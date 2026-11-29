/* graph.c - the road network and all graph algorithms */
#include "graph.h"
#include "sorting.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void graph_init(Graph *g, int n) {
    g->n = n;
    for (int i = 0; i < MAX_LOCATIONS; i++)
        for (int j = 0; j < MAX_LOCATIONS; j++) g->w[i][j] = (i == j) ? 0 : INF_DIST;
}
const char *location_name(int id) {
    return (id >= 0 && id < g_sys.location_count) ? g_sys.locations[id].name : "?";
}
int location_add(const char *name) {
    if (!valid_name(name)) return ERR_EMPTY_NAME;
    if (g_sys.location_count >= MAX_LOCATIONS) return ERR_FULL;
    for (int i = 0; i < g_sys.location_count; i++) {
        char a[NAME_LEN], b[NAME_LEN];
        to_lower_copy(a, sizeof a, g_sys.locations[i].name);
        to_lower_copy(b, sizeof b, name);
        if (strcmp(a, b) == 0) return ERR_DUPLICATE;
    }
    int id = g_sys.location_count;
    g_sys.locations[id].id = id;
    str_copy(g_sys.locations[id].name, NAME_LEN, name);
    g_sys.location_count++;
    g_sys.graph.n = g_sys.location_count;
    return id;
}
int road_add(int u, int v, int w) {
    if (u < 0 || v < 0 || u >= g_sys.location_count || v >= g_sys.location_count || u == v) return ERR_INVALID_LOCATION;
    if (w <= 0 || w > 100000) return ERR_INVALID_DISTANCE;     /* negative / zero distance rejected */
    if (g_sys.graph.w[u][v] < INF_DIST) return ERR_DUPLICATE;
    g_sys.graph.w[u][v] = g_sys.graph.w[v][u] = w;
    return ERR_OK;
}
int graph_edges(const Graph *g, Edge *out) {
    int m = 0;
    for (int u = 0; u < g->n; u++)
        for (int v = u + 1; v < g->n; v++)
            if (g->w[u][v] < INF_DIST) { out[m].u = u; out[m].v = v; out[m].w = g->w[u][v]; m++; }
    return m;
}

/* Dijkstra with an array scan: O(V^2) time, O(V) space; requires non-negative weights */
void dijkstra(const Graph *g, int src, int dist[], int prev[]) {
    int done[MAX_LOCATIONS];
    for (int i = 0; i < g->n; i++) { dist[i] = INF_DIST; prev[i] = -1; done[i] = 0; }
    if (src < 0 || src >= g->n) return;
    dist[src] = 0;
    for (int it = 0; it < g->n; it++) {
        int u = -1;
        for (int v = 0; v < g->n; v++)
            if (!done[v] && dist[v] < INF_DIST && (u == -1 || dist[v] < dist[u])) u = v;
        if (u == -1) break;                         /* remaining vertices unreachable */
        done[u] = 1;
        for (int v = 0; v < g->n; v++)
            if (!done[v] && v != u && g->w[u][v] < INF_DIST && dist[u] + g->w[u][v] < dist[v]) {
                dist[v] = dist[u] + g->w[u][v];
                prev[v] = u;
            }
    }
}

/* Bellman-Ford: O(VE); handles negative edges, detects negative cycles */
int bellman_ford_edges(int n, const Edge *e, int m, int src, int dist[], int prev[]) {
    for (int i = 0; i < n; i++) { dist[i] = INF_DIST; prev[i] = -1; }
    if (src < 0 || src >= n) return 1;
    dist[src] = 0;
    for (int pass = 1; pass < n; pass++) {
        int changed = 0;
        for (int i = 0; i < m; i++)
            if (dist[e[i].u] < INF_DIST && dist[e[i].u] + e[i].w < dist[e[i].v]) {
                dist[e[i].v] = dist[e[i].u] + e[i].w; prev[e[i].v] = e[i].u; changed = 1;
            }
        if (!changed) break;
    }
    for (int i = 0; i < m; i++)
        if (dist[e[i].u] < INF_DIST && dist[e[i].u] + e[i].w < dist[e[i].v]) return 0;
    return 1;
}
int bellman_ford(const Graph *g, int src, int dist[], int prev[]) {
    Edge *und = malloc(sizeof(Edge) * (size_t)(MAX_LOCATIONS * MAX_LOCATIONS));
    Edge *dir = malloc(sizeof(Edge) * (size_t)(MAX_LOCATIONS * MAX_LOCATIONS));
    if (!und || !dir) { free(und); free(dir); return 0; }
    int m = graph_edges(g, und), k = 0;
    for (int i = 0; i < m; i++) {
        dir[k++] = und[i];
        dir[k].u = und[i].v; dir[k].v = und[i].u; dir[k].w = und[i].w; k++;
    }
    int ok = bellman_ford_edges(g->n, dir, k, src, dist, prev);
    free(und); free(dir);
    return ok;
}

