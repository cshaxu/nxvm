# WHP I/O exits and execution scheduling

Use verified memory routes and repeat [T595 S11](../etc/evidence/t595-s11.md),
[S12](../etc/evidence/t595-s12.md) and [T596 S5](../etc/evidence/t596-s5.md).
Separate the cost of mandatory transitions from avoidable host work.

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

WHP owns VP service. Machine owns guest time and X86-NXVM owns board
deadlines. No firmware rewriting, read caching, artificial idle, unproved
budget extension or extra CPU. Stop promotion on changed work or timing,
unexplained tails or ambiguous benefit. Close each row with measured
limits or validated changes. Report remaining exit costs to display work.
Do not infer whole-product gains from diagnostic workloads.

Apply the [shared candidate gates](../states/QUEUE.md#pending-m5-product-work).
