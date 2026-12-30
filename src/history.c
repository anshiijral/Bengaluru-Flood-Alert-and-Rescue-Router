#include <stdio.h>
#include <stdlib.h>
#include "history.h"

void historyInit(History *h)
{
    h->head = NULL;
    h->count = 0;
}

/* Insert at the beginning, so the newest rescue is first */
void historyAdd(History *h, Request *r)
{
    HistoryNode *node = malloc(sizeof(HistoryNode));

    if (node == NULL) {
        printf("Out of memory\n");
        exit(1);
    }
    node->request = r;
    node->next = h->head;
    h->head = node;
    h->count++;
}

/* Frees only the nodes. The hash table frees the requests. */
void historyFree(History *h)
{
    HistoryNode *node = h->head, *next;

    while (node != NULL) {
        next = node->next;
        free(node);
        node = next;
    }
    h->head = NULL;
    h->count = 0;
}
