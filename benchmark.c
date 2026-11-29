/* benchmark.c - uses clock(); each result row records time, size, correctness and quality */
#include "benchmark.h"
#include "models.h"
#include "sorting.h"
#include "searching.h"
#include "graph.h"
#include "string_matching.h"
#include "dynamic_programming.h"
#include "backtracking.h"
#include "branch_bound.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { char suite[14], algo[24], data[12]; long n; double ms; int ok; char quality[30]; } Row;
static Row rows[200];
static int nrows, failures;
static unsigned long long rng_state = 88172645463325252ULL;
static unsigned rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (unsigned)(rng_state >> 11); }

static void add_row(const char *suite, const char *algo, const char *data, long n, double ms, int ok, const char *q) {
    if (nrows >= 200) return;
    Row *r = &rows[nrows++];
    str_copy(r->suite, sizeof r->suite, suite); str_copy(r->algo, sizeof r->algo, algo);
    str_copy(r->data, sizeof r->data, data); r->n = n; r->ms = ms; r->ok = ok; str_copy(r->quality, sizeof r->quality, q);
    if (!ok) failures++;
}
static double elapsed_ms(clock_t a, clock_t b, long reps) { return (double)(b - a) * 1000.0 / CLOCKS_PER_SEC / (double)(reps > 0 ? reps : 1); }

