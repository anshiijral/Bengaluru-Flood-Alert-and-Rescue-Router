#include "queue.h"

void queueInit(Queue *q)
{
    q->front = 0;
    q->count = 0;
}

/* % QUEUE_MAX makes the rear wrap around to index 0 */
int enqueue(Queue *q, int value)
{
    if (q->count == QUEUE_MAX) {
        return 0;
    }
    q->items[(q->front + q->count) % QUEUE_MAX] = value;
    q->count++;
    return 1;
}

int dequeue(Queue *q, int *value)
{
    if (q->count == 0) {
        return 0;
    }
    *value = q->items[q->front];
    q->front = (q->front + 1) % QUEUE_MAX;
    q->count--;
    return 1;
}
