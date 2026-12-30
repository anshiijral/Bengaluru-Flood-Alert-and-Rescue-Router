#ifndef HISTORY_H
#define HISTORY_H

#include "request.h"

/* SINGLY LINKED LIST: finished rescues, newest first */

typedef struct HistoryNode {
    Request *request;
    struct HistoryNode *next;
} HistoryNode;

typedef struct {
    HistoryNode *head;
    int count;
} History;

void historyInit(History *h);
void historyAdd(History *h, Request *r);
void historyFree(History *h);

#endif