/* ---------- sorting ---------- */
typedef struct { int priority; long arrival; } Rec;
static int cmp_rec(const void *a, const void *b) {
    const Rec *x = a, *y = b;
    if (x->priority != y->priority) return x->priority - y->priority;
    return (x->arrival > y->arrival) - (x->arrival < y->arrival);
}
static void bench_sorting(void) {
    static const struct { const char *name; long n; int sorted; } ds[] = {{"small", 200, 0}, {"medium", 5000, 0}, {"large", 50000, 0}, {"adversarial", 10000, 1}};
    for (int d = 0; d < 4; d++) {
        long n = ds[d].n;
        Rec *src = malloc((size_t)n * sizeof(Rec)), *w = malloc((size_t)n * sizeof(Rec));
        if (!src || !w) { free(src); free(w); continue; }
        long sum = 0;
        for (long i = 0; i < n; i++) { src[i].priority = ds[d].sorted ? (int)(i * 4 / n) + 1 : (int)(rnd() % 4) + 1; src[i].arrival = ds[d].sorted ? i : (long)(rnd() % 1000000); sum += src[i].priority + src[i].arrival; }
        const char *names[3] = {"Merge sort", "Quick (last pivot)", "Quick (median-of-3)"};
        for (int a = 0; a < 3; a++) {
            long reps = n < 1000 ? 200 : n < 10000 ? 5 : 1;
            clock_t t0 = clock();
            for (long r = 0; r < reps; r++) {
                memcpy(w, src, (size_t)n * sizeof(Rec));
                if (a == 0) merge_sort(w, (size_t)n, sizeof(Rec), cmp_rec);
                else quick_sort(w, (size_t)n, sizeof(Rec), cmp_rec, a == 1 ? PIVOT_LAST : PIVOT_MEDIAN3);
            }
            double ms = elapsed_ms(t0, clock(), reps);
            long s2 = 0;
            for (long i = 0; i < n; i++) s2 += w[i].priority + w[i].arrival;
            add_row("Sorting", names[a], ds[d].name, n, ms, is_sorted(w, (size_t)n, sizeof(Rec), cmp_rec) && s2 == sum, "exact order");
        }
        free(src); free(w);
    }
}
/* ---------- searching ---------- */
static int key_int(const void *e) { return *(const int *)e; }
static void bench_search(void) {
    static const struct { const char *name; long n; long q; int miss; } ds[] = {{"small", 100, 20000, 0}, {"medium", 10000, 20000, 0}, {"large", 1000000, 300, 0}, {"adversarial", 100000, 1000, 1}};
    for (int d = 0; d < 4; d++) {
        long n = ds[d].n, q = ds[d].q;
        int *a = malloc((size_t)n * sizeof(int));
        if (!a) continue;
        for (long i = 0; i < n; i++) a[i] = (int)(i * 2);                 /* even IDs only */
        const char *names[3] = {"Linear search", "Binary (iterative)", "Binary (recursive)"};
        long ref = 0;
        for (int al = 0; al < 3; al++) {
            long found = 0; volatile long sink = 0;
            clock_t t0 = clock();
            for (long k = 0; k < q; k++) {
                int key = ds[d].miss ? (int)(2 * (k % n) + 1) : (int)(2 * ((k * 7919) % n));
                int idx = al == 0 ? linear_search(a, (size_t)n, sizeof(int), key, key_int)
                        : al == 1 ? binary_search_iter(a, (size_t)n, sizeof(int), key, key_int)
                                  : binary_search_rec(a, 0, n - 1, sizeof(int), key, key_int);
                if (idx >= 0) found++;
                sink += idx;
            }
            double ms = elapsed_ms(t0, clock(), 1);
            (void)sink;
            if (al == 0) ref = found;
            add_row("Searching", names[al], ds[d].name, n, ms, found == ref, ds[d].miss ? "all misses" : "all hits");
        }
        free(a);
    }
}
/* ---------- shortest paths ---------- */
static void make_graph(Graph *g, int n, int mode) {     /* mode 0 random sparse, 1 complete (dense) */
    graph_init(g, n);
    for (int i = 0; i + 1 < n; i++) g->w[i][i + 1] = g->w[i + 1][i] = (int)(rnd() % 20) + 1;
    for (int i = 0; i < n; i++)
        for (int j = i + 2; j < n; j++)
            if (mode == 1 || rnd() % 100 < 25) g->w[i][j] = g->w[j][i] = (int)(rnd() % 20) + 1;
}
static void bench_paths(void) {
    static const struct { const char *name; int n; int mode; } ds[] = {{"small", 8, 0}, {"medium", 24, 0}, {"large", 64, 0}, {"adversarial", 64, 1}};
    static Graph g;
    static int d[MAX_LOCATIONS][MAX_LOCATIONS], nx[MAX_LOCATIONS][MAX_LOCATIONS];
    for (int k = 0; k < 4; k++) {
        int n = ds[k].n;
        make_graph(&g, n, ds[k].mode);
        long reps = n <= 8 ? 2000 : n <= 24 ? 200 : 20;
        long refsum = 0, sum;
        int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
        clock_t t0 = clock();
        for (long r = 0; r < reps; r++) { sum = 0; for (int s = 0; s < n; s++) { dijkstra(&g, s, dist, prev); for (int v = 0; v < n; v++) sum += dist[v]; } refsum = sum; }
        add_row("Shortest path", "Dijkstra (all src)", ds[k].name, n, elapsed_ms(t0, clock(), reps), 1, "optimal");
        long bsum = 0; int neg = 1;
        t0 = clock();
        for (long r = 0; r < reps; r++) { bsum = 0; for (int s = 0; s < n; s++) { neg &= bellman_ford(&g, s, dist, prev); for (int v = 0; v < n; v++) bsum += dist[v]; } }
        add_row("Shortest path", "Bellman-Ford (all)", ds[k].name, n, elapsed_ms(t0, clock(), reps), neg && bsum == refsum, "optimal");
        long fsum = 0;
        t0 = clock();
        for (long r = 0; r < reps; r++) { floyd_warshall(&g, d, nx); fsum = 0; for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) fsum += d[i][j]; }
        add_row("Shortest path", "Floyd-Warshall", ds[k].name, n, elapsed_ms(t0, clock(), reps), fsum == refsum, "optimal");
        int total_p, total_k, par[MAX_LOCATIONS]; Edge out[MAX_LOCATIONS];
        t0 = clock();
        for (long r = 0; r < reps; r++) prim_mst(&g, par, &total_p);
        add_row("MST", "Prim", ds[k].name, n, elapsed_ms(t0, clock(), reps), 1, "min weight");
        t0 = clock();
        for (long r = 0; r < reps; r++) kruskal_mst(&g, out, &total_k);
        add_row("MST", "Kruskal", ds[k].name, n, elapsed_ms(t0, clock(), reps), total_p == total_k, "min weight");
    }
}
/* ---------- string matching ---------- */
static void bench_strings(void) {
    static const struct { const char *name; long n; int adv; } ds[] = {{"small", 1000, 0}, {"medium", 50000, 0}, {"large", 1000000, 0}, {"adversarial", 100000, 1}};
    for (int d = 0; d < 4; d++) {
        long n = ds[d].n;
        char *t = malloc((size_t)n + 1);
        if (!t) continue;
        for (long i = 0; i < n; i++) t[i] = ds[d].adv ? 'a' : (char)('a' + rnd() % 4);
        t[n] = '\0';
        const char *pat = ds[d].adv ? "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab" : "abcabcab";
        int (*fn[4])(const char *, const char *, SMResult *) = {sm_naive, sm_rabin_karp, sm_automaton, sm_kmp};
        const char *names[4] = {"Naive", "Rabin-Karp", "Finite automaton", "KMP"};
        long reps = n <= 1000 ? 500 : n <= 100000 ? 5 : 1;
        int ref = -1;
        for (int a = 0; a < 4; a++) {
            SMResult r; int m = 0;
            clock_t t0 = clock();
            for (long k = 0; k < reps; k++) m = fn[a](t, pat, &r);
            double ms = elapsed_ms(t0, clock(), reps);
            if (a == 0) ref = m;
            char q[30]; snprintf(q, sizeof q, "%ld cmps, %d match", r.comparisons, m);
            add_row("String match", names[a], ds[d].name, n, ms, m == ref, q);
        }
        free(t);
    }
}
/* ---------- knapsack (solution quality) ---------- */
static void bench_knapsack(void) {
    static const struct { const char *name; int n; int adv; } ds[] = {{"small", 10, 0}, {"medium", 16, 0}, {"large", 20, 0}, {"adversarial", 20, 1}};
    for (int d = 0; d < 4; d++) {
        int n = ds[d].n, w[32], v[32], set[32], cap = 0;
        for (int i = 0; i < n; i++) {
            w[i] = (int)(rnd() % 20) + 5;
            v[i] = ds[d].adv ? w[i] * 3 : w[i] * 2 + (int)(rnd() % 15);      /* adversarial: identical value/weight ratio */
            cap += w[i];
        }
        cap /= 2;
        int chosen[32]; long nodes; clock_t t0 = clock();
        int dp = knapsack_01_dp(w, v, n, cap, chosen);
        add_row("Knapsack", "DP table", ds[d].name, n, elapsed_ms(t0, clock(), 1), dp >= 0, "optimal (reference)");
        t0 = clock();
        int bt = knapsack_backtrack(w, v, n, cap, set, &nodes);
        char q[30]; snprintf(q, sizeof q, "value %d, %ld nodes", bt, nodes);
        add_row("Knapsack", "Backtracking", ds[d].name, n, elapsed_ms(t0, clock(), 1), bt == dp, q);
        for (int s = 0; s < 3; s += 2) {
            t0 = clock();
            BBResult r = knapsack_bb(w, v, n, cap, (BBStrategy)s);
            snprintf(q, sizeof q, "value %d, %ld nodes", r.best, r.expanded);
            add_row("Knapsack", s == 0 ? "Branch&Bound FIFO" : "Branch&Bound LC", ds[d].name, n, elapsed_ms(t0, clock(), 1), r.best == dp && !r.truncated, q);
        }
    }
}

