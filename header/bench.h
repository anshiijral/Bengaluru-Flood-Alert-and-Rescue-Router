#ifndef BENCH_H
#define BENCH_H

#define BENCH_ROWS 6

typedef struct {
    int sensors;
    int arraySteps;     /* plain array: look at every sensor in the range */
    long querySteps;    /* segment tree query */
    long updateSteps;   /* segment tree update */
} BenchRow;

void benchRun(BenchRow rows[]);

#endif