/* Floyd-Warshall: O(V^3) time, O(V^2) space; nxt[][] reconstructs paths */
void floyd_warshall(const Graph *g, int d[][MAX_LOCATIONS], int nxt[][MAX_LOCATIONS]) {
    for (int i = 0; i < g->n; i++)
        for (int j = 0; j < g->n; j++) {
            d[i][j] = g->w[i][j];
            nxt[i][j] = (i != j && g->w[i][j] < INF_DIST) ? j : -1;
        }
    for (int k = 0; k < g->n; k++)
        for (int i = 0; i < g->n; i++) {
            if (d[i][k] >= INF_DIST) continue;
            for (int j = 0; j < g->n; j++)
                if (d[k][j] < INF_DIST && d[i][k] + d[k][j] < d[i][j]) {
                    d[i][j] = d[i][k] + d[k][j];
                    nxt[i][j] = nxt[i][k];
                }
        }
}

/* Prim: O(V^2) with an adjacency matrix */
int prim_mst(const Graph *g, int parent[], int *total) {
    int key[MAX_LOCATIONS], in[MAX_LOCATIONS], reached = 0;
    *total = 0;
    if (g->n == 0) return 0;
    for (int i = 0; i < g->n; i++) { key[i] = INF_DIST; in[i] = 0; parent[i] = -1; }
    key[0] = 0;
    for (int it = 0; it < g->n; it++) {
        int u = -1;
        for (int v = 0; v < g->n; v++) if (!in[v] && key[v] < INF_DIST && (u == -1 || key[v] < key[u])) u = v;
        if (u == -1) break;
        in[u] = 1; reached++; *total += key[u];
        for (int v = 0; v < g->n; v++)
            if (!in[v] && v != u && g->w[u][v] < key[v]) { key[v] = g->w[u][v]; parent[v] = u; }
    }
    return reached;
}

/* Kruskal: sort edges O(E log E) + union-find */
static int uf_find(int *p, int x) { while (p[x] != x) { p[x] = p[p[x]]; x = p[x]; } return x; }
int kruskal_mst(const Graph *g, Edge out[], int *total) {
    Edge *e = malloc(sizeof(Edge) * (size_t)(MAX_LOCATIONS * MAX_LOCATIONS));
    *total = 0;
    if (!e) return 0;
    int m = graph_edges(g, e), cnt = 0, p[MAX_LOCATIONS];
    merge_sort(e, (size_t)m, sizeof(Edge), cmp_edge_weight);
    for (int i = 0; i < g->n; i++) p[i] = i;
    for (int i = 0; i < m && cnt < g->n - 1; i++) {
        int a = uf_find(p, e[i].u), b = uf_find(p, e[i].v);
        if (a != b) { p[a] = b; out[cnt++] = e[i]; *total += e[i].w; }
    }
    free(e);
    return cnt;
}

/* Rebuild a path with a STACK (prev[] gives it backwards) */
int route_build(const int prev[], int src, int dst, const int dist[], Route *r) {
    r->count = 0; r->distance = 0;
    if (dst < 0 || src < 0 || dist[dst] >= INF_DIST) return ERR_NOT_FOUND;
    IntStack st; stack_init(&st);
    for (int v = dst; v != -1; v = prev[v]) { if (stack_push(&st, v) != ERR_OK) return ERR_FULL; if (v == src) break; }
    int v;
    while (stack_pop(&st, &v) == ERR_OK && r->count < MAX_LOCATIONS) r->nodes[r->count++] = v;
    r->distance = dist[dst];
    return ERR_OK;
}
void route_print(const Route *r) {
    for (int i = 0; i < r->count; i++) printf("%s%s", location_name(r->nodes[i]), i + 1 < r->count ? " -> " : "");
    printf("  (%d km)", r->distance);
}

