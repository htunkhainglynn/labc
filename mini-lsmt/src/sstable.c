#include <stdio.h>
#include <stdbool.h>
#include "memtable.h"
#include <string.h>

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

bool sstable_get(const char *filename, const char *key, int *value) {
    char stored_key[MAX_KEY_SIZE];
    int stored_value;

    FILE *file = fopen(filename, "r");

    while (fscanf(file, "%31s %d",
                stored_key, &stored_value) == 2) {
        if (strcmp(key, stored_key) == 0) {
            *value = stored_value; /* directly reference the stored_value memory to value's value*/
            fclose(file);
            return true;
        }
    }

    fclose(file);

    return false;
}
