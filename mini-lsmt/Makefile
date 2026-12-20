CC ?= cc
CPPFLAGS ?= -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic

BUILD_DIR := build

APP := $(BUILD_DIR)/mini-lsmt
MEMTABLE_TEST := $(BUILD_DIR)/memtable_test
SSTABLE_TEST := $(BUILD_DIR)/sstable_test

# Automatically discover source and header files
SOURCES := $(wildcard src/*.c)
HEADERS := $(wildcard include/*.h)

# Exclude main.c from test builds
COMMON_SOURCES := $(filter-out src/main.c,$(SOURCES))

.PHONY: all run test clean seed

all: $(APP)

$(BUILD_DIR):
	mkdir -p $@

$(APP): $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@

$(MEMTABLE_TEST): tests/memtable_test.c $(COMMON_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/memtable_test.c $(COMMON_SOURCES) -o $@

$(SSTABLE_TEST): tests/sstable_test.c $(COMMON_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/sstable_test.c $(COMMON_SOURCES) -o $@

run: $(APP)
	mkdir -p data
	./$(APP)

test: $(MEMTABLE_TEST) $(SSTABLE_TEST)
	mkdir -p data
	./$(MEMTABLE_TEST)
	./$(SSTABLE_TEST)

seed:
	mkdir -p data
	printf 'apple 100\nbanana 200\ncherry 300\n' > data/sstable_001.dat
	printf 'apple 150\ndate 400\nmango 500\n' > data/sstable_002.dat
	printf 'apple 999\nbanana 250\norange 600\n' > data/sstable_003.dat
	@echo "Seed data created successfully."

clean:
	$(RM) -r $(BUILD_DIR)
	$(RM) main memtable_test sstable_test