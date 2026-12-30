#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "api.h"
#include "bench.h"

/* A text buffer that grows when needed */
typedef struct {
    char *data;
    size_t length, capacity;
} Text;

static void textReserve(Text *t, size_t extra)
{
    if (t->length + extra + 1 > t->capacity) {
        t->capacity = (t->length + extra + 1) * 2;
        t->data = realloc(t->data, t->capacity);
        if (t->data == NULL) {
            printf("Out of memory\n");
            exit(1);
        }
    }
}

static void textAdd(Text *t, const char *format, ...)
{
    va_list args;
    char piece[256];
    int size;

    va_start(args, format);
    size = vsnprintf(piece, sizeof(piece), format, args);
    va_end(args);
    if (size >= (int)sizeof(piece)) {
        size = sizeof(piece) - 1;
    }
    textReserve(t, size);
    memcpy(t->data + t->length, piece, size);
    t->length += size;
    t->data[t->length] = '\0';
}

/* Add a string in quotes, escaping characters that would break JSON */
static void textAddString(Text *t, const char *s)
{
    textAdd(t, "\"");
    for (; *s != '\0'; s++) {
        if (*s == '"' || *s == '\\') {
            textAdd(t, "\\%c", *s);
        } else if ((unsigned char)*s < 32) {
            textAdd(t, " ");
        } else {
            textAdd(t, "%c", *s);
        }
    }
    textAdd(t, "\"");
}

static void comma(Text *t, int i)
{
    if (i > 0) {
        textAdd(t, ",");
    }
}

static void addRequest(Text *t, const Request *r)
{
    textAdd(t, "{\"id\":%d,\"name\":", r->id);
    textAddString(t, r->name);
    textAdd(t, ",\"area\":%d,\"people\":%d,\"severity\":%d,\"status\":%d,\"station\":%d,\"minutes\":%d}",
            r->area, r->people, r->severity, r->status, r->station, r->minutes);
}

static void addNumbers(Text *t, const int numbers[], int count)
{
    int i;

    textAdd(t, "[");
    for (i = 0; i < count; i++) {
        comma(t, i);
        textAdd(t, "%d", numbers[i]);
    }
    textAdd(t, "]");
}

static void addBench(Text *t)
{
    int i;
    BenchRow rows[BENCH_ROWS];

    benchRun(rows);
    textAdd(t, "\"bench\":[");
    for (i = 0; i < BENCH_ROWS; i++) {
        comma(t, i);
        textAdd(t, "{\"sensors\":%d,\"array\":%d,\"query\":%ld,\"update\":%ld}",
                rows[i].sensors, rows[i].arraySteps, rows[i].querySteps, rows[i].updateSteps);
    }
    textAdd(t, "],");
}

