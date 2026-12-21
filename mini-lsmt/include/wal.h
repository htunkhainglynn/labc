#ifndef WAL_H
#define WAL_H

#include <stdbool.h>
#include "memtable.h"

bool wal_append(const char *key, int value);
bool wal_clear(void);
bool wal_replay(struct memtable *table);

#endif