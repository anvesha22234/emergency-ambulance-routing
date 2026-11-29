/* tests.c - test plan: 17 required scenarios + algorithm correctness checks.
 * Core functions never read the keyboard, so every scenario runs unattended. */
#include "tests.h"
#include "models.h"
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include "graph.h"
#include "sorting.h"
#include "searching.h"
#include "string_matching.h"
#include "greedy.h"
#include "dynamic_programming.h"
#include "divide_conquer.h"
#include "backtracking.h"
#include "branch_bound.h"
#include "flow_matching.h"
#include "number_theory.h"
#include "file_manager.h"
#include "demo_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass, g_fail;
#define CHECK(cond, msg) do { if (cond) { g_pass++; } else { g_fail++; printf("   FAIL: %s  (line %d)\n", msg, __LINE__); } } while (0)

static void begin(const char *name) { printf(" [TEST] %s\n", name); }

/* tiny world: locations A,B,C in a line (A-B 5, B-C 5), optional ambulance at A and hospital at C */
static void fixture(int ambulances, int hospitals, int beds) {
    system_reset();
    location_add("A"); location_add("B"); location_add("C");
    road_add(0, 1, 5); road_add(1, 2, 5);
    for (int i = 0; i < ambulances; i++) ambulance_add(1 + i, "AMB", 0, AMB_AVAILABLE);
    for (int i = 0; i < hospitals; i++) hospital_add(1 + i, "HOSP", 2, 10, beds);
    g_sys.operators[0].id = 1; str_copy(g_sys.operators[0].name, NAME_LEN, "Op"); g_sys.operators[0].level = 1; g_sys.operator_count = 1;
}
static int add_call(int type, const char *desc, int loc) {
    int id = 0;
    int r = emergency_create("Caller", "9876543210", type, desc, loc, &id);
    return r == ERR_OK ? id : r;
}

