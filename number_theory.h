/* number_theory.h - extended Euclid, modular inverse, Chinese Remainder Theorem */
#ifndef NUMBER_THEORY_H
#define NUMBER_THEORY_H

long long ext_gcd(long long a, long long b, long long *x, long long *y);
long long mod_inverse(long long a, long long m);                 /* -1 if none */
/* Solves x = rem[i] (mod mod[i]); moduli must be pairwise coprime. Returns 1 on success. */
int crt(int n, const long long rem[], const long long mod[], long long *x, long long *M);
void crt_demo(void);

#endif
