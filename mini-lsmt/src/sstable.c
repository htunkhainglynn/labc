#include <stdio.h>
#include <stdbool.h>
#include "memtable.h"
#include "sstable.h"
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>

#define MAX_FILES 100
#define FILE_NAME_LEN 64


static int get_file_count(int *sequences);
static bool find_in_file(const char *filename, const char *key, int *value);
static void sort_sequences(int *sequences, const int count);
static bool sync_dir(char *path);

bool sstable_write(const struct memtable *table, const char *filename, const char *tmp_file) {
    FILE *file = fopen(tmp_file, "w");

    if (file == NULL) {
        return false;
    }

    for (int i = 0; i < table->count; i++) {

        /* fprintf return char count after every write. -1 if err.*/
        if (fprintf(file, "%s %d\n", table->entries[i].key, table->entries[i].value) < 0) {
            fclose(file);
            return false;
        }
    }

    if (fflush(file) != 0) {
        fclose(file);
        return false;
    }

    int fd = fileno(file);

    if (fsync(fd) != 0) {
        fclose(file);
        return false;
    } 

    rename(tmp_file, filename);
    sync_dir("data"); /* check description */

    return fclose(file) == 0;
}

bool sstable_get(const char *key, int *value) {
    int sequences[MAX_FILES];
    char filename[FILE_NAME_LEN];

    int count = get_file_count(sequences);

    if (count < 0 || count > MAX_FILES) {
        return false;
    }

    for (int i = 0; i < count; i++) {

        /* destination address, buffer size, format string, format argument */
        snprintf(filename, sizeof(filename), SSTABLE_PATH_FORMAT, sequences[i], "dat");
        if (find_in_file(filename, key, value)) {
            return true;
        }
    }

    return false;
}

int sstable_next_sequence(void) {
    DIR *dir = opendir("data");

    if (dir == NULL) {
        return -1;
    }

    int max_sequence = 0;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        int sequence;

        if (sscanf(entry->d_name,
                   "sstable_%d.dat", &sequence) == 1) {

            if (sequence > max_sequence) {
                max_sequence = sequence;
            }
        }
    }

    closedir(dir);

    return max_sequence + 1;
}

static bool find_in_file(const char *filename, const char *key, int *value) {
    char stored_key[MAX_KEY_SIZE];
    int stored_value;
    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        return false;
    }

    /* File stream, format string, destination addresses.
    * Returns 2 when both values are successfully assigned.
    */
    while (fscanf(file, "%31s %d", stored_key, &stored_value) == 2) { 
        int cmp = strcmp(key, stored_key);
        if (cmp == 0) {
            *value = stored_value;
            fclose(file);
            return true;
        }

        if (cmp < 0) {
            fclose(file);
            break;
        }
    }

    fclose(file);

    return false;
}

static int get_file_count(int *sequences) {
    DIR *dir = opendir("data");

    if (dir == NULL) {
        perror("Cannot open directory");
        return -1;
    }

    int count = 0;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        char* name = entry->d_name;

        if (name[0] != '.') {
            int sequence;

            if (sscanf(entry->d_name, "sstable_%d.dat", &sequence) == 1) {
                if (count >= MAX_FILES) {
                    break;
                }

                sequences[count] = sequence;
                count++;
            }
        }
    }

    closedir(dir);

    /* Sort sequences in descending order */
    sort_sequences(sequences, count);

    return count;
}

static void sort_sequences(int *sequences, const int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (sequences[j] < sequences[j + 1]) {
                int temp = sequences[j];
                sequences[j] = sequences[j + 1];
                sequences[j + 1] = temp;
            }
        }
    }
}

/*
 * filename -> inode -> data blocks
 *     ^          ^          ^
 * Directory   Metadata   Content
 *
 * fsync(file_fd) : Persist the file.
 * rename()       : Publish the name atomically.
 * fsync(dir_fd)  : Persist the name.
 * wal_clear()    : Discard the recovery log.
 *
 * Atomicity != Durability
 *
 * A durable file with a lost name is useless to our scanner.
 *
 * RULE: Persist DATA -> Publish NAME -> Persist NAME -> Clear WAL.
 */
static bool sync_dir(char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY);

    if (fd < 0) {
        false;
    }

    int sync = fsync(fd);
    int fd_close = close(fd);

    return sync == 0 && fd_close == 0;
}