/* branch_bound.h - FIFO, LIFO and Least-cost (best-bound) branch and bound for 0/1 knapsack */
#ifndef BRANCH_BOUND_H
#define BRANCH_BOUND_H

typedef enum { BB_FIFO, BB_LIFO, BB_LEAST_COST } BBStrategy;
typedef struct {
    int best;
    long generated, expanded, max_frontier;
    int truncated;                      /* node limit reached */
    int best_set[32];                   /* in original item order */
} BBResult;

BBResult knapsack_bb(const int *w, const int *v, int n, int cap, BBStrategy s);
const char *bb_strategy_name(BBStrategy s);
void bb_demo(void);

#endif
