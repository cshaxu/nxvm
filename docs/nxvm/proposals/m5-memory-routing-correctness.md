# Physical memory routing and transaction correctness

Recheck the [S39 finding](../etc/evidence/t582-s39-execution-convergence.md)
against current x86-core-base memory.c and memory_routes_smoke.c after
[T596](../history/M5-T596-memory-mapping.md). The old experiment was
discarded. Establish current behavior before changing production code.

## Coverage and exit

1. Reproduce masked multi-byte accesses and a successful query followed
   by an operation returning UNSUPPORTED. Compare addresses, byte results,
   provider order and side effects against explicit expected traces.
2. Cover RAM, aliases, mask transitions, decode limits, wrap and split
   access. Distinguish permitted splits from rejected accesses.
3. Check provider priority, side-effect-free decline, lower providers and
   RAM fallback. Record partial writes on real errors without replay.
4. Verify CPU and DMA routes separately, including parity, observers,
   direct-page eligibility and invalidation. Compare Soft and WHP where
   supported. Measure ordinary RAM and split costs against the same inputs.

Base owns routing. Backends consume one Machine contract. No new address
width, unrelated map redesign or default cost for unused features.
Close with regression evidence for each row and fixes for reproduced
defects. Existing coverage can discharge a row with direct proof.
Stop on ambiguous transaction semantics or unproved direct access.
Hand verified routes to the WHP I/O study.

Apply the [shared candidate gates](../states/QUEUE.md#pending-m5-product-work).

## Convergence ledger

Rows A through D correspond to items 1 through 4 above. Record route,
initiator, operation, addresses, outcome, regression owner and proof in
[history](../history/M5-T597-memory-routing.md). Each row requires direct
proof or justified inapplicability. Unresolved defects block closure.
