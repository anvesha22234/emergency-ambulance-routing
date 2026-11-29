/* flow_matching.h - Ford-Fulkerson max flow and bipartite matching, applied to dispatch assignment */
#ifndef FLOW_MATCHING_H
#define FLOW_MATCHING_H

#define FLOW_MAX 80
#define MATCH_MAX 64

/* use_bfs = 0: plain Ford-Fulkerson (DFS paths); 1: Edmonds-Karp (BFS paths) */
int max_flow(int n, int cap[][FLOW_MAX], int s, int t, int use_bfs, int flow[][FLOW_MAX]);
/* Kuhn's augmenting path algorithm; match_r[j] = left vertex matched to right j (or -1) */
int bipartite_matching(int nl, int nr, int adj[][MATCH_MAX], int match_l[], int match_r[]);

void flow_demo_hospitals(void);
void match_demo_ambulances(void);
void match_demo_operators(void);

#endif