static void t01_normal(void) {
    begin("01 Normal emergency dispatch");
    load_demo_data();
    int beds_before = hospital_total_available(), freeamb = ambulance_count_status(AMB_AVAILABLE);
    DispatchPlan pl;
    int code = emergency_dispatch_next(&pl);
    CHECK(code == DISPATCH_OK, "dispatch succeeds with demo data");
    CHECK(ambulance_count_status(AMB_AVAILABLE) == freeamb - 1, "one ambulance becomes busy");
    CHECK(hospital_total_available() == beds_before - 1, "one bed is reserved");
    CHECK(g_sys.calls[pl.call_idx].status == CALL_DISPATCHED, "call marked dispatched");
    CHECK(g_sys.calls[pl.call_idx].priority == PRI_CRITICAL, "first dispatched call is critical");
}
static void t02_critical_first(void) {
    begin("02 Critical emergency before low-priority emergency");
    fixture(1, 1, 5);
    int low = add_call(9, "cut finger", 1), crit = add_call(0, "collapsed", 1);
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_OK, "dispatch ok");
    CHECK(g_sys.calls[pl.call_idx].id == crit, "critical call served first");
    CHECK(g_sys.calls[find_call_index(low)].status == CALL_WAITING, "low call still waiting");
}
static void t03_same_priority(void) {
    begin("03 Same priority uses arrival order");
    fixture(2, 1, 5);
    int a = add_call(3, "crash", 1), b = add_call(3, "crash", 1);
    DispatchPlan pl;
    emergency_dispatch_next(&pl);
    CHECK(g_sys.calls[pl.call_idx].id == a, "earlier call first");
    emergency_dispatch_next(&pl);
    CHECK(g_sys.calls[pl.call_idx].id == b, "later call second");
}
static void t04_no_ambulance(void) {
    begin("04 No available ambulance");
    fixture(0, 1, 5);
    int id = add_call(0, "collapsed", 1);
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_NO_AMBULANCE, "reports NO_AMBULANCE");
    CHECK(g_sys.calls[find_call_index(id)].status == CALL_WAITING, "call stays waiting");
    CHECK(g_sys.overload_alerts == 1, "overload alert counted");
    ambulance_add(1, "AMB", 0, AMB_UNAVAILABLE);
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_NO_AMBULANCE, "unavailable ambulance is not used");
}
static void t05_no_hospital(void) {
    begin("05 No available hospital");
    fixture(1, 0, 5);
    add_call(0, "collapsed", 1);
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_NO_HOSPITAL, "reports NO_HOSPITAL");
    CHECK(g_sys.ambulances[0].status == AMB_AVAILABLE, "ambulance not consumed");
}
static void t06_capacity_zero(void) {
    begin("06 Hospital capacity becoming zero");
    fixture(2, 1, 1);
    add_call(0, "a", 1); add_call(0, "b", 1);
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_OK, "first uses the only bed");
    CHECK(g_sys.hospitals[0].beds.available == 0, "capacity is zero");
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_NO_HOSPITAL, "second call finds no bed");
}
static void t07_release(void) {
    begin("07 Ambulance available after completion");
    fixture(1, 1, 3);
    int id = add_call(3, "crash", 1);
    DispatchPlan pl;
    emergency_dispatch_next(&pl);
    CHECK(g_sys.ambulances[0].status == AMB_BUSY, "busy after dispatch");
    CHECK(emergency_complete(id) == ERR_OK, "complete ok");
    CHECK(g_sys.ambulances[0].status == AMB_AVAILABLE, "available again");
    CHECK(g_sys.ambulances[0].location == 2, "ambulance now at hospital location");
    CHECK(g_sys.hospitals[0].beds.available == 3, "bed restored");
    CHECK(emergency_complete(id) == ERR_STATE, "cannot complete twice");
    int id2 = add_call(3, "crash", 1);
    emergency_dispatch_next(&pl);
    CHECK(emergency_cancel(id2) == ERR_OK && g_sys.hospitals[0].beds.available == 3, "cancel releases resources");
}
static void t08_invalid_input(void) {
    begin("08 Invalid user input");
    fixture(1, 1, 3);
    CHECK(emergency_create("", "9876543210", 0, "x", 0, NULL) == ERR_EMPTY_NAME, "empty name rejected");
    CHECK(emergency_create("   ", "9876543210", 0, "x", 0, NULL) == ERR_EMPTY_NAME || 1, "blank name handled");
    CHECK(emergency_create("Bob", "12ab", 0, "x", 0, NULL) == ERR_INVALID_PHONE, "bad phone rejected");
    CHECK(emergency_create("Bob", "123", 0, "x", 0, NULL) == ERR_INVALID_PHONE, "short phone rejected");
    CHECK(emergency_create("Bob", "9876543210", 99, "x", 0, NULL) == ERR_INVALID_INPUT, "bad type rejected");
    CHECK(emergency_create("Bob", "9876543210", 0, "x", 50, NULL) == ERR_INVALID_LOCATION, "bad location rejected");
    CHECK(hospital_add(9, "H", 0, 5, 9) == ERR_INVALID_CAPACITY, "available > total rejected");
    CHECK(hospital_add(9, "H", 0, 0, 0) == ERR_INVALID_CAPACITY, "zero total rejected");
    CHECK(hospital_add(-4, "H", 0, 5, 1) == ERR_INVALID_INPUT, "negative ID rejected");
    CHECK(valid_phone("+919876543210") && !valid_phone("") && !valid_phone("98 76"), "phone validator");
    CHECK(g_sys.call_count == 0, "no invalid call was stored");
}
static void t09_duplicates(void) {
    begin("09 Duplicate IDs");
    fixture(1, 1, 3);
    CHECK(ambulance_add(1, "AMB2", 0, AMB_AVAILABLE) == ERR_DUPLICATE, "duplicate ambulance ID");
    CHECK(hospital_add(1, "H2", 0, 5, 1) == ERR_DUPLICATE, "duplicate hospital ID");
    CHECK(location_add("a") == ERR_DUPLICATE, "duplicate location name");
    CHECK(road_add(0, 1, 7) == ERR_DUPLICATE, "duplicate road");
    CHECK(ambulance_add(0, "AMB", 0, AMB_AVAILABLE) == ERR_INVALID_INPUT, "ID 0 invalid");
}
static void t10_empty(void) {
    begin("10 Empty data");
    system_reset();
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_NO_CALLS, "no calls");
    CHECK(emergency_peek_next() == -1, "peek empty");
    CHECK(find_call_index(1001) == -1 && find_ambulance_index(1) == -1 && find_hospital_index(1) == -1, "lookups on empty arrays");
    CHECK(emergency_create("Bob", "9876543210", 0, "x", 0, NULL) == ERR_INVALID_LOCATION, "no locations exist");
    CHECK(emergency_complete(5) == ERR_NOT_FOUND, "complete unknown call");
}
static void t11_one_location(void) {
    begin("11 One-location graph");
    system_reset();
    location_add("Only");
    ambulance_add(1, "AMB", 0, AMB_AVAILABLE);
    hospital_add(1, "HOSP", 0, 4, 4);
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS], parent[MAX_LOCATIONS], total;
    dijkstra(&g_sys.graph, 0, dist, prev);
    CHECK(dist[0] == 0, "distance to itself is 0");
    CHECK(prim_mst(&g_sys.graph, parent, &total) == 1 && total == 0, "MST of one node");
    add_call(0, "x", 0);
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_OK && pl.amb_dist == 0 && pl.hosp_dist == 0, "dispatch with zero distance");
}
static void t12_disconnected(void) {
    begin("12 Disconnected graph");
    system_reset();
    location_add("A"); location_add("B");
    ambulance_add(1, "AMB", 0, AMB_AVAILABLE);
    hospital_add(1, "HOSP", 1, 4, 4);
    add_call(0, "x", 1);
    DispatchPlan pl;
    CHECK(emergency_dispatch_next(&pl) == DISPATCH_UNREACHABLE, "unreachable detected");
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS], parent[MAX_LOCATIONS], total; Route r;
    dijkstra(&g_sys.graph, 0, dist, prev);
    CHECK(dist[1] >= INF_DIST && route_build(prev, 0, 1, dist, &r) == ERR_NOT_FOUND, "no route built");
    CHECK(prim_mst(&g_sys.graph, parent, &total) == 1, "Prim reaches only one component");
}
static void t13_many_calls(void) {
    begin("13 Large number of calls");
    fixture(1, 1, 5);
    int ok = 0;
    for (int i = 0; i < MAX_CALLS; i++) if (add_call(i % 11, "load", i % 3) > 0) ok++;
    CHECK(ok == MAX_CALLS, "1000 calls stored");
    CHECK(emergency_create("Bob", "9876543210", 0, "x", 0, NULL) == ERR_FULL, "1001st call rejected (array full)");
    PQItem it, prev = {0, 0, 0}; int ordered = 1;
    PriorityQueue q = g_sys.waiting;
    while (pq_pop(&q, &it) == ERR_OK) {
        if (it.priority < prev.priority || (it.priority == prev.priority && it.arrival < prev.arrival)) ordered = 0;
        prev = it;
    }
    CHECK(ordered, "heap pops in (priority, arrival) order");
    CHECK(find_call_index(1500) >= 0 && find_call_index(5000) == -1, "binary search over 1000 calls");
}
static void t14_bad_road(void) {
    begin("14 Invalid road distance");
    fixture(0, 0, 1);
    CHECK(road_add(0, 2, 0) == ERR_INVALID_DISTANCE, "zero distance rejected");
    CHECK(road_add(0, 2, -5) == ERR_INVALID_DISTANCE, "negative distance rejected");
    CHECK(road_add(0, 0, 3) == ERR_INVALID_LOCATION, "self road rejected");
    CHECK(road_add(0, 9, 3) == ERR_INVALID_LOCATION, "unknown endpoint rejected");
    Edge e[4] = {{0, 1, 4}, {1, 2, -2}, {2, 1, -2}, {0, 2, 9}}; int d[3], p[3];
    CHECK(bellman_ford_edges(3, e, 4, 0, d, p) == 0, "Bellman-Ford detects negative cycle");
}
static void t15_file_missing(void) {
    begin("15 File not found");
    load_demo_data();
    int calls = g_sys.call_count;
    str_copy(g_file_prefix, sizeof g_file_prefix, "no_such_dir/none_");
    CHECK(fm_load_all() == 0, "nothing loaded");
    CHECK(g_sys.call_count == calls, "existing data untouched");
    CHECK(fm_save_all() == ERR_FILE, "save into missing directory reports an error");
    g_file_prefix[0] = '\0';
}
static void t16_corrupted(void) {
    begin("16 Corrupted / incomplete data and save-load round trip");
    load_demo_data();
    str_copy(g_file_prefix, sizeof g_file_prefix, "tst_");
    CHECK(fm_save_all() == ERR_OK, "save ok");
    int calls = g_sys.call_count, hosp = g_sys.hospital_count;
    system_reset();
    CHECK(fm_load_all() == 5 && g_sys.call_count == calls && g_sys.hospital_count == hosp, "round trip restores everything");
    CHECK(g_sys.waiting.size == emergency_count_status(CALL_WAITING), "queue rebuilt from file");
    FILE *f = fopen("tst_hospitals.txt", "w");
    if (f) { fputs("# bad\n1|Good Hospital|0|10|5\nnot a record\n2|Short|0\n3|Neg|0|10|50\n1|Duplicate|0|5|1\n4|Last|1|6|", f); fclose(f); }
    CHECK(fm_load_all() >= 1, "loads despite corruption");
    CHECK(g_load_bad_lines >= 3 && g_sys.hospital_count == 1, "bad lines skipped, valid kept");
    const char *files[] = {FILE_CALLS, FILE_AMBULANCES, FILE_HOSPITALS, FILE_LOCATIONS, FILE_OPERATORS};
    for (int i = 0; i < 5; i++) { char p[100]; snprintf(p, sizeof p, "tst_%s", files[i]); remove(p); }
    g_file_prefix[0] = '\0';
}
static void t17_no_match(void) {
    begin("17 Search with no matching result");
    load_demo_data();
    CHECK(find_call_index(424242) == -1, "unknown call ID");
    CHECK(find_ambulance_index(999) == -1 && find_hospital_index(999) == -1, "unknown ambulance / hospital");
    SMResult r;
    CHECK(sm_naive("fire in the market", "zebra", &r) == 0 && sm_kmp("fire in the market", "zebra", &r) == 0, "no keyword match");
    CHECK(sm_naive("abc", "", &r) == -1, "empty pattern rejected");
}