/* The complete state of every data structure */
static void addState(Text *t, City *c)
{
    int i, j, first;
    HashNode *h;
    EdgeNode *e;
    StackNode *s;
    MaxHeap copy;
    HistoryNode *n;

    textAdd(t, "\"warning\":%d,\"danger\":%d,\"areas\":[", WARNING_LEVEL, DANGER_LEVEL);
    for (i = 0; i < AREA_COUNT; i++) {
        comma(t, i);
        textAdd(t, "{\"name\":\"%s\",\"lat\":%.4f,\"lon\":%.4f,\"reached\":%d}",
                areas[i].name, areas[i].lat, areas[i].lon, c->reached[i]);
    }
    textAdd(t, "],\"stations\":");
    addNumbers(t, stations, STATION_COUNT);
    textAdd(t, ",\"bfs\":");
    addNumbers(t, c->bfsOrder, c->reachedCount);
    textAdd(t, ",\"undo\":[");
    i = 0;
    for (s = c->undo.top; s != NULL && i < 8; s = s->next) {
        comma(t, i);
        addNumbers(t, s->levels, SENSOR_COUNT);
        i++;
    }
    textAdd(t, "],\"undoSize\":%d,\"adjacency\":[", c->undo.size);
    for (i = 0; i < AREA_COUNT; i++) {
        comma(t, i);
        textAdd(t, "[");
        j = 0;
        for (e = c->graph.adj[i]; e != NULL; e = e->next) {
            comma(t, j);
            textAdd(t, "{\"to\":%d,\"road\":%d}", e->to, e->road);
            j++;
        }
        textAdd(t, "]");
    }
    textAdd(t, "],\"sensors\":[");
    for (i = 0; i < SENSOR_COUNT; i++) {
        comma(t, i);
        textAdd(t, "{\"area\":%d,\"level\":%d}", sensorArea[i], c->levels[i]);
    }
    textAdd(t, "],\"tree\":[");
    for (i = 1; i < 2 * SENSOR_COUNT; i++) {
        comma(t, i - 1);
        textAdd(t, "%d", c->tree->tree[i]);
    }
    textAdd(t, "],\"touched\":[");
    for (i = 0; i < c->tree->touchedCount; i++) {
        comma(t, i);
        textAdd(t, "%d", c->tree->touched[i]);
    }
    textAdd(t, "],\"roads\":[");
    for (i = 0; i < c->graph.roadCount; i++) {
        Road *r = &c->graph.roads[i];
        comma(t, i);
        textAdd(t, "{\"u\":%d,\"v\":%d,\"minutes\":%d,\"lo\":%d,\"hi\":%d,\"blocked\":%d}",
                r->u, r->v, r->minutes, r->lo, r->hi, r->blocked);
    }
    textAdd(t, "],\"route\":{\"from\":%d,\"to\":%d,\"found\":%d,\"minutes\":%d,\"normal\":%d,\"path\":",
            c->from, c->to, c->route.found, c->route.minutes, c->normal.minutes);
    addNumbers(t, c->route.path, c->route.count);
    textAdd(t, ",\"order\":");
    addNumbers(t, c->route.order, c->route.settled);
    textAdd(t, "},\"heap\":[");
    for (i = 0; i < c->urgent.size; i++) {
        comma(t, i);
        addRequest(t, c->urgent.items[i]);
    }
    /* Copy the heap and keep popping: gives everyone in priority order */
    textAdd(t, "],\"priority\":[");
    copy = c->urgent;
    for (i = 0; i < c->urgent.size; i++) {
        comma(t, i);
        addRequest(t, maxHeapPop(&copy));
    }
    textAdd(t, "],\"buckets\":[");
    for (i = 0; i < BUCKETS; i++) {
        comma(t, i);
        textAdd(t, "[");
        j = 0;
        for (h = c->byId.buckets[i]; h != NULL; h = h->next) {
            comma(t, j);
            textAdd(t, "%d", h->request->id);
            j++;
        }
        textAdd(t, "]");
    }
    textAdd(t, "],\"history\":[");
    i = 0;
    for (n = c->done.head; n != NULL; n = n->next) {
        comma(t, i);
        addRequest(t, n->request);
        i++;
    }
    textAdd(t, "],\"logCount\":%d,\"log\":[", c->logCount);
    first = 0;
    if (c->logCount > LOG_LINES) {
        first = c->logCount - LOG_LINES;
    }
    for (i = first; i < c->logCount; i++) {
        comma(t, i - first);
        textAddString(t, c->log[i % LOG_LINES]);
    }
    textAdd(t, "]");
}

