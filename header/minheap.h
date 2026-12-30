#ifndef MINHEAP_H
#define MINHEAP_H

/* MIN HEAP: Dijkstra uses it to get the nearest unvisited area first */

#define MINHEAP_MAX 200

typedef struct {
    int minutes;
    int area;
} HeapItem;

typedef struct {
    HeapItem items[MINHEAP_MAX];
    int size;
} MinHeap;

void minHeapInit(MinHeap *h);
int minHeapPush(MinHeap *h, int minutes, int area);
int minHeapPop(MinHeap *h, HeapItem *out);

#endif
