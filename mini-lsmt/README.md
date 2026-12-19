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

```sh
make test
```

## Clean build output

```sh
make clean
```
