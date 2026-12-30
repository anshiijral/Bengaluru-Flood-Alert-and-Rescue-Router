#include <stdio.h>
#include <stdlib.h>
#include "graph.h"
#include "minheap.h"
#include "queue.h"

#define INFINITE 1000000

void graphInit(Graph *g, int areaCount)
{
    int i;

    g->areaCount = areaCount;
    g->roadCount = 0;
    for (i = 0; i < MAX_AREAS; i++) {
        g->adj[i] = NULL;
    }
}

/* Insert at the beginning of area "from"'s linked list */
static void addEdge(Graph *g, int from, int to, int road)
{
    EdgeNode *node = malloc(sizeof(EdgeNode));

    if (node == NULL) {
        printf("Out of memory\n");
        exit(1);
    }
    node->to = to;
    node->road = road;
    node->next = g->adj[from];
    g->adj[from] = node;
}

int graphAddRoad(Graph *g, int u, int v, int minutes, int lo, int hi)
{
    Road *r;
    int id = g->roadCount;

    if (id == MAX_ROADS) {
        return -1;
    }
    r = &g->roads[id];
    r->u = u;
    r->v = v;
    r->minutes = minutes;
    r->lo = lo;
    r->hi = hi;
    r->blocked = 0;
    g->roadCount++;

    addEdge(g, u, v, id);       /* two-way road, so add it both ways */
    addEdge(g, v, u, id);
    return id;
}

/* avoidFloods = 0 gives the normal dry-day route */
Route graphDijkstra(const Graph *g, int from, int to, int avoidFloods)
{
    int dist[MAX_AREAS], parent[MAX_AREAS], done[MAX_AREAS];
    int i, newDist, area, temp;
    MinHeap heap;
    HeapItem item;
    EdgeNode *e;
    Route route;

    route.found = 0;
    route.minutes = 0;
    route.count = 0;
    route.settled = 0;

    /* Step 1: every distance is infinite, except the start */
    for (i = 0; i < g->areaCount; i++) {
        dist[i] = INFINITE;
        parent[i] = -1;
        done[i] = 0;
    }
    dist[from] = 0;
    minHeapInit(&heap);
    minHeapPush(&heap, 0, from);

    /* Step 2: keep taking the nearest area from the min heap */
    while (minHeapPop(&heap, &item)) {
        area = item.area;
        if (done[area]) {
            continue;                   /* old entry, already finalised */
        }
        done[area] = 1;
        route.order[route.settled] = area;
        route.settled++;
        if (area == to) {
            break;
        }

        /* Step 3: try to improve every neighbour */
        for (e = g->adj[area]; e != NULL; e = e->next) {
            if (avoidFloods && g->roads[e->road].blocked) {
                continue;               /* flooded road: skip it */
            }
            newDist = dist[area] + g->roads[e->road].minutes;
            if (newDist < dist[e->to]) {
                dist[e->to] = newDist;
                parent[e->to] = area;
                minHeapPush(&heap, newDist, e->to);
            }
        }
    }

    if (dist[to] == INFINITE) {
        return route;                   /* no safe road */
    }

    /* Step 4: follow parents from end to start, then reverse */
    route.found = 1;
    route.minutes = dist[to];
    for (area = to; area != -1; area = parent[area]) {
        route.path[route.count] = area;
        route.count++;
    }
    for (i = 0; i < route.count / 2; i++) {
        temp = route.path[i];
        route.path[i] = route.path[route.count - 1 - i];
        route.path[route.count - 1 - i] = temp;
    }
    return route;
}

/* BFS from all rescue stations together. reached[i] = 0 means cut off.
   Returns how many areas were reached. */
int graphBfs(const Graph *g, const int starts[], int startCount, int reached[], int order[])
{
    int i, area, count = 0;
    Queue q;
    EdgeNode *e;

    queueInit(&q);
    for (i = 0; i < g->areaCount; i++) {
        reached[i] = 0;
    }
    for (i = 0; i < startCount; i++) {
        if (!reached[starts[i]]) {
            reached[starts[i]] = 1;
            enqueue(&q, starts[i]);
        }
    }
    while (dequeue(&q, &area)) {
        order[count] = area;
        count++;
        for (e = g->adj[area]; e != NULL; e = e->next) {
            if (!g->roads[e->road].blocked && !reached[e->to]) {
                reached[e->to] = 1;
                enqueue(&q, e->to);
            }
        }
    }
    return count;
}

void graphFree(Graph *g)
{
    int i;
    EdgeNode *e, *next;

    for (i = 0; i < g->areaCount; i++) {
        e = g->adj[i];
        while (e != NULL) {
            next = e->next;
            free(e);
            e = next;
        }
        g->adj[i] = NULL;
    }
}
