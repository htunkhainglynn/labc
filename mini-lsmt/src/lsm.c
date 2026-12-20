#include "lsm.h"
#include "memtable.h"
#include "sstable.h"
#include "wal.h"
#include <string.h>
#include <stdio.h>

static bool flush_to_sstable(struct memtable *table);

bool lsm_get(struct memtable *table, const char *key, int *value) {
    if (memtable_get(table, key, value)) {
        return true;    
    } 

    return sstable_get(key, value);
}

bool lsm_put(struct memtable *table, const char *key, int value) {
    if (strlen(key) >= MAX_KEY_SIZE) {
        return false;
    }

    int existing_value;

    bool exists = memtable_get(table, key, &existing_value); 

    /* If exists it is just an update. No need to flush to db */
    if (!exists && (table->count >= MAX_ENTRIES)) {
        if (!flush_to_sstable(table)) {
            return false;
        }
    }

    bool is_wal_success = wal_append(key, value);

    return is_wal_success && memtable_put(table, key, value);
}

static bool flush_to_sstable(struct memtable *table) {
    int sequence = sstable_next_sequence();
    
    if (sequence < 0) {
        return false;
    }

    bool result;                       

    char filename[64];

    snprintf(filename, sizeof(filename), "data/sstable_%03d.dat", sequence);

    result = sstable_write(table, filename);

    if (result) {
        table->count = 0;
        sequence++;
        wal_clear();
    }

    return result;
}
