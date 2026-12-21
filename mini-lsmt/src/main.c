#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "memtable.h"
#include "lsm.h"
#include "wal.h"

int main(void) {
    struct memtable memtable = {0};

    char input[256];
    char command[16];
    char key[MAX_KEY_SIZE];
    int value;

    bool replay = wal_replay(&memtable);

    if (!replay) {
        return -1;
    }

    puts("LSM Tree Database");
    puts("Commands: put, get, print, exit");

    while (1) {
        printf("lsm> ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }

        if (sscanf(input, "%15s", command) != 1) {
            continue;
        }

        if (strcmp(command, "put") == 0) {
            if (sscanf(input, "%*s %31s %d", key, &value) == 2) {
                lsm_put(&memtable, key, value);
            } else {
                puts("Usage: put <key> <value>");
            }

        } else if (strcmp(command, "get") == 0) {
            if (sscanf(input, "%*s %31s", key) != 1) {
                puts("Usage: get <key>");
                continue;
            }

            if (lsm_get(&memtable, key, &value)) {
                printf("Value: %d\n", value);
            } else {
                puts("Key not found!");
            }

        } else if (strcmp(command, "print") == 0) {
            memtable_print(&memtable);

        } else if (strcmp(command, "exit") == 0) {
            break;

        } else {
            puts("Unknown command!");
        }
    }

    return 0;
}