static void print_table(FILE *o) {
    fprintf(o, "\n %-13s %-20s %-12s %9s %11s %-8s %s\n", "Suite", "Algorithm", "Dataset", "Records", "Time (ms)", "Correct", "Quality / work");
    fprintf(o, " ");
    for (int i = 0; i < 100; i++) fputc('-', o);
    fputc('\n', o);
    for (int i = 0; i < nrows; i++)
        fprintf(o, " %-13s %-20s %-12s %9ld %11.4f %-8s %s\n", rows[i].suite, rows[i].algo, rows[i].data, rows[i].n, rows[i].ms, rows[i].ok ? "YES" : "NO", rows[i].quality);
    fprintf(o, "\nMemory discussion:\n"
               "  Merge sort needs an O(n) temporary buffer (extra memory, stable); quick sort sorts in place with O(log n) stack\n"
               "  (the implementation recurses on the smaller half). Last-pivot quick sort degrades to O(n^2) on already-sorted\n"
               "  (adversarial) data, which median-of-3 avoids. Binary search uses O(1) memory iteratively, O(log n) recursively.\n"
               "  Dijkstra O(V), Bellman-Ford O(V+E), Floyd-Warshall O(V^2). DP knapsack stores an n*W table, backtracking only O(n).\n"
               "  KMP stores an O(m) prefix table, the automaton O(m*256). Times are CPU time from clock(), averaged over repetitions.\n");
}
int benchmark_run_all(void) {
    nrows = 0; failures = 0;
    print_title("BENCHMARK TESTS (clock())");
    printf(" Running sorting, searching, shortest-path/MST, string-matching and knapsack benchmarks...\n");
    bench_sorting(); bench_search(); bench_paths(); bench_strings(); bench_knapsack();
    print_table(stdout);
    printf("\n Correctness checks failed: %d\n", failures);
    FILE *f = fopen("benchmark_report.txt", "w");
    if (!f) printf(" ! Could not write benchmark_report.txt\n");
    else {
        fprintf(f, "SMART EMERGENCY AMBULANCE ROUTING - BENCHMARK REPORT\n");
        print_table(f);
        fprintf(f, "\nCorrectness checks failed: %d\n", failures);
        if (fclose(f) != 0) printf(" ! Error writing benchmark_report.txt\n"); else printf(" Report saved to benchmark_report.txt\n");
    }
    return failures;
}
