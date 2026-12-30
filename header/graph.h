#ifndef GRAPH_H
#define GRAPH_H

/* GRAPH: areas are vertices, roads are edges (adjacency list).
   DIJKSTRA: finds the fastest route that avoids flooded roads.
   BFS: finds which areas can still be reached at all. */

#define MAX_AREAS 20
#define MAX_ROADS 40

typedef struct {
    int u, v;           /* the two areas this road joins */
    int minutes;        /* travel time = edge weight */
    int lo, hi;         /* sensors along this road, -1 if away from the drain */
    int blocked;        /* 1 if flooded */
} Road;

typedef struct EdgeNode {
    int to;                     /* neighbouring area */
    int road;                   /* index in roads[] */
    struct EdgeNode *next;
} EdgeNode;

typedef struct {
    int areaCount;
    int roadCount;
    EdgeNode *adj[MAX_AREAS];   /* one linked list per area */
    Road roads[MAX_ROADS];
} Graph;

typedef struct {
    int found;              /* 0 = no safe road */
    int minutes;
    int path[MAX_AREAS];    /* areas from start to end */
    int count;
    int order[MAX_AREAS];   /* order in which Dijkstra finalised areas */
    int settled;            /* how many areas it finalised */
} Route;

void graphInit(Graph *g, int areaCount);
int graphAddRoad(Graph *g, int u, int v, int minutes, int lo, int hi);
Route graphDijkstra(const Graph *g, int from, int to, int avoidFloods);
int graphBfs(const Graph *g, const int starts[], int startCount, int reached[], int order[]);
void graphFree(Graph *g);

#endif
