#include <stdio.h>
#include "wal.h"

#define WAL_PATH "data/wal.log"

bool wal_append(const char *key, int value) {
    FILE *file = fopen(WAL_PATH, "a");

    if (file == NULL) {
        return false;
    }

    if (fprintf(file, "%s %d\n", key, value) < 0) {
        fclose(file);
        return false;
    }

    return fclose(file) == 0;
}

bool wal_clear(void) {
    FILE *file = fopen(WAL_PATH, "w");

    if (file == NULL) {
        return false;
    }

    return fclose(file) == 0;
}
