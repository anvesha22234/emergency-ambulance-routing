/* searching.c - binary search (iterative + recursive) and the Search Records menu */
#include "searching.h"
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include "string_matching.h"
#include "graph.h"
#include <stdio.h>
#include <string.h>

/* Iterative: O(log n) time, O(1) space */
int binary_search_iter(const void *base, size_t n, size_t size, int key, KeyFn kf) {
    const char *a = base;
    long lo = 0, hi = (long)n - 1;
    while (lo <= hi) {
        long mid = lo + (hi - lo) / 2;
        int k = kf(a + (size_t)mid * size);
        if (k == key) return (int)mid;
        if (k < key) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}
/* Recursive: T(n) = T(n/2) + O(1), O(log n) stack */
int binary_search_rec(const void *base, long lo, long hi, size_t size, int key, KeyFn kf) {
    if (lo > hi) return -1;
    long mid = lo + (hi - lo) / 2;
    int k = kf((const char *)base + (size_t)mid * size);
    if (k == key) return (int)mid;
    if (k < key) return binary_search_rec(base, mid + 1, hi, size, key, kf);
    return binary_search_rec(base, lo, mid - 1, size, key, kf);
}
int linear_search(const void *base, size_t n, size_t size, int key, KeyFn kf) {
    const char *a = base;
    for (size_t i = 0; i < n; i++) if (kf(a + i * size) == key) return (int)i;
    return -1;
}
int key_call(const void *e) { return ((const EmergencyCall *)e)->id; }
int key_ambulance(const void *e) { return ((const Ambulance *)e)->id; }
int key_hospital(const void *e) { return ((const Hospital *)e)->id; }

int find_call_index(int id) {
    return binary_search_iter(g_sys.calls, (size_t)g_sys.call_count, sizeof(EmergencyCall), id, key_call);
}
int find_ambulance_index(int id) {
    return binary_search_rec(g_sys.ambulances, 0, g_sys.ambulance_count - 1, sizeof(Ambulance), id, key_ambulance);
}
int find_hospital_index(int id) {
    return binary_search_iter(g_sys.hospitals, (size_t)g_sys.hospital_count, sizeof(Hospital), id, key_hospital);
}

static int run_matcher(int algo, const char *text, const char *pat, SMResult *r) {
    switch (algo) {
    case 1: return sm_naive(text, pat, r);
    case 2: return sm_rabin_karp(text, pat, r);
    case 3: return sm_automaton(text, pat, r);
    default: return sm_kmp(text, pat, r);
    }
}

void search_menu(void) {
    for (;;) {
        print_title("SEARCH RECORDS");
        printf(" 1. Emergency call by ID        (iterative binary search)\n"
               " 2. Ambulance by ID             (recursive binary search)\n"
               " 3. Hospital by ID              (iterative binary search)\n"
               " 4. Keyword in emergency calls  (string matching algorithm of your choice)\n"
               " 5. Ambulances by status\n"
               " 6. Hospitals by name keyword   (KMP)\n"
               " 0. Back\n");
        int c, id;
        if (!read_int("Choice: ", 0, 6, &c) || c == 0) return;
        if (c == 1) {
            if (!read_int(" Call ID: ", 1, 999999, &id)) return;
            int i = find_call_index(id);
            if (i < 0) printf(" No emergency call with ID %d was found.\n", id);
            else print_call_detail(&g_sys.calls[i]);
        } else if (c == 2) {
            if (!read_int(" Ambulance ID: ", 1, 999999, &id)) return;
            int i = find_ambulance_index(id);
            if (i < 0) printf(" No ambulance with ID %d was found.\n", id);
            else print_ambulance_table(&g_sys.ambulances[i], 1);
        } else if (c == 3) {
            if (!read_int(" Hospital ID: ", 1, 999999, &id)) return;
            int i = find_hospital_index(id);
            if (i < 0) printf(" No hospital with ID %d was found.\n", id);
            else print_hospital_table(&g_sys.hospitals[i], 1);
        } else if (c == 4) {
            char pat[NAME_LEN], lpat[NAME_LEN];
            int algo;
            printf(" Algorithm: 1 Naive  2 Rabin-Karp  3 Finite automaton  4 KMP\n");
            if (!read_int(" Choose algorithm: ", 1, 4, &algo)) return;
            if (!read_line(" Keyword (type, description, caller or location): ", pat, sizeof pat)) return;
            if (pat[0] == '\0') { printf(" ! Keyword cannot be empty.\n"); continue; }
            to_lower_copy(lpat, sizeof lpat, pat);
            int found = 0; long cmps = 0;
            for (int i = 0; i < g_sys.call_count; i++) {
                const EmergencyCall *e = &g_sys.calls[i];
                char hay[400], lhay[400];
                snprintf(hay, sizeof hay, "%s | %s | %s | %s", e->type, e->description, e->caller.name,
                         e->location < g_sys.location_count ? g_sys.locations[e->location].name : "");
                to_lower_copy(lhay, sizeof lhay, hay);
                SMResult r;
                int m = run_matcher(algo, lhay, lpat, &r);
                if (m > 0) { found++; if (found == 1) print_call_table_header(); print_call_row(e); }
                if (m >= 0) cmps += r.comparisons;
            }
            if (!found) printf(" No emergency matched \"%s\".\n", pat);
            else printf(" %d record(s) found. Character comparisons used: %ld\n", found, cmps);
        } else if (c == 5) {
            int s;
            if (!read_int(" Status (0 available, 1 busy, 2 unavailable): ", 0, 2, &s)) return;
            int found = 0;
            for (int i = 0; i < g_sys.ambulance_count; i++)
                if ((int)g_sys.ambulances[i].status == s) { print_ambulance_table(&g_sys.ambulances[i], 1); found++; }
            if (!found) printf(" No ambulance has that status.\n");
        } else {
            char pat[NAME_LEN];
            if (!read_line(" Name keyword: ", pat, sizeof pat)) return;
            if (pat[0] == '\0') { printf(" ! Keyword cannot be empty.\n"); continue; }
            int found = 0;
            for (int i = 0; i < g_sys.hospital_count; i++)
                if (text_contains_ci(g_sys.hospitals[i].name, pat)) { print_hospital_table(&g_sys.hospitals[i], 1); found++; }
            if (!found) printf(" No hospital name contains \"%s\".\n", pat);
        }
    }
}

void searching_demo(void) {
    print_title("DEMO: Binary search (iterative + recursive)");
    if (g_sys.call_count == 0) { printf(" No calls loaded.\n"); return; }
    int target = g_sys.calls[g_sys.call_count / 2].id;
    int a = binary_search_iter(g_sys.calls, (size_t)g_sys.call_count, sizeof(EmergencyCall), target, key_call);
    int b = binary_search_rec(g_sys.calls, 0, g_sys.call_count - 1, sizeof(EmergencyCall), target, key_call);
    printf(" Searching call ID %d in %d IDs: iterative -> index %d, recursive -> index %d\n", target, g_sys.call_count, a, b);
    printf(" Searching missing ID 99999: iterative -> %d, recursive -> %d\n",
           binary_search_iter(g_sys.calls, (size_t)g_sys.call_count, sizeof(EmergencyCall), 99999, key_call),
           binary_search_rec(g_sys.calls, 0, g_sys.call_count - 1, sizeof(EmergencyCall), 99999, key_call));
    printf(" Project use: every ID lookup (call / ambulance / hospital) uses binary search because\n"
           " the arrays are always kept sorted by ID (sorted insertion).\n");
}
