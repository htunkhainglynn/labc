#include <assert.h>
#include <stdio.h>
#include "memtable.h"
#include "sstable.h"

static void cleanup(void) {
    remove("data/sstable_001.dat");
    remove("data/sstable_002.dat");
}

static void test_write_and_read(void) {
    struct memtable table = {0};
    int value;

    cleanup();
    memtable_put(&table, "apple", 100);
    memtable_put(&table, "banana", 200);

    assert(sstable_write(&table, "data/sstable_001.dat", "data/sstable_001.tmp"));
    assert(sstable_get("apple", &value));
    assert(value == 100);
    assert(sstable_get("banana", &value));
    assert(value == 200);
}

static void test_latest_sstable_wins(void) {
    struct memtable old_table = {0};
    struct memtable new_table = {0};
    int value;

    cleanup();
    memtable_put(&old_table, "apple", 100);
    memtable_put(&new_table, "apple", 999);

    assert(sstable_write(&old_table, "data/sstable_001.dat", "data/sstable_001.tmp"));
    assert(sstable_write(&new_table, "data/sstable_002.dat", "data/sstable_001.tmp"));
    assert(sstable_get("apple", &value));
    assert(value == 999);
}

static void test_search_older_sstable(void) {
    struct memtable old_table = {0};
    struct memtable new_table = {0};
    int value;

    cleanup();
    memtable_put(&old_table, "cherry", 300);
    memtable_put(&new_table, "apple", 999);

    assert(sstable_write(&old_table, "data/sstable_001.dat", "data/sstable_001.tmp"));
    assert(sstable_write(&new_table, "data/sstable_002.dat", "data/sstable_001.tmp"));
    assert(sstable_get("cherry", &value));
    assert(value == 300);
}

static void test_missing_key(void) {
    int value;

    cleanup();
    assert(!sstable_get("unknown", &value));
}

int main(void) {
    test_write_and_read();
    test_latest_sstable_wins();
    test_search_older_sstable();
    test_missing_key();
    cleanup();

    puts("[PASS] All SSTable tests");
    return 0;
}
