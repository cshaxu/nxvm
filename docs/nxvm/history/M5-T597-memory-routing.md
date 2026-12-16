# M5 T597 Memory routing and transaction correctness

Owner approved continuous delivery on 2026-12-15 at 0bdfa6568.
See the [proposal](../proposals/m5-memory-routing-correctness.md).

## S1 Baseline

[Reproduction](../etc/evidence/t597-s1.md) covers A through D. A ordinary RAM passes, raw decline fails. B split bounds, protected edges and physical overflow fail. C needs lower-provider continuation without replay. D DMA query diverges from execution. One Base repair owns all four.

Accepted S1 P1 after review. S2 consumes all open rows together at the shared resolver.
