/* ambulance.c */
#include "ambulance.h"
#include "searching.h"
#include "graph.h"
#include <stdio.h>
#include <string.h>

const char *ambulance_status_name(AmbStatus s) {
    switch (s) { case AMB_AVAILABLE: return "Available"; case AMB_BUSY: return "Busy"; default: return "Unavailable"; }
}
int ambulance_add(int id, const char *plate, int location, AmbStatus status) {
    if (id <= 0 || id > 999999) return ERR_INVALID_INPUT;
    if (!valid_name(plate)) return ERR_EMPTY_NAME;
    if (location < 0 || location >= g_sys.location_count) return ERR_INVALID_LOCATION;
    if (status != AMB_AVAILABLE && status != AMB_BUSY && status != AMB_UNAVAILABLE) return ERR_INVALID_INPUT;
    if (g_sys.ambulance_count >= MAX_AMBULANCES) return ERR_FULL;
    if (find_ambulance_index(id) >= 0) return ERR_DUPLICATE;
    int pos = g_sys.ambulance_count;                    /* sorted insertion keeps binary search valid */
    while (pos > 0 && g_sys.ambulances[pos - 1].id > id) { g_sys.ambulances[pos] = g_sys.ambulances[pos - 1]; pos--; }
    Ambulance *a = &g_sys.ambulances[pos];
    memset(a, 0, sizeof *a);
    a->id = id; str_copy(a->plate, NAME_LEN, plate); a->location = location; a->status = status;
    g_sys.ambulance_count++;
    return ERR_OK;
}
int ambulance_set_status(int id, AmbStatus status) {
    int i = find_ambulance_index(id);
    if (i < 0) return ERR_NOT_FOUND;
    if (status != AMB_AVAILABLE && status != AMB_UNAVAILABLE) return ERR_STATE;
    if (g_sys.ambulances[i].status == AMB_BUSY) return ERR_STATE;   /* finish the emergency first */
    g_sys.ambulances[i].status = status;
    return ERR_OK;
}
int ambulance_count_status(AmbStatus s) {
    int c = 0;
    for (int i = 0; i < g_sys.ambulance_count; i++) if (g_sys.ambulances[i].status == s) c++;
    return c;
}
void print_ambulance_table(const Ambulance *list, int n) {
    printf("\n %-6s %-18s %-22s %-12s %s\n", "ID", "Plate", "Base/Location", "Status", "Call");
    print_rule(70);
    for (int i = 0; i < n; i++) {
        const char *col = list[i].status == AMB_AVAILABLE ? CL_GREEN : list[i].status == AMB_BUSY ? CL_YELLOW : CL_RED;
        printf(" %-6d %-18s %-22s %s%-12s%s ", list[i].id, list[i].plate, location_name(list[i].location),
               clr(col), ambulance_status_name(list[i].status), clr(CL_RESET));
        if (list[i].current_call) printf("%d\n", list[i].current_call); else printf("-\n");
    }
}
void ui_add_ambulance(void) {
    print_title("ADD AMBULANCE");
    if (g_sys.location_count == 0) { printf(" ! Add locations first (menu 10).\n"); return; }
    if (g_sys.ambulance_count >= MAX_AMBULANCES) { printf(" ! %s\n", err_text(ERR_FULL)); return; }
    int id, loc, st; char plate[NAME_LEN];
    for (;;) {
        if (!read_int(" Ambulance ID (1-999999): ", 1, 999999, &id)) return;
        if (find_ambulance_index(id) >= 0) { printf(" ! ID %d already exists.\n", id); continue; }
        break;
    }
    for (;;) {
        if (!read_line(" Plate / vehicle name: ", plate, sizeof plate)) return;
        if (valid_name(plate)) break;
        printf(" ! %s\n", err_text(ERR_EMPTY_NAME));
    }
    printf(" "); graph_print_locations_compact();
    if (!read_int(" Base location ID: ", 0, g_sys.location_count - 1, &loc)) return;
    if (!read_int(" Status (0 available, 2 unavailable): ", 0, 2, &st)) return;
    if (st == 1) { printf(" ! Busy is set automatically by dispatch; using Available.\n"); st = 0; }
    int r = ambulance_add(id, plate, loc, (AmbStatus)st);
    if (r != ERR_OK) printf(" ! %s\n", err_text(r)); else { printf(" Ambulance %d added.\n", id); log_event("Ambulance %d added", id); }
}
void ui_view_ambulances(void) {
    print_title("AMBULANCES");
    if (g_sys.ambulance_count == 0) { printf(" No ambulances registered.\n"); return; }
    print_ambulance_table(g_sys.ambulances, g_sys.ambulance_count);
    printf("\n Available: %d   Busy: %d   Unavailable: %d\n", ambulance_count_status(AMB_AVAILABLE),
           ambulance_count_status(AMB_BUSY), ambulance_count_status(AMB_UNAVAILABLE));
    int id;
    printf(" Change availability of an ambulance? Enter its ID (0 = no): ");
    fflush(stdout);
    if (!read_int("", 0, 999999, &id) || id == 0) return;
    int st;
    if (!read_int(" New status (0 available, 2 unavailable): ", 0, 2, &st)) return;
    int r = ambulance_set_status(id, (AmbStatus)st);
    if (r != ERR_OK) printf(" ! %s\n", err_text(r)); else { printf(" Status updated.\n"); log_event("Ambulance %d set to %s", id, ambulance_status_name((AmbStatus)st)); }
}
