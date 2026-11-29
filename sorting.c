/* sorting.c - Merge sort, Quick sort and the "Sort Records" menu */
#include "sorting.h"
#include "graph.h"
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- comparators (used through function pointers) ---------- */
int cmp_call_priority_time(const void *a, const void *b) {
    const EmergencyCall *x = a, *y = b;
    if (x->priority != y->priority) return (int)x->priority - (int)y->priority;
    return (x->arrival > y->arrival) - (x->arrival < y->arrival);
}
int cmp_call_arrival(const void *a, const void *b) {
    const EmergencyCall *x = a, *y = b;
    return (x->arrival > y->arrival) - (x->arrival < y->arrival);
}
int cmp_call_id(const void *a, const void *b) {
    const EmergencyCall *x = a, *y = b;
    return (x->id > y->id) - (x->id < y->id);
}
int cmp_amb_candidate(const void *a, const void *b) {
    const AmbCandidate *x = a, *y = b;
    if (x->distance != y->distance) return (x->distance > y->distance) - (x->distance < y->distance);
    return (x->id > y->id) - (x->id < y->id);
}
int cmp_amb_id(const void *a, const void *b) {
    const Ambulance *x = a, *y = b;
    return (x->id > y->id) - (x->id < y->id);
}
int cmp_amb_status(const void *a, const void *b) {
    const Ambulance *x = a, *y = b;
    if (x->status != y->status) return (int)x->status - (int)y->status;
    return (x->id > y->id) - (x->id < y->id);
}
int cmp_hosp_id(const void *a, const void *b) {
    const Hospital *x = a, *y = b;
    return (x->id > y->id) - (x->id < y->id);
}
int cmp_hosp_beds_desc(const void *a, const void *b) {
    const Hospital *x = a, *y = b;
    if (x->beds.available != y->beds.available) return y->beds.available - x->beds.available;
    return (x->id > y->id) - (x->id < y->id);
}
int cmp_edge_weight(const void *a, const void *b) {
    const Edge *x = a, *y = b;
    return (x->w > y->w) - (x->w < y->w);
}

/* ---------- Merge sort: T(n) = 2T(n/2) + Theta(n) -> Theta(n log n), stable ---------- */
static void ms_rec(char *a, char *tmp, size_t lo, size_t hi, size_t sz, CmpFn cmp) {
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    ms_rec(a, tmp, lo, mid, sz, cmp);
    ms_rec(a, tmp, mid, hi, sz, cmp);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (cmp(a + i * sz, a + j * sz) <= 0) { memcpy(tmp + k * sz, a + i * sz, sz); i++; }
        else { memcpy(tmp + k * sz, a + j * sz, sz); j++; }
        k++;
    }
    while (i < mid) { memcpy(tmp + k * sz, a + i * sz, sz); i++; k++; }
    while (j < hi) { memcpy(tmp + k * sz, a + j * sz, sz); j++; k++; }
    memcpy(a + lo * sz, tmp + lo * sz, (hi - lo) * sz);
}
void merge_sort(void *base, size_t n, size_t size, CmpFn cmp) {
    if (n < 2 || size == 0) return;
    char *tmp = malloc(n * size);          /* dynamic memory: only where necessary */
    if (!tmp) { insertion_sort(base, n, size, cmp); return; }
    ms_rec(base, tmp, 0, n, size, cmp);
    free(tmp);
}

/* ---------- Quick sort: average T(n)=2T(n/2)+n, worst T(n)=T(n-1)+n ---------- */
static void swap_bytes(char *a, char *b, size_t sz) {
    while (sz--) { char t = *a; *a++ = *b; *b++ = t; }
}
static void qs_rec(char *a, long lo, long hi, size_t sz, CmpFn cmp, PivotRule rule) {
    while (lo < hi) {
        if (rule == PIVOT_MEDIAN3) {                   /* median of first/middle/last -> last */
            long mid = lo + (hi - lo) / 2;
            if (cmp(a + mid * sz, a + lo * sz) < 0) swap_bytes(a + mid * sz, a + lo * sz, sz);
            if (cmp(a + hi * sz, a + lo * sz) < 0) swap_bytes(a + hi * sz, a + lo * sz, sz);
            if (cmp(a + hi * sz, a + mid * sz) < 0) swap_bytes(a + hi * sz, a + mid * sz, sz);
            swap_bytes(a + mid * sz, a + hi * sz, sz);
        }
        long i = lo - 1;                               /* Lomuto partition, pivot at hi */
        for (long j = lo; j < hi; j++)
            if (cmp(a + j * sz, a + hi * sz) <= 0) { i++; swap_bytes(a + i * sz, a + j * sz, sz); }
        swap_bytes(a + (i + 1) * sz, a + hi * sz, sz);
        long p = i + 1;
        if (p - lo < hi - p) { qs_rec(a, lo, p - 1, sz, cmp, rule); lo = p + 1; }  /* recurse on smaller part */
        else { qs_rec(a, p + 1, hi, sz, cmp, rule); hi = p - 1; }
    }
}
void quick_sort(void *base, size_t n, size_t size, CmpFn cmp, PivotRule rule) {
    if (n < 2 || size == 0) return;
    qs_rec(base, 0, (long)n - 1, size, cmp, rule);
}
void insertion_sort(void *base, size_t n, size_t size, CmpFn cmp) {
    char *a = base;
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0 && cmp(a + (j - 1) * size, a + j * size) > 0; j--)
            swap_bytes(a + (j - 1) * size, a + j * size, size);
}
int is_sorted(const void *base, size_t n, size_t size, CmpFn cmp) {
    const char *a = base;
    for (size_t i = 1; i < n; i++) if (cmp(a + (i - 1) * size, a + i * size) > 0) return 0;
    return 1;
}

