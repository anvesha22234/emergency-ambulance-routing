/* file_manager.c
 * File format: plain text, one record per line, fields separated by '|'.
 * Lines starting with '#' are comments. Saving writes to "<file>.tmp" first and then replaces the
 * old file, so a failed save never destroys existing data. Loading works on a COPY of the system
 * state and only commits it when at least one file was readable; bad lines are skipped and counted. */
#include "file_manager.h"
#include "models.h"
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include "graph.h"
#include "searching.h"
#include "sorting.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

char g_file_prefix[64] = "";
int g_load_bad_lines = 0;

static void make_path(char *out, size_t n, const char *base, const char *suffix) {
    snprintf(out, n, "%s%s%s", g_file_prefix, base, suffix);
}
static int replace_file(const char *tmp, const char *final) {
    if (rename(tmp, final) == 0) return 1;
    remove(final);                                   /* some systems refuse to overwrite */
    return rename(tmp, final) == 0;
}
static int save_one(const char *base, int (*writer)(FILE *)) {
    char path[160], tmp[170];
    make_path(path, sizeof path, base, "");
    make_path(tmp, sizeof tmp, base, ".tmp");
    FILE *f = fopen(tmp, "w");
    if (!f) return ERR_FILE;
    int ok = writer(f);
    if (fflush(f) != 0 || ferror(f)) ok = 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok) { remove(tmp); return ERR_FILE; }
    return replace_file(tmp, path) ? ERR_OK : ERR_FILE;
}
static int w_locations(FILE *f) {
    fprintf(f, "# EMS locations file v1\n# L|id|name   and   E|from|to|km\n");
    for (int i = 0; i < g_sys.location_count; i++) fprintf(f, "L|%d|%s\n", i, g_sys.locations[i].name);
    for (int u = 0; u < g_sys.location_count; u++)
        for (int v = u + 1; v < g_sys.location_count; v++)
            if (g_sys.graph.w[u][v] < INF_DIST) fprintf(f, "E|%d|%d|%d\n", u, v, g_sys.graph.w[u][v]);
    return 1;
}
static int w_ambulances(FILE *f) {
    fprintf(f, "# EMS ambulances file v1\n# id|plate|location|status(0 avail,1 busy,2 unavailable)|current_call\n");
    for (int i = 0; i < g_sys.ambulance_count; i++) {
        const Ambulance *a = &g_sys.ambulances[i];
        fprintf(f, "%d|%s|%d|%d|%d\n", a->id, a->plate, a->location, (int)a->status, a->current_call);
    }
    return 1;
}
static int w_hospitals(FILE *f) {
    fprintf(f, "# EMS hospitals file v1\n# id|name|location|total_beds|available_beds\n");
    for (int i = 0; i < g_sys.hospital_count; i++) {
        const Hospital *h = &g_sys.hospitals[i];
        fprintf(f, "%d|%s|%d|%d|%d\n", h->id, h->name, h->location, h->beds.total, h->beds.available);
    }
    return 1;
}
static int w_operators(FILE *f) {
    fprintf(f, "# EMS operators file v1\n# id|name|level\n");
    for (int i = 0; i < g_sys.operator_count; i++) fprintf(f, "%d|%s|%d\n", g_sys.operators[i].id, g_sys.operators[i].name, g_sys.operators[i].level);
    return 1;
}
static int w_calls(FILE *f) {
    fprintf(f, "# EMS emergency calls file v1\n# id|caller|phone|type|description|location|priority|status|arrival|ambulance|hospital|operator|amb_km|hosp_km\n");
    for (int i = 0; i < g_sys.call_count; i++) {
        const EmergencyCall *c = &g_sys.calls[i];
        fprintf(f, "%d|%s|%s|%s|%s|%d|%d|%d|%ld|%d|%d|%d|%d|%d\n", c->id, c->caller.name, c->caller.phone, c->type, c->description,
                c->location, (int)c->priority, (int)c->status, c->arrival, c->ambulance_id, c->hospital_id, c->operator_id, c->amb_dist, c->hosp_dist);
    }
    return 1;
}
int fm_save_all(void) {
    int r = ERR_OK;
    if (save_one(FILE_LOCATIONS, w_locations) != ERR_OK) r = ERR_FILE;
    if (save_one(FILE_AMBULANCES, w_ambulances) != ERR_OK) r = ERR_FILE;
    if (save_one(FILE_HOSPITALS, w_hospitals) != ERR_OK) r = ERR_FILE;
    if (save_one(FILE_OPERATORS, w_operators) != ERR_OK) r = ERR_FILE;
    if (save_one(FILE_CALLS, w_calls) != ERR_OK) r = ERR_FILE;
    return r;
}

