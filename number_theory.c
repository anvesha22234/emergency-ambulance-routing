/* number_theory.c */
#include "number_theory.h"
#include "models.h"
#include <stdio.h>

long long ext_gcd(long long a, long long b, long long *x, long long *y) {
    if (b == 0) { *x = 1; *y = 0; return a; }
    long long x1, y1, g = ext_gcd(b, a % b, &x1, &y1);
    *x = y1; *y = x1 - (a / b) * y1;
    return g;
}
long long mod_inverse(long long a, long long m) {
    long long x, y;
    if (m <= 0) return -1;
    long long g = ext_gcd(((a % m) + m) % m, m, &x, &y);
    return g == 1 ? ((x % m) + m) % m : -1;
}
int crt(int n, const long long rem[], const long long mod[], long long *x, long long *M) {
    if (n < 1) return 0;
    long long prod = 1;
    for (int i = 0; i < n; i++) {
        if (mod[i] < 2) return 0;
        for (int j = i + 1; j < n; j++) { long long a, b; if (ext_gcd(mod[i], mod[j], &a, &b) != 1) return 0; }
        prod *= mod[i];
    }
    long long sum = 0;
    for (int i = 0; i < n; i++) {
        long long Mi = prod / mod[i], inv = mod_inverse(Mi, mod[i]);
        if (inv < 0) return 0;
        sum = (sum + (((rem[i] % mod[i]) + mod[i]) % mod[i]) * Mi % prod * inv) % prod;
    }
    *x = sum; *M = prod;
    return 1;
}
void crt_demo(void) {
    print_title("DEMO: Chinese Remainder Theorem - distributed counters & ID checks");
    long long rem[3] = {2, 3, 2}, mod[3] = {3, 5, 7}, x, M;
    printf(" Three dispatch centres count emergencies modulo 3, 5 and 7: remainders 2, 3, 2.\n");
    if (crt(3, rem, mod, &x, &M)) printf(" Combined total (mod %lld) = %lld\n", M, x);
    printf("\n Verifying report IDs with residues (mod 5, 7, 9):\n");
    long long m2[3] = {5, 7, 9};
    int checked = 0, good = 0;
    for (int i = 0; i < g_sys.call_count && i < 6; i++) {
        long long id = g_sys.calls[i].id, r2[3] = {id % 5, id % 7, id % 9}, y, MM;
        crt(3, r2, m2, &y, &MM);
        checked++; if (y == id % MM) good++;
        printf("  ID %lld -> residues (%lld,%lld,%lld) -> reconstructed %lld (mod %lld) %s\n", id, r2[0], r2[1], r2[2], y, MM, y == id % MM ? "OK" : "MISMATCH");
    }
    if (!checked) printf("  (no calls loaded)\n");
    else printf(" %d/%d IDs verified. Project use: modular record verification and merging counters.\n", good, checked);
}
