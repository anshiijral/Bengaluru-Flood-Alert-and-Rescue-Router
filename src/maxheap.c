#include <stddef.h>
#include "maxheap.h"

void maxHeapInit(MaxHeap *h)
{
    h->size = 0;
}

/* Higher severity first, then more people, then whoever asked first */
int moreUrgent(const Request *a, const Request *b)
{
    if (a->severity != b->severity) {
        return a->severity > b->severity;
    }
    if (a->people != b->people) {
        return a->people > b->people;
    }
    return a->id < b->id;
}

static void swapItems(MaxHeap *h, int i, int j)
{
    Request *temp = h->items[i];
    h->items[i] = h->items[j];
    h->items[j] = temp;
}

/* Put at the end, then move up while more urgent than the parent */
int maxHeapPush(MaxHeap *h, Request *r)
{
    int i, parent;

    if (h->size == MAXHEAP_MAX) {
        return 0;
    }
    i = h->size;
    h->items[i] = r;
    h->size++;

    while (i > 0) {
        parent = (i - 1) / 2;
        if (!moreUrgent(h->items[i], h->items[parent])) {
            break;
        }
        swapItems(h, i, parent);
        i = parent;
    }
    return 1;
}

/* Take the root, move the last item to the root, then push it down */
Request *maxHeapPop(MaxHeap *h)
{
    Request *top;
    int i = 0, left, right, best;

    if (h->size == 0) {
        return NULL;
    }
    top = h->items[0];
    h->size--;
    h->items[0] = h->items[h->size];

    while (1) {
        left = 2 * i + 1;
        right = 2 * i + 2;
        best = i;
        if (left < h->size && moreUrgent(h->items[left], h->items[best])) {
            best = left;
        }
        if (right < h->size && moreUrgent(h->items[right], h->items[best])) {
            best = right;
        }
        if (best == i) {
            break;
        }
        swapItems(h, i, best);
        i = best;
    }
    return top;
}
