# T594 S165 - First executor and software control flow

[Receipts](t594-s165-executor.json) compare 061cf3e64 and 2d3df72df.
The sixteen published programs still use software. WHP is opt-in via
REPOSITORY_BUILD_WHP on Windows x64. Base owns the common plan and
opaque lifetime. Only WHP includes native platform declarations.
The existing execution provider remains a reset and time listener.

## Control flow review

GCC 16.1.0, x64, C11, O3, NDEBUG, runtime trace disabled. Compile each
revision of machine.c against the unchanged include tree with
`-fdump-tree-cfg`. For each local definition count edges from successor
lists plus the implicit entry edge. Count distinct blocks including entry
and exit. Use E - N + 2 per connected function. Exclude the header
inline external_cycle_invalidate. The JSON retains both function maps.

| Measurement | Before | After |
| --- | ---: | ---: |
| Machine file lines | 1415 | 1309 |
| Local function count | 57 | 58 |
| Sum of local cyclomatic complexities | 384 | 382 |
| execute_budget complexity | 116 | 112 |
| execute_budget lines through closing brace | 460 | 349 |
| execute_budget returns | 48 | 43 |
| Machine file STOP_FAULT assignments | 18 | 1 |

Separate source counts strip comments and strings and count if, while,
for, case, logical AND, logical OR and conditional operators. The file
drops from 362 to 358 such sites. The reduction in duplicated code
exceeds the reduction in decision count. No throughput inference.

* Public run owns result validation and partial fault publication. The
  mutable-operation predicate already checks the machine pointer.
* Fault reporting retains the original detail. Normal completion owns
  pause, PC, reason, trace and completion hooks. A stop consumes a cold
  reset once. An incomplete retirement must still yield without firing
  a completion hook or charging event time twice.
* A board hold and a pending retirement blocked by READY use one
  external wait path. Refresh remains earlier and may advance multiple
  ticks. Keep asynchronous stop, debug, reset and fault priority.
* Base validates sorted disjoint GPA ranges, page alignment, overflow
  and backing lifetime at the boundary. WHP recreates the VP on reset,
  retains backing on failed teardown and refuses replay after failed I/O.
  The hardware test exercises real mode, x87 result 2, protected mode,
  the 12345634h partial register result and cancellation during a gated
  port callback. String I/O and unhandled exits remain explicit failures.

## Private default AT experiment

An isolated build linked the current board construction and overlay
floppy to an experimental copy of the executor. No software instruction
loop ran. It borrowed internal Machine state, aligned the existing RAM
allocation and paired its release, mapped low RAM and the read-only
firmware and used the native instruction emulator for video access.
Those private dependencies and timing guesses must stay out of production.

1. First real ROM port exit wrote 03h to 03C2h after the 1024-byte IVT
   matched, including INT 10h at F000:4000. A separate test ROM run
   reached RTC selection after 160 transfers and one repeated font copy
   exit with 4096 reads and 4096 writes. All 8192 font bytes matched.
2. Advancing devices exposed a rejected 03CFh transfer at port operation
   17. Draining refresh only before ports moved the failure to IRQ
   acknowledgement. Accounting for the remaining refresh interval after
   time advancement allowed both operations to use the same bus.
3. The guest reached HIMEM and exited on 100008h. Extending data
   callbacks alone still failed. Remapping the first 640 KiB above 1 MiB
   from the board address-clear mask let this workload progress. Without
   bounded kicks the probe timed out after 30 seconds. Adding a 10 ms
   cancellation source allowed DOS to reach its prompt. This does not
   establish which loop occupied the entire timed-out interval.
4. Repeat with the release default ROM
   `e82032d437ef1c43de771baeb0943bf3163ce4bd63fab53ab2bec74397f1e741`
   and DOS 5 floppy
   `fadeb3a27c6a0e1cf582dde0b9aecb7e5d30678f2f967f2f4562f167cc0cb1d5`.
   The overlay left the source hash unchanged. The board snapshot
   contained `A:\>` at 80 by 25 with a 16-row matching font and cursor
   lines 14 and 15. The observer deliberately stopped on the prompt
   with LIMIT_EXCEEDED and the probe returned zero. Observed 47123 port
   transfers, 384 memory exits and 847 vector injections in that run.

The private probe used 16 ticks per ordinary exit, 1024 per halted
advance and 65536 extra on a timer kick. These are diagnostic values.
They cannot demonstrate clock accuracy, responsiveness or performance.
The final IVT had changed under DOS as expected. No ROM or disk changes,
hardware App delivery, graphical desktop or six-PC comparison.

## Next extraction

Move route and time ownership once. Software retains its instruction
and retirement machinery. Resolve an occupied bus before admitting
either a port or an interrupt. Publish mapping changes before re-entry.
Use one deadline owner for HLT and CPU-only loops. Treat cancellation
as a wakeup, with the cause read from the owner. Validate shared RAM
with DMA and A20 aliases, complete invalidation and device boundaries.
Test failures before and after accepted I/O separately. The experimental
alias covers only part of the address space. Require explicit hardware
capability and unsupported exits before any product release.

## Coupling and duplication inventory for extraction

Of 15 Machine C files, eight call a CPU or FPU function directly
(machine, scheduler, CPU bus, debug, entry plan, memory interface,
retirement observation, trace). A direct call scan found none in
clock, firmware, memory, port, port interface, ROM mapping and transaction.
This is a starting order for dependency work, not proof those files
can move unchanged. Machine alone has 51 CPU and seven FPU call sites.
The six scheduler calls cover FPU deadlines, CPU wait polling, bus
advance, prefetch reservation, FPU advance and CPU wait progression.
Leave software-specific progression on the software side.

The NXVM execution provider resets devices and leaves advance_time null.
Keep its role distinct from executor selection. During software IN the
operand write and SMM recording occur between port transfer and completion.
Preserve that commit boundary when separating device routes. A WHP port
write followed by a failed register update must never replay the write.
The temporary probe completes the board transaction before updating
native registers, so it cannot qualify this ordering.

Seven remaining direct null checks duplicate the mutable-operation
predicate in machine.c (3), machine_scheduler.c (2) and memory_interface.c
(2). Remove them with the corresponding extraction, preserving argument
validation and firmware exclusion. Keep the ABI and executable baselines
fixed for this qualification.