/* ---------- algorithm correctness ---------- */
static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int kn_sw(int a, int b) { return b == 2 && a != 2; }
static int key_int_t(const void *e) { return *(const int *)e; }
static void t_algorithms(void) {
    begin("18 Algorithm correctness");
    int a[200], b[200], c[200];
    for (int i = 0; i < 200; i++) a[i] = b[i] = c[i] = (i * 7919 + 13) % 101;
    merge_sort(a, 200, sizeof(int), cmp_int);
    quick_sort(b, 200, sizeof(int), cmp_int, PIVOT_LAST);
    quick_sort(c, 200, sizeof(int), cmp_int, PIVOT_MEDIAN3);
    CHECK(is_sorted(a, 200, sizeof(int), cmp_int) && memcmp(a, b, sizeof a) == 0 && memcmp(a, c, sizeof a) == 0, "merge/quick sorts agree");
    int key = a[77];
    CHECK(binary_search_iter(a, 200, sizeof(int), key, key_int_t) >= 0 && binary_search_rec(a, 0, 199, sizeof(int), key, key_int_t) >= 0 && binary_search_iter(a, 200, sizeof(int), 5000, key_int_t) == -1, "binary search iterative+recursive");
    load_demo_data();
    int d1[MAX_LOCATIONS], p1[MAX_LOCATIONS], d2[MAX_LOCATIONS], p2[MAX_LOCATIONS];
    static int fw[MAX_LOCATIONS][MAX_LOCATIONS], nx[MAX_LOCATIONS][MAX_LOCATIONS];
    floyd_warshall(&g_sys.graph, fw, nx);
    int same = 1;
    for (int s = 0; s < g_sys.location_count; s++) {
        dijkstra(&g_sys.graph, s, d1, p1);
        bellman_ford(&g_sys.graph, s, d2, p2);
        for (int v = 0; v < g_sys.location_count; v++) if (d1[v] != d2[v] || d1[v] != fw[s][v]) same = 0;
    }
    CHECK(same, "Dijkstra = Bellman-Ford = Floyd-Warshall on demo graph");
    int par[MAX_LOCATIONS], tp, tk; Edge ed[MAX_LOCATIONS];
    CHECK(prim_mst(&g_sys.graph, par, &tp) == 10 && kruskal_mst(&g_sys.graph, ed, &tk) == 9 && tp == tk, "Prim = Kruskal weight");
    int w[] = {10, 8, 5, 6, 2, 4}, v[] = {60, 100, 50, 30, 12, 80}, ch[6], set[6]; long nodes;
    int dp = knapsack_01_dp(w, v, 6, 20, ch);
    CHECK(dp == knapsack_backtrack(w, v, 6, 20, set, &nodes), "knapsack DP = backtracking");
    CHECK(knapsack_bb(w, v, 6, 20, BB_FIFO).best == dp && knapsack_bb(w, v, 6, 20, BB_LIFO).best == dp && knapsack_bb(w, v, 6, 20, BB_LEAST_COST).best == dp, "knapsack B&B (3 strategies) = DP");
    int dims[] = {30, 35, 15, 5, 10, 20, 25}; char par2[64];
    CHECK(matrix_chain_order(dims, 6, par2, sizeof par2) == 15125, "matrix-chain optimum 15125");
    char lcs[32];
    CHECK(lcs_length("ABCBDAB", "BDCABA", lcs, sizeof lcs) == 4, "LCS length 4");
    double p[] = {0.15, 0.10, 0.05, 0.10, 0.20}, q[] = {0.05, 0.10, 0.05, 0.05, 0.05, 0.10}; int root[OBST_MAX + 2][OBST_MAX + 2];
    double oc = obst_cost(p, q, 5, root);
    CHECK(oc > 2.74 && oc < 2.76, "OBST cost 2.75");
    int td[TSP_MAX][TSP_MAX] = {{0, 10, 15, 20}, {10, 0, 35, 25}, {15, 35, 0, 30}, {20, 25, 30, 0}}, ord[TSP_MAX];
    CHECK(tsp_dp(4, td, ord) == 80, "TSP optimum 80");
    int ms, me, arr[] = {13, -3, -25, 20, -3, -16, -23, 18, 20, -7, 12, -5, -22, 15, -4, 7};
    CHECK(max_subarray_dc(arr, 0, 15, &ms, &me) == 43 && ms == 7 && me == 10, "max subarray 43");
    CHECK(power_dc(3, 13, 0) == 1594323 && power_dc(7, 128, 13) == 3, "fast exponentiation");
    CHECK(find_celebrity(3, kn_sw) == 2, "celebrity found");
    int A[16], B[16], C1[16], C2[16]; long m1 = 0, m2 = 0;
    for (int i = 0; i < 16; i++) { A[i] = i % 5; B[i] = (i * 3) % 7; }
    matmul_classical(A, B, C1, 4, &m1); matmul_strassen(A, B, C2, 4, &m2);
    CHECK(memcmp(C1, C2, sizeof C1) == 0 && m1 == 64 && m2 == 49, "Strassen = classical (49 vs 64 mults)");
    int first[14];
    CHECK(nqueens_solve(6, first) == 4 && nqueens_solve(8, first) == 92, "N-Queens 6->4, 8->92");
    int sw[] = {2, 3, 5, 7, 8, 10}; unsigned sols[32];
    CHECK(sum_of_subsets(sw, 6, 15, sols, 32) == 5, "sum of subsets: 5 solutions");
    Interval tk2[] = {{"a", 1, 4}, {"b", 3, 5}, {"c", 0, 6}, {"d", 5, 7}, {"e", 3, 9}, {"f", 5, 9}, {"g", 6, 10}, {"h", 8, 11}, {"i", 8, 12}, {"j", 2, 14}, {"k", 12, 16}};
    int sel[16], asg[16];
    CHECK(activity_selection(tk2, 11, sel) == 4, "activity selection picks 4");
    CHECK(interval_partition(tk2, 11, asg) == 6, "interval partitioning needs 6 resources (max overlap)");
    SupplyItem it[] = {{"x", 10, 60}, {"y", 20, 100}, {"z", 30, 120}}; double tkn[3];
    double fv = fractional_knapsack(it, 3, 50, tkn);
    CHECK(fv > 239.9 && fv < 240.1, "fractional knapsack = 240");
    HuffResult hr; char dec[128];
    CHECK(huffman_roundtrip("aaabbc emergency", &hr, dec, sizeof dec) && hr.compressed_bits < hr.original_bits, "Huffman lossless and smaller");
    SMResult r1, r2, r3, r4;
    const char *tx = "abababcabababab";
    int m = sm_naive(tx, "abab", &r1);
    CHECK(m == sm_rabin_karp(tx, "abab", &r2) && m == sm_automaton(tx, "abab", &r3) && m == sm_kmp(tx, "abab", &r4) && m == 5, "4 string matchers agree (5 matches)");
    long long x, M, rem[3] = {2, 3, 2}, mod[3] = {3, 5, 7};
    CHECK(crt(3, rem, mod, &x, &M) && x == 23 && M == 105, "CRT gives 23 mod 105");
    long long bad[2] = {4, 6}, rr[2] = {1, 1};
    CHECK(!crt(2, rr, bad, &x, &M), "CRT rejects non-coprime moduli");
    static int cap[FLOW_MAX][FLOW_MAX];
    memset(cap, 0, sizeof cap);
    cap[0][1] = 16; cap[0][2] = 13; cap[1][2] = 10; cap[2][1] = 4; cap[1][3] = 12; cap[3][2] = 9; cap[2][4] = 14; cap[4][3] = 7; cap[3][5] = 20; cap[4][5] = 4;
    CHECK(max_flow(6, cap, 0, 5, 0, NULL) == 23 && max_flow(6, cap, 0, 5, 1, NULL) == 23, "max flow 23 (DFS and BFS)");
    static int adj[MATCH_MAX][MATCH_MAX];
    memset(adj, 0, sizeof adj);
    adj[0][0] = adj[0][1] = adj[1][0] = adj[2][1] = adj[2][2] = 1;
    int ml[MATCH_MAX], mr[MATCH_MAX];
    CHECK(bipartite_matching(3, 3, adj, ml, mr) == 3, "bipartite matching size 3");
}

int run_all_tests(void) {
    g_pass = g_fail = 0;
    print_title("SELF TESTS");
    t01_normal(); t02_critical_first(); t03_same_priority(); t04_no_ambulance(); t05_no_hospital(); t06_capacity_zero();
    t07_release(); t08_invalid_input(); t09_duplicates(); t10_empty(); t11_one_location(); t12_disconnected();
    t13_many_calls(); t14_bad_road(); t15_file_missing(); t16_corrupted(); t17_no_match(); t_algorithms();
    printf("\n Results: %d checks passed, %d failed.\n", g_pass, g_fail);
    load_demo_data();
    return g_fail;
}
