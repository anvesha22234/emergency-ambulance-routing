/* emergency.c - the emergency control-centre logic */
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include "graph.h"
#include "searching.h"
#include "sorting.h"
#include "string_matching.h"
#include <stdio.h>
#include <string.h>

static const struct { const char *name; Priority pri; } TYPES[] = {
    {"Cardiac Arrest", PRI_CRITICAL}, {"Stroke", PRI_CRITICAL}, {"Severe Bleeding", PRI_CRITICAL},
    {"Road Accident", PRI_HIGH}, {"Burns/Fire", PRI_HIGH}, {"Breathing Difficulty", PRI_HIGH},
    {"Fracture", PRI_MEDIUM}, {"Pregnancy/Labour", PRI_MEDIUM}, {"High Fever", PRI_MEDIUM},
    {"Minor Injury", PRI_LOW}, {"General Illness", PRI_LOW}
};
#define NTYPES ((int)(sizeof TYPES / sizeof TYPES[0]))

int emergency_type_count(void) { return NTYPES; }
const char *emergency_type_name(int idx) { return (idx >= 0 && idx < NTYPES) ? TYPES[idx].name : "?"; }
const char *priority_name(Priority p) {
    switch (p) { case PRI_CRITICAL: return "CRITICAL"; case PRI_HIGH: return "HIGH"; case PRI_MEDIUM: return "MEDIUM"; default: return "LOW"; }
}
const char *call_status_name(CallStatus s) {
    switch (s) { case CALL_WAITING: return "Waiting"; case CALL_DISPATCHED: return "Dispatched"; case CALL_COMPLETED: return "Completed"; default: return "Cancelled"; }
}
const char *dispatch_code_text(int code) {
    switch (code) {
    case DISPATCH_OK: return "Dispatched";
    case DISPATCH_NO_CALLS: return "No waiting emergency calls";
    case DISPATCH_NO_AMBULANCE: return "NO AMBULANCE AVAILABLE";
    case DISPATCH_NO_HOSPITAL: return "NO HOSPITAL WITH FREE BEDS";
    default: return "No reachable ambulance/hospital (road network disconnected)";
    }
}
static const char *pri_colour(Priority p) {
    return p == PRI_CRITICAL ? CL_RED : p == PRI_HIGH ? CL_YELLOW : p == PRI_MEDIUM ? CL_CYAN : CL_GREEN;
}

/* Priority rule: type gives the base priority; description keywords can only ESCALATE it. */
Priority emergency_assign_priority(int type_idx, const char *desc) {
    static const char *crit[] = {"unconscious", "not breathing", "no pulse", "severe bleeding", "cardiac"};
    static const char *high[] = {"trapped", "fire", "chest pain", "difficulty breathing", "child", "bleeding"};
    Priority p = (type_idx >= 0 && type_idx < NTYPES) ? TYPES[type_idx].pri : PRI_LOW;
    if (!desc) return p;
    for (size_t i = 0; i < sizeof crit / sizeof crit[0]; i++)
        if (text_contains_ci(desc, crit[i])) { p = PRI_CRITICAL; break; }
    if (p > PRI_HIGH)
        for (size_t i = 0; i < sizeof high / sizeof high[0]; i++)
            if (text_contains_ci(desc, high[i])) { p = PRI_HIGH; break; }
    return p;
}

/* operator with the lowest current load whose skill level allows this priority */
static int pick_operator(Priority p) {
    int best = 0, bestload = 1 << 30;
    for (int i = 0; i < g_sys.operator_count; i++) {
        if ((int)p < g_sys.operators[i].level) continue;
        int load = 0;
        for (int k = 0; k < g_sys.call_count; k++)
            if (g_sys.calls[k].operator_id == g_sys.operators[i].id &&
                (g_sys.calls[k].status == CALL_WAITING || g_sys.calls[k].status == CALL_DISPATCHED)) load++;
        if (load < bestload) { bestload = load; best = g_sys.operators[i].id; }
    }
    return best;
}

