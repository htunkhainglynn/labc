#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "wal.h"
#include "memtable.h"

#define WAL_PATH "data/wal.log"

static void cleanup(void) {
    remove(WAL_PATH);
}

static bool wal_exists(void) {
    FILE *file = fopen(WAL_PATH, "r");

    if (file == NULL) {
        return false;
    }

    fclose(file);
    return true;
}

static size_t read_wal(char *buffer, size_t size) {
    FILE *file = fopen(WAL_PATH, "r");

    if (file == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    size_t length = fread(buffer, 1, size - 1, file);
    buffer[length] = '\0';
    fclose(file);

    return length;
}

static void test_append_creates_wal(void) {
    char contents[128];

    cleanup();
    assert(!wal_exists());
    assert(wal_append("apple", 100));
    assert(wal_exists());

    read_wal(contents, sizeof(contents));
    assert(strcmp(contents, "apple 100\n") == 0);
}

static void test_multiple_records_preserve_order_and_duplicates(void) {
    char contents[128];

    cleanup();
    assert(wal_append("apple", 100));
    assert(wal_append("banana", 200));
    assert(wal_append("apple", 999));

    read_wal(contents, sizeof(contents));
    assert(strcmp(contents,
                  "apple 100\n"
                  "banana 200\n"
                  "apple 999\n") == 0);
}

static void test_negative_and_zero_values(void) {
    char contents[128];

    cleanup();
    assert(wal_append("negative", -1));
    assert(wal_append("zero", 0));

    read_wal(contents, sizeof(contents));
    assert(strcmp(contents,
                  "negative -1\n"
                  "zero 0\n") == 0);
}

static void test_clear_empties_wal(void) {
    char contents[128];

    cleanup();
    assert(wal_append("apple", 100));
    assert(wal_clear());
    assert(read_wal(contents, sizeof(contents)) == 0);
}

static void prepare_wal(const char *content) {
    FILE *file = fopen(WAL_PATH, "w");

    assert(file != NULL);
    assert(fputs(content, file) != EOF);
    assert(fclose(file) == 0);
}

static void test_wal_replay_missing_file(void) {
    remove(WAL_PATH);

    struct memtable table = {0};

    assert(wal_replay(&table));
    assert(table.count == 0);
}

static void test_wal_replay_empty_file(void) {
    prepare_wal("");

    struct memtable table = {0};

    assert(wal_replay(&table));
    assert(table.count == 0);
}

static void test_wal_replay_normal(void) {
    prepare_wal("apple 100\nbanana 200\n");

    struct memtable table = {0};
    int value;

    assert(wal_replay(&table));
    assert(table.count == 2);

    assert(memtable_get(&table, "apple", &value));
    assert(value == 100);

    assert(memtable_get(&table, "banana", &value));
    assert(value == 200);
}

static void test_wal_replay_duplicate_key(void) {
    prepare_wal("apple 100\napple 500\n");

    struct memtable table = {0};
    int value;

    assert(wal_replay(&table));
    assert(table.count == 1);

    assert(memtable_get(&table, "apple", &value));
    assert(value == 500);
}

static void test_wal_replay_malformed_record(void) {
    prepare_wal("apple 100\nbanana xyz\n");

    struct memtable table = {0};

    assert(!wal_replay(&table));
}

static void test_wal_replay_incomplete_record(void) {
    prepare_wal("apple 100\nbanana");

    struct memtable table = {0};

    assert(!wal_replay(&table));
}

static void test_wal_replay_overflow(void) {
    FILE *file = fopen(WAL_PATH, "w");

    assert(file != NULL);

    for (int i = 0; i <= MAX_ENTRIES; i++) {
        assert(fprintf(file, "key%d %d\n", i, i) > 0);
    }

    assert(fclose(file) == 0);

    struct memtable table = {0};

    assert(!wal_replay(&table));
    assert(table.count == MAX_ENTRIES);
}

static void test_wal_replay_repeated_startup(void) {
    prepare_wal("apple 100\napple 500\nbanana 200\n");

    struct memtable first = {0};
    struct memtable second = {0};
    int value;

    assert(wal_replay(&first));
    assert(wal_replay(&second));

    assert(first.count == 2);
    assert(second.count == 2);

    assert(memtable_get(&second, "apple", &value));
    assert(value == 500);

    assert(memtable_get(&second, "banana", &value));
    assert(value == 200);
}

static void test_wal_append_persistence(void) {
    remove(WAL_PATH);

    assert(wal_append("apple", 100));

    FILE *file = fopen(WAL_PATH, "r");
    assert(file != NULL);

    char key[MAX_KEY_SIZE];
    int value;

    assert(fscanf(file, "%31s %d", key, &value) == 2);
    assert(strcmp(key, "apple") == 0);
    assert(value == 100);

    assert(fclose(file) == 0);

    puts("[PASS] WAL append persistence");
}

static void test_wal_multiple_durable_appends(void) {
    remove(WAL_PATH);

    assert(wal_append("apple", 100));
    assert(wal_append("banana", 200));
    assert(wal_append("apple", 500));

    struct memtable table = {0};

    assert(wal_replay(&table));
    assert(table.count == 2);

    int value;

    assert(memtable_get(&table, "apple", &value));
    assert(value == 500);

    assert(memtable_get(&table, "banana", &value));
    assert(value == 200);

    puts("[PASS] WAL multiple durable appends");
}

static void test_wal_recovery_after_append(void) {
    remove(WAL_PATH);

    assert(wal_append("apple", 100));
    assert(wal_append("banana", 200));

    struct memtable first = {0};
    struct memtable second = {0};

    assert(wal_replay(&first));
    assert(wal_replay(&second));

    assert(first.count == 2);
    assert(second.count == 2);

    int value;

    assert(memtable_get(&second, "apple", &value));
    assert(value == 100);

    assert(memtable_get(&second, "banana", &value));
    assert(value == 200);

    puts("[PASS] WAL recovery after append");
}

extern int (*sync_file)(int);

static int fake_fsync(int fd) {
    (void)fd;

    errno = EIO;
    return -1;
}

static void test_wal_fsync_failure(void) {
    remove(WAL_PATH);

    sync_file = fake_fsync;

    bool result = wal_append("apple", 100);

    sync_file = fsync;

    assert(result == false);

    puts("[PASS] WAL fsync failure");
}

int main(void) {
    test_append_creates_wal();
    test_multiple_records_preserve_order_and_duplicates();
    test_negative_and_zero_values();
    test_clear_empties_wal();
    cleanup();

    test_wal_replay_missing_file();
    test_wal_replay_empty_file();
    test_wal_replay_normal();
    test_wal_replay_duplicate_key();
    test_wal_replay_malformed_record();
    test_wal_replay_incomplete_record();
    test_wal_replay_overflow();
    test_wal_replay_repeated_startup();

    test_wal_append_persistence();
    test_wal_multiple_durable_appends();
    test_wal_recovery_after_append();

    test_wal_fsync_failure();

    remove(WAL_PATH);

    puts("[PASS] All WAL recovery tests");

    return 0;
}