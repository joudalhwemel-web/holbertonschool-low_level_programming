# AI Memory Visualizer

## 1. Stack Example

The program was compiled using the provided Makefile
and executed normally without Valgrind.

The main function calls walk_stack(0, 3).
Each recursive call creates a separate stack frame.

| Depth | marker | local_int | local_buf[0] |
|-------|--------|-----------|--------------|
| 0 | 0 | 100 | A |
| 1 | 10 | 101 | B |
| 2 | 20 | 102 | C |
| 3 | 30 | 103 | D |

Stack memory map at maximum recursion depth:

main()
  walk_stack(0): marker = 0
    walk_stack(1): marker = 10
      walk_stack(2): marker = 20
        walk_stack(3): marker = 30
          dump_frame(): local_int = 103
                        local_buf = "D"
                        p_local -> local_int

The pointer p_local aliases local_int.
Both refer to the same integer object.

At depth 3, the observed address of local_int
and the value of p_local were 0x7ffcff5700d4.

Each marker remains alive until its corresponding
walk_stack invocation returns.

The local variables inside dump_frame cease to
exist when dump_frame returns. The exit call
creates new local objects, even when their
addresses match those observed during entry.

The recursion unwinds in reverse order: 3, 2, 1, 0.

## 2. Heap Example

The program allocates two Person structures
and two separate character arrays on the heap.

Observed memory map:

Stack:
  alice -> 0x564dea3986b0
  bob   -> 0x564dea3986f0

Heap:
  Alice structure:
    name -> 0x564dea3986d0
    age = 30

  Alice name allocation:
    "Alice" (6 bytes including null terminator)

  Bob structure:
    name -> 0x564dea398710
    age = 41

  Bob name allocation:
    "Bob" (4 bytes including null terminator)

The local pointer p in person_new has automatic
storage duration. The heap allocations remain
alive after person_new returns.

free(bob->name) releases Bob's character array.
free(bob) releases Bob's structure.

person_free_partial(alice) releases only Alice's
structure, not the separately allocated name.

Therefore, Alice's name allocation becomes
unreachable, causing a deliberate 6-byte leak.

The correct deallocation order is:

    free(alice->name);
    free(alice);

## 3. Aliasing Example

The make_numbers function allocates space for
five integers on the heap.

Initial heap contents:

    Index:  0   1   2   3   4
    Value:  0  11  22  33  44

After b = a:

Stack:
    a ----+
          +----> Heap array
    b ----+

Both pointers refer to the same allocation,
not two independent arrays.

Observed address:
    a = 0x55c3946336b0
    b = 0x55c3946336b0

Before deallocation:
    a[2] = 22
    b[2] = 22

After free(a), the lifetime of the heap
allocation ends. Both pointers become dangling.

The pointer variables themselves remain alive
until main returns.

The expression b[2] attempts to read an integer
from the freed allocation.

The expression b[3] = 1234 attempts to write
an integer into the freed allocation.

Both operations constitute undefined behavior.

The normal execution produced:

    reading b[2]=309271245
    wrote b[3]=1234

These results do not establish that the memory
is valid. Undefined behavior may produce
different results or cause a crash.

## 4. Critical Review of AI Explanations

AI tool used: ChatGPT.

An incomplete explanation would suggest that
local variables displayed during recursive
entry remain alive until recursive exit.

Correction:
The local variables belong to dump_frame,
not walk_stack. Their lifetimes end when
dump_frame returns. Repeated addresses indicate
storage reuse, not continuous object lifetime.

Another misleading explanation would suggest
that free(a) invalidates only pointer a.

Correction:
free(a) ends the lifetime of the shared heap
allocation. Every alias, including b, loses
its valid target. Reading or writing through
b after deallocation is undefined behavior.

The observed program output supports the
aliasing analysis but cannot establish
the validity of access to freed memory.

## 5. Conclusion

Stack variables have automatic storage duration,
while dynamically allocated objects remain alive
until explicitly deallocated.

Pointer assignment does not duplicate a heap
allocation. All aliases must respect the lifetime
of the object they reference.

Correct memory management requires tracking
allocation, ownership, aliasing and deallocation.

## References

- https://valgrind.org/docs/manual/manual.html
- https://cmu-sei.github.io/secure-coding-standards/sei-cert-c-coding-standard/rules/memory-management-mem/mem30-c/