/* ---------------- user interface ---------------- */
void graph_print_locations_compact(void) {
    for (int i = 0; i < g_sys.location_count; i++) printf("[%d] %s%s", i, g_sys.locations[i].name, i + 1 < g_sys.location_count ? "  " : "");
    printf("\n");
}
void graph_display(void) {
    const Graph *g = &g_sys.graph;
    print_title("LOCATION GRAPH (weighted, undirected, distances in km)");
    if (g->n == 0) { printf(" The graph is empty.\n"); return; }
    printf(" Locations:\n");
    for (int i = 0; i < g->n; i++) printf("  %2d  %s\n", i, g_sys.locations[i].name);
    printf("\n Adjacency matrix ('-' = no direct road):\n     ");
    for (int j = 0; j < g->n; j++) printf("%4d", j);
    printf("\n");
    for (int i = 0; i < g->n; i++) {
        printf(" %2d |", i);
        for (int j = 0; j < g->n; j++) {
            if (g->w[i][j] >= INF_DIST) printf("   -"); else printf("%4d", g->w[i][j]);
        }
        printf("\n");
    }
    printf("\n Adjacency list:\n");
    int roads = 0;
    for (int i = 0; i < g->n; i++) {
        printf("  %-22s:", g_sys.locations[i].name);
        for (int j = 0; j < g->n; j++) if (i != j && g->w[i][j] < INF_DIST) { printf(" %d(%d)", j, g->w[i][j]); if (j > i) roads++; }
        printf("\n");
    }
    printf("\n %d locations, %d roads.\n", g->n, roads);
}
void ui_find_route(void) {
    print_title("FIND SHORTEST ROUTE (Dijkstra)");
    if (g_sys.location_count == 0) { printf(" No locations defined.\n"); return; }
    printf(" "); graph_print_locations_compact();
    int a, b;
    if (!read_int(" From location ID: ", 0, g_sys.location_count - 1, &a)) return;
    if (!read_int(" To location ID: ", 0, g_sys.location_count - 1, &b)) return;
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
    dijkstra(&g_sys.graph, a, dist, prev);
    Route r;
    if (route_build(prev, a, b, dist, &r) != ERR_OK) {
        printf(" %s!! No route exists between %s and %s (disconnected).%s\n", clr(CL_RED), location_name(a), location_name(b), clr(CL_RESET));
        return;
    }
    printf(" Shortest route: "); route_print(&r); printf("\n");
}
void graph_menu(void) {
    for (;;) {
        print_title("LOCATION GRAPH MANAGEMENT");
        printf(" 1. Display graph\n 2. Add location\n 3. Add road\n"
               " 4. Minimum spanning tree (Prim)\n 5. Minimum spanning tree (Kruskal)\n"
               " 6. All-pairs shortest distances (Floyd-Warshall)\n 0. Back\n");
        int c;
        if (!read_int("Choice: ", 0, 6, &c) || c == 0) return;
        if (c == 1) graph_display();
        else if (c == 2) {
            char name[NAME_LEN];
            if (!read_line(" Location name: ", name, sizeof name)) return;
            int r = location_add(name);
            if (r < 0) printf(" ! %s\n", err_text(r)); else printf(" Added location %d.\n", r);
        } else if (c == 3) {
            if (g_sys.location_count < 2) { printf(" ! Need at least two locations.\n"); continue; }
            int u, v, w;
            printf(" "); graph_print_locations_compact();
            if (!read_int(" From ID: ", 0, g_sys.location_count - 1, &u)) return;
            if (!read_int(" To ID: ", 0, g_sys.location_count - 1, &v)) return;
            if (!read_int(" Distance (km): ", -1000000, 1000000, &w)) return;
            int r = road_add(u, v, w);
            if (r < 0) printf(" ! %s\n", err_text(r)); else printf(" Road added.\n");
        } else if (c == 4) prim_demo();
        else if (c == 5) kruskal_demo();
        else floyd_warshall_demo();
    }
}

