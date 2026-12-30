#ifndef MAXHEAP_H
#define MAXHEAP_H

#include "request.h"

/* MAX HEAP: the most urgent rescue request is always at index 0 */

#define MAXHEAP_MAX 50

typedef struct {
    Request *items[MAXHEAP_MAX];
    int size;
} MaxHeap;

void maxHeapInit(MaxHeap *h);
int moreUrgent(const Request *a, const Request *b);
int maxHeapPush(MaxHeap *h, Request *r);
Request *maxHeapPop(MaxHeap *h);

#endif
