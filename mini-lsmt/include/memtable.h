#ifndef MEMTABLE_H
#define MEMTABLE_H

#define MAX_ENTRIES 3
#define MAX_KEY_SIZE 32

#include "stdbool.h"

struct entry {
    char key[MAX_KEY_SIZE];
    int value;
};

struct memtable {
    struct entry entries[MAX_ENTRIES];
    int count;
};

void memtable_put(struct memtable *table,
                  const char *key, int value);

bool memtable_get(struct memtable *table,
                 const char *key, int *value);

void memtable_print(const struct memtable *table);

#endif