#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "wal.h"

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

int main(void) {
    test_append_creates_wal();
    test_multiple_records_preserve_order_and_duplicates();
    test_negative_and_zero_values();
    test_clear_empties_wal();
    cleanup();

    puts("[PASS] All WAL tests");
    return 0;
}
