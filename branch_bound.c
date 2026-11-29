/* branch_bound.c - the three classic node-selection strategies on the same problem */
#include "branch_bound.h"
#include "models.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BB_NODE_LIMIT 4000000L
typedef struct { int level, profit, weight; double bound; unsigned mask; } BBNode;

const char *bb_strategy_name(BBStrategy s) {
    return s == BB_FIFO ? "FIFO (queue)" : s == BB_LIFO ? "LIFO (stack)" : "Least-cost (heap)";
}
/* upper bound = fractional knapsack relaxation of the remaining items (items sorted by ratio) */
static double bound_of(const BBNode *nd, const int *w, const int *v, int n, int cap) {
    if (nd->weight > cap) return 0;
    double b = nd->profit; int wt = nd->weight;
    for (int i = nd->level; i < n; i++) {
        if (wt + w[i] <= cap) { wt += w[i]; b += v[i]; }
        else { b += (double)(cap - wt) * v[i] / w[i]; break; }
    }
    return b;
}
/* frontier: growable array, used as queue / stack / max-heap according to the strategy */
typedef struct { BBNode *a; long size, head, cap; } Frontier;
static int f_push(Frontier *f, BBStrategy s, BBNode x) {
    if (f->size + f->head >= f->cap) {
        if (f->head > 0 && f->head * 2 >= f->cap) { memmove(f->a, f->a + f->head, (size_t)f->size * sizeof(BBNode)); f->head = 0; }
        if (f->size + f->head >= f->cap) {
            long nc = f->cap ? f->cap * 2 : 1024;
            BBNode *p = realloc(f->a, (size_t)nc * sizeof(BBNode));
            if (!p) return 0;
            f->a = p; f->cap = nc;
        }
    }
    if (s == BB_LEAST_COST) {
        long i = f->size++;
        f->a[i] = x;
        while (i > 0 && f->a[i].bound > f->a[(i - 1) / 2].bound) { BBNode t = f->a[i]; f->a[i] = f->a[(i - 1) / 2]; f->a[(i - 1) / 2] = t; i = (i - 1) / 2; }
    } else { f->a[f->head + f->size] = x; f->size++; }
    return 1;
}
static BBNode f_pop(Frontier *f, BBStrategy s) {
    BBNode r;
    if (s == BB_FIFO) { r = f->a[f->head++]; f->size--; if (f->size == 0) f->head = 0; }
    else if (s == BB_LIFO) { r = f->a[f->head + f->size - 1]; f->size--; }
    else {
        r = f->a[0]; f->a[0] = f->a[--f->size];
        long i = 0;
        for (;;) {
            long l = 2 * i + 1, rr = l + 1, m = i;
            if (l < f->size && f->a[l].bound > f->a[m].bound) m = l;
            if (rr < f->size && f->a[rr].bound > f->a[m].bound) m = rr;
            if (m == i) break;
            BBNode t = f->a[i]; f->a[i] = f->a[m]; f->a[m] = t; i = m;
        }
    }
    return r;
}

BBResult knapsack_bb(const int *w0, const int *v0, int n, int cap, BBStrategy s) {
    BBResult res; memset(&res, 0, sizeof res);
    if (n < 1 || n > 31 || cap < 0) return res;
    int w[32], v[32], ord[32];
    for (int i = 0; i < n; i++) ord[i] = i;
    for (int i = 1; i < n; i++) {                        /* order by value/weight ratio, best first */
        int t = ord[i], j = i - 1;
        while (j >= 0 && (double)v0[ord[j]] / w0[ord[j]] < (double)v0[t] / w0[t]) { ord[j + 1] = ord[j]; j--; }
        ord[j + 1] = t;
    }
    for (int i = 0; i < n; i++) { w[i] = w0[ord[i]]; v[i] = v0[ord[i]]; }
    Frontier f = {0, 0, 0, 0};
    BBNode root = {0, 0, 0, 0, 0};
    root.bound = bound_of(&root, w, v, n, cap);
    unsigned bestmask = 0;
    if (!f_push(&f, s, root)) return res;
    res.generated = 1; res.max_frontier = 1;
    while (f.size > 0) {
        BBNode u = f_pop(&f, s);
        if (u.bound <= res.best || u.level == n) continue;   /* pruned */
        res.expanded++;
        for (int take = 1; take >= 0; take--) {
            BBNode c = u;
            c.level = u.level + 1;
            if (take) { c.weight += w[u.level]; c.profit += v[u.level]; c.mask |= 1u << u.level; }
            if (c.weight > cap) continue;
            if (c.profit > res.best) { res.best = c.profit; bestmask = c.mask; }
            c.bound = bound_of(&c, w, v, n, cap);
            if (c.bound > res.best && c.level < n) {
                if (res.generated >= BB_NODE_LIMIT || !f_push(&f, s, c)) { res.truncated = 1; continue; }
                res.generated++;
                if (f.size > res.max_frontier) res.max_frontier = f.size;
            }
        }
    }
    free(f.a);
    for (int i = 0; i < n; i++) if (bestmask & (1u << i)) res.best_set[ord[i]] = 1;
    return res;
}

void bb_demo(void) {
    print_title("DEMO: Branch and Bound - FIFO vs LIFO vs Least-cost (knapsack)");
    int w[] = {12, 7, 11, 8, 9, 6, 5, 10, 3, 14}, v[] = {24, 13, 23, 15, 16, 11, 9, 19, 5, 27};
    int n = 10, cap = 40;
    printf(" 10 supply packages, capacity %d kg (maximise urgency value)\n\n", cap);
    printf(" %-20s %6s %10s %10s %14s\n", "Strategy", "Best", "Generated", "Expanded", "Max frontier");
    print_rule(66);
    for (int s = 0; s < 3; s++) {
        BBResult r = knapsack_bb(w, v, n, cap, (BBStrategy)s);
        printf(" %-20s %6d %10ld %10ld %14ld\n", bb_strategy_name((BBStrategy)s), r.best, r.generated, r.expanded, r.max_frontier);
    }
    printf("\n All strategies find the same optimum; least-cost (best-bound first) usually expands the\n"
           " fewest nodes, LIFO needs the least memory (depth-first), FIFO explores level by level.\n");
}
