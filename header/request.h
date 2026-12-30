#ifndef REQUEST_H
#define REQUEST_H

#define NAME_LEN 31

#define WAITING 0
#define RESCUED 1       /* team sent by road */
#define BOAT 2          /* no safe road, boat team sent */

/* One rescue request. The heap, hash table and history
   all store a POINTER to the same request, not a copy. */
typedef struct {
    int id;
    char name[NAME_LEN];
    int area;
    int people;
    int severity;       /* 1 = low, 5 = life in danger */
    int status;
    int station;        /* area of the rescue station that went, -1 if none */
    int minutes;        /* travel time once sent */
} Request;

#endif
