/* dynamic_programming.c */
#include "dynamic_programming.h"
#include "models.h"
#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 0/1 knapsack: O(nW) time and space (table kept for item reconstruction) */
int knapsack_01_dp(const int *w, const int *v, int n, int cap, int chosen[]) {
    if (n < 0 || cap < 0) return -1;
    int *t = calloc((size_t)(n + 1) * (size_t)(cap + 1), sizeof(int));
    if (!t) return -1;
    size_t W = (size_t)cap + 1;
    for (int i = 1; i <= n; i++)
        for (int c = 0; c <= cap; c++) {
            int best = t[(size_t)(i - 1) * W + (size_t)c];
            if (w[i - 1] <= c) {
                int with = t[(size_t)(i - 1) * W + (size_t)(c - w[i - 1])] + v[i - 1];
                if (with > best) best = with;
            }
            t[(size_t)i * W + (size_t)c] = best;
        }
    int c = cap;
    for (int i = n; i >= 1; i--) {
        if (t[(size_t)i * W + (size_t)c] != t[(size_t)(i - 1) * W + (size_t)c]) { chosen[i - 1] = 1; c -= w[i - 1]; }
        else chosen[i - 1] = 0;
    }
    int res = t[(size_t)n * W + (size_t)cap];
    free(t);
    return res;
}

/* Matrix-chain order: O(n^3) time, O(n^2) space */
static void paren_rec(int s[16][16], int i, int j, char *out, size_t cap) {
    size_t l = strlen(out);
    if (i == j) { if (l + 4 < cap) snprintf(out + l, cap - l, "A%d", i); return; }
    if (l + 2 < cap) { out[l] = '('; out[l + 1] = '\0'; }
    paren_rec(s, i, s[i][j], out, cap);
    paren_rec(s, s[i][j] + 1, j, out, cap);
    l = strlen(out);
    if (l + 2 < cap) { out[l] = ')'; out[l + 1] = '\0'; }
}
long matrix_chain_order(const int *dims, int n, char *paren, size_t cap) {
    if (n < 1 || n > 15) return -1;
    long m[16][16]; int s[16][16];
    for (int i = 1; i <= n; i++) m[i][i] = 0;
    for (int len = 2; len <= n; len++)
        for (int i = 1; i + len - 1 <= n; i++) {
            int j = i + len - 1;
            m[i][j] = -1;
            for (int k = i; k < j; k++) {
                long c = m[i][k] + m[k + 1][j] + (long)dims[i - 1] * dims[k] * dims[j];
                if (m[i][j] < 0 || c < m[i][j]) { m[i][j] = c; s[i][j] = k; }
            }
        }
    if (cap) paren[0] = '\0';
    paren_rec(s, 1, n, paren, cap);
    return m[1][n];
}

/* LCS: O(mn) time and space */
int lcs_length(const char *a, const char *b, char *out, size_t cap) {
    size_t la = strlen(a), lb = strlen(b);
    int *t = calloc((la + 1) * (lb + 1), sizeof(int));
    if (!t) return -1;
    size_t W = lb + 1;
    for (size_t i = 1; i <= la; i++)
        for (size_t j = 1; j <= lb; j++)
            t[i * W + j] = (a[i - 1] == b[j - 1]) ? t[(i - 1) * W + j - 1] + 1
                           : (t[(i - 1) * W + j] > t[i * W + j - 1] ? t[(i - 1) * W + j] : t[i * W + j - 1]);
    int len = t[la * W + lb];
    if (out && cap > 0) {
        size_t i = la, j = lb, k = (size_t)len;
        if (k < cap) {
            out[k] = '\0';
            while (i > 0 && j > 0) {
                if (a[i - 1] == b[j - 1]) { out[--k] = a[i - 1]; i--; j--; }
                else if (t[(i - 1) * W + j] >= t[i * W + j - 1]) i--;
                else j--;
            }
        } else out[0] = '\0';
    }
    free(t);
    return len;
}

/* Optimal BST (CLRS): O(n^3) */
double obst_cost(const double *p, const double *q, int n, int root[OBST_MAX + 2][OBST_MAX + 2]) {
    if (n < 1 || n > OBST_MAX) return -1;
    double e[OBST_MAX + 2][OBST_MAX + 2], w[OBST_MAX + 2][OBST_MAX + 2];
    for (int i = 1; i <= n + 1; i++) { e[i][i - 1] = q[i - 1]; w[i][i - 1] = q[i - 1]; }
    for (int l = 1; l <= n; l++)
        for (int i = 1; i <= n - l + 1; i++) {
            int j = i + l - 1;
            e[i][j] = 1e18;
            w[i][j] = w[i][j - 1] + p[j - 1] + q[j];
            for (int r = i; r <= j; r++) {
                double t = e[i][r - 1] + e[r + 1][j] + w[i][j];
                if (t < e[i][j]) { e[i][j] = t; root[i][j] = r; }
            }
        }
    return e[1][n];
}

