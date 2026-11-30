# AI Memory Visualizer

## 1. Introduction

This analysis examines stack memory, heap memory,
pointer aliasing, object lifetime, and memory ownership
in two C programs.

The programs were compiled using the provided Makefile:

    make

Compiler flags:

    -Wall -Wextra -Werror -pedantic -std=gnu89 -g

Both programs were executed normally without Valgrind:

    ./stack_example
    ./aliasing_example

The memory maps below are based on the source code
and actual execution results.

## 2. Stack Example

File: stack_example.c

### 2.1 Program behavior

The program demonstrates recursion, stack frames,
automatic storage duration, and pointer relationships.

The main function calls walk_stack(0, 3).

Each invocation of walk_stack creates its own parameters
and local variable marker.

The function dump_frame creates:

- local_int = 100 + depth
- local_buf[16]
- p_local = &local_int

The pointer p_local refers to a local automatic object,
not to dynamically allocated heap memory.

Only the first two elements of local_buf are initialized.
The remaining elements are not initialized by this code.

### 2.2 Execution sequence

    main()
      walk_stack(0, 3)
        walk_stack(1, 3)
          walk_stack(2, 3)
            walk_stack(3, 3)

The recursive calls enter at depths 0, 1, 2, and 3.
They return in reverse order: 3, 2, 1, and 0.

This demonstrates Last In, First Out (LIFO) behavior.

### 2.3 Memory map: initial function call

When walk_stack(0, 3) calls dump_frame("enter", 0):

    STACK
    +-----------------------------+
    | dump_frame                  |
    | depth = 0                   |
    | label -> "enter"            |
    | local_int = 100             |
    | local_buf = ['A', '\0', ...] |
    | p_local -> local_int        |
    +-----------------------------+
    | walk_stack                  |
    | depth = 0                   |
    | max_depth = 3               |
    | marker = 0                  |
    +-----------------------------+
    | main                        |
    +-----------------------------+

    HEAP
    No explicit heap allocation by this program.

The pointer label refers to a string literal with
static storage duration.

When dump_frame returns, the lifetimes of local_int,
local_buf, p_local, and its parameters end.

The walk_stack frame remains active.

### 2.4 Memory map: maximum recursion depth

At depth 3, while dump_frame("enter", 3) is active:

    STACK
    +-----------------------------+
    | dump_frame                  |
    | depth = 3                   |
    | label -> "enter"            |
    | local_int = 103             |
    | local_buf = ['D', '\0', ...] |
    | p_local -> local_int        |
    +-----------------------------+
    | walk_stack                  |
    | depth = 3                   |
    | max_depth = 3               |
    | marker = 30                 |
    +-----------------------------+
    | walk_stack                  |
    | depth = 2                   |
    | max_depth = 3               |
    | marker = 20                 |
    +-----------------------------+
    | walk_stack                  |
    | depth = 1                   |
    | max_depth = 3               |
    | marker = 10                 |
    +-----------------------------+
    | walk_stack                  |
    | depth = 0                   |
    | max_depth = 3               |
    | marker = 0                  |
    +-----------------------------+
    | main                        |
    +-----------------------------+

    HEAP
    No explicit heap allocation.

Each active walk_stack invocation has its own marker.
These variables are separate objects.

The earlier dump_frame invocations have already returned.
Their local variables are no longer alive.

### 2.5 Actual runtime observations

The following addresses were recorded during the
second execution:

| Depth | local_int address | local_buf address | marker address |
|---|---|---|---|
| 0 | 0x7ffd83de3bf4 | 0x7ffd83de3c00 | 0x7ffd83de3c44 |
| 1 | 0x7ffd83de3bc4 | 0x7ffd83de3bd0 | 0x7ffd83de3c14 |
| 2 | 0x7ffd83de3b94 | 0x7ffd83de3ba0 | 0x7ffd83de3be4 |
| 3 | 0x7ffd83de3b64 | 0x7ffd83de3b70 | 0x7ffd83de3bb4 |

