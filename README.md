# malloc-impl

A from-scratch implementation of `malloc`, `free`, `calloc`, and `realloc` in C.

## How it works

Manages the heap via `sbrk()` syscall. Each allocation is preceded by a
16-byte aligned header storing the block size, free status, and a pointer
to the next block — forming an intrusive linked list of all allocated regions.

On `free()`, if the block is the last in the heap it is returned to the OS
via negative `sbrk()`. Otherwise it is marked free and reused by future
allocations (first-fit strategy).

Thread safety is handled with a single global `pthread_mutex_t`.

## Usage

    gcc -o malloc.so -fPIC -shared malloc.c
    LD_PRELOAD=./malloc.so ./your_program

## Limitations

- `sbrk()` is not thread-safe at the OS level — concurrent external `sbrk()`
  calls can corrupt the heap
- First-fit free list without coalescing — fragmentation grows over time
- No production use — educational purposes only