/* Tests every data structure on its own, against a slow but obvious method */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "segtree.h"
#include "graph.h"
#include "minheap.h"
#include "maxheap.h"
#include "hashtable.h"
#include "history.h"
#include "queue.h"
#include "stack.h"

static void testSegTree(void)
{
    int round, n, i, l, r, best, op, a[60];
    for (round = 0; round < 300; round++) {
        n = 1 + rand() % 60;
        for (i = 0; i < n; i++) a[i] = rand() % 101;
        SegTree *st = segCreate(a, n);
        for (op = 0; op < 200; op++) {
            i = rand() % n; a[i] = rand() % 101;
            segUpdate(st, i, a[i]);
            l = rand() % n; r = l + rand() % (n - l);
            best = -1;
            for (i = l; i <= r; i++) if (a[i] > best) best = a[i];
            assert(segQuery(st, l, r) == best);
        }
        assert(segQuery(st, 0, n) == -1);
        assert(segQuery(st, -1, 0) == -1);
        segFree(st);
    }
    printf("segment tree ... OK (60000 random checks)\n");
}

static void testGraph(void)
{
    int round, n, m, i, j, k, d[MAX_AREAS][MAX_AREAS];
    for (round = 0; round < 2000; round++) {
        Graph g; n = 2 + rand() % 18; m = rand() % MAX_ROADS;
        graphInit(&g, n);
        for (i = 0; i < n; i++) for (j = 0; j < n; j++) { d[i][j] = 1000000; if (i == j) d[i][j] = 0; }
        for (k = 0; k < m; k++) {
            int u = rand() % n, v = rand() % n, w = 1 + rand() % 30;
            int id = graphAddRoad(&g, u, v, w, -1, -1);
            g.roads[id].blocked = rand() % 4 == 0;
            if (!g.roads[id].blocked && w < d[u][v]) { d[u][v] = w; d[v][u] = w; }
        }
        for (k = 0; k < n; k++) for (i = 0; i < n; i++) for (j = 0; j < n; j++)
            if (d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
        for (i = 0; i < n; i++) for (j = 0; j < n; j++) {
            Route r = graphDijkstra(&g, i, j, 1);
            assert(r.found == (d[i][j] < 1000000));
            if (r.found) { assert(r.minutes == d[i][j]); assert(r.path[0] == i && r.path[r.count - 1] == j); }
        }
        {
            int starts[2], reached[MAX_AREAS], order[MAX_AREAS], count, total = 0;
            starts[0] = rand() % n; starts[1] = rand() % n;
            count = graphBfs(&g, starts, 2, reached, order);
            for (i = 0; i < n; i++) {
                assert(reached[i] == (d[starts[0]][i] < 1000000 || d[starts[1]][i] < 1000000));
                total += reached[i];
            }
            assert(total == count);
        }
        graphFree(&g);
    }
    printf("graph + dijkstra + min heap + bfs ... OK (2000 random cities)\n");
}

static void testRescue(void)
{
    int round, i, steps;
    for (round = 0; round < 500; round++) {
        MaxHeap h; HashTable t; History hist; Request *prev = NULL, *r;
        maxHeapInit(&h); hashInit(&t); historyInit(&hist);
        for (i = 0; i < MAXHEAP_MAX; i++) {
            r = calloc(1, sizeof(Request));
            r->id = 101 + i; r->severity = 1 + rand() % 5; r->people = 1 + rand() % 5;
            assert(maxHeapPush(&h, r)); hashInsert(&t, r);
        }
        assert(!maxHeapPush(&h, r));
        for (i = 0; i < MAXHEAP_MAX; i++) { r = hashFind(&t, 101 + i, &steps); assert(r && r->id == 101 + i); }
        assert(hashFind(&t, 999, &steps) == NULL);
        assert(hashFind(&t, -5, &steps) == NULL);
        while ((r = maxHeapPop(&h)) != NULL) {
            if (prev) assert(moreUrgent(prev, r));
            prev = r; historyAdd(&hist, r);
            assert(hist.head->request == r);
        }
        assert(hist.count == MAXHEAP_MAX);
        historyFree(&hist); hashFree(&t);
    }
    printf("max heap + hash table + linked list ... OK (500 random rounds)\n");
}

static void testQueueAndStack(void)
{
    Queue q; Stack s; int i, j, x, next = 0, expect = 0, levels[LEVEL_COUNT];
    queueInit(&q);
    for (i = 0; i < 100000; i++) {
        if (rand() % 2) { if (enqueue(&q, next)) next++; else assert(q.count == QUEUE_MAX); }
        else if (dequeue(&q, &x)) { assert(x == expect); expect++; }
        else assert(q.count == 0);
    }
    stackInit(&s);
    for (i = 0; i < 500; i++) { for (j = 0; j < LEVEL_COUNT; j++) levels[j] = i + j; push(&s, levels); }
    for (i = 499; i >= 100; i--) { assert(pop(&s, levels)); assert(levels[0] == i && levels[7] == i + 7); }
    stackFree(&s); assert(s.size == 0 && !pop(&s, levels));
    printf("circular queue + stack ... OK\n");
}

int main(void)
{
    srand(7);
    testSegTree(); testGraph(); testRescue(); testQueueAndStack();
    printf("ALL STRUCTURE TESTS PASSED\n");
    return 0;
}
