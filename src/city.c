#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "city.h"

/* Approximate centre of each area */
const Area areas[AREA_COUNT] = {
    {"Majestic", 12.9767, 77.5713},     {"Shivajinagar", 12.9857, 77.6057},
    {"Indiranagar", 12.9784, 77.6408},  {"KR Market", 12.9620, 77.5770},
    {"Shanthinagar", 12.9570, 77.5990}, {"Domlur", 12.9609, 77.6387},
    {"Jayanagar", 12.9299, 77.5826},    {"Koramangala", 12.9352, 77.6245},
    {"HSR Layout", 12.9121, 77.6446},   {"Bellandur", 12.9304, 77.6784},
    {"Marathahalli", 12.9569, 77.7011}, {"Varthur", 12.9389, 77.7412},
    {"Whitefield", 12.9698, 77.7500},   {"Silk Board", 12.9177, 77.6238}
};

/* Rescue stations in our model: Majestic, Indiranagar, Jayanagar */
const int stations[STATION_COUNT] = {0, 2, 6};

/* Sensors in order along the drain, from upstream to downstream */
const int sensorArea[SENSOR_COUNT] = {0, 3, 4, 7, 8, 9, 10, 11};

static const int startLevels[SENSOR_COUNT] = {22, 28, 25, 40, 35, 48, 38, 42};

/* Dry, light rain, heavy rain, cloudburst */
static const int rainLevels[RAIN_TYPES][SENSOR_COUNT] = {
    {12, 15, 14, 18, 16, 22, 20, 21},
    {30, 38, 41, 58, 49, 64, 52, 61},
    {45, 62, 70, 91, 84, 88, 66, 93},
    {82, 88, 86, 97, 92, 98, 90, 99}
};
static const char *rainNames[RAIN_TYPES] = {"Dry day", "Light rain", "Heavy rain", "Cloudburst"};

/* from, to, minutes, first sensor, last sensor (-1 = away from the drain) */
static const int roadData[][5] = {
    {0, 1, 12, -1, -1},  {0, 3, 8, 0, 1},     {1, 2, 14, -1, -1},
    {1, 4, 12, -1, -1},  {3, 4, 9, 1, 2},     {3, 6, 12, -1, -1},
    {4, 7, 13, 2, 3},    {4, 5, 14, -1, -1},  {2, 5, 7, -1, -1},
    {5, 7, 11, 3, 3},    {5, 10, 18, -1, -1}, {2, 10, 22, -1, -1},
    {6, 13, 12, -1, -1}, {7, 13, 8, -1, -1},  {7, 8, 10, 3, 4},
    {7, 9, 16, 3, 5},    {13, 8, 6, -1, -1},  {13, 9, 19, 4, 5},
    {8, 9, 18, -1, -1},  {9, 10, 12, 5, 6},   {10, 12, 15, -1, -1},
    {10, 11, 17, 6, 7},  {11, 12, 13, 7, 7}
};

/* Print in Terminal, and keep the last lines for the website */
void cityLog(City *c, const char *format, ...)
{
    va_list args;
    char *line = c->log[c->logCount % LOG_LINES];

    va_start(args, format);
    vsnprintf(line, LOG_LEN, format, args);
    va_end(args);
    c->logCount++;
    printf("%s\n", line);
    fflush(stdout);
}

/* For each road near the drain, ask the segment tree for the
   highest level along that road. Too high = road is blocked. */
static void updateRoads(City *c)
{
    int i, highest, blocked;
    Road *r;

    for (i = 0; i < c->graph.roadCount; i++) {
        r = &c->graph.roads[i];
        if (r->lo == -1) {
            continue;
        }
        highest = segQuery(c->tree, r->lo, r->hi);
        blocked = 0;
        if (highest >= DANGER_LEVEL) {
            blocked = 1;
        }
        if (blocked != r->blocked) {
            r->blocked = blocked;
            if (blocked) {
                cityLog(c, "[GRAPH] %s - %s CLOSED (highest level %d%%)",
                        areas[r->u].name, areas[r->v].name, highest);
            } else {
                cityLog(c, "[GRAPH] %s - %s open again", areas[r->u].name, areas[r->v].name);
            }
        }
    }
}

