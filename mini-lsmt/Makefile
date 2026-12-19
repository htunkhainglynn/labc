CC ?= cc
CPPFLAGS ?= -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic

BUILD_DIR := build
APP := $(BUILD_DIR)/mini-lsmt
MEMTABLE_TEST := $(BUILD_DIR)/memtable_test
SSTABLE_TEST := $(BUILD_DIR)/sstable_test
COMMON_SOURCES := src/memtable.c src/sstable.c
HEADERS := include/memtable.h include/sstable.h

.PHONY: all run test clean

all: $(APP)

$(BUILD_DIR):
	mkdir -p $@

$(APP): src/main.c $(COMMON_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c $(COMMON_SOURCES) -o $@

$(MEMTABLE_TEST): tests/memtable_test.c $(COMMON_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/memtable_test.c $(COMMON_SOURCES) -o $@

$(SSTABLE_TEST): tests/sstable_test.c src/sstable.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/sstable_test.c src/sstable.c -o $@

run: $(APP)
	mkdir -p data
	./$(APP)

test: $(MEMTABLE_TEST) $(SSTABLE_TEST)
	mkdir -p data
	./$(MEMTABLE_TEST)
	./$(SSTABLE_TEST)

clean:
	$(RM) -r $(BUILD_DIR)
	$(RM) main memtable_test sstable_test