/* ---------- Sort Records menu (sorts COPIES so ID-ordered arrays stay valid) ---------- */
void sort_menu(void) {
    for (;;) {
        print_title("SORT RECORDS");
        printf(" 1. Emergency calls by priority then arrival (Merge Sort)\n"
               " 2. Emergency calls by arrival time           (Quick Sort)\n"
               " 3. Emergency calls by ID                      (Merge Sort)\n"
               " 4. Ambulances by distance to a location       (Dijkstra + Quick Sort)\n"
               " 5. Ambulances by availability                 (Merge Sort)\n"
               " 6. Hospitals by available beds                (Quick Sort)\n"
               " 0. Back\n");
        int c;
        if (!read_int("Choice: ", 0, 6, &c) || c == 0) return;
        if (c <= 3) {
            if (g_sys.call_count == 0) { printf(" No emergency calls to sort.\n"); continue; }
            EmergencyCall *copy = malloc((size_t)g_sys.call_count * sizeof *copy);
            if (!copy) { printf(" Out of memory.\n"); continue; }
            memcpy(copy, g_sys.calls, (size_t)g_sys.call_count * sizeof *copy);
            if (c == 1) merge_sort(copy, (size_t)g_sys.call_count, sizeof *copy, cmp_call_priority_time);
            else if (c == 2) quick_sort(copy, (size_t)g_sys.call_count, sizeof *copy, cmp_call_arrival, PIVOT_MEDIAN3);
            else merge_sort(copy, (size_t)g_sys.call_count, sizeof *copy, cmp_call_id);
            print_call_table(copy, g_sys.call_count);
            free(copy);
        } else if (c == 4) {
            if (g_sys.location_count == 0) { printf(" No locations defined.\n"); continue; }
            int loc;
            printf(" Locations: "); graph_print_locations_compact();
            if (!read_int(" Target location ID: ", 0, g_sys.location_count - 1, &loc)) return;
            AmbCandidate cand[MAX_AMBULANCES]; int nc = 0;
            for (int i = 0; i < g_sys.ambulance_count; i++) {
                int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
                dijkstra(&g_sys.graph, g_sys.ambulances[i].location, dist, prev);
                cand[nc].index = i; cand[nc].id = g_sys.ambulances[i].id; cand[nc].distance = dist[loc]; nc++;
            }
            quick_sort(cand, (size_t)nc, sizeof cand[0], cmp_amb_candidate, PIVOT_MEDIAN3);
            printf("\n %-6s %-16s %-12s %s\n", "Amb", "Plate", "Status", "Distance");
            print_rule(52);
            for (int i = 0; i < nc; i++) {
                const Ambulance *a = &g_sys.ambulances[cand[i].index];
                if (cand[i].distance >= INF_DIST) printf(" %-6d %-16s %-12s unreachable\n", a->id, a->plate, ambulance_status_name(a->status));
                else printf(" %-6d %-16s %-12s %d km\n", a->id, a->plate, ambulance_status_name(a->status), cand[i].distance);
            }
        } else if (c == 5) {
            if (g_sys.ambulance_count == 0) { printf(" No ambulances.\n"); continue; }
            Ambulance copy[MAX_AMBULANCES];
            memcpy(copy, g_sys.ambulances, (size_t)g_sys.ambulance_count * sizeof copy[0]);
            merge_sort(copy, (size_t)g_sys.ambulance_count, sizeof copy[0], cmp_amb_status);
            print_ambulance_table(copy, g_sys.ambulance_count);
        } else {
            if (g_sys.hospital_count == 0) { printf(" No hospitals.\n"); continue; }
            Hospital copy[MAX_HOSPITALS];
            memcpy(copy, g_sys.hospitals, (size_t)g_sys.hospital_count * sizeof copy[0]);
            quick_sort(copy, (size_t)g_sys.hospital_count, sizeof copy[0], cmp_hosp_beds_desc, PIVOT_MEDIAN3);
            print_hospital_table(copy, g_sys.hospital_count);
        }
    }
}

void sorting_demo(void) {
    print_title("DEMO: Merge Sort & Quick Sort on emergency calls");
    if (g_sys.call_count == 0) { printf(" No calls loaded. Use option 19 (Reset Demo Data).\n"); return; }
    size_t n = (size_t)g_sys.call_count;
    EmergencyCall *m = malloc(n * sizeof *m), *q = malloc(n * sizeof *q);
    if (!m || !q) { free(m); free(q); printf(" Out of memory.\n"); return; }
    memcpy(m, g_sys.calls, n * sizeof *m);
    memcpy(q, g_sys.calls, n * sizeof *q);
    merge_sort(m, n, sizeof *m, cmp_call_priority_time);
    quick_sort(q, n, sizeof *q, cmp_call_priority_time, PIVOT_MEDIAN3);
    int same = 1;
    for (size_t i = 0; i < n; i++) if (m[i].id != q[i].id) same = 0;
    printf(" Merge sort and quick sort give the %s order (keys are unique).\n", same ? "same" : "DIFFERENT");
    printf(" Order of service (priority, then arrival):\n");
    for (size_t i = 0; i < n && i < 12; i++)
        printf("  %2zu. call %d  priority %d  arrival %ld\n", i + 1, m[i].id, (int)m[i].priority, m[i].arrival);
    printf(" Project use: orders waiting calls for reports and the Sort Records menu.\n");
    free(m); free(q);
}
