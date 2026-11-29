/* dynamic_programming.h - 0/1 knapsack, matrix chain, LCS, OBST, TSP (Bellman-Ford / Floyd-Warshall live in graph.c) */
#ifndef DYNAMIC_PROGRAMMING_H
#define DYNAMIC_PROGRAMMING_H
#include <stddef.h>

#define OBST_MAX 15
#define TSP_MAX 12

int knapsack_01_dp(const int *w, const int *v, int n, int cap, int chosen[]);
long matrix_chain_order(const int *dims, int n, char *paren, size_t cap);   /* n matrices, dims has n+1 */
int lcs_length(const char *a, const char *b, char *out, size_t cap);
double obst_cost(const double *p, const double *q, int n, int root[OBST_MAX + 2][OBST_MAX + 2]);
int tsp_dp(int n, int dist[TSP_MAX][TSP_MAX], int order[]);                 /* min tour cost from city 0, or -1 */

void dp_demo_knapsack(void);
void dp_demo_matrix_chain(void);
void dp_demo_lcs(void);
void dp_demo_obst(void);
void dp_demo_tsp(void);

#endif
