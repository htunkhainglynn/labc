#include <stdio.h>
#include <stdbool.h>
#include "memtable.h"

bool sstable_write(const struct memtable *table, const char *filename) {
    FILE *file = fopen(filename, "w");

    if (file == NULL) {
        return false;
    }

    for (int i = 0; i < table->count; i++) {
        fprintf(file, "%s %d\n", table->entries[i].key, table->entries[i].value);
    }

    fclose(file);

    return true;
}