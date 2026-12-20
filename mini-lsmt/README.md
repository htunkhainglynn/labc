# mini-lsmt

A small C project for learning how an LSM-tree storage engine works.

The current implementation provides:

- a sorted in-memory table
- binary-search key lookup
- automatic flushing to generated SSTable files
- a simple `put`, `get`, `print`, and `exit` command-line interface

## Project layout

```text
mini-lsmt/
├── include/    Public header files
├── src/        C implementation files
├── tests/      Test programs
├── data/       Generated SSTable data
├── build/      Generated binaries
├── Makefile
└── README.md
```

## Requirements

- A C11-compatible compiler such as Clang or GCC
- Make

## Build and run

From this directory:

```sh
make
make run
```

Example commands:

```text
put apple 10
get apple
print
exit
```

Generated binaries and SSTable files are written to `build/` and `data/`. Neither directory is committed to Git.

## Tests

The test suite uses the C standard library's `assert` macro and covers:

- `memtable_test`: insert, lookup, update, ordering, missing keys, values, and key limits
- `sstable_test`: disk writes, reads, newest-value priority, older-table lookup, and missing keys
- `lsm_test`: WAL-first writes, updates, flush ordering, failure atomicity, and sequence recovery
- `wal_test`: file creation, ordered appends, duplicate keys, signed values, and clearing

Tests run in an isolated workspace under `build/`, so they do not overwrite the project's `data/` files.

```sh
make clean
make test
```

Expected output:

```text
Running build/lsm_test
[PASS] All LSM integration tests
Running build/memtable_test
[PASS] All Memtable tests
Running build/sstable_test
[PASS] All SSTable tests
Running build/wal_test
[PASS] All WAL tests
```

## Clean build output

```sh
make clean
```
