#include <assert.h>
#include <stdio.h>
#include "lsm.h"
#include "memtable.h"
#include "sstable.h"

static void cleanup(void) {
    remove("data/sstable_001.dat");
    remove("data/sstable_002.dat");
}

static void test_memtable_priority(void) {
    struct memtable disk_table = {0};
    struct memtable table = {0};
    int value;

    cleanup();
    memtable_put(&disk_table, "apple", 100);
    assert(sstable_write(&disk_table, "data/sstable_001.dat"));
    memtable_put(&table, "apple", 999);

    assert(lsm_get(&table, "apple", &value));
    assert(value == 999);
}

static void test_disk_fallback(void) {
    struct memtable disk_table = {0};
    struct memtable table = {0};
    int value;

    cleanup();
    memtable_put(&disk_table, "banana", 200);
    assert(sstable_write(&disk_table, "data/sstable_001.dat"));

    assert(lsm_get(&table, "banana", &value));
    assert(value == 200);
}

static void test_missing_key(void) {
    struct memtable table = {0};
    int value;

    cleanup();
    assert(!lsm_get(&table, "unknown", &value));
}

static void test_automatic_flush(void) {
    struct memtable table = {0};
    char key[MAX_KEY_SIZE];
    int value;

    cleanup();
    for (int i = 0; i < MAX_ENTRIES + 1; i++) {
        snprintf(key, sizeof(key), "key_%03d", i);
        memtable_put(&table, key, i);
    }

    assert(table.count == 1);

    for (int i = 0; i < MAX_ENTRIES + 1; i++) {
        snprintf(key, sizeof(key), "key_%03d", i);
        assert(lsm_get(&table, key, &value));
        assert(value == i);
    }
}

int main(void) {
    test_memtable_priority();
    test_disk_fallback();
    test_missing_key();
    test_automatic_flush();
    cleanup();

    puts("[PASS] All LSM integration tests");
    return 0;
}