static int hexValue(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

/* Get "value" out of a query like "sensor=3&value=90" */
static int getText(const char *query, const char *key, char *out, int size)
{
    size_t keyLen = strlen(key);
    const char *p = query;
    int i = 0;

    while (p != NULL && (strncmp(p, key, keyLen) != 0 || p[keyLen] != '=')) {
        p = strchr(p, '&');
        if (p != NULL) {
            p++;
        }
    }
    if (p == NULL) {
        return 0;
    }
    p += keyLen + 1;
    while (*p != '\0' && *p != '&' && i < size - 1) {
        if (*p == '%' && hexValue(p[1]) >= 0 && hexValue(p[2]) >= 0) {
            out[i] = (char)(hexValue(p[1]) * 16 + hexValue(p[2]));
            p += 3;
        } else if (*p == '+') {
            out[i] = ' ';
            p++;
        } else {
            out[i] = *p;
            p++;
        }
        i++;
    }
    out[i] = '\0';
    return 1;
}

/* Returns -1 if missing or not a number */
static int getNumber(const char *query, const char *key)
{
    char text[16], *end;
    long value;

    if (!getText(query, key, text, sizeof(text)) || text[0] == '\0') {
        return -1;
    }
    value = strtol(text, &end, 10);
    if (*end != '\0' || value < 0 || value > 1000000) {
        return -1;
    }
    return (int)value;
}

char *apiHandle(City *c, const char *path, const char *query, int *status)
{
    Text t = {NULL, 0, 0};
    Request *r;
    char name[NAME_LEN];
    int highest;
    const char *error = NULL;

    *status = 200;
    textAdd(&t, "{");

    if (strcmp(path, "/api/state") == 0) {
        /* nothing to change, just send the state */
    } else if (strcmp(path, "/api/level") == 0) {
        if (!citySetLevel(c, getNumber(query, "sensor"), getNumber(query, "value"),
                          getNumber(query, "save") == 1)) {
            error = "Sensor or level is not valid";
        }
    } else if (strcmp(path, "/api/highest") == 0) {
        highest = cityHighest(c, getNumber(query, "left"), getNumber(query, "right"));
        if (highest < 0) {
            error = "Pick a stretch that goes downstream";
        } else {
            textAdd(&t, "\"highest\":%d,\"visits\":%ld,", highest, c->tree->visits);
        }
    } else if (strcmp(path, "/api/route") == 0) {
        if (!citySetRoute(c, getNumber(query, "from"), getNumber(query, "to"))) {
            error = "Area is not valid";
        }
    } else if (strcmp(path, "/api/add") == 0) {
        name[0] = '\0';
        getText(query, "name", name, sizeof(name));
        r = cityAddRequest(c, name, getNumber(query, "area"),
                           getNumber(query, "people"), getNumber(query, "severity"));
        if (r == NULL) {
            error = "Enter a name, 1-99 people and severity 1-5 (max 50 waiting)";
        }
    } else if (strcmp(path, "/api/dispatch") == 0) {
        r = cityDispatch(c);
        if (r == NULL) {
            error = "No requests are waiting";
        } else {
            textAdd(&t, "\"sent\":");
            addRequest(&t, r);
            textAdd(&t, ",");
        }
    } else if (strcmp(path, "/api/find") == 0) {
        r = cityFind(c, getNumber(query, "id"));
        if (r == NULL) {
            error = "No request with that ID";
        } else {
            textAdd(&t, "\"found\":");
            addRequest(&t, r);
            textAdd(&t, ",");
        }
    } else if (strcmp(path, "/api/rain") == 0) {
        if (!cityRain(c, getNumber(query, "type"))) {
            error = "Rain type is not valid";
        }
    } else if (strcmp(path, "/api/undo") == 0) {
        if (!cityUndo(c)) {
            error = "Nothing to undo";
        }
    } else if (strcmp(path, "/api/bench") == 0) {
        addBench(&t);
    } else if (strcmp(path, "/api/reset") == 0) {
        cityFree(c);
        cityInit(c);
    } else {
        *status = 404;
        error = "Unknown address";
    }

    if (error != NULL) {
        if (*status == 200) {
            *status = 400;
        }
        textAdd(&t, "\"error\":");
        textAddString(&t, error);
        textAdd(&t, ",");
    }
    addState(&t, c);
    textAdd(&t, "}");
    return t.data;
}
