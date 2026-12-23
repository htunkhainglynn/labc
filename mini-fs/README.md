# Mini FS

A minimal filesystem simulator written in C to understand how file operations work beneath the C standard library and operating system.

## Learning Goals

- Directory entries, inodes, and data blocks
- File descriptors and file offsets
- C library buffering and OS page cache
- File synchronization and durability
- Crash recovery

## Build and Run

```bash
make
make run
make test
make clean
```

## Scope

An educational project using fixed-size arrays and simulated storage without actual disk I/O, dynamic memory allocation, or concurrency.

Built to understand the underlying filesystem mechanisms behind an LSM-tree storage engine.