int emergency_create(const char *name, const char *phone, int type_idx, const char *desc, int location, int *out_id) {
    if (!valid_name(name)) return ERR_EMPTY_NAME;
    if (!valid_phone(phone)) return ERR_INVALID_PHONE;
    if (type_idx < 0 || type_idx >= NTYPES) return ERR_INVALID_INPUT;
    if (location < 0 || location >= g_sys.location_count) return ERR_INVALID_LOCATION;
    if (g_sys.call_count >= MAX_CALLS) return ERR_FULL;
    EmergencyCall *c = &g_sys.calls[g_sys.call_count];
    memset(c, 0, sizeof *c);
    c->id = g_sys.next_call_id;
    str_copy(c->caller.name, NAME_LEN, name);
    str_copy(c->caller.phone, PHONE_LEN, phone);
    str_copy(c->type, NAME_LEN, TYPES[type_idx].name);
    str_copy(c->description, DESC_LEN, (desc && desc[0]) ? desc : TYPES[type_idx].name);
    c->location = location;
    c->priority = emergency_assign_priority(type_idx, c->description);
    c->status = CALL_WAITING;
    c->arrival = g_sys.next_arrival;
    c->operator_id = pick_operator(c->priority);
    PQItem it = { c->id, (int)c->priority, c->arrival };
    if (pq_push(&g_sys.waiting, it) != ERR_OK) return ERR_FULL;
    if (out_id) *out_id = c->id;
    log_event("Call %d received (%s, %s)", c->id, c->type, priority_name(c->priority));
    g_sys.call_count++; g_sys.next_call_id++; g_sys.next_arrival++;
    return ERR_OK;
}

/* Highest-priority waiting call. Stale heap entries (cancelled/dispatched) are discarded lazily. */
int emergency_peek_next(void) {
    PQItem it;
    while (pq_peek(&g_sys.waiting, &it) == ERR_OK) {
        int idx = find_call_index(it.id);
        if (idx >= 0 && g_sys.calls[idx].status == CALL_WAITING) return idx;
        pq_pop(&g_sys.waiting, &it);
    }
    return -1;
}

int emergency_plan(int call_idx, DispatchPlan *pl) {
    memset(pl, 0, sizeof *pl);
    pl->call_idx = call_idx; pl->amb_idx = pl->hosp_idx = -1;
    const EmergencyCall *c = &g_sys.calls[call_idx];
    const Graph *g = &g_sys.graph;
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
    /* steps 6-8: Dijkstra from every available ambulance, nearest wins */
    AmbCandidate cand[MAX_AMBULANCES]; int nc = 0, avail = 0;
    for (int i = 0; i < g_sys.ambulance_count; i++) {
        if (g_sys.ambulances[i].status != AMB_AVAILABLE) continue;
        avail++;
        dijkstra(g, g_sys.ambulances[i].location, dist, prev);
        if (dist[c->location] < INF_DIST) {
            cand[nc].index = i; cand[nc].id = g_sys.ambulances[i].id; cand[nc].distance = dist[c->location]; nc++;
        }
    }
    if (avail == 0) return DISPATCH_NO_AMBULANCE;
    if (nc == 0) return DISPATCH_UNREACHABLE;
    quick_sort(cand, (size_t)nc, sizeof cand[0], cmp_amb_candidate, PIVOT_MEDIAN3);
    pl->amb_idx = cand[0].index; pl->amb_dist = cand[0].distance; pl->candidates = nc;
    const Ambulance *amb = &g_sys.ambulances[pl->amb_idx];
    dijkstra(g, amb->location, dist, prev);
    route_build(prev, amb->location, c->location, dist, &pl->to_scene);
    /* steps 9-11: routes scene -> hospitals; best score among hospitals with free beds */
    dijkstra(g, c->location, dist, prev);
    int open = 0, best = -1, bscore = 0, bdist = 0;
    for (int h = 0; h < g_sys.hospital_count; h++) {
        const Hospital *hp = &g_sys.hospitals[h];
        if (hp->beds.available <= 0) continue;
        open++;
        if (dist[hp->location] >= INF_DIST) continue;
        int s = hospital_score(hp, dist[hp->location], c->priority);
        if (best < 0 || s < bscore || (s == bscore && (dist[hp->location] < bdist ||
            (dist[hp->location] == bdist && hp->id < g_sys.hospitals[best].id)))) {
            best = h; bscore = s; bdist = dist[hp->location];
        }
    }
    if (open == 0) return DISPATCH_NO_HOSPITAL;
    if (best < 0) return DISPATCH_UNREACHABLE;
    pl->hosp_idx = best; pl->hosp_dist = bdist; pl->hosp_score = bscore;
    route_build(prev, c->location, g_sys.hospitals[best].location, dist, &pl->to_hospital);
    return DISPATCH_OK;
}

