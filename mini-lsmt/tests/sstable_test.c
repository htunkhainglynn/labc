#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include "sstable.h"

#define MAX_FILES 100

int main(void) {
    DIR *dir = opendir("data");

    if (dir == NULL) {
        perror("Cannot open directory");
        return 1;
    }

    int sequences[MAX_FILES];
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
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (sequences[j] < sequences[j + 1]) {
                int temp = sequences[j];
                sequences[j] = sequences[j + 1];
                sequences[j + 1] = temp;
            }
        }
    }



    /* Print sorted sequences */
    for (int i = 0; i < count; i++) {
        char filename[64];
        char key[20] = "apple";
        int value;

        snprintf(filename, sizeof(filename), "data/sstable_%03d.dat", sequences[i]);
        if (sstable_get(filename, key, &value)) {
            printf("Found value %d \n", value);
        }
    }

    return 0;
}