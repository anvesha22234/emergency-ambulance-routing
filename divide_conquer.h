/* divide_conquer.h - maximum subarray, fast exponentiation, celebrity, classical & Strassen matrix multiplication */
#ifndef DIVIDE_CONQUER_H
#define DIVIDE_CONQUER_H

int max_subarray_dc(const int *a, int lo, int hi, int *start, int *end);
long long power_dc(long long base, long long exp, long long mod);      /* mod <= 0 means no modulus */
int find_celebrity(int n, int (*knows)(int, int));                      /* -1 if none */
void matmul_classical(const int *A, const int *B, int *C, int n, long *mults);
void matmul_strassen(const int *A, const int *B, int *C, int n, long *mults);   /* n must be a power of two */

void dc_demo_max_subarray(void);
void dc_demo_power(void);
void dc_demo_celebrity(void);
void dc_demo_matrix(void);

#endif
