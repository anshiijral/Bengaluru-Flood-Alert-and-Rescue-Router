#ifndef STACK_H
#define STACK_H

/* STACK (linked list): saves old water levels, so we can undo */

#define LEVEL_COUNT 8

typedef struct StackNode {
    int levels[LEVEL_COUNT];
    struct StackNode *next;
} StackNode;

typedef struct {
    StackNode *top;
    int size;
} Stack;

void stackInit(Stack *s);
void push(Stack *s, const int levels[]);
int pop(Stack *s, int levels[]);
void stackFree(Stack *s);

#endif
