/* hospital.c */
#include "hospital.h"
#include "searching.h"
#include "graph.h"
#include <stdio.h>
#include <string.h>

int hospital_add(int id, const char *name, int location, int total_beds, int available_beds) {
    if (id <= 0 || id > 999999) return ERR_INVALID_INPUT;
    if (!valid_name(name)) return ERR_EMPTY_NAME;
    if (location < 0 || location >= g_sys.location_count) return ERR_INVALID_LOCATION;
    if (total_beds < 1 || total_beds > 10000 || available_beds < 0 || available_beds > total_beds) return ERR_INVALID_CAPACITY;
    if (g_sys.hospital_count >= MAX_HOSPITALS) return ERR_FULL;
    if (find_hospital_index(id) >= 0) return ERR_DUPLICATE;
    int pos = g_sys.hospital_count;
    while (pos > 0 && g_sys.hospitals[pos - 1].id > id) { g_sys.hospitals[pos] = g_sys.hospitals[pos - 1]; pos--; }
    Hospital *h = &g_sys.hospitals[pos];
    memset(h, 0, sizeof *h);
    h->id = id; str_copy(h->name, NAME_LEN, name); h->location = location;
    h->beds.total = total_beds; h->beds.available = available_beds;
    g_sys.hospital_count++;
    return ERR_OK;
}
int hospital_set_capacity(int id, int total_beds, int available_beds) {
    int i = find_hospital_index(id);
    if (i < 0) return ERR_NOT_FOUND;
    if (total_beds < 1 || total_beds > 10000 || available_beds < 0 || available_beds > total_beds) return ERR_INVALID_CAPACITY;
    g_sys.hospitals[i].beds.total = total_beds;
    g_sys.hospitals[i].beds.available = available_beds;
    return ERR_OK;
}
/* Selection rule (simple words): score = distance + crowding penalty. The more critical the
 * patient, the less crowding matters:   Critical: 0   High: occ%/10   Medium: occ%/5   Low: occ%/2
 * where occ% = percentage of beds already used. Lowest score wins. So a critical patient goes to
 * the nearest hospital with a bed, while low-priority patients are steered to emptier hospitals,
 * keeping scarce beds free for critical cases. */
int hospital_score(const Hospital *h, int distance, Priority p) {
    int occ = h->beds.total > 0 ? (h->beds.total - h->beds.available) * 100 / h->beds.total : 100;
    int div = p == PRI_CRITICAL ? 0 : p == PRI_HIGH ? 10 : p == PRI_MEDIUM ? 5 : 2;
    return distance + (div ? occ / div : 0);
}
int hospital_total_available(void) {
    int t = 0;
    for (int i = 0; i < g_sys.hospital_count; i++) t += g_sys.hospitals[i].beds.available;
    return t;
}
void print_hospital_table(const Hospital *list, int n) {
    printf("\n %-6s %-26s %-20s %6s %6s  %s\n", "ID", "Name", "Location", "Total", "Free", "Occupancy");
    print_rule(78);
    for (int i = 0; i < n; i++) {
        int occ = list[i].beds.total ? (list[i].beds.total - list[i].beds.available) * 100 / list[i].beds.total : 0;
        const char *col = list[i].beds.available == 0 ? CL_RED : list[i].beds.available <= 2 ? CL_YELLOW : CL_GREEN;
        printf(" %-6d %-26s %-20s %6d %s%6d%s  %d%%%s\n", list[i].id, list[i].name, location_name(list[i].location),
               list[i].beds.total, clr(col), list[i].beds.available, clr(CL_RESET), occ,
               list[i].beds.available == 0 ? "  FULL" : list[i].beds.available <= 2 ? "  LOW" : "");
    }
}
void ui_add_hospital(void) {
    print_title("ADD HOSPITAL");
    if (g_sys.location_count == 0) { printf(" ! Add locations first (menu 10).\n"); return; }
    if (g_sys.hospital_count >= MAX_HOSPITALS) { printf(" ! %s\n", err_text(ERR_FULL)); return; }
    int id, loc, total, avail; char name[NAME_LEN];
    for (;;) {
        if (!read_int(" Hospital ID (1-999999): ", 1, 999999, &id)) return;
        if (find_hospital_index(id) >= 0) { printf(" ! ID %d already exists.\n", id); continue; }
        break;
    }
    for (;;) {
        if (!read_line(" Hospital name: ", name, sizeof name)) return;
        if (valid_name(name)) break;
        printf(" ! %s\n", err_text(ERR_EMPTY_NAME));
    }
    printf(" "); graph_print_locations_compact();
    if (!read_int(" Location ID: ", 0, g_sys.location_count - 1, &loc)) return;
    if (!read_int(" Total beds (1-10000): ", 1, 10000, &total)) return;
    if (!read_int(" Available beds: ", 0, total, &avail)) return;
    int r = hospital_add(id, name, loc, total, avail);
    if (r != ERR_OK) printf(" ! %s\n", err_text(r)); else { printf(" Hospital %d added.\n", id); log_event("Hospital %d added", id); }
}
void ui_view_hospitals(void) {
    print_title("HOSPITALS");
    if (g_sys.hospital_count == 0) { printf(" No hospitals registered.\n"); return; }
    print_hospital_table(g_sys.hospitals, g_sys.hospital_count);
    printf("\n Total free beds in the region: %d\n", hospital_total_available());
    int id;
    printf(" Update bed counts of a hospital? Enter its ID (0 = no): ");
    fflush(stdout);
    if (!read_int("", 0, 999999, &id) || id == 0) return;
    int i = find_hospital_index(id);
    if (i < 0) { printf(" ! %s\n", err_text(ERR_NOT_FOUND)); return; }
    int total, avail;
    if (!read_int(" New total beds (1-10000): ", 1, 10000, &total)) return;
    if (!read_int(" New available beds: ", 0, total, &avail)) return;
    int r = hospital_set_capacity(id, total, avail);
    if (r != ERR_OK) printf(" ! %s\n", err_text(r)); else printf(" Capacity updated.\n");
}