/* step 12: update statuses */
int emergency_commit(const DispatchPlan *pl) {
    if (pl->call_idx < 0 || pl->amb_idx < 0 || pl->hosp_idx < 0) return ERR_INVALID_INPUT;
    EmergencyCall *c = &g_sys.calls[pl->call_idx];
    Ambulance *a = &g_sys.ambulances[pl->amb_idx];
    Hospital *h = &g_sys.hospitals[pl->hosp_idx];
    if (c->status != CALL_WAITING || a->status != AMB_AVAILABLE || h->beds.available <= 0) return ERR_STATE;
    a->status = AMB_BUSY; a->current_call = c->id;
    h->beds.available--;
    c->status = CALL_DISPATCHED; c->ambulance_id = a->id; c->hospital_id = h->id;
    c->amb_dist = pl->amb_dist; c->hosp_dist = pl->hosp_dist;
    log_event("Call %d dispatched: ambulance %d -> hospital %d", c->id, a->id, h->id);
    return ERR_OK;
}
int emergency_dispatch_next(DispatchPlan *pl) {
    int idx = emergency_peek_next();
    if (idx < 0) { memset(pl, 0, sizeof *pl); return DISPATCH_NO_CALLS; }
    int code = emergency_plan(idx, pl);
    if (code != DISPATCH_OK) { g_sys.overload_alerts++; return code; }
    if (emergency_commit(pl) != ERR_OK) return DISPATCH_UNREACHABLE;
    PQItem it;
    pq_pop(&g_sys.waiting, &it);              /* it was the heap top (peek) */
    return DISPATCH_OK;
}

static void release_resources(EmergencyCall *c, int move_ambulance) {
    int ai = find_ambulance_index(c->ambulance_id), hi = find_hospital_index(c->hospital_id);
    if (ai >= 0 && g_sys.ambulances[ai].current_call == c->id) {
        g_sys.ambulances[ai].status = AMB_AVAILABLE;
        g_sys.ambulances[ai].current_call = 0;
        if (move_ambulance && hi >= 0) g_sys.ambulances[ai].location = g_sys.hospitals[hi].location;
    }
    if (hi >= 0 && g_sys.hospitals[hi].beds.available < g_sys.hospitals[hi].beds.total) g_sys.hospitals[hi].beds.available++;
}
int emergency_complete(int call_id) {
    int i = find_call_index(call_id);
    if (i < 0) return ERR_NOT_FOUND;
    EmergencyCall *c = &g_sys.calls[i];
    if (c->status != CALL_DISPATCHED) return ERR_STATE;
    release_resources(c, 1);
    c->status = CALL_COMPLETED;
    log_event("Call %d completed, ambulance %d released", c->id, c->ambulance_id);
    return ERR_OK;
}
int emergency_cancel(int call_id) {
    int i = find_call_index(call_id);
    if (i < 0) return ERR_NOT_FOUND;
    EmergencyCall *c = &g_sys.calls[i];
    if (c->status == CALL_COMPLETED || c->status == CALL_CANCELLED) return ERR_STATE;
    if (c->status == CALL_DISPATCHED) release_resources(c, 0);
    c->status = CALL_CANCELLED;
    log_event("Call %d cancelled", c->id);
    return ERR_OK;
}
int emergency_count_status(CallStatus s) {
    int n = 0;
    for (int i = 0; i < g_sys.call_count; i++) if (g_sys.calls[i].status == s) n++;
    return n;
}

