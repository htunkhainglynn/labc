#ifndef SSTABLE_H
#define SSTABLE_H

#include <stdbool.h>
#include "memtable.h"

bool sstable_write(const struct memtable *table,
                   const char *filename);

bool sstable_get(const char *key, int *value);

int sstable_next_sequence(void);

#endif

