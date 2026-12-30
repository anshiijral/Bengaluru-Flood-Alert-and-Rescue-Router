#ifndef API_H
#define API_H

#include "city.h"

/* Turns a website request like /api/level?sensor=3&value=90
   into a function call, and returns the result as JSON text. */
char *apiHandle(City *c, const char *path, const char *query, int *status);

#endif
