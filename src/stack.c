#include <stdio.h>
#include <stdlib.h>
#include "stack.h"

void stackInit(Stack *s)
{
    s->top = NULL;
    s->size = 0;
}

void push(Stack *s, const int levels[])
{
    int i;
    StackNode *node = malloc(sizeof(StackNode));

    if (node == NULL) {
        printf("Out of memory\n");
        exit(1);
    }
    for (i = 0; i < LEVEL_COUNT; i++) {
        node->levels[i] = levels[i];
    }
    node->next = s->top;
    s->top = node;
    s->size++;
}

/* Copies the top levels out, then removes the top node */
int pop(Stack *s, int levels[])
{
    int i;
    StackNode *node = s->top;

    if (node == NULL) {
        return 0;
    }
    for (i = 0; i < LEVEL_COUNT; i++) {
        levels[i] = node->levels[i];
    }
    s->top = node->next;
    free(node);
    s->size--;
    return 1;
}

void stackFree(Stack *s)
{
    int unused[LEVEL_COUNT];

    while (pop(s, unused)) {
    }
}