/* TSP with bitmask DP: O(n^2 2^n) time, O(n 2^n) space */
int tsp_dp(int n, int dist[TSP_MAX][TSP_MAX], int order[]) {
    if (n < 2 || n > TSP_MAX) return -1;
    int full = 1 << n;
    int *dp = malloc((size_t)full * (size_t)n * sizeof(int)), *par = malloc((size_t)full * (size_t)n * sizeof(int));
    if (!dp || !par) { free(dp); free(par); return -1; }
    for (int i = 0; i < full * n; i++) { dp[i] = INF_DIST; par[i] = -1; }
    dp[1 * n + 0] = 0;
    for (int mask = 1; mask < full; mask += 2)           /* only masks containing city 0 */
        for (int last = 0; last < n; last++) {
            int cur = dp[mask * n + last];
            if (cur >= INF_DIST || !(mask & (1 << last))) continue;
            for (int nx = 1; nx < n; nx++) {
                if (mask & (1 << nx) || dist[last][nx] >= INF_DIST) continue;
                int nm = mask | (1 << nx);
                if (cur + dist[last][nx] < dp[nm * n + nx]) { dp[nm * n + nx] = cur + dist[last][nx]; par[nm * n + nx] = last; }
            }
        }
    int best = INF_DIST, bl = -1;
    for (int last = 1; last < n; last++)
        if (dp[(full - 1) * n + last] < INF_DIST && dist[last][0] < INF_DIST && dp[(full - 1) * n + last] + dist[last][0] < best) {
            best = dp[(full - 1) * n + last] + dist[last][0]; bl = last;
        }
    if (bl < 0) { free(dp); free(par); return -1; }
    int mask = full - 1, pos = n - 1, cur = bl;
    while (cur != -1 && pos >= 0) { order[pos--] = cur; int pr = par[mask * n + cur]; mask &= ~(1 << cur); cur = pr; }
    free(dp); free(par);
    return best;
}

/* ---------------- demos ---------------- */
void dp_demo_knapsack(void) {
    print_title("DEMO: 0/1 knapsack (dynamic programming) - loading an ambulance");
    const char *nm[] = {"Oxygen cylinder", "Defibrillator", "Trauma kit", "IV fluids", "Splint set", "Blood units"};
    int w[] = {10, 8, 5, 6, 2, 4}, v[] = {60, 100, 50, 30, 12, 80}, ch[6];
    int best = knapsack_01_dp(w, v, 6, 20, ch);
    printf(" Capacity 20 kg, whole items only. Best total value = %d. Loaded:\n", best);
    for (int i = 0; i < 6; i++) if (ch[i]) printf("  %-16s %2d kg  value %3d\n", nm[i], w[i], v[i]);
    printf(" Project use: choosing which indivisible equipment goes on a limited-space ambulance.\n");
}
void dp_demo_matrix_chain(void) {
    print_title("DEMO: Matrix-chain multiplication - cost of combining zone tables");
    int dims[] = {30, 35, 15, 5, 10, 20, 25};
    char par[128];
    long c = matrix_chain_order(dims, 6, par, sizeof par);
    printf(" Dimensions 30x35, 35x15, 15x5, 5x10, 10x20, 20x25\n Minimum scalar multiplications: %ld\n Best order: %s\n", c, par);
    printf(" Project use: ordering the product of response-time matrices (zone x zone x hospital).\n");
}
void dp_demo_lcs(void) {
    print_title("DEMO: Longest Common Subsequence - comparing two emergency reports");
    const char *a = "unconscious patient road accident near market";
    const char *b = "patient unconscious at road accident site near market square";
    char out[128];
    int l = lcs_length(a, b, out, sizeof out);
    printf(" Report 1: %s\n Report 2: %s\n LCS length %d: \"%s\"\n", a, b, l, out);
    printf(" Similarity = %.0f%% of report 1. Project use: spotting duplicate calls about the same incident.\n", 100.0 * l / (double)strlen(a));
}
static void obst_print(int root[OBST_MAX + 2][OBST_MAX + 2], const char **key, int i, int j, int depth) {
    if (i > j) return;
    int r = root[i][j];
    obst_print(root, key, r + 1, j, depth + 1);
    printf("   %*s%s\n", depth * 4, "", key[r - 1]);
    obst_print(root, key, i, r - 1, depth + 1);
}
void dp_demo_obst(void) {
    print_title("DEMO: Optimal Binary Search Tree - medical keyword lookup");
    const char *key[] = {"bleeding", "burn", "cardiac", "fracture", "stroke"};
    double p[] = {0.15, 0.10, 0.05, 0.10, 0.20}, q[] = {0.05, 0.10, 0.05, 0.05, 0.05, 0.10};
    int root[OBST_MAX + 2][OBST_MAX + 2];
    double c = obst_cost(p, q, 5, root);
    printf(" Expected search cost of the optimal tree: %.2f comparisons. Tree (rotated, root at left):\n", c);
    obst_print(root, key, 1, 5, 0);
    printf(" Project use: arranging priority keywords by how often they are searched.\n");
}
void dp_demo_tsp(void) {
    print_title("DEMO: Travelling Salesperson (bitmask DP) - supply round trip");
    int n = g_sys.location_count < 7 ? g_sys.location_count : 7;
    if (n < 3) { printf(" Need at least 3 locations.\n"); return; }
    static int d[MAX_LOCATIONS][MAX_LOCATIONS], nx[MAX_LOCATIONS][MAX_LOCATIONS];
    floyd_warshall(&g_sys.graph, d, nx);
    int m[TSP_MAX][TSP_MAX], order[TSP_MAX];
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) m[i][j] = d[i][j];
    int c = tsp_dp(n, m, order);
    if (c < 0) { printf(" No tour exists (graph disconnected).\n"); return; }
    printf(" Shortest tour through the first %d locations starting at %s: %d km\n  ", n, location_name(0), c);
    for (int i = 0; i < n; i++) printf("%s -> ", location_name(order[i]));
    printf("%s\n Project use: one vehicle restocking several stations (distances from Floyd-Warshall).\n", location_name(0));
}
