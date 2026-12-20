#include "lsm.h"
#include "memtable.h"
#include "sstable.h"

bool lsm_get(struct memtable *table, const char *key, int *value) {
    if (memtable_get(table, key, value)) {
        return true;    
    } 

    return sstable_get(key, value);
}