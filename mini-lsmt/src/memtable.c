#include "memtable.h"
#include "sstable.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

static int memtable_find(const struct memtable *table, 
                         const char *key, int start, int end);
                
static int calcuate_index_to_sort(const struct memtable *table, 
                          const char *key);

static int memtable_insert_sorted(struct memtable *table, 
                          const struct entry *entry);

static void flush_to_sstable(struct memtable *table);

void memtable_put(struct memtable *table, const char *key, int value) {
    /* check edge cases */
    if (strlen(key) >= MAX_KEY_SIZE) {
        return;
    }

    /* check it is existing record 
     * if it is true update the value and return, don't update count
    */
    int index = memtable_find(table, key, 0, table->count - 1);

    if (index >= 0) {
        table->entries[index].value = value;
        return;
    }

    if (table->count >= MAX_ENTRIES) {
        flush_to_sstable(table);
    }

    struct entry entry;

    strcpy(entry.key, key);
    entry.value = value;

    int insert_sorted_index = memtable_insert_sorted(table, &entry);

    if (insert_sorted_index >= 0) {
        return;
    }
    
    /* adding new entry */
    table->entries[table->count] = entry;
    table->count++;
}

bool memtable_get(struct memtable *table, const char *key, int *value) {
    int index = memtable_find(table, key, 0, table->count - 1);

    if (index >= 0) {
        *value = table->entries[index].value;  /* dereferencing */
        return true;
    } else {
        sstable_get()
    }

    return false;
}

void memtable_print(const struct memtable *table) {
    for (int i = 0; i < table->count; i++) {
        printf("key: [%s], value: [%d]\n", table->entries[i].key, table->entries[i].value);
    }
}

/* use binary search because the list is already sorted */
static int memtable_find(const struct memtable *table, const char *key, int start, int end) {
    if (start > end) {
        return -1;
    }

    int mid = start + (end - start) / 2;
    int cmp = strcmp(key, table->entries[mid].key);

    if (cmp == 0) {
        return mid;
    }

    if (cmp > 0) {
        return memtable_find(table, key, mid + 1, end);
    }

    return memtable_find(table, key, start, mid - 1);
}

static int calcuate_index_to_sort(const struct memtable *table, const char *key) {
    for (int i = 0; i < table->count; i++) {
        if (strcmp(key, table->entries[i].key) < 0) {
            return i;
        }
    }

    return -1;
}

static int memtable_insert_sorted(struct memtable *table, const struct entry *entry) {
    /* calculate index to add the right postion for key to sort */
    int index = calcuate_index_to_sort(table, entry->key);

    if (index != -1) {
        for (int i = table->count - 1; i >= index; i--) {
            table->entries[i + 1] = table->entries[i];
        }
        table->entries[index] = *entry;
        table->count++;
        return index;
    }

    return -1;
}

static void flush_to_sstable(struct memtable *table) {
    static int sequence = 1;                          

    char filename[64];

    snprintf(filename, sizeof(filename), "data/sstable_%03d.dat", sequence);

    sstable_write(table, filename);

    table->count = 0;
    sequence++;
}