static void updateRoute(City *c)
{
    c->normal = graphDijkstra(&c->graph, c->from, c->to, 0);
    c->route = graphDijkstra(&c->graph, c->from, c->to, 1);
    if (c->route.found) {
        cityLog(c, "[DIJKSTRA] %s to %s: %d min, %d areas checked",
                areas[c->from].name, areas[c->to].name, c->route.minutes, c->route.settled);
    } else {
        cityLog(c, "[DIJKSTRA] %s to %s: no safe road",
                areas[c->from].name, areas[c->to].name);
    }
}

static void updateReach(City *c)
{
    int before = c->reachedCount;

    c->reachedCount = graphBfs(&c->graph, stations, STATION_COUNT, c->reached, c->bfsOrder);
    if (c->reachedCount != before) {
        cityLog(c, "[BFS] %d of %d areas can be reached", c->reachedCount, AREA_COUNT);
    }
}

void cityInit(City *c)
{
    int i, count = sizeof(roadData) / sizeof(roadData[0]);

    c->logCount = 0;
    c->nextId = FIRST_ID;
    for (i = 0; i < SENSOR_COUNT; i++) {
        c->levels[i] = startLevels[i];
    }
    c->tree = segCreate(c->levels, SENSOR_COUNT);

    graphInit(&c->graph, AREA_COUNT);
    for (i = 0; i < count; i++) {
        graphAddRoad(&c->graph, roadData[i][0], roadData[i][1],
                     roadData[i][2], roadData[i][3], roadData[i][4]);
    }
    maxHeapInit(&c->urgent);
    hashInit(&c->byId);
    historyInit(&c->done);
    stackInit(&c->undo);
    c->reachedCount = 0;

    cityLog(c, "[START] %d sensors, %d areas, %d roads loaded", SENSOR_COUNT, AREA_COUNT, count);
    cityAddRequest(c, "Ravi", 7, 3, 3);
    cityAddRequest(c, "Meena", 9, 5, 4);
    cityAddRequest(c, "Arjun", 12, 2, 2);
    c->from = 0;
    c->to = 9;
    updateReach(c);
    updateRoute(c);
}

void cityFree(City *c)
{
    segFree(c->tree);
    graphFree(&c->graph);
    historyFree(&c->done);
    stackFree(&c->undo);
    hashFree(&c->byId);         /* also frees the requests */
}

/* The main chain: sensors -> segment tree -> roads -> BFS and Dijkstra.
   Only the sensors that really changed are updated. */
static void applyLevels(City *c, const int levels[])
{
    int i, touched[MAX_TOUCHED], count = 0;

    for (i = 0; i < SENSOR_COUNT; i++) {
        if (levels[i] == c->levels[i]) {
            continue;
        }
        c->levels[i] = levels[i];
        segUpdate(c->tree, i, levels[i]);
        cityLog(c, "[SEGMENT TREE] %s sensor = %d%%, %ld nodes updated",
                areas[sensorArea[i]].name, levels[i], c->tree->visits);
        /* updateRoads runs its own queries, so keep this update's path */
        count = c->tree->touchedCount;
        memcpy(touched, c->tree->touched, sizeof(touched));
    }
    updateRoads(c);
    updateReach(c);
    updateRoute(c);
    if (count > 0) {
        memcpy(c->tree->touched, touched, sizeof(touched));
    }
    c->tree->touchedCount = count;
}

static void saveForUndo(City *c)
{
    push(&c->undo, c->levels);
    cityLog(c, "[STACK] old levels pushed, size %d", c->undo.size);
}

/* save = 1 at the start of a slider drag, so one drag = one undo */
int citySetLevel(City *c, int sensor, int level, int save)
{
    int levels[SENSOR_COUNT];

    if (sensor < 0 || sensor >= SENSOR_COUNT || level < 0 || level > 100) {
        return 0;
    }
    if (save) {
        saveForUndo(c);
    }
    memcpy(levels, c->levels, sizeof(levels));
    levels[sensor] = level;
    applyLevels(c, levels);
    return 1;
}

