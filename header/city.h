#ifndef CITY_H
#define CITY_H

#include "segtree.h"
#include "graph.h"
#include "maxheap.h"
#include "hashtable.h"
#include "history.h"
#include "stack.h"

/* CITY: joins all the data structures into one flood system */

#define AREA_COUNT 14
#define SENSOR_COUNT LEVEL_COUNT
#define STATION_COUNT 3
#define RAIN_TYPES 4
#define WARNING_LEVEL 60    /* % of drain capacity */
#define DANGER_LEVEL 80     /* roads close at this level */
#define FIRST_ID 101

#define LOG_LINES 40
#define LOG_LEN 160

typedef struct {
    const char *name;
    double lat, lon;        /* position on the real map */
} Area;

extern const Area areas[AREA_COUNT];
extern const int sensorArea[SENSOR_COUNT];
extern const int stations[STATION_COUNT];

typedef struct {
    int levels[SENSOR_COUNT];
    SegTree *tree;          /* highest water level in a stretch */
    Graph graph;            /* areas and roads */
    MaxHeap urgent;         /* waiting requests */
    HashTable byId;         /* all requests */
    History done;           /* finished rescues */
    Stack undo;             /* old water levels */
    int nextId;
    int from, to;           /* route shown on the map */
    Route route;            /* fastest safe route */
    Route normal;           /* same trip on a dry day */
    int reached[AREA_COUNT];    /* 0 = cut off from every station */
    int bfsOrder[AREA_COUNT];
    int reachedCount;
    char log[LOG_LINES][LOG_LEN];
    int logCount;           /* total lines ever written */
} City;

void cityInit(City *c);
void cityFree(City *c);
int citySetLevel(City *c, int sensor, int level, int save);
int cityRain(City *c, int type);
int cityUndo(City *c);
int cityHighest(City *c, int left, int right);
int citySetRoute(City *c, int from, int to);
Request *cityAddRequest(City *c, const char *name, int area, int people, int severity);
Request *cityDispatch(City *c);
Request *cityFind(City *c, int id);
void cityLog(City *c, const char *format, ...);

#endif
