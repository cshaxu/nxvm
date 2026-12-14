# Shared component review for runos and the NXVM family

## Decision

Reuse the existing chip implementations, Base maps, clock arithmetic, WHP
executor and Emulator presentation. The first impediment to whole-board
reuse is the software Machine binding. The cheapest independent improvement
is to decouple media and frame conversion from the full Board link. Neither
requires a second implementation of the chips or an App-local WHP backend.

This is a review of runos 850bbd3ea (NXVM 34de67692) against committed
NXVM 94b95ed95. It does not change Shared ownership or admit implementation.
The [shared proposal](../proposals/shared-reuse.md) orders the follow-up.
The [design](../design/ARCHITECTURE.md) owns runos policy.

## Build evidence

Windows x64 GCC Release, Ninja, WHP and runos checks enabled, NXVM, MyNES
and MyRaidenII product builds disabled. Shared packages remain configured.
Build the four targets below and inspect their static archives with GNU
`nm -u`. Deduplicate undefined names within each archive and intersect them
with external text symbols from `nm -g --defined-only` on the Base and
software Machine archives. Use exact case. The columns count distinct names.

| Target | Undefined names | Defined by x86-core-base | Defined by x86-core-machine |
| --- | ---: | ---: | ---: |
| x86-nxvm-machine-media | 13 | 0 | 0 |
| x86-nxvm-machine-conversion | 4 | 0 | 0 |
| x86-nxvm-board-base | 262 | 5 | 26 |
| x86-nxvm-machine | 157 | 0 | 30 |

These are archive member references, including internal cross-object calls.
Counts depend on build flags and do not measure runtime cost or final linked
objects. Media referenced CRT and Storage only. Conversion referenced CRT
only. Their source still consumes Board declarations. Confirm with clean
standalone, Debug and observable builds before removing any build edge.

The [Board targets](../../../src/x86-nxvm/CMakeLists.txt) link both leaf
libraries publicly to board-base. board-base links x86-core-machine, which
[selects software CPU and FPU](../../../src/x86-core-soft/CMakeLists.txt).
The observable variant follows the same pattern. Even standalone chip
configuration currently adds the software package if the Machine target
is missing. Separate configuration, target build and executable linkage in
all acceptance reports. A static archive build alone proves no final closure.

To repeat, set the CMake options REPOSITORY_BUILD_WHP and
REPOSITORY_BUILD_RUNOS to ON, build the four named archives, then inspect
them under the build tree's src/x86-nxvm directory. For the matching
targeted suite, run CTest from that tree with this filter.

```powershell
ctest --output-on-failure --no-tests=error -R '^(x86-core-base\.|lib\.storage/|x86-nxvm\.chips/(hdc|pic8259|pit825x|kbc8042|rtc146818|ps2mouse|dma8237|video)/|x86-nxvm\.board-at/|x86-core-whp\.|runos\.|repository\.line-endings)'
```

Build the selected test executables first. This sample includes an AT
test that builds Soft. It cannot certify a WHP-only product link.

## Findings by owner

### 1. Board creation and shared routing

[Machine construction](../../../src/x86-nxvm/board-base/machine_board.c)
calls x86_core_machine_neutral_create before attachment. Despite its name
the implementation is in Soft. The 26 references include creation, teardown,
route registration, reset, NMI, address mask, ROM and DMA. Changing just the
linked CPU library leaves real calls unresolved. The five Base references
are all clock operations.

Reuse the [port map](../../../src/x86-core-base/machine/port_map_interface.h)
and [physical map](../../../src/x86-core-base/machine/memory_map_interface.h)
for both consumers. Bind the same device descriptors and rollback path.
Keep the transfer latch and operand completion in one place. An accepted
REP operand must complete before the next one. A port write can change A20,
bank selection or the IRQ state before the next guest entry.

Board should own peripherals and their wiring. The selected Machine should
own construction of execution state, route lifetime, device arbitration
and destruction. Audit existing board_attach_machine failure paths before
moving ownership. A half-installed route cannot survive a failed attach.
Keep physical refresh, HOLD and historical DMA timing in qualified profiles.
Do not make WHP pretend to retire software instruction cycles.

### 2. Runtime and time

