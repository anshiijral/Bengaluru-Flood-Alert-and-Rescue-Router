#include <stdio.h>
#include <stdlib.h>
#include "segtree.h"

static int maxOf(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

/* Remember which nodes we visited, so the website can highlight them */
static void touch(SegTree *st, int node)
{
    if (st->touchedCount < MAX_TOUCHED) {
        st->touched[st->touchedCount] = node;
        st->touchedCount++;
    }
    st->visits++;
}

/* Build: fill the leaves, then every parent = max of its 2 children */
static void build(SegTree *st, const int levels[], int node, int start, int end)
{
    int mid;

    if (start == end) {                 /* leaf = one sensor */
        st->tree[node] = levels[start];
        return;
    }
    mid = (start + end) / 2;
    build(st, levels, 2 * node, start, mid);
    build(st, levels, 2 * node + 1, mid + 1, end);
    st->tree[node] = maxOf(st->tree[2 * node], st->tree[2 * node + 1]);
}

/* Update: go down to one leaf, change it, fix parents on the way back */
static void update(SegTree *st, int node, int start, int end, int sensor, int level)
{
    int mid;

    touch(st, node);
    if (start == end) {
        st->tree[node] = level;
        return;
    }
    mid = (start + end) / 2;
    if (sensor <= mid) {
        update(st, 2 * node, start, mid, sensor, level);
    } else {
        update(st, 2 * node + 1, mid + 1, end, sensor, level);
    }
    st->tree[node] = maxOf(st->tree[2 * node], st->tree[2 * node + 1]);
}

/* Query: 3 cases - outside, fully inside, partly inside */
static int query(SegTree *st, int node, int start, int end, int left, int right)
{
    int mid, a, b;

    touch(st, node);
    if (end < left || start > right) {      /* fully outside: ignore */
        return -1;
    }
    if (left <= start && end <= right) {    /* fully inside: use it directly */
        return st->tree[node];
    }
    mid = (start + end) / 2;                /* partly inside: ask both children */
    a = query(st, 2 * node, start, mid, left, right);
    b = query(st, 2 * node + 1, mid + 1, end, left, right);
    return maxOf(a, b);
}

SegTree *segCreate(const int levels[], int n)
{
    SegTree *st = malloc(sizeof(SegTree));

    if (st == NULL) {
        printf("Out of memory\n");
        exit(1);
    }
    st->n = n;
    st->touchedCount = 0;
    st->visits = 0;
    st->tree = calloc(4 * n, sizeof(int));  /* 4n is always enough space */
    if (st->tree == NULL) {
        printf("Out of memory\n");
        exit(1);
    }
    build(st, levels, 1, 0, n - 1);
    return st;
}

void segUpdate(SegTree *st, int sensor, int level)
{
    st->touchedCount = 0;
    st->visits = 0;
    if (sensor < 0 || sensor >= st->n) {
        return;
    }
    update(st, 1, 0, st->n - 1, sensor, level);
}

/* Returns -1 if the range is not valid */
int segQuery(SegTree *st, int left, int right)
{
    st->touchedCount = 0;
    st->visits = 0;
    if (left < 0 || right >= st->n || left > right) {
        return -1;
    }
    return query(st, 1, 0, st->n - 1, left, right);
}

void segFree(SegTree *st)
{
    free(st->tree);
    free(st);
}
