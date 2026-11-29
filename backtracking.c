/* backtracking.c */
#include "backtracking.h"
#include "models.h"
#include <stdio.h>
#include <string.h>

/* N-Queens: place one queen per row, prune columns/diagonals that are attacked */
static void nq_rec(int row, int n, int *col, int *cols, int *d1, int *d2, long *count, int *first, int *have) {
    if (row == n) {
        if (!*have) { memcpy(first, col, (size_t)n * sizeof(int)); *have = 1; }
        (*count)++;
        return;
    }
    for (int c = 0; c < n; c++) {
        if (cols[c] || d1[row + c] || d2[row - c + n - 1]) continue;
        cols[c] = d1[row + c] = d2[row - c + n - 1] = 1;
        col[row] = c;
        nq_rec(row + 1, n, col, cols, d1, d2, count, first, have);
        cols[c] = d1[row + c] = d2[row - c + n - 1] = 0;      /* backtrack */
    }
}
long nqueens_solve(int n, int first[]) {
    if (n < 1 || n > 14) return -1;
    int col[14], cols[14] = {0}, d1[28] = {0}, d2[28] = {0}, have = 0;
    long count = 0;
    nq_rec(0, n, col, cols, d1, d2, &count, first, &have);
    return count;
}

/* Sum of subsets: include/exclude with the two classic pruning tests */
static void ss_rec(const int *w, int n, int i, int sum, int remaining, int target, unsigned mask, unsigned *sols, int max, int *count) {
    if (sum == target) { if (*count < max) sols[*count] = mask; (*count)++; return; }
    if (i >= n || sum + w[i] > target || sum + remaining < target) return;     /* prune */
    ss_rec(w, n, i + 1, sum + w[i], remaining - w[i], target, mask | (1u << i), sols, max, count);   /* include */
    ss_rec(w, n, i + 1, sum, remaining - w[i], target, mask, sols, max, count);                      /* exclude */
}
int sum_of_subsets(const int *w, int n, int target, unsigned *sols, int max_sols) {
    if (n < 0 || n > 31 || target < 0) return -1;
    int total = 0, count = 0;
    for (int i = 0; i < n; i++) total += w[i];
    ss_rec(w, n, 0, 0, total, target, 0, sols, max_sols, &count);
    return count;
}

/* 0/1 knapsack: explore take / skip, prune on capacity and on an optimistic value bound */
typedef struct { const int *w, *v; int n, cap, best; int cur[32], bestset[32]; int suffix[33]; long nodes; } KS;
static void ks_rec(KS *k, int i, int weight, int value) {
    k->nodes++;
    if (value > k->best) { k->best = value; memcpy(k->bestset, k->cur, sizeof k->cur); }
    if (i == k->n || value + k->suffix[i] <= k->best) return;
    if (weight + k->w[i] <= k->cap) { k->cur[i] = 1; ks_rec(k, i + 1, weight + k->w[i], value + k->v[i]); k->cur[i] = 0; }
    ks_rec(k, i + 1, weight, value);
}
int knapsack_backtrack(const int *w, const int *v, int n, int cap, int best_set[], long *nodes) {
    if (n < 0 || n > 31 || cap < 0) return -1;
    static KS k;
    memset(&k, 0, sizeof k);
    k.w = w; k.v = v; k.n = n; k.cap = cap;
    for (int i = n - 1; i >= 0; i--) k.suffix[i] = k.suffix[i + 1] + v[i];
    ks_rec(&k, 0, 0, 0);
    if (best_set) memcpy(best_set, k.bestset, (size_t)n * sizeof(int));
    if (nodes) *nodes = k.nodes;
    return k.best;
}

void bt_demo_nqueens(void) {
    print_title("DEMO: N-Queens (backtracking) - non-conflicting crew positions");
    int first[14];
    for (int n = 4; n <= 8; n += 2) printf(" N=%d -> %ld solutions\n", n, nqueens_solve(n, first));
    nqueens_solve(6, first);
    printf(" One 6x6 solution (row -> column):");
    for (int i = 0; i < 6; i++) printf(" %d->%d", i, first[i]);
    printf("\n Project use: placing N response units so none shares a zone row, column or diagonal.\n");
}
void bt_demo_subsets(void) {
    print_title("DEMO: Sum of subsets (backtracking) - matching supply weights");
    int w[] = {2, 3, 5, 7, 8, 10}, target = 15;
    unsigned sols[32];
    int c = sum_of_subsets(w, 6, target, sols, 32);
    printf(" Weights {2,3,5,7,8,10}, target %d kg -> %d subset(s):\n", target, c);
    for (int s = 0; s < c && s < 32; s++) {
        printf("  {");
        for (int i = 0; i < 6; i++) if (sols[s] & (1u << i)) printf(" %d", w[i]);
        printf(" }\n");
    }
    printf(" Project use: packing a kit of exactly the allowed weight.\n");
}
void bt_demo_knapsack(void) {
    print_title("DEMO: 0/1 knapsack by backtracking");
    int w[] = {10, 8, 5, 6, 2, 4}, v[] = {60, 100, 50, 30, 12, 80}, set[6]; long nodes;
    int best = knapsack_backtrack(w, v, 6, 20, set, &nodes);
    printf(" Capacity 20 kg: best value %d using items:", best);
    for (int i = 0; i < 6; i++) if (set[i]) printf(" #%d(%dkg)", i + 1, w[i]);
    printf("\n Search-tree nodes visited: %ld (full tree would be 127). Same answer as the DP demo.\n", nodes);
}