/* ---------------- display ---------------- */
void print_call_table_header(void) {
    printf("\n %-5s %-9s %-20s %-14s %-18s %-11s %4s %4s %4s\n", "ID", "Priority", "Type", "Caller", "Location", "Status", "Arr", "Amb", "Hosp");
    print_rule(100);
}
void print_call_row(const EmergencyCall *c) {
    char amb[12] = "-", hos[12] = "-";
    if (c->ambulance_id) snprintf(amb, sizeof amb, "%d", c->ambulance_id);
    if (c->hospital_id) snprintf(hos, sizeof hos, "%d", c->hospital_id);
    printf(" %-5d %s%-9s%s %-20s %-14.14s %-18.18s %-11s %4ld %4s %4s\n", c->id, clr(pri_colour(c->priority)),
           priority_name(c->priority), clr(CL_RESET), c->type, c->caller.name, location_name(c->location),
           call_status_name(c->status), c->arrival, amb, hos);
}
void print_call_table(const EmergencyCall *list, int n) {
    if (n == 0) { printf(" (no emergency calls)\n"); return; }
    print_call_table_header();
    for (int i = 0; i < n; i++) print_call_row(&list[i]);
}
void print_call_detail(const EmergencyCall *c) {
    printf("\n Call #%d  [%s%s%s]  status: %s\n", c->id, clr(pri_colour(c->priority)), priority_name(c->priority), clr(CL_RESET), call_status_name(c->status));
    printf("   Caller: %s (%s)\n   Type: %s\n   Description: %s\n   Location: %s\n   Arrival tick: %ld   Operator: %d\n",
           c->caller.name, c->caller.phone, c->type, c->description, location_name(c->location), c->arrival, c->operator_id);
    if (c->ambulance_id) printf("   Ambulance: %d (%d km)   Hospital: %d (%d km)\n", c->ambulance_id, c->amb_dist, c->hospital_id, c->hosp_dist);
}
static void print_plan(const DispatchPlan *pl, int committed) {
    const EmergencyCall *c = &g_sys.calls[pl->call_idx];
    const Ambulance *a = &g_sys.ambulances[pl->amb_idx];
    const Hospital *h = &g_sys.hospitals[pl->hosp_idx];
    print_call_detail(c);
    printf("\n %s--- %s ---%s\n", clr(CL_BOLD), committed ? "DISPATCH INFORMATION" : "PROPOSED DISPATCH (preview, nothing changed)", clr(CL_RESET));
    printf(" Ambulance : %d (%s) from %s -- nearest of %d reachable available unit(s)\n", a->id, a->plate, location_name(a->location), pl->candidates);
    printf("   Route to scene   : "); route_print(&pl->to_scene); printf("\n");
    printf(" Hospital  : %d %s -- score %d (distance %d km), free beds %s%d\n", h->id, h->name, pl->hosp_score, pl->hosp_dist, committed ? "after allocation: " : "now: ", h->beds.available);
    printf("   Route to hospital: "); route_print(&pl->to_hospital); printf("\n");
    printf(" Total trip : %d km\n", pl->amb_dist + pl->hosp_dist);
}
void print_overload_status(void) {
    int waiting = emergency_count_status(CALL_WAITING), freeamb = ambulance_count_status(AMB_AVAILABLE), beds = hospital_total_available();
    if (waiting > 0 && freeamb == 0) printf(" %s!! OVERLOAD ALERT: %d call(s) waiting and NO ambulance available.%s\n", clr(CL_RED), waiting, clr(CL_RESET));
    if (waiting > freeamb && freeamb > 0) printf(" %s!  ALERT: %d call(s) waiting but only %d ambulance(s) free.%s\n", clr(CL_YELLOW), waiting, freeamb, clr(CL_RESET));
    if (beds == 0 && g_sys.hospital_count > 0) printf(" %s!! OVERLOAD ALERT: no free hospital beds anywhere.%s\n", clr(CL_RED), clr(CL_RESET));
}
static void alert(int code) {
    printf("\n %s!! OVERLOAD ALERT: %s%s\n", clr(CL_RED), dispatch_code_text(code), clr(CL_RESET));
    if (code != DISPATCH_NO_CALLS) printf("    The call stays in the priority queue and keeps its place; retry when resources are free.\n");
}

