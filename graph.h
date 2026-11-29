/* graph.h - weighted graph, shortest paths (Dijkstra, Bellman-Ford, Floyd-Warshall) and MSTs */
#ifndef GRAPH_H
#define GRAPH_H
#include "models.h"

void graph_init(Graph *g, int n);
int location_add(const char *name);                 /* returns new location id or error */
int road_add(int u, int v, int w);                  /* validated, undirected */
int graph_edges(const Graph *g, Edge *out);         /* undirected edge list (u<v), returns m */

void dijkstra(const Graph *g, int src, int dist[], int prev[]);
int bellman_ford_edges(int n, const Edge *e, int m, int src, int dist[], int prev[]); /* 1 ok, 0 neg cycle */
int bellman_ford(const Graph *g, int src, int dist[], int prev[]);
void floyd_warshall(const Graph *g, int d[][MAX_LOCATIONS], int nxt[][MAX_LOCATIONS]);
int prim_mst(const Graph *g, int parent[], int *total);   /* returns vertices reached */
int kruskal_mst(const Graph *g, Edge out[], int *total);  /* returns edges chosen */

int route_build(const int prev[], int src, int dst, const int dist[], Route *r);
void route_print(const Route *r);
const char *location_name(int id);

void graph_print_locations_compact(void);
void graph_display(void);
void graph_menu(void);
void ui_find_route(void);
void dijkstra_demo(void);
void bellman_ford_demo(void);
void floyd_warshall_demo(void);
void prim_demo(void);
void kruskal_demo(void);

#endif
