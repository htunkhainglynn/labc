#include <stdio.h>
#include "wal.h"
#include "memtable.h"
#include <errno.h>
#include <unistd.h>

#define WAL_PATH "data/wal.log"

/* Store fsync as a function pointer for dependency injection. Looks like first-class function. */
int (*sync_file)(int) = fsync;

bool wal_append(const char *key, int value) {
    FILE *file = fopen(WAL_PATH, "a");

    if (file == NULL) {
        return false;
    }

    if (fprintf(file, "%s %d\n", key, value) < 0) {
        fclose(file);
        return false;
    }

    /* Flush to os cache. */
    if (fflush(file) != 0) {
        fclose(file);
        return false;
    }

    /* Get the file descriptor of file stream. */
    int fd = fileno(file);

    /* Synchronize the file's cached data and metadata to disk. */
    // int sync = fsync(fd); 

    if (sync_file(fd) != 0) {
        fclose(file);
        return false;
    }

    return fclose(file) == 0;
}

bool wal_clear(void) {
    /* Closing a filestream opens with w permission will truncate the data. */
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

    /* If the reading isn't stopped by EOF or an error occurs. */
    if (result != EOF || ferror(file)) {
        fprintf(stderr, "Malformed WAL record\n");  /* sestderr is os's default filestream and it's FD is 2.*/
        fclose(file);
    }
 
    return fclose(file) == 0;
}
