#include <stdio.h>
#include <stdlib.h>
#include "bench.h"
#include "segtree.h"

/* Counts the steps for a nearly full range: sensor 1 to sensor n-2 */
void benchRun(BenchRow rows[])
{
    static const int sizes[BENCH_ROWS] = {8, 100, 1000, 10000, 100000, 1000000};
    int i, j, n, *levels;
    SegTree *st;

    for (i = 0; i < BENCH_ROWS; i++) {
        n = sizes[i];
        levels = malloc(n * sizeof(int));
        if (levels == NULL) {
            printf("Out of memory\n");
            exit(1);
        }
        for (j = 0; j < n; j++) {
            levels[j] = rand() % 101;
        }
        st = segCreate(levels, n);
        rows[i].sensors = n;
        rows[i].arraySteps = n - 2;
        segQuery(st, 1, n - 2);
        rows[i].querySteps = st->visits;
        segUpdate(st, n / 2, 50);
        rows[i].updateSteps = st->visits;
        segFree(st);
        free(levels);
    }
}
