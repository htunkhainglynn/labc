CC ?= cc
CPPFLAGS ?= -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -g

BUILD_DIR := build

APP := $(BUILD_DIR)/mini-lsmt

# Automatically discover source and header files
SOURCES := $(wildcard src/*.c)
HEADERS := $(wildcard include/*.h)

# Exclude main.c from test builds
COMMON_SOURCES := $(filter-out src/main.c,$(SOURCES))

TEST_SOURCES := $(wildcard tests/*_test.c)
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/%,$(TEST_SOURCES))

.PHONY: all run test clean seed

all: $(APP)

$(BUILD_DIR):
	mkdir -p $@

$(APP): $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@

$(BUILD_DIR)/%_test: tests/%_test.c $(COMMON_SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(COMMON_SOURCES) -o $@

run: $(APP)
	mkdir -p data
	./$(APP)

test: $(TEST_BINS)
	@set -e; \
	for test in $(TEST_BINS); do \
		echo "Running $$test"; \
		rm -rf $(BUILD_DIR)/test_workspace; \
		mkdir -p $(BUILD_DIR)/test_workspace/data; \
		(cd $(BUILD_DIR)/test_workspace && ../$$(basename "$$test")); \
	done

seed:
	mkdir -p data
	printf 'apple 100\nbanana 200\ncherry 300\n' > data/sstable_001.dat
	printf 'apple 150\ndate 400\nmango 500\n' > data/sstable_002.dat
	printf 'apple 999\nbanana 250\norange 600\n' > data/sstable_003.dat
	@echo "Seed data created successfully."

clean:
	$(RM) -r $(BUILD_DIR)