/* ---------------- loading ---------------- */
static int split_fields(char *line, char *f[], int max) {      /* keeps empty fields */
    int n = 0;
    f[n++] = line;
    for (char *p = line; *p && n < max; p++) if (*p == '|') { *p = '\0'; f[n++] = p + 1; }
    return n;
}
static int parse_long(const char *s, long *out) {
    char *end;
    if (!s || !*s) return 0;
    *out = strtol(s, &end, 10);
    return *end == '\0';
}
typedef int (*LineFn)(SystemState *t, char *line);
static int load_lines(const char *base, SystemState *t, LineFn fn, int *bad) {
    char path[160], line[600];
    make_path(path, sizeof path, base, "");
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        size_t l = strlen(line);
        if (l && line[l - 1] == '\n') line[--l] = '\0';
        else if (l == sizeof line - 1) { (*bad)++; int ch; while ((ch = fgetc(f)) != '\n' && ch != EOF) { } continue; }
        if (l && line[l - 1] == '\r') line[--l] = '\0';
        if (l == 0 || line[0] == '#') continue;
        if (!fn(t, line)) (*bad)++;
    }
    fclose(f);
    return 1;
}
static int p_location(SystemState *t, char *line) {
    char *f[5]; long a, b, c;
    int n = split_fields(line, f, 5);
    if (f[0][0] == 'L' && n == 3) {
        if (!parse_long(f[1], &a) || a != t->location_count || t->location_count >= MAX_LOCATIONS || !valid_name(f[2])) return 0;
        t->locations[a].id = (int)a; str_copy(t->locations[a].name, NAME_LEN, f[2]);
        t->location_count++; t->graph.n = t->location_count;
        return 1;
    }
    if (f[0][0] == 'E' && n == 4) {
        if (!parse_long(f[1], &a) || !parse_long(f[2], &b) || !parse_long(f[3], &c)) return 0;
        if (a < 0 || b < 0 || a >= t->location_count || b >= t->location_count || a == b || c <= 0 || c > 100000) return 0;
        t->graph.w[a][b] = t->graph.w[b][a] = (int)c;
        return 1;
    }
    return 0;
}
static int p_ambulance(SystemState *t, char *line) {
    char *f[6]; long id, loc, st, cc;
    if (split_fields(line, f, 6) != 5) return 0;
    if (!parse_long(f[0], &id) || !parse_long(f[2], &loc) || !parse_long(f[3], &st) || !parse_long(f[4], &cc)) return 0;
    if (id <= 0 || id > 999999 || !valid_name(f[1]) || loc < 0 || loc >= t->location_count || st < 0 || st > 2 || t->ambulance_count >= MAX_AMBULANCES) return 0;
    Ambulance *a = &t->ambulances[t->ambulance_count++];
    memset(a, 0, sizeof *a);
    a->id = (int)id; str_copy(a->plate, NAME_LEN, f[1]); a->location = (int)loc; a->status = (AmbStatus)st; a->current_call = (int)cc;
    return 1;
}
static int p_hospital(SystemState *t, char *line) {
    char *f[6]; long id, loc, tot, av;
    if (split_fields(line, f, 6) != 5) return 0;
    if (!parse_long(f[0], &id) || !parse_long(f[2], &loc) || !parse_long(f[3], &tot) || !parse_long(f[4], &av)) return 0;
    if (id <= 0 || id > 999999 || !valid_name(f[1]) || loc < 0 || loc >= t->location_count || tot < 1 || tot > 10000 || av < 0 || av > tot || t->hospital_count >= MAX_HOSPITALS) return 0;
    Hospital *h = &t->hospitals[t->hospital_count++];
    memset(h, 0, sizeof *h);
    h->id = (int)id; str_copy(h->name, NAME_LEN, f[1]); h->location = (int)loc; h->beds.total = (int)tot; h->beds.available = (int)av;
    return 1;
}
static int p_operator(SystemState *t, char *line) {
    char *f[4]; long id, lv;
    if (split_fields(line, f, 4) != 3) return 0;
    if (!parse_long(f[0], &id) || !parse_long(f[2], &lv) || id <= 0 || lv < 1 || lv > 4 || !valid_name(f[1]) || t->operator_count >= MAX_OPERATORS) return 0;
    Operator *o = &t->operators[t->operator_count++];
    o->id = (int)id; str_copy(o->name, NAME_LEN, f[1]); o->level = (int)lv;
    return 1;
}
static int p_call(SystemState *t, char *line) {
    char *f[15]; long v[14];
    if (split_fields(line, f, 15) != 14) return 0;
    static const int numeric[] = {0, 5, 6, 7, 8, 9, 10, 11, 12, 13};
    for (size_t i = 0; i < sizeof numeric / sizeof numeric[0]; i++) if (!parse_long(f[numeric[i]], &v[numeric[i]])) return 0;
    if (v[0] <= 0 || v[0] > 999999 || !valid_name(f[1]) || !valid_phone(f[2]) || !valid_name(f[3]) || v[5] < 0 || v[5] >= t->location_count ||
        v[6] < 1 || v[6] > 4 || v[7] < 0 || v[7] > 3 || v[8] < 0 || t->call_count >= MAX_CALLS) return 0;
    EmergencyCall *c = &t->calls[t->call_count++];
    memset(c, 0, sizeof *c);
    c->id = (int)v[0]; str_copy(c->caller.name, NAME_LEN, f[1]); str_copy(c->caller.phone, PHONE_LEN, f[2]);
    str_copy(c->type, NAME_LEN, f[3]); str_copy(c->description, DESC_LEN, f[4]);
    c->location = (int)v[5]; c->priority = (Priority)v[6]; c->status = (CallStatus)v[7]; c->arrival = v[8];
    c->ambulance_id = (int)v[9]; c->hospital_id = (int)v[10]; c->operator_id = (int)v[11]; c->amb_dist = (int)v[12]; c->hosp_dist = (int)v[13];
    return 1;
}
/* sort by ID and drop duplicate IDs (binary search relies on sorted unique IDs) */
static int dedupe(void *base, int n, size_t sz, CmpFn cmp, KeyFn key, int *bad) {
    merge_sort(base, (size_t)n, sz, cmp);
    int w = 0;
    char *a = base;
    for (int i = 0; i < n; i++) {
        if (w > 0 && key(a + (size_t)(w - 1) * sz) == key(a + (size_t)i * sz)) { (*bad)++; continue; }
        if (w != i) memcpy(a + (size_t)w * sz, a + (size_t)i * sz, sz);
        w++;
    }
    return w;
}
int fm_load_all(void) {
    SystemState *t = malloc(sizeof *t);
    if (!t) return 0;
    memcpy(t, &g_sys, sizeof *t);
    int found = 0, bad = 0;
    g_load_bad_lines = 0;
    /* locations first: other files validate their location IDs against them */
    char path[160];
    make_path(path, sizeof path, FILE_LOCATIONS, "");
    FILE *probe = fopen(path, "r");
    if (probe) {
        fclose(probe);
        t->location_count = 0; memset(t->locations, 0, sizeof t->locations); graph_init(&t->graph, 0);
        found += load_lines(FILE_LOCATIONS, t, p_location, &bad);
    }
    make_path(path, sizeof path, FILE_AMBULANCES, "");
    if ((probe = fopen(path, "r")) != NULL) { fclose(probe); t->ambulance_count = 0; found += load_lines(FILE_AMBULANCES, t, p_ambulance, &bad); t->ambulance_count = dedupe(t->ambulances, t->ambulance_count, sizeof(Ambulance), cmp_amb_id, key_ambulance, &bad); }
    make_path(path, sizeof path, FILE_HOSPITALS, "");
    if ((probe = fopen(path, "r")) != NULL) { fclose(probe); t->hospital_count = 0; found += load_lines(FILE_HOSPITALS, t, p_hospital, &bad); t->hospital_count = dedupe(t->hospitals, t->hospital_count, sizeof(Hospital), cmp_hosp_id, key_hospital, &bad); }
    make_path(path, sizeof path, FILE_OPERATORS, "");
    if ((probe = fopen(path, "r")) != NULL) { fclose(probe); t->operator_count = 0; found += load_lines(FILE_OPERATORS, t, p_operator, &bad); }
    make_path(path, sizeof path, FILE_CALLS, "");
    if ((probe = fopen(path, "r")) != NULL) { fclose(probe); t->call_count = 0; found += load_lines(FILE_CALLS, t, p_call, &bad); t->call_count = dedupe(t->calls, t->call_count, sizeof(EmergencyCall), cmp_call_id, key_call, &bad); }
    if (found == 0) { free(t); return 0; }
    /* rebuild derived data: next IDs and the priority queue */
    t->next_call_id = 1001; t->next_arrival = 1;
    pq_init(&t->waiting);
    for (int i = 0; i < t->call_count; i++) {
        if (t->calls[i].id >= t->next_call_id) t->next_call_id = t->calls[i].id + 1;
        if (t->calls[i].arrival >= t->next_arrival) t->next_arrival = t->calls[i].arrival + 1;
        if (t->calls[i].status == CALL_WAITING) { PQItem it = { t->calls[i].id, (int)t->calls[i].priority, t->calls[i].arrival }; pq_push(&t->waiting, it); }
    }
    memcpy(&g_sys, t, sizeof g_sys);
    free(t);
    g_load_bad_lines = bad;
    return found;
}

