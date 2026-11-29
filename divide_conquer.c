/* divide_conquer.c - Divide and Conquer algorithms (binary search / merge / quick sort are in searching.c / sorting.c) */
#include "divide_conquer.h"
#include "models.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* T(n) = 2T(n/2) + Theta(n) = Theta(n log n) */
int max_subarray_dc(const int *a, int lo, int hi, int *start, int *end) {
    if (lo == hi) { *start = *end = lo; return a[lo]; }
    int mid = lo + (hi - lo) / 2, ls, le, rs, re;
    int lbest = max_subarray_dc(a, lo, mid, &ls, &le);
    int rbest = max_subarray_dc(a, mid + 1, hi, &rs, &re);
    int sum = 0, lcross = a[mid], ci = mid, rcross = a[mid + 1], cj = mid + 1;
    int lmax = -2147483647 - 1, rmax = -2147483647 - 1;
    for (int i = mid; i >= lo; i--) { sum += a[i]; if (sum > lmax) { lmax = sum; ci = i; } }
    sum = 0;
    for (int j = mid + 1; j <= hi; j++) { sum += a[j]; if (sum > rmax) { rmax = sum; cj = j; } }
    (void)lcross; (void)rcross;
    int cross = lmax + rmax;
    if (lbest >= rbest && lbest >= cross) { *start = ls; *end = le; return lbest; }
    if (rbest >= lbest && rbest >= cross) { *start = rs; *end = re; return rbest; }
    *start = ci; *end = cj;
    return cross;
}

/* Fast exponentiation: T(n) = T(n/2) + O(1) = O(log n) */
long long power_dc(long long base, long long exp, long long mod) {
    if (exp == 0) return mod > 0 ? 1 % mod : 1;
    long long half = power_dc(base, exp / 2, mod), r;
    r = mod > 0 ? (half * half) % mod : half * half;
    if (exp % 2) r = mod > 0 ? (r * (base % mod)) % mod : r * base;
    return r;
}

/* Celebrity problem: eliminate one person per comparison, then verify. O(n) calls to knows() */
static int celeb_candidate(int n, int (*knows)(int, int)) {
    if (n == 1) return 0;
    int c = celeb_candidate(n - 1, knows);
    return knows(c, n - 1) ? n - 1 : c;       /* if c knows n-1, c is not a celebrity; else n-1 is not */
}
int find_celebrity(int n, int (*knows)(int, int)) {
    if (n < 1) return -1;
    int c = celeb_candidate(n, knows);
    for (int i = 0; i < n; i++) {
        if (i == c) continue;
        if (knows(c, i) || !knows(i, c)) return -1;
    }
    return c;
}

void matmul_classical(const int *A, const int *B, int *C, int n, long *mults) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int s = 0;
            for (int k = 0; k < n; k++) { s += A[i * n + k] * B[k * n + j]; (*mults)++; }
            C[i * n + j] = s;
        }
}
static void quad(const int *M, int n, int r, int c, int *out) {
    int h = n / 2;
    for (int i = 0; i < h; i++) memcpy(out + i * h, M + (r * h + i) * n + c * h, (size_t)h * sizeof(int));
}
static void put(int *M, int n, int r, int c, const int *in) {
    int h = n / 2;
    for (int i = 0; i < h; i++) memcpy(M + (r * h + i) * n + c * h, in + i * h, (size_t)h * sizeof(int));
}
/* Strassen: T(n) = 7T(n/2) + Theta(n^2) = Theta(n^2.807) */
void matmul_strassen(const int *A, const int *B, int *C, int n, long *mults) {
    if (n == 1) { C[0] = A[0] * B[0]; (*mults)++; return; }
    int h = n / 2; size_t sz = (size_t)h * (size_t)h;
    int *mem = malloc(25 * sz * sizeof(int));
    if (!mem) { matmul_classical(A, B, C, n, mults); return; }
    int *a11 = mem, *a12 = mem + sz, *a21 = mem + 2 * sz, *a22 = mem + 3 * sz;
    int *b11 = mem + 4 * sz, *b12 = mem + 5 * sz, *b21 = mem + 6 * sz, *b22 = mem + 7 * sz;
    int *m1 = mem + 8 * sz, *m2 = mem + 9 * sz, *m3 = mem + 10 * sz, *m4 = mem + 11 * sz, *m5 = mem + 12 * sz, *m6 = mem + 13 * sz, *m7 = mem + 14 * sz;
    int *t1 = mem + 15 * sz, *t2 = mem + 16 * sz, *c11 = mem + 17 * sz, *c12 = mem + 18 * sz, *c21 = mem + 19 * sz, *c22 = mem + 20 * sz;
    quad(A, n, 0, 0, a11); quad(A, n, 0, 1, a12); quad(A, n, 1, 0, a21); quad(A, n, 1, 1, a22);
    quad(B, n, 0, 0, b11); quad(B, n, 0, 1, b12); quad(B, n, 1, 0, b21); quad(B, n, 1, 1, b22);
#define FOR_ALL for (size_t i = 0; i < sz; i++)
    FOR_ALL { t1[i] = a11[i] + a22[i]; t2[i] = b11[i] + b22[i]; } matmul_strassen(t1, t2, m1, h, mults);
    FOR_ALL { t1[i] = a21[i] + a22[i]; }                           matmul_strassen(t1, b11, m2, h, mults);
    FOR_ALL { t2[i] = b12[i] - b22[i]; }                           matmul_strassen(a11, t2, m3, h, mults);
    FOR_ALL { t2[i] = b21[i] - b11[i]; }                           matmul_strassen(a22, t2, m4, h, mults);
    FOR_ALL { t1[i] = a11[i] + a12[i]; }                           matmul_strassen(t1, b22, m5, h, mults);
    FOR_ALL { t1[i] = a21[i] - a11[i]; t2[i] = b11[i] + b12[i]; } matmul_strassen(t1, t2, m6, h, mults);
    FOR_ALL { t1[i] = a12[i] - a22[i]; t2[i] = b21[i] + b22[i]; } matmul_strassen(t1, t2, m7, h, mults);
    FOR_ALL { c11[i] = m1[i] + m4[i] - m5[i] + m7[i]; c12[i] = m3[i] + m5[i]; c21[i] = m2[i] + m4[i]; c22[i] = m1[i] - m2[i] + m3[i] + m6[i]; }
#undef FOR_ALL
    put(C, n, 0, 0, c11); put(C, n, 0, 1, c12); put(C, n, 1, 0, c21); put(C, n, 1, 1, c22);
    free(mem);
}