The [runner](../../../src/x86-nxvm/machine/runner.c) sets instruction and
tick budgets, consults breakpoints and invokes x86_core_machine_run.
[Waiting](../../../src/x86-nxvm/machine/waiting.c) advances historical
deadlines. The 30 software references include debug register and watchpoint
operations. The [WHP executor](../../../src/x86-core-whp/executor.c) instead
returns a reason and service ticks. Both reviewed revisions have only a
declaration and a definition of x86_core_executor_run in src. The
[MyOB300 preview](../../nxvm/etc/evidence/t594-s169-clock.md) used temporary
assembly. Its desktop evidence does not establish a supported production link.

Retain [Board deadline selection](../../../src/x86-nxvm/board-base/board_deadline.c)
and [device advancement](../../../src/x86-nxvm/board-base/board_advance.c).
The missing piece is a production Machine path satisfying their ordering
for WHP. Keep one Emulator executor and one clock owner. Separate software
debug and pacing policy from control, input, frame publication and shutdown.
A backend without historical tracing must explicitly decline the feature.

The current WHP fast path already skips rebuilding an unchanged map and
avoids register queries when neither IRQ nor NMI is pending. In contrast,
each VP entry arms, disarms and drains a threadpool timer. Measure the cost
under repeated PIO, MMIO and idle wake before changing it. The drain keeps
late callbacks away from a recreated VP. No bypass or unqualified batching.

### 3. Chips, media and display

Reuse AT wiring, PIC, PIT, RTC, 8237, 8042, keyboard, PS/2 and VGA chip
contracts where supported. No evidence calls for replacing them. Separate
an absent device from an empty drive. Keep equipment flags, CMOS, ports
and IRQs consistent when omitting FDC and optical devices.

[HDD capacity](../../../src/x86-nxvm/machine/media/hdd.c) rounds raw file
length up to whole sectors. This is appropriate for its raw input policy.
Feeding it a fixed VHD as raw exposes the footer. Add a bounded logical
extent before the existing [media contract](../../../src/x86-nxvm/board-base/media_interface.h).
The existing HDD read/write range checks already use virtual_byte_count.
Set that extent once when opening the container, derive CHS and LBA from
it, and audit format and fill paths too. Keep raw callers unchanged. [Storage](../../../src/lib/storage/medium_interface.h)
already supplies random access, exclusive direct mode and a volatile overlay.
Its [write path](../../../src/lib/storage/medium.c) flushes the stream per
successful direct write. Measure host call counts before changing buffering.
Never conflate that overlay with a persistent differencing disk.

[HDC](../../../src/x86-nxvm/chips/hdc/hdc_interface.h) has an ATA PIO
personality, LBA28 and 512-byte records. Retain its status, task file and
IRQ state. PCI bus mastering needs descriptor validation and a bounded
Machine memory transaction, separate from ISA 8237 arbitration. ATAPI needs
packet phases, sense data and optical block sizes. Neither follows from
existing ATA support. Do not add optical I/O to the first boot milestone.

Do not relax the controller validation in machine_board.c for every
profile. The Compaq and IBM WD1003 paths explicitly reject LBA28, and the
WD1003 step-rate contract requires a suitable clock. Enable LBA28 only on
the ATA personality. Use the existing command and next-sector timing inputs
for a measured low-latency profile. Test zero-delay progress and status
visibility before choosing values.

The [Emulator driver](../../../src/emulator/machine/machine_interface.h)
already separates input, wake, heartbeat and frame delivery. Keep its
Console and Window exchanges. Reuse keyboard, mouse and frame conversion
without taking the PC product monitor. Check borrowed frame lifetime on
close. Preserve banked VGA, CT display and legacy text behavior while
evaluating a separately proven linear aperture. Do not assume that an
ordinary RAM write observer sees every directly mapped guest write.

### 4. Upstream delta and coordination

At 94b95ed95, WHP, HDC and the default firmware match the reviewed base.
Emulator internals, the PC runner and product extensions have moved. Recheck
consumer call sites after the next rebase. A separate uncommitted main-tree
experiment observed during review narrows memory write observation by range.
Treat it as volatile. Reconcile watch overlap, aliases, DMA writes and direct
page eligibility with that owner before any framebuffer optimization.

Follow [T594 shared work](../../nxvm/proposals/m5-x86-execution-latency.md)
on hardware binding and historical qualification. The first runos consumer
should reuse its accepted path. Do not import a scratch MyOB300 adapter or
fork historical scheduling. The [hardware notes](hardware.md) cover remaining
firmware and OS uncertainties.