void fm_describe_format(void) {
    printf("\n File format (plain text, '|' separated, '#' lines are comments, saved via temp file + replace):\n"
           "  locations.txt        L|id|name            E|from|to|km\n"
           "  ambulances.txt       id|plate|location|status|current_call\n"
           "  hospitals.txt        id|name|location|total_beds|available_beds\n"
           "  operators.txt        id|name|level\n"
           "  emergency_calls.txt  id|caller|phone|type|description|location|priority|status|arrival|ambulance|hospital|operator|amb_km|hosp_km\n"
           "  reports.txt          human-readable summary report (written by menu 16)\n");
}
void ui_save(void) {
    print_title("SAVE DATA");
    if (fm_save_all() == ERR_OK) printf(" %sAll records saved.%s\n", clr(CL_GREEN), clr(CL_RESET));
    else printf(" %s! Some files could not be written; existing files were left untouched.%s\n", clr(CL_RED), clr(CL_RESET));
    fm_describe_format();
}
void ui_load(void) {
    print_title("LOAD DATA");
    int n = fm_load_all();
    if (n == 0) { printf(" %s! No saved files found; current data kept unchanged.%s\n", clr(CL_YELLOW), clr(CL_RESET)); return; }
    printf(" Loaded %d file(s): %d locations, %d ambulances, %d hospitals, %d calls.\n", n, g_sys.location_count, g_sys.ambulance_count, g_sys.hospital_count, g_sys.call_count);
    if (g_load_bad_lines) printf(" %s! %d corrupted/duplicate line(s) were skipped.%s\n", clr(CL_YELLOW), g_load_bad_lines, clr(CL_RESET));
}

