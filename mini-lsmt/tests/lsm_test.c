#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "lsm.h"
#include "memtable.h"
#include "sstable.h"
#include "wal.h"

#define DATA_DIR "data"
#define WAL_PATH "data/wal.log"

static void cleanup(void) {
    char filename[64];

    chmod(DATA_DIR, 0700);
    remove(WAL_PATH);

    for (int sequence = 1; sequence <= 10; sequence++) {
        snprintf(filename, sizeof(filename),
                 "data/sstable_%03d.dat", sequence);
        remove(filename);
    }
}

static bool file_exists(const char *path) {
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        return false;
    }

    fclose(file);
    return true;
}

static size_t read_file(const char *path, char *buffer, size_t size) {
    FILE *file = fopen(path, "r");

    assert(file != NULL);

    size_t length = fread(buffer, 1, size - 1, file);
    buffer[length] = '\0';
    fclose(file);

    return length;
}

static void assert_value(struct memtable *table,
                         const char *key, int expected) {
    int value;

    assert(memtable_get(table, key, &value));
    assert(value == expected);
}

static void seed_full_memtable_with_wal(struct memtable *table) {
    assert(memtable_put(table, "apple", 100));
    assert(memtable_put(table, "banana", 200));
    assert(memtable_put(table, "cherry", 300));

    assert(wal_append("apple", 100));
    assert(wal_append("banana", 200));
    assert(wal_append("cherry", 300));
}

static void test_memtable_priority(void) {
    struct memtable disk_table = {0};
    struct memtable table = {0};
    int value;

    cleanup();
    assert(memtable_put(&disk_table, "apple", 100));
    assert(sstable_write(&disk_table, "data/sstable_001.dat", "data/sstable_001.tmp"));
    assert(memtable_put(&table, "apple", 999));

    assert(lsm_get(&table, "apple", &value));
    assert(value == 999);
}

static void test_disk_fallback(void) {
    struct memtable disk_table = {0};
    struct memtable table = {0};
    int value;

    cleanup();
    assert(memtable_put(&disk_table, "banana", 200));
    assert(sstable_write(&disk_table, "data/sstable_001.dat", "data/sstable_001.tmp"));

    assert(lsm_get(&table, "banana", &value));
    assert(value == 200);
}

static void test_missing_key(void) {
    struct memtable table = {0};
    int value;

    cleanup();
    assert(!lsm_get(&table, "unknown", &value));
}

static void test_successful_put_updates_wal_and_memtable(void) {
    struct memtable table = {0};
    char wal[128];

    cleanup();
    assert(lsm_put(&table, "apple", 100));

    assert(table.count == 1);
    assert_value(&table, "apple", 100);
    read_file(WAL_PATH, wal, sizeof(wal));
    assert(strcmp(wal, "apple 100\n") == 0);
}

static void test_existing_key_update_keeps_count(void) {
    struct memtable table = {0};

    cleanup();
    assert(lsm_put(&table, "apple", 100));
    assert(lsm_put(&table, "apple", 999));

    assert(table.count == 1);
    assert_value(&table, "apple", 999);
}

static void test_full_memtable_existing_key_does_not_flush(void) {
    struct memtable table = {0};

    cleanup();
    seed_full_memtable_with_wal(&table);

    assert(lsm_put(&table, "banana", 250));
    assert(table.count == MAX_ENTRIES);
    assert_value(&table, "banana", 250);
    assert(!file_exists("data/sstable_001.dat"));
}

static void test_full_memtable_new_key_flushes_in_order(void) {
    struct memtable table = {0};
    char sstable[256];
    char wal[128];

    cleanup();
    seed_full_memtable_with_wal(&table);

    assert(lsm_put(&table, "date", 400));

    assert(file_exists("data/sstable_001.dat"));
    read_file("data/sstable_001.dat", sstable, sizeof(sstable));
    assert(strcmp(sstable,
                  "apple 100\n"
                  "banana 200\n"
                  "cherry 300\n") == 0);

    assert(table.count == 1);
    assert_value(&table, "date", 400);

    read_file(WAL_PATH, wal, sizeof(wal));
    assert(strcmp(wal, "date 400\n") == 0);
}

static void test_sstable_write_failure_preserves_existing_data(void) {
    struct memtable table = {0};
    char wal[256];

    cleanup();
    seed_full_memtable_with_wal(&table);
    assert(chmod(DATA_DIR, 0500) == 0);

    assert(!lsm_put(&table, "date", 400));

    assert(chmod(DATA_DIR, 0700) == 0);
    assert(table.count == MAX_ENTRIES);
    assert_value(&table, "apple", 100);
    assert_value(&table, "banana", 200);
    assert_value(&table, "cherry", 300);

    read_file(WAL_PATH, wal, sizeof(wal));
    assert(strcmp(wal,
                  "apple 100\n"
                  "banana 200\n"
                  "cherry 300\n") == 0);
}

static void test_wal_append_failure_leaves_memtable_unchanged(void) {
    struct memtable table = {0};

    cleanup();
    assert(mkdir(WAL_PATH, 0700) == 0);

    assert(!lsm_put(&table, "apple", 100));
    assert(table.count == 0);

    assert(remove(WAL_PATH) == 0);
}

static void test_sstable_sequence_continues_after_restart(void) {
    struct memtable previous = {0};
    struct memtable table = {0};

    cleanup();
    assert(memtable_put(&previous, "old", 1));
    assert(sstable_write(&previous, "data/sstable_001.dat", "data/sstable_001.tmp"));
    assert(sstable_write(&previous, "data/sstable_003.dat", "data/sstable_003.tmp"));
    assert(sstable_next_sequence() == 4);

    seed_full_memtable_with_wal(&table);
    assert(lsm_put(&table, "date", 400));

    assert(file_exists("data/sstable_004.dat"));
    assert(!file_exists("data/sstable_002.dat"));
}

int main(void) {
    test_memtable_priority();
    test_disk_fallback();
    test_missing_key();
    test_successful_put_updates_wal_and_memtable();
    test_existing_key_update_keeps_count();
    test_full_memtable_existing_key_does_not_flush();
    test_full_memtable_new_key_flushes_in_order();
    test_sstable_write_failure_preserves_existing_data();
    test_wal_append_failure_leaves_memtable_unchanged();
    test_sstable_sequence_continues_after_restart();
    cleanup();

    puts("[PASS] All LSM integration tests");
    return 0;
}