int cityRain(City *c, int type)
{
    if (type < 0 || type >= RAIN_TYPES) {
        return 0;
    }
    cityLog(c, "[RAIN] %s", rainNames[type]);
    saveForUndo(c);
    applyLevels(c, rainLevels[type]);
    return 1;
}

int cityUndo(City *c)
{
    int levels[SENSOR_COUNT];

    if (!pop(&c->undo, levels)) {
        return 0;
    }
    cityLog(c, "[STACK] levels popped, size %d", c->undo.size);
    applyLevels(c, levels);
    return 1;
}

int cityHighest(City *c, int left, int right)
{
    int highest = segQuery(c->tree, left, right);

    if (highest >= 0) {
        cityLog(c, "[SEGMENT TREE] highest from %s to %s = %d%%, %ld nodes visited",
                areas[sensorArea[left]].name, areas[sensorArea[right]].name,
                highest, c->tree->visits);
    }
    return highest;
}

int citySetRoute(City *c, int from, int to)
{
    if (from < 0 || from >= AREA_COUNT || to < 0 || to >= AREA_COUNT) {
        return 0;
    }
    c->from = from;
    c->to = to;
    updateRoute(c);
    return 1;
}

Request *cityAddRequest(City *c, const char *name, int area, int people, int severity)
{
    Request *r;

    if (area < 0 || area >= AREA_COUNT || people < 1 || people > 99 ||
        severity < 1 || severity > 5 || name[0] == '\0' ||
        c->urgent.size == MAXHEAP_MAX) {
        return NULL;
    }
    r = malloc(sizeof(Request));
    if (r == NULL) {
        return NULL;
    }
    r->id = c->nextId;
    c->nextId++;
    snprintf(r->name, NAME_LEN, "%s", name);
    r->area = area;
    r->people = people;
    r->severity = severity;
    r->status = WAITING;
    r->station = -1;
    r->minutes = 0;

    hashInsert(&c->byId, r);
    maxHeapPush(&c->urgent, r);
    cityLog(c, "[HASH TABLE] ID %d stored in bucket %d %% %d = %d",
            r->id, r->id, BUCKETS, hashOf(r->id));
    cityLog(c, "[MAX HEAP] #%d %s added, most urgent is now #%d %s",
            r->id, r->name, c->urgent.items[0]->id, c->urgent.items[0]->name);
    return r;
}

/* Run Dijkstra from each station and keep the fastest. -1 = no road. */
static int nearestStation(City *c, int area)
{
    int i, best = -1, bestMinutes = 0;
    Route r;

    for (i = 0; i < STATION_COUNT; i++) {
        r = graphDijkstra(&c->graph, stations[i], area, 1);
        if (r.found && (best == -1 || r.minutes < bestMinutes)) {
            best = stations[i];
            bestMinutes = r.minutes;
        }
    }
    return best;
}

/* Most urgent request -> nearest station -> safe route -> history */
Request *cityDispatch(City *c)
{
    Request *r = maxHeapPop(&c->urgent);

    if (r == NULL) {
        return NULL;
    }
    cityLog(c, "[MAX HEAP] removed #%d %s (severity %d)", r->id, r->name, r->severity);
    r->station = nearestStation(c, r->area);
    if (r->station != -1) {
        c->from = r->station;
        cityLog(c, "[DIJKSTRA] nearest station is %s", areas[r->station].name);
    }
    c->to = r->area;
    updateRoute(c);
    if (r->station != -1) {
        r->status = RESCUED;
        r->minutes = c->route.minutes;
    } else {
        r->status = BOAT;
    }
    historyAdd(&c->done, r);
    cityLog(c, "[LINKED LIST] #%d added at the head of history", r->id);
    return r;
}

Request *cityFind(City *c, int id)
{
    int steps;
    Request *r = hashFind(&c->byId, id, &steps);

    if (r != NULL) {
        cityLog(c, "[HASH TABLE] ID %d found in bucket %d after %d step(s)", id, hashOf(id), steps);
    } else {
        cityLog(c, "[HASH TABLE] ID %d not found, %d step(s)", id, steps);
    }
    return r;
}