/* ---------------- reports ---------------- */
void report_write(FILE *o, int to_console) {
    (void)to_console;
    int byp[5] = {0}, bys[4] = {0};
    long dist_amb = 0, dist_hosp = 0; int dn = 0;
    for (int i = 0; i < g_sys.call_count; i++) {
        const EmergencyCall *c = &g_sys.calls[i];
        byp[c->priority]++; bys[c->status]++;
        if (c->ambulance_id) { dist_amb += c->amb_dist; dist_hosp += c->hosp_dist; dn++; }
    }
    time_t now = time(NULL);
    fprintf(o, "=== SMART EMERGENCY AMBULANCE ROUTING - SUMMARY REPORT ===\nGenerated: %s", ctime(&now));
    fprintf(o, "\nEMERGENCIES (%d total)\n  Waiting %d | Dispatched %d | Completed %d | Cancelled %d\n", g_sys.call_count, bys[0], bys[1], bys[2], bys[3]);
    fprintf(o, "  By priority: Critical %d | High %d | Medium %d | Low %d\n", byp[1], byp[2], byp[3], byp[4]);
    if (dn) fprintf(o, "  Average ambulance distance %.1f km, average hospital distance %.1f km (over %d dispatched)\n", (double)dist_amb / dn, (double)dist_hosp / dn, dn);
    fprintf(o, "\nAMBULANCES (%d)\n  Available %d | Busy %d | Unavailable %d\n", g_sys.ambulance_count, ambulance_count_status(AMB_AVAILABLE), ambulance_count_status(AMB_BUSY), ambulance_count_status(AMB_UNAVAILABLE));
    fprintf(o, "\nHOSPITALS (%d)\n", g_sys.hospital_count);
    int tb = 0, fb = 0;
    for (int i = 0; i < g_sys.hospital_count; i++) {
        const Hospital *h = &g_sys.hospitals[i];
        tb += h->beds.total; fb += h->beds.available;
        fprintf(o, "  %-26s %3d/%3d beds free (%d%% occupied)\n", h->name, h->beds.available, h->beds.total, h->beds.total ? (h->beds.total - h->beds.available) * 100 / h->beds.total : 0);
    }
    fprintf(o, "  Region: %d of %d beds free\n", fb, tb);
    fprintf(o, "\nOPERATOR LOAD\n");
    for (int i = 0; i < g_sys.operator_count; i++) {
        int load = 0;
        for (int k = 0; k < g_sys.call_count; k++)
            if (g_sys.calls[k].operator_id == g_sys.operators[i].id && (g_sys.calls[k].status == CALL_WAITING || g_sys.calls[k].status == CALL_DISPATCHED)) load++;
        fprintf(o, "  %-12s level %d: %d active call(s)\n", g_sys.operators[i].name, g_sys.operators[i].level, load);
    }
    fprintf(o, "\nOVERLOAD ALERTS RAISED THIS SESSION: %d\n", g_sys.overload_alerts);
    fprintf(o, "\nRECENT EVENTS (newest first)\n");
    for (int i = g_sys.log_count - 1; i >= 0 && i >= g_sys.log_count - 10; i--) fprintf(o, "  - %s\n", g_sys.log[i]);
}
int report_generate(void) {
    print_title("SUMMARY REPORT");
    report_write(stdout, 1);
    print_overload_status();
    char path[160];
    make_path(path, sizeof path, FILE_REPORT, "");
    FILE *f = fopen(path, "w");
    if (!f) { printf(" ! Could not write %s\n", path); return ERR_FILE; }
    report_write(f, 0);
    if (fclose(f) != 0) { printf(" ! Error while writing %s\n", path); return ERR_FILE; }
    printf("\n Report also saved to %s\n", path);
    return ERR_OK;
}
