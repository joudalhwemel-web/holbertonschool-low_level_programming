# Valgrind & AI Memory Tracer

## 1. Execution Environment

Tool: Valgrind Memcheck 3.18.1.

The programs were compiled using the provided Makefile
with debugging information and strict compiler flags.

Commands used:

    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./heap_example

    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./aliasing_example

## 2. Heap Example

### Observed Valgrind Results

- Total allocations: 5
- Total frees: 4
- Total allocated memory: 4138 bytes
- Memory in use at exit: 6 bytes in 1 block
- Definitely lost: 6 bytes
- Indirectly lost: 0 bytes
- Possibly lost: 0 bytes
- Still reachable: 0 bytes
- Error summary: 1 error from 1 context

### Error Classification

Memory leak caused by lost ownership of a dynamically
allocated character array.

### Allocation Trace

- malloc()
- person_new(): heap_example.c:21
- main(): heap_example.c:51

### Memory Map Before Deallocation

Stack:

    alice -> 0x4a8d080
    bob   -> 0x4a8d120

Heap:

    Alice structure at 0x4a8d080
        age = 30
        name -> 0x4a8d0d0

    Alice name at 0x4a8d0d0
        "Alice" = 6 bytes including null terminator

    Bob structure at 0x4a8d120
        age = 41
        name -> 0x4a8d170

    Bob name at 0x4a8d170
        "Bob" = 4 bytes including null terminator

### Root Cause

The person_new function creates two separate heap
allocations for each Person: a structure and a name.

Bob's name and structure are both released correctly.

However, person_free_partial(alice) releases only
the Alice structure without releasing alice->name.

Once the structure is freed, the program loses its
only valid reference to the separately allocated
name.

The character array remains allocated but becomes
unreachable. Valgrind classifies this allocation as
definitely lost.

The six leaked bytes represent five characters
in "Alice" and one null terminator.

### Correct Deallocation

The nested allocation should be released before
the structure containing its pointer:

    free(alice->name);
    free(alice);
    alice = NULL;

This correction is proposed for explanation only.
The original program was not modified.

## 3. Aliasing Example

### Observed Valgrind Results

- Total allocations: 2
- Total frees: 2
- Total allocated memory: 4116 bytes
- Memory in use at exit: 0 bytes
- Memory leaks: none
- Error summary: 3 errors from 3 contexts

### Initial Memory Map

The make_numbers function allocates five integers.
Each integer occupies four bytes on this system.

Heap allocation size: 20 bytes.

    Stack:
        a ----+
              |
        b ----+----> Heap block at 0x4a8d080

    Heap:
        Index:  0   1   2   3   4
        Value:  0  11  22  33  44

The assignment b = a copies the pointer value,
not the allocated array.

Both pointers refer to the same heap object.

### Allocation and Deallocation Trace

Allocation:
- malloc()
- make_numbers(): aliasing_example.c:12
- main(): aliasing_example.c:30

Deallocation:
- free()
- main(): aliasing_example.c:38

After free(a), the lifetime of the entire 20-byte
heap allocation ends.

Both a and b lose their valid target.
Their pointer variables still exist in main,
but neither may be dereferenced.

### Error 1: Invalid Read

Location: aliasing_example.c:42

Expression:

    b[2]

Valgrind diagnostic:

    Invalid read of size 4
    Address 0x4a8d088 is 8 bytes inside
    a block of size 20 free'd.

The original allocation began at 0x4a8d080.

Index 2 corresponds to an offset of 8 bytes
because sizeof(int) is 4 on this system.

The read accesses an integer whose allocation
has already been released.

Classification: heap use-after-free.

### Error 2: Invalid Write

Location: aliasing_example.c:44

Expression:

    b[3] = 1234;

Valgrind diagnostic:

    Invalid write of size 4
    Address 0x4a8d08c is 12 bytes inside
    a block of size 20 free'd.

Index 3 corresponds to an offset of 12 bytes
from the original allocation.

Although the offset was within the original
array bounds, the allocation is no longer alive.

The write therefore violates the object's
lifetime and may corrupt reused heap memory.

Classification: heap use-after-free.

### Error 3: Invalid Read

Location: aliasing_example.c:45

Expression:

    printf("  wrote b[3]=%d\n", b[3]);

Valgrind diagnostic:

    Invalid read of size 4
    Address 0x4a8d08c is 12 bytes inside
    a block of size 20 free'd.

The program reads b[3] again to print its value.

The previous invalid write did not restore
the lifetime of the allocation.

Classification: heap use-after-free.

### Comparison With Normal Execution

During normal execution in Task 0:

    reading b[2]=309271245
    wrote b[3]=1234

During execution under Valgrind:

    reading b[2]=22
    wrote b[3]=1234

The difference demonstrates that undefined
behavior does not guarantee consistent results.

Obtaining the expected integer value under
Valgrind does not make the access valid.

### Uninitialized Memory

No uninitialized-memory errors were reported
in either captured Valgrind execution.

The reported problems concern memory leaks
and accesses after deallocation.

## 4. Critical Review of AI Explanations

AI tool: ChatGPT.

### Initial AI Explanation

The following deliberately simplified hypothesis
was considered for critical evaluation:

"Because all heap blocks were freed in the
aliasing example, the program has no memory
management errors."

### Correction

This explanation is incorrect because memory
leaks and invalid memory accesses are different
categories of memory errors.

The heap summary confirms that no allocations
remain at program exit. However, Memcheck
reports three invalid accesses to the freed
20-byte allocation.

A program can have zero memory leaks while
still exhibiting serious use-after-free errors.

### Additional AI Hypothesis

"Freeing a makes a invalid, while b remains
usable because it is a separate pointer."

### Correction

The variables a and b are separate pointer
objects, but they reference one heap allocation.

The free operation releases the allocation,
not just one pointer variable.

Consequently, every alias loses its valid
target when the allocation's lifetime ends.

### Verification Against Task 0

The memory maps explain all three invalid
accesses reported by Valgrind.

The equal pointer addresses confirm aliasing.

The allocation trace identifies the original
20-byte heap block.

The deallocation trace confirms that its
lifetime ended at line 38.

The accesses at lines 42, 44 and 45 occur
after that deallocation.

The heap example also confirms the six-byte
lost allocation predicted by the memory maps.

## 5. Conclusion

Valgrind diagnostics correspond to specific
violations of memory ownership and lifetime.

The heap example demonstrates a definitely
lost allocation caused by incomplete cleanup.

The aliasing example demonstrates two invalid
reads and one invalid write after deallocation.

Successful execution and correct-looking
output do not establish memory safety.

AI explanations must be checked against
source code, memory maps and actual runtime
diagnostics.

The original source programs were not modified.

## References

- Valgrind User Manual:
  https://valgrind.org/docs/manual/manual.html

- CERT C Coding Standard, MEM30-C:
  https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/memory-management-mem/mem30-c/
