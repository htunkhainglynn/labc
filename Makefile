CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic

SRC_DIR := mini-lsmt
APP := $(SRC_DIR)/main
TEST := $(SRC_DIR)/memtable_test
COMMON_SOURCES := $(SRC_DIR)/memtable.c $(SRC_DIR)/sstable.c
HEADERS := $(SRC_DIR)/memtable.h $(SRC_DIR)/sstable.h

.PHONY: all run test clean

all: $(APP)

$(APP): $(SRC_DIR)/main.c $(COMMON_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC_DIR)/main.c $(COMMON_SOURCES) -o $@

$(TEST): $(SRC_DIR)/memtable_test.c $(COMMON_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC_DIR)/memtable_test.c $(COMMON_SOURCES) -o $@

run: $(APP)
	mkdir -p $(SRC_DIR)/data
	cd $(SRC_DIR) && ./main

test: $(TEST)
	mkdir -p $(SRC_DIR)/data
	cd $(SRC_DIR) && ./memtable_test

clean:
	$(RM) $(APP) $(TEST)
