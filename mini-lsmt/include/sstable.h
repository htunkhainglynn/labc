#ifndef SSTABLE_H
#define SSTABLE_H

#include <stdbool.h>
#include "memtable.h"

#define SSTABLE_PATH_FORMAT "data/sstable_%03d.%s"

bool sstable_write(const struct memtable *table,
                   const char *filename, const char *tmp_file);

bool sstable_get(const char *key, int *value);

int sstable_next_sequence(void);

#endif

