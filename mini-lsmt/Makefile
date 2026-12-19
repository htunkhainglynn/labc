CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic

APP := main
TEST := memtable_test
COMMON_SOURCES := memtable.c sstable.c
HEADERS := memtable.h sstable.h

.PHONY: all run test clean

all: $(APP)

$(APP): main.c $(COMMON_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) main.c $(COMMON_SOURCES) -o $@

$(TEST): memtable_test.c $(COMMON_SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) memtable_test.c $(COMMON_SOURCES) -o $@

run: $(APP)
	mkdir -p data
	./$(APP)

test: $(TEST)
	mkdir -p data
	./$(TEST)

clean:
	$(RM) $(APP) $(TEST)
