/* backtracking.h - N-Queens, sum of subsets, 0/1 knapsack by backtracking */
#ifndef BACKTRACKING_H
#define BACKTRACKING_H

long nqueens_solve(int n, int first[]);                                   /* number of solutions (n<=14) */
int sum_of_subsets(const int *w, int n, int target, unsigned *sols, int max_sols);   /* w sorted ascending */
int knapsack_backtrack(const int *w, const int *v, int n, int cap, int best_set[], long *nodes);

void bt_demo_nqueens(void);
void bt_demo_subsets(void);
void bt_demo_knapsack(void);

#endif