| Depth | local_int | local_buf[0] | marker |
|---|---|---|---|
| 0 | 100 | A | 0 |
| 1 | 101 | B | 10 |
| 2 | 102 | C | 20 |
| 3 | 103 | D | 30 |

The observed addresses decrease as recursion deepens.
This is consistent with downward stack growth on the
tested system.

The address difference between consecutive marker
variables is 0x30, or 48 bytes, in this execution.

These addresses and offsets are implementation-specific
and are not guaranteed by the C language.

The printed value of p_local equals &local_int because
p_local stores the address of local_int.

The address of the pointer variable itself is not printed.

### 2.6 Function exit and lifetime

After reaching depth 3, the recursion unwinds.

Each call executes dump_frame("exit", depth).

Although the entry and exit calls display identical
local_int addresses at the same depth, they are separate
invocations with separate object lifetimes.

The same stack storage can be reused after a function
returns.

The marker variable remains alive throughout its
corresponding walk_stack invocation.

When walk_stack returns, the lifetime of its marker
and parameters ends.

No free operation is required for automatic variables.

## 3. Aliasing Example

File: aliasing_example.c

### 3.1 Initial memory state

Lines 24-26 initialize three local variables:

    int *a = NULL;
    int *b = NULL;
    int n = 5;

    STACK
    +------------------+
    | main             |
    | a = NULL         |
    | b = NULL         |
    | n = 5            |
    +------------------+

    HEAP
    No program-owned allocation yet.

The pointers exist as local variables but do not
refer to allocated objects.

### 3.2 Heap allocation

At line 30, main calls make_numbers(n).

At line 12, malloc reserves space for five integers.

The requested allocation size is 5 * sizeof(int),
which is 20 bytes when sizeof(int) equals 4.

The loop at lines 16-17 initializes the elements:

    [0, 11, 22, 33, 44]

Memory state after initialization:

    STACK                        HEAP
    +------------------+         +------------------+
    | make_numbers     |         | Allocation H1    |
    | n = 5            |         | arr[0] = 0       |
    | i = 5            |         | arr[1] = 11      |
    | arr = H1 --------+-------->| arr[2] = 22      |
    +------------------+         | arr[3] = 33      |
    | main             |         | arr[4] = 44      |
    | a = NULL         |         +------------------+
    | b = NULL         |
    | n = 5            |
    +------------------+

H1 is a symbolic name for the base address of the
allocated block.

The pointer arr stores the base address of H1.

### 3.3 Function return and ownership

At line 19:

    return arr;

The lifetime of the local pointer arr ends when
make_numbers returns.

However, the dynamically allocated block remains alive.

At line 30, main receives the returned address in a.

    STACK                 HEAP
    +---------------+     +---------------------+
    | main          |     | H1                  |
    | a = H1 -------+---->| 0, 11, 22, 33, 44   |
    | b = NULL      |     +---------------------+
    | n = 5         |
    +---------------+

The caller is responsible for releasing the allocation.

Memory ownership is a programming responsibility;
C does not automatically track pointer ownership.

### 3.4 Pointer aliasing

At line 34:

    b = a;

This assignment copies the pointer value, not the
allocated array.

    STACK                 HEAP
    +---------------+     +---------------------+
    | main          |     | H1                  |
    | a = H1 -------+---->| 0, 11, 22, 33, 44   |
    | b = H1 -------+---->| Same allocation     |
    | n = 5         |     +---------------------+
    +---------------+

Both pointers refer to the same allocated block.
There is only one heap allocation.

At line 36, both a[2] and b[2] evaluate to 22.

Observed addresses:

First execution:

    a = 0x55dfe45a46b0
    b = 0x55dfe45a46b0

Second execution:

    a = 0x558bbe7a06b0
    b = 0x558bbe7a06b0

The equal addresses confirm the aliasing relationship
in both executions.

### 3.5 Deallocation

At line 38:

    free(a);

This releases the allocated block H1.

    STACK                 FORMER HEAP ALLOCATION
    +---------------+     +---------------------+
    | main          |     | H1: freed           |
    | a: dangling --+--X  | Lifetime ended      |
    | b: dangling --+--X  | No valid access     |
    | n = 5         |     +---------------------+
    +---------------+

