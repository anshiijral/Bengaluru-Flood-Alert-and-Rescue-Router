#ifndef SEGTREE_H
#define SEGTREE_H

/* SEGMENT TREE: gives the highest water level in any stretch of sensors.
   Node 1 is the root. Children of node i are 2i and 2i+1. */

#define MAX_TOUCHED 64

typedef struct {
    int n;                      /* number of sensors */
    int *tree;                  /* tree[node] = max of that node's range */
    int touched[MAX_TOUCHED];   /* nodes visited in the last operation */
    int touchedCount;
    long visits;                /* how many nodes were visited */
} SegTree;

SegTree *segCreate(const int levels[], int n);
void segUpdate(SegTree *st, int sensor, int level);
int segQuery(SegTree *st, int left, int right);
void segFree(SegTree *st);

#endif
