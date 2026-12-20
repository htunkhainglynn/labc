#ifndef LSM_H
#define LSM_H

#include <stdbool.h>
#include "memtable.h"

bool lsm_get(struct memtable *table,
             const char *key, int *value);

bool lsm_put(struct memtable *table, 
             const char *key, int value);

#endif