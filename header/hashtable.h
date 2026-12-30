#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "request.h"

/* HASH TABLE: find a request by its ID.
   Collisions are handled by chaining (a linked list in each bucket). */

#define BUCKETS 7       /* prime, and small so collisions are visible */

typedef struct HashNode {
    Request *request;
    struct HashNode *next;
} HashNode;

typedef struct {
    HashNode *buckets[BUCKETS];
} HashTable;

void hashInit(HashTable *t);
int hashOf(int id);
void hashInsert(HashTable *t, Request *r);
Request *hashFind(const HashTable *t, int id, int *steps);
void hashFree(HashTable *t);

#endif
