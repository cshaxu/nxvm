# WHP I/O exits and execution scheduling

Use verified memory routes and repeat [T595 S11](../etc/evidence/t595-s11.md),
[S12](../etc/evidence/t595-s12.md) and [T596 S5](../etc/evidence/t596-s5.md).
Separate the cost of mandatory transitions from avoidable host work.

## Required deliverables

Deliver a production optimization in the shared WHP execution path.
Start with scalar port traffic and MMIO. Use exit traces to select work
such as eliminating redundant register synchronization, reducing device
dispatch overhead or servicing valid REP batches. Evaluate deadline and
wake handling separately. Preserve a single Executor and Machine contract.
WHP owns VP service, Machine owns guest time and X86-NXVM owns board
deadlines. Keep consumers independent of the backend.

Ship the selected change in the affected releases with a permanent
regression test, a reproducible workload and a before/after cost breakdown.
Name the operations removed, the production caller and the remaining
hardware transitions. Count guest operations separately from VP exits.
No firmware rewriting, cached side-effecting reads, artificial idle,
unproved budget extension, shadow CPU or change to Soft timing.

## Coverage and exit

1. Reuse the native, Executor, Machine and Board controls. Record wall,
   host CPU, VP intervals, exits by reason, register and translation calls,
   emulator, timer, mapping and device costs. Explain incomparable layers.
2. Separate scalar IN/OUT and same-site polling from REP INS/OUTS. Verify
   count, order, faults, partial progress and exactly-once side effects.
3. Measure MMIO reads and writes, split and paged operands, stable and
   changing mappings. Preserve DMA arbitration and interrupt delivery.
4. Separate deadline density from timer precision. Measure HLT idle CPU,
   IRQ/NMI wake and pause, stop, reset and destroy tails. Prove no stale
   cancellation or lost wake across VP recreation.

Before implementation, select a primary workload, metric, minimum useful
gain and regression limits from repeated baseline measurements. Include
a control for the cost shifted to other paths. Compare identical guest
instructions, operands and results with the optimization off and on.
Replacing scalar polls with REP changes the workload and cannot qualify
a scalar speedup.

Require a repeatable gain above noise on the selected production path
using uninstrumented Release binaries. Verify that a shipped product
exercises it. Repeat the three Standard product comparisons, check
control tails and publish the full release matrix. Report whole-machine
results separately from isolated gains. Transfer residual exit costs to
the display task.

A measured limit can settle an individual experiment. If no production
change qualifies, keep the task blocked and present the evidence and
revised options to the owner. Changed work or timing, unexplained
regressions, unresolved tails or ambiguous benefit block promotion.

Apply the [shared candidate gates](../states/QUEUE.md#pending-m5-product-work).

## Convergence ledger

Rows A-D are items 1-4 above. S1 records baseline evidence, production
caller and promotion thresholds. Require verified effects and before/after
evidence or a measured limit per row in [history](../history/M5-T598-whp-io.md).
A blocked row or missing production gain prevents task closure.
