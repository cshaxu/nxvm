# M5 T598 WHP exits and scheduling

Owner approved continuous delivery after T597 at cf35fe690.
See the [proposal](M5-T598-whp-io-proposal.md).

## S1 baseline

P1 NXVM admission and [A-D baseline](../etc/evidence/t598-s1.md).
Select same-page device read translation for S2. Preserve the timer,
port, DMA, IRQ and mapping controls. No product delta.

P2 NXVM accepted f8518d726 after reviewing the traces, workload,
unchanged matrix and promotion rule. Both widths passed. Transfer the
comparison and all controls to S2. Display proposal remains pending.

## S2 production qualification

P1 Shared 0e239b068, P2 MyNES 7e5b8d5cc, P3 MyRaidenII 53ac2d66d,
P4 NXVM 1833d25ed delivered atomically. P5 NXVM [A-D results](../etc/evidence/t598-s2.md).

P6 NXVM accepted P1-P5 after actual change, test, profile, artifact and
remote review. Close T598. Carry residuals in [TODO](../states/TODO.md).
