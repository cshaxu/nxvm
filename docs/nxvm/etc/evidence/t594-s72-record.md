# T594 S72 - Recording bytes from the active prefetch

[Exact candidate, probes and observations](t594-s72-record.json).
[Work distribution](t594-s71-dispatch.md). A1 decode and A4 memory review
at 12e4172a4. Scratch builds only. The S71 equal-byte count is an upper
bound for this candidate, not a count of eliminated writes.

## Invariant

ExecFetchBoundary initializes the instruction start and clears the
record. ExecPrefetch copies the suffix of a valid queue beginning at
that start. Execution and lexical preview both establish this invariant.
The queue is not advanced by the decoder. Its 8088 reservation moves
or extends bytes at the bus boundary. Invalidation disables the hit.

_s_read_cs keeps its profile-specific offset, wrap and length checks
before accessing the queue. On a hit, copy into the caller as before.
Skip the second copy only when the recorded and queue offsets identify
the same byte and the record still ends at the original queue end.
The arithmetic uses the existing unsigned displacement convention.
No opcodes or memory values are compared to decide this.

A read straddling the end can fetch the entire operand from changed
memory and update the overlapping recorded byte. A later one-byte hit
must put the queue byte back. If a crossing read updates the record,
its length grows beyond the suffix. The end equality then fails and
normal recording runs. A fault or unrecordable overlength read does
not write the record. The old path also remains on a miss. Scope is
decoder code reads with stable CS during instruction decoding. No new
cache, second provider, branch prediction hint or REP shortcut.

## Tests

Run match.py and test.py from the task scratch directory with the repo
as current directory. Run receipt.py after both exit. The fixture
includes the existing bus and both versions of the real static helper
in one test translation unit. Restore the same fixture before each
call and compare returned data and the entire fixture, including fault,
access, prefetch and instruction state. The counter is in the test only.

Both x64 and x86 matched 115,872 calls per width, including 34,516
with exception state and 20,819 early returns. Profiles cover 8086,
8088, 80186, 80286, 80386, 80486SX, AM386SXLV and V30. Exercise
queue positions and lengths, 1/2/4-byte reads, offset and linear
wrap, preview, invalidation, transfer failure and crossing re-read.
The length-only mutant diverged 11,730 times per width. The crossing
case fixes the second offset and size, so these are repeated calls,
not 11,730 independent patterns or observed firmware faults.


## Comparison

Variant A checks the start displacement and end separately (+6/-0).
Variant B uses the equivalent remaining length on a hit with stable
CS (+5/-0). Queue bytes from the current read through the end must
equal the remaining record length. Adding the small remaining queue
count to the instruction offset is bounded by the prior length check
on protected architectures and the masked 16-bit displacement elsewhere.
A wrapped linear address that misses still takes the existing path.

Use the same directory and retain the original receipt. Run end.py
after receipt.py, endtest.py against the generated source, then
endreceipt.py. The second link reuses all objects except the instruction
unit. Compare identical baseline executables within each width. Each
run includes all nine S52 FAT12 cases, with no profile feedback in
the CPU and memory objects. Variant A order ABBA (baseline first),
variant B reversed (candidate first). Both variants agree exactly on
all nine output rows across runs and widths including stop assertions,
1,549,105 instructions, per-case ticks and result 15,552. Boundary tests
also agree for both variants.

Variant B reduced x64 CPU time but increased x86 CPU time in both
orders. Run recheck.py for the reversed x86 group. Inspect the linked
x86 _s_read_cs at 411c60. The baseline reserved 0x24 stack bytes and
B reserved 0x28. B loaded prefetch_count again at 411e9d after the
copy through the destination pointer. Variant C computes the same
predicate before the copy. This is valid because decoder destinations
do not alias queue counts or record metadata. C retains the 0x28 stack
frame but needs only the load at 411d72. This is an observed codegen
difference, not proof of the entire cause of the timing difference.
Run before.py, beforetest.py and final.py for C. C uses the same order
as the first B group and matches the same diagnostic and workload rows.

D adds a one-byte direct load on top of C (+9/-2). Run byte.py,
beforetest.py on its generated source and bytefinal.py. Linked x86
does use a direct byte load at 411d9a but the stack reservation grows
to 0x2c. Its two x86 pairs disagree in direction. D matched the prior
boundary results and the same nine guest outputs. For each variant
the archived patch applied to the original file reproduces its SHA-256.

| Group | x64 CPU seconds, base to change | x86 CPU seconds, base to change |
| --- | --- | --- |
| A | 6.000 to 6.297 | 7.914 to 7.789 |
| B | 5.906 to 5.539 | 7.086 to 7.695 |
| B reversed | not repeated | 7.219 to 7.906 |
| C | 5.836 to 5.422 | 7.109 to 7.750 |
| D | 8.883 to 8.773 | 8.766 to 9.195 |

Each cell compares the mean of two processes per variant within a
group. Identical baseline binaries varied across groups. Scheduling,
code layout and host load remain confounders. Changes in the x86
stack frame do not establish the cause of the whole-loop slowdown.

## S75 receiver

Select A (top-level patch in the receipt) for the integrated trial.
It makes both record assumptions explicit and eliminates redundant
copies without B/C's consistent x86 penalty or D's extra width branch.
A had mixed pair directions on both widths. Its x64 mean was 4.95%
slower and x86 1.58% faster. No general throughput gain established.
Use a matched combined build with and without A before release to
resolve the x64 risk. Retire B, C and D. Do not add target-specific
branches. S73 addresses range invalidation and S74 repeated dispatch.
No tracked production change, real boot, desktop or release qualification
in this experiment.
