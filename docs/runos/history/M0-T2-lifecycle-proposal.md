# Execution and lifecycle

Archived T2 proposal under the [common contracts](../proposals/shared-reuse.md).

**Entry** — Accepted synthetic Machine and reset fixture.

## Proposed stages

Use the synthetic guest for busy execution, masked HLT, IRQ, NMI, pause,
resume and stop. Distinguish host wake requests, measured service and guest
time. Leave historical poll compensation and CPU-rate matching disabled.

Measure drift, idle CPU and cancellation tails through Emulator. Check exact
effects, frozen pause time, VP recreation and no stale callback. Block on
spinning idle, lost wake or unbounded stop.

## Work within the active stage

Prepare busy and idle guest probes independently from host control tests. Join on the Machine time and wake contract before measuring.

**Exit** — Bounded control, correct guest time, idle CPU and stop latency under load.
