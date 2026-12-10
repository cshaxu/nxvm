# T594 S23 ordinary RAM prefetch research

## Decision and scope

Select the combined ordinary-RAM span admission and fixed byte-parity fold for
S24 implementation. The [receipt](t594-s23-ram-prefetch-research.json) preserves
the exact memory.c patch: +6/-4, net +2. This research changes no production,
permanent test or artifact. The existing span callback remains the only span
path; no API, mutable state, table or product-specific branch is added.

The user's receiving target is Windows desktop icon population. This work
reduces generic CPU/Core work; the fixed guest workload is not a Windows
benchmark, and no desktop acceleration is inferred from its percentage.

## Ownership and safety

The current memory page proof already certifies a complete ordinary backing
page, excluding decode/alias/provider boundaries. The candidate reuses that
proof and existing copy for live reads only when memory parity is not installed.
Cold proofs and cross-page spans decline without changing the destination.
Parity-backed memory retains scalar reads and its first-fault notification.

CPU admission still requires an eligible V30/Am386SXLV prefetch, no exception or
lock, ordinary effective provenance and a nonwrapping physical range. Live
external-cycle observers and V30 timing-bus execution still prevent admission.
SMM/reset/data operations are not given a new path. Core refuses active/held
transactions, tracing and cache-control callbacks. Accepted live spans retain
the scalar guest lane count and final access metadata. Observe-only copies do
not publish transactions. No guest bus width or time model changes.

MyOB300's board parity-port configuration does not install parity memory:
its parity configuration leaves memory_bytes zero. The board parity factory
only installs the byte parity array for nonzero memory_bytes. No App cache-control
or external-wait override was found on that composition. This makes ordinary
RAM prefetch eligible without an App-name condition. The parity fold instead
benefits actual parity-memory users; it is not claimed as an OB300 hot path.

The byte fold computes the same XOR of eight bits in three shifts/XORs and one
mask. Both implementations are bounded for an eight-bit input; this is removal
of data-dependent work, not a claim of a new asymptotic complexity class.

## Verification and measurements

All reference/span/fold/combined memory objects and actual CPU comparison
objects were compiled without PGO or LTO using the stable build's other flags.
Scratch replacement objects precede the existing archives; they do not change
the stable release graph. Processes are hidden and bounded; comparisons use
the same processor affinity, workloads and alternating order where recorded.

- Both widths pass all 256 parity inputs, 24 odd/even span shapes, unchanged
  byte values, lane counts, final access metadata and parity fault delivery.
- Both widths pass the existing immutable-ROM fixture, with only its ordinary
  RAM expectation adapted for the selected behavior. This retains trace,
  observation, short-ROM/cross-page and A20 checks.
- Additional real-bus probes reject CPU-owned, DMA-held, cache-control and
  cross-page spans without destination or transaction changes.
- Actual CPU execution retains 1,549,105 retirements, 6,668,907 ticks, DX=15552
  and the same halted outcome in both RAM and ROM mappings, both widths and
  all compared arms.

First CPU reference/span comparison, median of the recorded two order-reversed
runs, in host thread cycles:

| Host | RAM reference | RAM span | Change | ROM control change |
| --- | ---: | ---: | ---: | ---: |
| x64 | 1,330,286,404.5 | 1,081,423,716.5 | -18.71% | +0.07% |
| x86 | 1,745,670,770.5 | 1,322,001,796 | -24.27% | -0.59% |

The later combined run retains exact guest outcomes. Its single CPU comparison
is -6.14% x64 and -15.94% x86 for RAM; ROM controls are -5.28% and +1.52%.
The later span-only x64 run is +4.52%, so these are not stable whole-machine
speed guarantees. Raw results, including that unfavorable result, are retained.

At the real memory-bus entry, two million six-byte requests keep 7,000,000
guest lanes and checksum 204,000,000. Combined ordinary-RAM cycle medians fall
90.75% x64 and 87.84% x86; parity-backed requests still decline the span and
retain their faults, with +1.01% x64 and -25.03% x86 in that combined run.
These local percentages must not be advertised as desktop speedups.

## Regression investigation and disposition

The earlier fold-only x64 no-parity probe rose 9.70%. Generated-code review
shows the same ordinary-path prologue, frame size and parity-pointer test;
the changed arithmetic is after the nonzero-parity branch. The fold removes
the unrolled value-dependent branch chain and moves the return/adjacent blocks.
This establishes code-layout change, not proof that one alignment caused the
measured difference. No padding, compiler exception or duplicated read path
is introduced to tune that one binary. The combined candidate avoids scalar
dispatch entirely for eligible RAM prefetch and is selected as the cohesive
batch. Ordinary data reads remain an S24 regression receiver.

Initial scratch failures were harness setup errors: missing reset, attempting
parity installation after freeze, and recognizing only an unprefixed gcc name.
They were corrected at the fixture, not worked around in production. Their
receipts remain archived. No existing test or budget was weakened.

## S24 implementation and receiving plan

Install the exact selected patch in memory.c. Correct the two existing CPU
and Machine span comments that still describe only immutable/preview access;
do not change signatures. Estimated production/comments total +8/-6, net +2.
Extend existing immutable-ROM and parity fixtures, approximately +35 to +65/-3
to -8 lines, rather than creating a new framework or public test entry.
Retain existing device-registration/inspection and CPU prefetch tests.

Screen both widths at Core and relevant inward boundaries, then use actual
MyOB300 Program Manager-to-complete-icons receiving, recording wall and process
CPU time separately. Preserve source/device/order/failure semantics. Regenerate
the affected memory PGO profile through the existing tooling; stale counters
must not be accepted by weakening mismatch checks. Qualify cached complete
unit/integration suites and all sixteen published EXEs once for the selected
batch, then audit, scoped commit/push and automatic acceptance.

No native desktop, physical RDP or full-repo test was run for this research.
S22 remains the published baseline. Scratch build/t594-s23 is transferred to
the immediately following S24 for exact reproducibility and removal after its
evidence is archived and owned processes exit. T594 desktop latency stays open.