/* ---------------- demos ---------------- */
void dc_demo_max_subarray(void) {
    print_title("DEMO: Maximum subarray (divide and conquer) - peak call surge");
    int d[] = {13, -3, -25, 20, -3, -16, -23, 18, 20, -7, 12, -5, -22, 15, -4, 7};
    int n = (int)(sizeof d / sizeof d[0]), s, e, best = max_subarray_dc(d, 0, n - 1, &s, &e);
    printf(" Hourly change in waiting calls (16 hours): ");
    for (int i = 0; i < n; i++) printf("%d ", d[i]);
    printf("\n Largest cumulative surge = %d, hours %d..%d\n Project use: finding the busiest window to schedule extra ambulances.\n", best, s, e);
}
void dc_demo_power(void) {
    print_title("DEMO: Fast exponentiation");
    printf(" 3^13 = %lld\n 2^40 = %lld\n 7^128 mod 13 = %lld\n 5^117 mod 19 = %lld\n", power_dc(3, 13, 0), power_dc(2, 40, 0), power_dc(7, 128, 13), power_dc(5, 117, 19));
    printf(" Only O(log n) multiplications. Project use: modular checks of record IDs (see CRT demo).\n");
}
static int g_know[5][5];
static int knows_fn(int a, int b) { return g_know[a][b]; }
void dc_demo_celebrity(void) {
    print_title("DEMO: Celebrity problem - the referral hub everybody knows");
    const char *nm[5] = {"North centre", "South centre", "East centre", "Central Hospital", "West centre"};
    memset(g_know, 0, sizeof g_know);
    for (int i = 0; i < 5; i++) if (i != 3) { g_know[i][3] = 1; g_know[i][(i + 1) % 5 == 3 ? 0 : (i + 1) % 5] = 1; }
    g_know[3][3] = 0;
    int c = find_celebrity(5, knows_fn);
    printf(" 5 parties; 'knows' matrix has every centre referring to Central Hospital, which refers to nobody.\n");
    printf(" Celebrity found: %s (using %s)\n Project use: identifying the hospital all dispatch centres already know.\n", c >= 0 ? nm[c] : "none", "O(n) comparisons");
}
void dc_demo_matrix(void) {
    print_title("DEMO: Classical vs Strassen matrix multiplication (4x4)");
    int A[16], B[16], C1[16], C2[16];
    for (int i = 0; i < 16; i++) { A[i] = (i * 3 + 1) % 7; B[i] = (i * 5 + 2) % 6; }
    long m1 = 0, m2 = 0;
    matmul_classical(A, B, C1, 4, &m1);
    matmul_strassen(A, B, C2, 4, &m2);
    printf(" Result matrix (Strassen):\n");
    for (int i = 0; i < 4; i++) { printf("  "); for (int j = 0; j < 4; j++) printf("%5d", C2[i * 4 + j]); printf("\n"); }
    printf(" Classical used %ld multiplications, Strassen used %ld. Results %s.\n", m1, m2, memcmp(C1, C2, sizeof C1) == 0 ? "are identical" : "DIFFER");
    printf(" Project use: combining zone-to-zone travel-time tables.\n");
}
