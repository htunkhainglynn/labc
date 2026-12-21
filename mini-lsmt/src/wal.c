#include <stdio.h>
#include "wal.h"
#include "memtable.h"
#include <errno.h>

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

bool wal_replay(struct memtable *table) {
    FILE *file = fopen(WAL_PATH, "r"); 
    char stored_key[MAX_KEY_SIZE];
    int stored_value;

    if (file == NULL) {
        return errno == ENOENT; /* The error can be ENOENT. Return true.*/
    }

    int result;

    while ((result = fscanf(file, "%31s %d", stored_key, &stored_value)) == 2) { 
        if (!memtable_put(table, stored_key, stored_value)) {
            fclose(file);
            return false;
        }
    }

    if (result != EOF || ferror(file)) {
        fprintf(stderr, "Malformed WAL record\n");  /* sending to specific output file stream. stderr is C's default FD [2].*/
        fclose(file);
    }
 
    return fclose(file) == 0;
}
