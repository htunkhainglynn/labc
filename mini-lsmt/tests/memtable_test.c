#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "memtable.h"

static void test_put_and_get(void) {
    struct memtable table = {0};
    int value;

    memtable_put(&table, "apple", 100);

    assert(memtable_get(&table, "apple", &value));
    assert(value == 100);
    assert(table.count == 1);
}

static void test_update(void) {
    struct memtable table = {0};
    int value;

    memtable_put(&table, "apple", 100);
    memtable_put(&table, "apple", 200);

    assert(memtable_get(&table, "apple", &value));
    assert(value == 200);
    assert(table.count == 1);
}

static void test_sorted_order(void) {
    struct memtable table = {0};

    memtable_put(&table, "mango", 300);
    memtable_put(&table, "apple", 100);
    memtable_put(&table, "banana", 200);

    assert(table.count == 3);
    assert(strcmp(table.entries[0].key, "apple") == 0);
    assert(strcmp(table.entries[1].key, "banana") == 0);
    assert(strcmp(table.entries[2].key, "mango") == 0);
}

static void test_missing_key(void) {
    struct memtable table = {0};
    int value;

    memtable_put(&table, "apple", 100);
    assert(!memtable_get(&table, "orange", &value));
}

static void test_empty_memtable(void) {
    struct memtable table = {0};
    int value;

    assert(!memtable_get(&table, "apple", &value));
}

static void test_negative_and_zero_values(void) {
    struct memtable table = {0};
    int value;

    memtable_put(&table, "apple", -1);
    memtable_put(&table, "banana", 0);

    assert(memtable_get(&table, "apple", &value));
    assert(value == -1);
    assert(memtable_get(&table, "banana", &value));
    assert(value == 0);
}

static void test_oversized_key(void) {
    struct memtable table = {0};
    char key[MAX_KEY_SIZE + 1];

    memset(key, 'a', MAX_KEY_SIZE);
    key[MAX_KEY_SIZE] = '\0';

    memtable_put(&table, key, 100);
    assert(table.count == 0);
}

int main(void) {
    test_put_and_get();
    test_update();
    test_sorted_order();
    test_missing_key();
    test_empty_memtable();
    test_negative_and_zero_values();
    test_oversized_key();

    puts("[PASS] All Memtable tests");
    return 0;
}
