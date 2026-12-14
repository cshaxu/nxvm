# M5 T594 S169 P35 through P39 - VP control and physical map ownership

Baseline da882a9a9. The [receipt](t594-s169-controller.json) pins source,
test and experiment hashes, publication commands and artifact identities.
This batch publishes software only. S169 and all six hardware Apps remain open.

## Production

The plan borrows one frozen Base memory map. Base checks raw ROM before
address masking, skips the gap to high ROM, and merges only adjacent
physical pages with continuous backing, identical write rights and
the same parity owner. No second range-list API remains. A revision
comparison replaces per-entry topology reconstruction. On change WHP
withdraws the prior loans and maps the current runs. It records successful
operations even on partial failure. Dirty parity queries cover only their
own runs. The owner must keep backing live and must invalidate changed
decode between entries. Scanning installed pages on a changed map still
costs time. Dynamic bank switching needs explicit board qualification.

One entry refreshes routes, arbitrates pending delivery, runs the VP,
drains timer work and synchronizes dirty ranges before dispatch. NMI
precedes maskable injection when deliverable. The timer requests a host
exit using the same cancellation operation. Disarm and drain prevent a
late callback from touching a recreated processor. Neither the host
interval nor cancellation latency measures guest time. Scheduling delay
and native cancellation failure preclude a hard deadline guarantee.

- [SetThreadpoolTimer](https://learn.microsoft.com/en-us/windows/win32/api/threadpoolapiset/nf-threadpoolapiset-setthreadpooltimer)
- [WaitForThreadpoolTimerCallbacks](https://learn.microsoft.com/en-us/windows/win32/api/threadpoolapiset/nf-threadpoolapiset-waitforthreadpooltimercallbacks)

## Validation and complexity

The isolated x64 native case exercises actual VP reset at the high
vector with A20 masked, native far jump, remapping, IRQ, NMI delivery,
reset of pending state, halt and a compute loop interrupted by a 20 ms
host request. It links no software CPU or FPU. Base passed 9 and Soft 8
standalone tests per width. Both PGO profiles were trained, sixteen
software executables matched deployment hashes and PE widths, and
non-executable asset hashes stayed unchanged. Aggregate counts were
726 x64 units, 49 x64 integrations and 725 x86 units without skips.
No x86 performance or integration runs.

GCC 16.1 optimized CFG sample across Base memory, routes, ROM, plan
and WHP executor, same named-function filter on both sides. Functions
91 to 98, summed cyclomatic complexity 625 to 655, decisions above
baseline 534 to 557, return sites 261 to 278. Executor run fell from
13 to 11 and setup from 10 to 8. Interrupt delivery grew from 10 to
14, page selection from 17 to 20. This is a local simplification with
an aggregate increase for new behavior. No measured speedup is claimed.

## Machine investigation outside production

The scratch link joined a provisional controller to the actual default
board, firmware, Machine driver and DOS prompt check. It omitted software
execution and used experimental timing, unsupported debug and temporary
route assumptions. It does not qualify an App or a performance result.

- Pilot 39 reproduced a stack write exit at FFFE. A global video write
  observer denied direct writes even outside the video aperture. Narrowing
  the observed range in scratch reached the DOS extended-memory check.
  Require an explicit owner-provided range before changing production.
- Pilot 45 failed on the string comparison at 0255:01E2 reading 100003.
  A temporary read-only FF mapping allowed that read but failed on the
  store at 9047:0A66 to 100000. Pilot 49 traced instruction fetch and
  internal emulation failure before device write dispatch. Changing the
  exit address alone or the segment selector alone did not solve it.
- Pilot 58 used separate data segment windows only in the instruction
  emulator's temporary register copy and reversed the page translation
  before dispatch. The two comparison reads reached 2704 and 100003.
  The word store and subsequent comparison reached 100000. No FF page or
  replacement guest instruction was required. The prompt check passed.
  This isolates the observed failure to handling high real-mode operand
  addresses on this host. It establishes no universal SDK limitation.
  Probe 60 compared stock and candidate with a nonzero code segment,
  equal operand offsets in DS and ES, two string comparisons, an ES
  store and a split word read at 100FFF. Stock returned unsupported.
  The candidate delivered 70010 and 100000 separately, completed the
  store, read 100FFF and 101000 in order, and reported ES FFFF before
  masked halt. A second test against mapped read-only ROM (probe 61)
  exposed an instruction refetch from the wrong page when the temporary
  addressing excluded instruction translations. Including CS in the
  inverse translation (probe 62) restored fetch at 4011A and the single
  word write at 100000. A final halt alone cannot establish correctness.
  This is experiment evidence, pending retained regression.
  [Native emulation result contract](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-instruction-emulator/funcs/whvemulatortryemulation).

Outstanding work includes actual Machine binding, DMA, scheduler and
stop boundaries, board wiring, desktop operation and paired standard
speed measurements. Scratch logs include transient host details. Retain
hashes only.

## Source delta

- Shared production, 11 paths, +246 / -113, net +133.
- Shared tests, 4 paths, +87 / -36, net +51.