/* ---------------- demonstrations ---------------- */
void dijkstra_demo(void) {
    print_title("DEMO: Dijkstra - shortest ambulance route");
    if (g_sys.location_count == 0) { printf(" No graph loaded.\n"); return; }
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
    dijkstra(&g_sys.graph, 0, dist, prev);
    printf(" Distances from %s:\n", location_name(0));
    for (int i = 0; i < g_sys.location_count; i++) {
        Route r;
        printf("  -> %-22s ", location_name(i));
        if (route_build(prev, 0, i, dist, &r) == ERR_OK) { route_print(&r); printf("\n"); } else printf("unreachable\n");
    }
    printf(" Project use: ambulance-to-scene and scene-to-hospital routes in every dispatch.\n");
}
void bellman_ford_demo(void) {
    print_title("DEMO: Bellman-Ford - negative edge validation");
    int n = g_sys.location_count;
    if (n < 3) { printf(" Need at least 3 locations.\n"); return; }
    Edge *und = malloc(sizeof(Edge) * (size_t)(MAX_LOCATIONS * MAX_LOCATIONS));
    Edge *dir = malloc(sizeof(Edge) * (size_t)(MAX_LOCATIONS * MAX_LOCATIONS + 4));
    if (!und || !dir) { free(und); free(dir); printf(" Out of memory.\n"); return; }
    int m = graph_edges(&g_sys.graph, und), k = 0;
    for (int i = 0; i < m; i++) {
        dir[k++] = und[i];
        dir[k].u = und[i].v; dir[k].v = und[i].u; dir[k].w = und[i].w; k++;
    }
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS], dj[MAX_LOCATIONS], pj[MAX_LOCATIONS];
    int ok = bellman_ford_edges(n, dir, k, 0, dist, prev);
    dijkstra(&g_sys.graph, 0, dj, pj);
    int same = 1;
    for (int i = 0; i < n; i++) if (dist[i] != dj[i]) same = 0;
    printf(" 1) Valid road network (all weights positive): %s, results %s Dijkstra.\n",
           ok ? "no negative cycle" : "NEGATIVE CYCLE", same ? "match" : "DIFFER from");
    dir[k].u = 1 % n; dir[k].v = 2 % n; dir[k].w = -1; k++;     /* one directed 'rebate' edge */
    ok = bellman_ford_edges(n, dir, k, 0, dist, prev);
    printf(" 2) Adding ONE directed edge %s->%s with weight -1: %s\n", location_name(1), location_name(2),
           ok ? "still valid (no negative cycle), Bellman-Ford handles it" : "negative cycle detected");
    dir[k].u = 2 % n; dir[k].v = 1 % n; dir[k].w = -1; k++;     /* both ways -> negative cycle */
    ok = bellman_ford_edges(n, dir, k, 0, dist, prev);
    printf(" 3) Adding the reverse edge as -1 too: %s\n", ok ? "valid" : "NEGATIVE CYCLE detected -> shortest route is undefined");
    printf(" Project use: road_add() rejects non-positive distances; Bellman-Ford validates any imported\n"
           " road data that might contain negative values before Dijkstra is trusted.\n");
    free(und); free(dir);
}
void floyd_warshall_demo(void) {
    print_title("DEMO: Floyd-Warshall - all-pairs shortest distances");
    int n = g_sys.location_count;
    if (n == 0) { printf(" No graph loaded.\n"); return; }
    static int d[MAX_LOCATIONS][MAX_LOCATIONS], nx[MAX_LOCATIONS][MAX_LOCATIONS];
    floyd_warshall(&g_sys.graph, d, nx);
    printf("     ");
    for (int j = 0; j < n; j++) printf("%4d", j);
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf(" %2d |", i);
        for (int j = 0; j < n; j++) { if (d[i][j] >= INF_DIST) printf("   -"); else printf("%4d", d[i][j]); }
        printf("\n");
    }
    if (n >= 2) {
        int a = 0, b = n - 1;
        printf(" Path %s -> %s:", location_name(a), location_name(b));
        if (nx[a][b] < 0) printf(" unreachable\n");
        else { int c = a; printf(" %s", location_name(c)); while (c != b) { c = nx[c][b]; printf(" -> %s", location_name(c)); } printf(" (%d km)\n", d[a][b]); }
    }
    printf(" Project use: pre-computed distance table (also feeds the TSP solver).\n");
}
void prim_demo(void) {
    print_title("DEMO: Prim - minimum road network");
    int parent[MAX_LOCATIONS], total, r = prim_mst(&g_sys.graph, parent, &total);
    if (g_sys.location_count == 0) { printf(" No graph loaded.\n"); return; }
    for (int v = 1; v < g_sys.location_count; v++)
        if (parent[v] >= 0) printf("  %-22s - %-22s %d km\n", location_name(parent[v]), location_name(v), g_sys.graph.w[parent[v]][v]);
    if (r < g_sys.location_count) printf(" %sGraph is disconnected: only %d of %d locations reached.%s\n", clr(CL_YELLOW), r, g_sys.location_count, clr(CL_RESET));
    printf(" Total MST length: %d km. Project use: cheapest road set that keeps every location connected.\n", total);
}
void kruskal_demo(void) {
    print_title("DEMO: Kruskal - minimum road network");
    if (g_sys.location_count == 0) { printf(" No graph loaded.\n"); return; }
    Edge out[MAX_LOCATIONS]; int total, c = kruskal_mst(&g_sys.graph, out, &total);
    for (int i = 0; i < c; i++) printf("  %-22s - %-22s %d km\n", location_name(out[i].u), location_name(out[i].v), out[i].w);
    if (c < g_sys.location_count - 1) printf(" %sGraph is disconnected: a spanning forest of %d edges was produced.%s\n", clr(CL_YELLOW), c, clr(CL_RESET));
    printf(" Total MST length: %d km (same as Prim for a connected graph).\n", total);
}
