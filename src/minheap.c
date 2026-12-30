#include "minheap.h"

static void swapItems(HeapItem *a, HeapItem *b)
{
    HeapItem temp = *a;
    *a = *b;
    *b = temp;
}

void minHeapInit(MinHeap *h)
{
    h->size = 0;
}

/* Put at the end, then move up while smaller than the parent */
int minHeapPush(MinHeap *h, int minutes, int area)
{
    int i, parent;

    if (h->size == MINHEAP_MAX) {
        return 0;
    }
    i = h->size;
    h->items[i].minutes = minutes;
    h->items[i].area = area;
    h->size++;

    while (i > 0) {
        parent = (i - 1) / 2;
        if (h->items[i].minutes >= h->items[parent].minutes) {
            break;
        }
        swapItems(&h->items[i], &h->items[parent]);
        i = parent;
    }
    return 1;
}

/* Take the root, move the last item to the root, then push it down */
int minHeapPop(MinHeap *h, HeapItem *out)
{
    int i = 0, left, right, smallest;

    if (h->size == 0) {
        return 0;
    }
    *out = h->items[0];
    h->size--;
    h->items[0] = h->items[h->size];

    while (1) {
        left = 2 * i + 1;
        right = 2 * i + 2;
        smallest = i;
        if (left < h->size && h->items[left].minutes < h->items[smallest].minutes) {
            smallest = left;
        }
        if (right < h->size && h->items[right].minutes < h->items[smallest].minutes) {
            smallest = right;
        }
        if (smallest == i) {
            break;
        }
        swapItems(&h->items[i], &h->items[smallest]);
        i = smallest;
    }
    return 1;
}
