#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "memtable.h"

int main(void) {
    struct memtable table = {0};

    memtable_put(&table, "mango", -1);
    memtable_put(&table, "cherry", 2);
    memtable_put(&table, "apple", 0);

    memtable_print(&table);

    assert(table.count == 3);
    assert(strcmp(table.entries[0].key, "apple") == 0);
    assert(strcmp(table.entries[1].key, "cherry") == 0);
    assert(strcmp(table.entries[2].key, "mango") == 0);

    memtable_put(&table, "banana", 1);

    assert(table.count == 1);
    assert(strcmp(table.entries[0].key, "banana") == 0);

    printf("All tests passed!\n");
    return 0;
}
