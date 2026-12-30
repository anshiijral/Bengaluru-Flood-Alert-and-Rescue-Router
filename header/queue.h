#ifndef QUEUE_H
#define QUEUE_H

/* CIRCULAR QUEUE: BFS uses it to visit areas level by level */

#define QUEUE_MAX 20

typedef struct {
    int items[QUEUE_MAX];
    int front;
    int count;
} Queue;

void queueInit(Queue *q);
int enqueue(Queue *q, int value);
int dequeue(Queue *q, int *value);

#endif
