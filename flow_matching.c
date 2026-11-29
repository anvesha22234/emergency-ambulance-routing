/* flow_matching.c */
#include "flow_matching.h"
#include "models.h"
#include "graph.h"
#include "emergency.h"
#include <stdio.h>
#include <string.h>

static int ff_dfs(int n, int res[][FLOW_MAX], int u, int t, int f, int *seen) {
    if (u == t) return f;
    seen[u] = 1;
    for (int v = 0; v < n; v++)
        if (!seen[v] && res[u][v] > 0) {
            int d = ff_dfs(n, res, v, t, f < res[u][v] ? f : res[u][v], seen);
            if (d > 0) { res[u][v] -= d; res[v][u] += d; return d; }
        }
    return 0;
}
static int ff_bfs(int n, int res[][FLOW_MAX], int s, int t) {
    int par[FLOW_MAX], v;
    IntQueue q; queue_init(&q);
    for (int i = 0; i < n; i++) par[i] = -1;
    par[s] = s; queue_push(&q, s);
    while (queue_pop(&q, &v) == ERR_OK)
        for (int x = 0; x < n; x++)
            if (par[x] < 0 && res[v][x] > 0) { par[x] = v; queue_push(&q, x); }
    if (par[t] < 0) return 0;
    int f = 1 << 30;
    for (int x = t; x != s; x = par[x]) if (res[par[x]][x] < f) f = res[par[x]][x];
    for (int x = t; x != s; x = par[x]) { res[par[x]][x] -= f; res[x][par[x]] += f; }
    return f;
}
/* Ford-Fulkerson: O(E * maxflow) with DFS, O(VE^2) with BFS (Edmonds-Karp) */
int max_flow(int n, int cap[][FLOW_MAX], int s, int t, int use_bfs, int flow[][FLOW_MAX]) {
    if (n < 2 || n > FLOW_MAX || s == t) return -1;
    static int res[FLOW_MAX][FLOW_MAX];
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) res[i][j] = cap[i][j];
    int total = 0, f, seen[FLOW_MAX];
    for (;;) {
        if (use_bfs) f = ff_bfs(n, res, s, t);
        else { memset(seen, 0, sizeof seen); f = ff_dfs(n, res, s, t, 1 << 30, seen); }
        if (f <= 0) break;
        total += f;
    }
    if (flow) for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) flow[i][j] = cap[i][j] > res[i][j] ? cap[i][j] - res[i][j] : 0;
    return total;
}

static int try_kuhn(int u, int nr, int adj[][MATCH_MAX], int *seen, int match_l[], int match_r[]) {
    for (int v = 0; v < nr; v++)
        if (adj[u][v] && !seen[v]) {
            seen[v] = 1;
            if (match_r[v] < 0 || try_kuhn(match_r[v], nr, adj, seen, match_l, match_r)) { match_r[v] = u; match_l[u] = v; return 1; }
        }
    return 0;
}
/* Bipartite matching: O(V * E) */
int bipartite_matching(int nl, int nr, int adj[][MATCH_MAX], int match_l[], int match_r[]) {
    if (nl < 0 || nr < 0 || nl > MATCH_MAX || nr > MATCH_MAX) return -1;
    int seen[MATCH_MAX], cnt = 0;
    for (int i = 0; i < nl; i++) match_l[i] = -1;
    for (int j = 0; j < nr; j++) match_r[j] = -1;
    for (int u = 0; u < nl; u++) { memset(seen, 0, sizeof seen); if (try_kuhn(u, nr, adj, seen, match_l, match_r)) cnt++; }
    return cnt;
}

/* collect indices of waiting calls in service order (priority, arrival) without changing the queue */
static int waiting_calls(int out[], int max) {
    PriorityQueue copy = g_sys.waiting;      /* copy of the heap; popping the copy leaves the real queue untouched */
    PQItem it; int n = 0;
    while (n < max && pq_pop(&copy, &it) == ERR_OK) {
        for (int i = 0; i < g_sys.call_count; i++)
            if (g_sys.calls[i].id == it.id && g_sys.calls[i].status == CALL_WAITING) { out[n++] = i; break; }
    }
    return n;
}

