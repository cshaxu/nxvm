# M5 T598 WHP exits and scheduling

Owner approved continuous delivery after T597 at cf35fe690.
See the [proposal](../proposals/m5-whp-io-scheduling.md).

## S1 baseline

P1 NXVM admission and [A-D baseline](../etc/evidence/t598-s1.md).
Select same-page device read translation for S2. Preserve the timer,
port, DMA, IRQ and mapping controls. No product delta.

P2 NXVM accepted f8518d726 after reviewing the traces, workload,
unchanged matrix and promotion rule. Both widths passed. Transfer the
comparison and all controls to S2. Display proposal remains pending.