/* ---------------- menu actions ---------------- */
void ui_add_emergency(void) {
    print_title("ADD EMERGENCY CALL");
    if (g_sys.location_count == 0) { printf(" ! No locations exist. Add locations first (menu 10).\n"); return; }
    if (g_sys.call_count >= MAX_CALLS) { printf(" ! %s\n", err_text(ERR_FULL)); return; }
    char name[NAME_LEN], phone[PHONE_LEN + 8], desc[DESC_LEN];
    for (;;) {
        if (!read_line(" Caller name: ", name, sizeof name)) return;
        if (valid_name(name)) break;
        printf(" ! %s\n", err_text(ERR_EMPTY_NAME));
    }
    for (;;) {
        if (!read_line(" Caller phone: ", phone, sizeof phone)) return;
        if (valid_phone(phone)) break;
        printf(" ! %s\n", err_text(ERR_INVALID_PHONE));
    }
    printf(" Emergency types:\n");
    for (int i = 0; i < NTYPES; i++) printf("  %2d. %-22s (base priority %d)\n", i + 1, TYPES[i].name, (int)TYPES[i].pri);
    int t, loc;
    if (!read_int(" Type number: ", 1, NTYPES, &t)) return;
    if (!read_line(" Short description (optional): ", desc, sizeof desc)) return;
    printf(" "); graph_print_locations_compact();
    if (!read_int(" Location ID: ", 0, g_sys.location_count - 1, &loc)) return;
    int id, r = emergency_create(name, phone, t - 1, desc, loc, &id);
    if (r != ERR_OK) { printf(" ! %s\n", err_text(r)); return; }
    printf(" %sEmergency #%d registered.%s Priority assigned automatically: %s (%d)\n", clr(CL_GREEN), id, clr(CL_RESET),
           priority_name(g_sys.calls[g_sys.call_count - 1].priority), (int)g_sys.calls[g_sys.call_count - 1].priority);
    printf(" Queue position is decided by priority first, then arrival order.\n");
}
void ui_view_calls(void) {
    print_title("ALL EMERGENCY CALLS");
    print_call_table(g_sys.calls, g_sys.call_count);
    printf("\n Waiting: %d   Dispatched: %d   Completed: %d   Cancelled: %d\n", emergency_count_status(CALL_WAITING),
           emergency_count_status(CALL_DISPATCHED), emergency_count_status(CALL_COMPLETED), emergency_count_status(CALL_CANCELLED));
    print_overload_status();
}
void ui_process_next(void) {
    print_title("PROCESS NEXT EMERGENCY (preview)");
    printf(" Rule: lowest priority number first (1 Critical ... 4 Low); equal priority -> earlier arrival first.\n");
    int idx = emergency_peek_next();
    if (idx < 0) { alert(DISPATCH_NO_CALLS); return; }
    DispatchPlan pl;
    int code = emergency_plan(idx, &pl);
    if (code != DISPATCH_OK) { print_call_detail(&g_sys.calls[idx]); g_sys.overload_alerts++; alert(code); return; }
    print_plan(&pl, 0);
    printf("\n Use menu 4 to dispatch it.\n");
}
void ui_dispatch(void) {
    print_title("DISPATCH AMBULANCE");
    int mode;
    printf(" 1. Dispatch the next emergency\n 2. Dispatch as many waiting emergencies as possible\n");
    if (!read_int("Choice: ", 1, 2, &mode)) return;
    int done = 0;
    do {
        DispatchPlan pl;
        int code = emergency_dispatch_next(&pl);
        if (code == DISPATCH_OK) { print_plan(&pl, 1); done++; }
        else { alert(code); break; }
    } while (mode == 2);
    printf("\n %d emergency call(s) dispatched.\n", done);
}
static void print_filtered(CallStatus s1, int use2, CallStatus s2, const char *none) {
    int n = 0;
    for (int i = 0; i < g_sys.call_count; i++)
        if (g_sys.calls[i].status == s1 || (use2 && g_sys.calls[i].status == s2)) { if (!n++) print_call_table_header(); print_call_row(&g_sys.calls[i]); }
    if (!n) printf(" %s\n", none);
}
void ui_complete_menu(void) {
    for (;;) {
        print_title("COMPLETE / CANCEL EMERGENCY");
        printf(" 1. Complete a dispatched emergency\n 2. Cancel an emergency\n 3. Show active emergencies\n 4. Show completed emergencies\n 0. Back\n");
        int c, id;
        if (!read_int("Choice: ", 0, 4, &c) || c == 0) return;
        if (c == 1 || c == 2) {
            print_filtered(CALL_DISPATCHED, c == 2, CALL_WAITING, "No active emergencies.");
            if (!read_int(" Call ID: ", 1, 999999, &id)) return;
            int r = (c == 1) ? emergency_complete(id) : emergency_cancel(id);
            if (r != ERR_OK) printf(" ! %s\n", err_text(r));
            else printf(" %sEmergency #%d %s.%s Ambulance released and hospital bed restored where applicable.\n", clr(CL_GREEN), id, c == 1 ? "completed" : "cancelled", clr(CL_RESET));
        } else if (c == 3) { print_title("ACTIVE EMERGENCIES"); print_filtered(CALL_WAITING, 1, CALL_DISPATCHED, "No active emergencies."); }
        else { print_title("COMPLETED EMERGENCIES"); print_filtered(CALL_COMPLETED, 0, CALL_COMPLETED, "No completed emergencies."); }
    }
}
