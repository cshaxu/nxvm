# M5 T597 Memory routing and transaction correctness

Owner approved continuous delivery on 2026-12-15 at 0bdfa6568.
See the [proposal](../proposals/m5-memory-routing-correctness.md).

## S1 Baseline

[Reproduction](../etc/evidence/t597-s1.md) covers A through D. A ordinary RAM passes, raw decline fails. B split bounds, protected edges and physical overflow fail. C needs lower-provider continuation without replay. D DMA query diverges from execution. One Base repair owns all four.

Accepted S1 P1 after review. S2 consumes all open rows together at the shared resolver.

## S2 Common transaction qualification

[Acceptance and ledger](../etc/evidence/t597-s2.md) resolve A through D at Base. Shared 1169f5af3 and the three release targets through a1c50bea5 preserve direct-page proofs, timing and P57. Keep physical placement and exactly-once checks in the Base suite. Retain the measured exit and B800 costs for the next candidates.