The lifetime of the allocated object ends immediately.

The local pointer variables themselves remain alive,
but their former pointer values cannot be safely used.

free does not automatically set a or b to NULL.

The existence of an alias does not extend the lifetime
of dynamically allocated memory.

### 3.6 Invalid memory accesses

Line 40 evaluates and prints the dangling pointer b.
This is not a dereference, but the pointer value is
indeterminate after the allocation lifetime ends.

Line 42:

    printf("  reading b[2]=%d\n", b[2]);

This attempts to read an integer from the freed block.

It is an invalid read and a use-after-free error.

Line 44:

    b[3] = 1234;

This attempts to write an integer into the freed block.

It is an invalid write and a use-after-free error.

Line 45 reads b[3] again from the freed allocation.

These operations have undefined behavior.

### 3.7 Actual execution results

| Observation | First run | Second run |
|---|---|---|
| a[2] before free | 22 | 22 |
| b[2] before free | 22 | 22 |
| b[2] after free | 624397951 | -552377602 |
| b[3] after invalid write | 1234 | 1234 |

The original value of b[2] was 22.

After free(a), the two executions produced different
values when reading b[2].

The memory allocator may reuse or modify freed storage.
However, the exact cause of the observed values cannot
be established from this output alone.

The program printed 1234 after the invalid write in
both executions.

This does not mean that the write was valid.

Neither observed execution showed a segmentation fault.
Undefined behavior does not necessarily cause a crash.

### 3.8 Memory ownership and safe behavior

The allocation must be released exactly once.

A second free through b would attempt to release
the same allocation again.

A possible safe approach is to finish all accesses
before releasing the allocation:

    free(a);
    a = NULL;
    b = NULL;

Setting a to NULL alone would not reset b.

All aliases must be managed so that no pointer is used
after the allocation lifetime ends.

## 4. AI Usage and Critical Review

### 4.1 AI tool

ChatGPT was used as an analysis assistant to generate
memory maps and explain recursion, pointer aliasing,
heap allocation, and object lifetimes.

The explanations were compared with the original
source code and actual terminal output.

### 4.2 Incomplete AI explanation: stack lifetime

An initial AI explanation showed the recursive
walk_stack frames and stated that each dump_frame
invocation creates its own local variables.

However, it did not explicitly distinguish the
lifetimes of walk_stack and dump_frame during
the complete recursive sequence.

This omission could suggest that all dump_frame
local variables remain alive until recursion ends.

### 4.3 Correction

Line 22 calls dump_frame before the recursive call
at line 26.

Therefore, dump_frame returns before the next
walk_stack invocation begins.

Its local variables are no longer alive when the
recursive call starts.

Line 28 creates another dump_frame invocation
during recursion unwinding.

The repeated addresses in the terminal output
represent reused stack storage, not continuous
object lifetimes.

The corrected memory maps distinguish active
walk_stack frames from temporary dump_frame frames.

### 4.4 Critical review of aliasing

The actual output confirms that a and b share the
same address before deallocation.

After free(a), the program still printed an address
for b and performed an invalid write.

A printed address or apparently successful access
does not establish that an object is still alive.

The differing post-free values from the two runs
demonstrate why observed behavior cannot be treated
as a guarantee of valid memory access.

The corrected interpretation is based on object
lifetime, not simply on whether the program crashes.

## 5. Conclusion

Stack objects and dynamically allocated objects
have different lifetime rules.

Automatic local variables cease to exist when
their corresponding execution blocks end.

Heap allocations remain alive until explicitly
deallocated.

Pointer assignment can create multiple aliases
to one allocation without creating a copy.

Freeing an allocation invalidates access through
every alias to that allocation.

Correct memory analysis requires tracking object
lifetime, pointer relationships, and ownership,
rather than relying only on program output.

## 6. References

- Valgrind User Manual:
  https://valgrind.org/docs/manual/manual.html

- SEI CERT C Coding Standard, MEM30-C:
  https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/memory-management-mem/mem30-c/