void flow_demo_hospitals(void) {
    print_title("DEMO: Ford-Fulkerson max flow - how many waiting patients can be hospitalised?");
    int calls[40], k = waiting_calls(calls, 40), h = g_sys.hospital_count;
    if (k == 0 || h == 0) { printf(" Need waiting calls and hospitals (use demo data).\n"); return; }
    static int cap[FLOW_MAX][FLOW_MAX], fl[FLOW_MAX][FLOW_MAX];
    memset(cap, 0, sizeof cap);
    int S = 0, T = k + h + 1, n = T + 1;
    for (int i = 0; i < k; i++) {
        cap[S][1 + i] = 1;
        int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
        dijkstra(&g_sys.graph, g_sys.calls[calls[i]].location, dist, prev);
        for (int j = 0; j < h; j++) if (dist[g_sys.hospitals[j].location] < INF_DIST) cap[1 + i][1 + k + j] = 1;
    }
    for (int j = 0; j < h; j++) cap[1 + k + j][T] = g_sys.hospitals[j].beds.available;
    int ff = max_flow(n, cap, S, T, 0, fl), ek = max_flow(n, cap, S, T, 1, NULL);
    printf(" Network: source -> %d waiting calls -> %d hospitals -> sink (capacity = free beds)\n", k, h);
    printf(" Max flow: Ford-Fulkerson (DFS) = %d, Edmonds-Karp (BFS) = %d  -> %d of %d calls can get a bed.\n", ff, ek, ff, k);
    for (int i = 0; i < k; i++)
        for (int j = 0; j < h; j++)
            if (fl[1 + i][1 + k + j]) printf("   call %d (%s) -> %s\n", g_sys.calls[calls[i]].id, priority_name(g_sys.calls[calls[i]].priority), g_sys.hospitals[j].name);
    if (ff < k) printf(" %s!! %d call(s) cannot be placed: hospital capacity overload predicted.%s\n", clr(CL_RED), k - ff, clr(CL_RESET));
}

void match_demo_ambulances(void) {
    print_title("DEMO: Bipartite matching - ambulances <-> emergency calls");
    int calls[MATCH_MAX], k = waiting_calls(calls, 20), amb[MATCH_MAX], a = 0;
    for (int i = 0; i < g_sys.ambulance_count; i++) if (g_sys.ambulances[i].status == AMB_AVAILABLE) amb[a++] = i;
    if (k == 0 || a == 0) { printf(" Need waiting calls and available ambulances.\n"); return; }
    static int adj[MATCH_MAX][MATCH_MAX];
    memset(adj, 0, sizeof adj);
    const int radius = 12;
    for (int j = 0; j < a; j++) {
        int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
        dijkstra(&g_sys.graph, g_sys.ambulances[amb[j]].location, dist, prev);
        for (int i = 0; i < k; i++) adj[i][j] = dist[g_sys.calls[calls[i]].location] <= radius;
    }
    int ml[MATCH_MAX], mr[MATCH_MAX], m = bipartite_matching(k, a, adj, ml, mr);
    printf(" Edge = ambulance can reach the call within %d km. Maximum matching = %d pair(s):\n", radius, m);
    for (int i = 0; i < k; i++)
        if (ml[i] >= 0) printf("   call %d (%s) <- ambulance %d\n", g_sys.calls[calls[i]].id, priority_name(g_sys.calls[calls[i]].priority), g_sys.ambulances[amb[ml[i]]].id);
    int un = 0;
    for (int i = 0; i < k; i++) if (ml[i] < 0) un++;
    printf(" %d of %d waiting call(s) have no ambulance in range at the same time.\n", un, k);
}
void match_demo_operators(void) {
    print_title("DEMO: Bipartite matching - operators <-> emergency calls");
    int calls[MATCH_MAX], k = waiting_calls(calls, 20), slots = 0, owner[MATCH_MAX];
    if (k == 0 || g_sys.operator_count == 0) { printf(" Need waiting calls and operators.\n"); return; }
    for (int i = 0; i < g_sys.operator_count && slots + 2 <= MATCH_MAX; i++) { owner[slots++] = i; owner[slots++] = i; }  /* 2 lines per operator */
    static int adj[MATCH_MAX][MATCH_MAX];
    memset(adj, 0, sizeof adj);
    for (int i = 0; i < k; i++)
        for (int j = 0; j < slots; j++) adj[i][j] = (int)g_sys.calls[calls[i]].priority >= g_sys.operators[owner[j]].level;
    int ml[MATCH_MAX], mr[MATCH_MAX], m = bipartite_matching(k, slots, adj, ml, mr);
    printf(" Each operator can handle 2 calls at once; level L handles priority >= L. Matched %d of %d calls:\n", m, k);
    for (int i = 0; i < k; i++)
        if (ml[i] >= 0) printf("   call %d (%s) -> operator %s\n", g_sys.calls[calls[i]].id, priority_name(g_sys.calls[calls[i]].priority), g_sys.operators[owner[ml[i]]].name);
}
