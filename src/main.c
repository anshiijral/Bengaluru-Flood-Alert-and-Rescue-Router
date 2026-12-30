#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "city.h"
#include "server.h"
#include "bench.h"

/* ./flood        -> website
   ./flood menu   -> Terminal menu (backup)
   ./flood bench  -> segment tree vs plain array */

static int readLine(const char *message, char *out, int size)
{
    size_t length;
    int ch;

    printf("%s", message);
    fflush(stdout);
    if (fgets(out, size, stdin) == NULL) {
        return 0;                       /* input closed */
    }
    length = strlen(out);
    if (length > 0 && out[length - 1] == '\n') {
        out[length - 1] = '\0';
    } else {
        do {                            /* throw away extra characters */
            ch = getchar();
        } while (ch != '\n' && ch != EOF);
    }
    return 1;
}

static int readNumber(const char *message)
{
    char line[32], *end;
    long value;

    if (!readLine(message, line, sizeof(line))) {
        return -1;
    }
    value = strtol(line, &end, 10);
    if (end == line || *end != '\0' || value < 0 || value > 1000000) {
        return -1;
    }
    return (int)value;
}

static void showSensors(const City *c)
{
    int i;

    for (i = 0; i < SENSOR_COUNT; i++) {
        printf("  %d. %-14s %3d%%", i, areas[sensorArea[i]].name, c->levels[i]);
        if (c->levels[i] >= DANGER_LEVEL) {
            printf("  DANGER");
        } else if (c->levels[i] >= WARNING_LEVEL) {
            printf("  warning");
        }
        printf("\n");
    }
}

static void showAreas(void)
{
    int i;

    for (i = 0; i < AREA_COUNT; i++) {
        printf("  %2d. %s\n", i, areas[i].name);
    }
}

static void showRoute(const City *c)
{
    int i;

    if (!c->route.found) {
        printf("  No safe road. Send a boat team.\n");
        return;
    }
    printf("  ");
    for (i = 0; i < c->route.count; i++) {
        if (i > 0) {
            printf(" -> ");
        }
        printf("%s", areas[c->route.path[i]].name);
    }
    printf(" (%d min)\n", c->route.minutes);
}

static void showRequest(const Request *r)
{
    const char *status = "waiting";

    if (r->status == RESCUED) {
        status = "team sent by road";
    } else if (r->status == BOAT) {
        status = "boat team sent";
    }
    printf("  #%d %s, %s, %d people, severity %d, %s\n",
           r->id, r->name, areas[r->area].name, r->people, r->severity, status);
}

static int menuRun(City *c)
{
    char line[16], name[NAME_LEN];
    int a, b, people, severity, i;
    Request *r;
    HistoryNode *n;

    while (1) {
        printf("\n1 Change water level   2 Highest in a stretch   3 Safe route\n");
        printf("4 Add request          5 Send next team         6 Find by ID\n");
        printf("7 Waiting + history    8 Rain                   9 Undo water change   0 Exit\n");
        if (!readLine("Choice: ", line, sizeof(line)) || strcmp(line, "0") == 0) {
            return 0;
        }
        if (strcmp(line, "1") == 0) {
            showSensors(c);
            a = readNumber("Sensor (0-7): ");
            b = readNumber("New level (0-100): ");
            if (!citySetLevel(c, a, b, 1)) {
                printf("  Not valid\n");
            } else {
                showRoute(c);
            }
        } else if (strcmp(line, "2") == 0) {
            showSensors(c);
            a = readNumber("From sensor: ");
            b = readNumber("To sensor: ");
            if (cityHighest(c, a, b) < 0) {
                printf("  Not valid\n");
            }
        } else if (strcmp(line, "3") == 0) {
            showAreas();
            a = readNumber("From area: ");
            b = readNumber("To area: ");
            if (!citySetRoute(c, a, b)) {
                printf("  Not valid\n");
            } else {
                showRoute(c);
            }
        } else if (strcmp(line, "4") == 0) {
            if (!readLine("Name: ", name, sizeof(name))) {
                return 0;
            }
            showAreas();
            a = readNumber("Area: ");
            people = readNumber("People (1-99): ");
            severity = readNumber("Severity (1-5): ");
            if (cityAddRequest(c, name, a, people, severity) == NULL) {
                printf("  Not valid\n");
            }
        } else if (strcmp(line, "5") == 0) {
            r = cityDispatch(c);
            if (r == NULL) {
                printf("  No requests are waiting\n");
            } else {
                showRequest(r);
                showRoute(c);
            }
        } else if (strcmp(line, "6") == 0) {
            r = cityFind(c, readNumber("ID: "));
            if (r != NULL) {
                showRequest(r);
            }
        } else if (strcmp(line, "7") == 0) {
            printf("Waiting (heap array order, index 0 is most urgent):\n");
            for (i = 0; i < c->urgent.size; i++) {
                showRequest(c->urgent.items[i]);
            }
            printf("History (newest first):\n");
            for (n = c->done.head; n != NULL; n = n->next) {
                showRequest(n->request);
            }
        } else if (strcmp(line, "8") == 0) {
            a = readNumber("0 dry, 1 light, 2 heavy, 3 cloudburst: ");
            if (!cityRain(c, a)) {
                printf("  Not valid\n");
            }
        } else if (strcmp(line, "9") == 0) {
            if (!cityUndo(c)) {
                printf("  Nothing to undo\n");
            }
        } else {
            printf("  Not valid\n");
        }
    }
}

static int showBench(void)
{
    int i;
    BenchRow rows[BENCH_ROWS];

    benchRun(rows);
    printf("Steps to find the highest level in a nearly full range\n\n");
    printf("%10s %14s %14s %14s\n", "sensors", "array query", "tree query", "tree update");
    for (i = 0; i < BENCH_ROWS; i++) {
        printf("%10d %14d %14ld %14ld\n", rows[i].sensors, rows[i].arraySteps,
               rows[i].querySteps, rows[i].updateSteps);
    }
    return 0;
}

int main(int argc, char *argv[])
{
    City *city;
    int result;

    if (argc > 1 && strcmp(argv[1], "bench") == 0) {
        return showBench();
    }
    city = malloc(sizeof(City));
    if (city == NULL) {
        printf("Out of memory\n");
        return 1;
    }
    cityInit(city);
    if (argc > 1 && strcmp(argv[1], "menu") == 0) {
        result = menuRun(city);
    } else {
        result = serverRun(city);
    }
    cityFree(city);
    free(city);
    return result;
}
