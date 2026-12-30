#include <stdio.h>
#include <stdlib.h>
#include "hashtable.h"

void hashInit(HashTable *t)
{
    int i;

    for (i = 0; i < BUCKETS; i++) {
        t->buckets[i] = NULL;
    }
}

/* Division method */
int hashOf(int id)
{
    return id % BUCKETS;
}

/* Insert at the beginning of the bucket's chain */
void hashInsert(HashTable *t, Request *r)
{
    int b = hashOf(r->id);
    HashNode *node = malloc(sizeof(HashNode));

    if (node == NULL) {
        printf("Out of memory\n");
        exit(1);
    }
    node->request = r;
    node->next = t->buckets[b];
    t->buckets[b] = node;
}

/* Go straight to one bucket and search only that chain */
Request *hashFind(const HashTable *t, int id, int *steps)
{
    HashNode *node;

    *steps = 0;
    if (id < 0) {
        return NULL;
    }
    for (node = t->buckets[hashOf(id)]; node != NULL; node = node->next) {
        (*steps)++;
        if (node->request->id == id) {
            return node->request;
        }
    }
    return NULL;
}

/* Every request is in the table exactly once, so free requests here */
void hashFree(HashTable *t)
{
    int i;
    HashNode *node, *next;

    for (i = 0; i < BUCKETS; i++) {
        node = t->buckets[i];
        while (node != NULL) {
            next = node->next;
            free(node->request);
            free(node);
            node = next;
        }
        t->buckets[i] = NULL;
    }
}
