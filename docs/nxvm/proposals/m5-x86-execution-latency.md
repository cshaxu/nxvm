# M5 T594: Shared x86 execution architecture and latency

Admitted on 2026-12-04 from queue position 5. This task receives the open performance work from
[T593 stage closure](../history/M5-T593-ob300-performance.md).
[Queue](../states/QUEUE.md) owns order. Start with the P46 qualification
recorded in the [T593 evidence](../etc/evidence/t593-s6-decoded-execution.md).

Compare fixed guest instruction counts, ticks and outcomes while
separating host thread CPU time from wall time. Measure CPU execution,
routed memory and event scheduling through the existing execution
path. Protect device event order, fetches, faults and timing grades.
Use short equivalent probes to isolate and rank shared changes before
running the full guest workload on each selected batch.

## Design objective

Reduce work required to execute the same guest program, without removing guest
semantics. CPU owns architectural execution and instruction timing; neutral
Machine owns physical routing and guest time; Board owns peripheral composition;
the Emulator adapter owns host pacing and publication. Simplify mechanisms at
these owners rather than merging packages or adding a parallel fast executor.

The owner explicitly values lower algorithmic time/space complexity and simpler
code even when short elapsed-time measurements cannot resolve a gain, provided
other properties do not materially regress. Keep correctness evidence separate
from throughput evidence. A repeatable slowdown requires explanation, not silent
rejection or silent acceptance based only on asymptotic notation.

The [architecture ledger](../etc/evidence/t594-s1-execution-architecture.md) freezes
the research universe and owns candidate dispositions. S1 is design-only.
Subsequent implementation admission must pin the changed mechanism, preserved
facts, invalidation/rollback rules, actual tests and code-size estimate.

## Proposed S sequence

| S | Bounded objective | Exit |
| --- | --- | --- |
| S1 | Execution architecture, prior-work reconciliation and complexity inventory | Source-backed ledger, design/risk/diff estimates and ranked receivers; no production changes. |
| S2 | Batch invariant computation cleanup: decode/timing plus bounded scheduler work | One decoded-fact owner; fewer rescans, rejected selectors and unused clock/request operations; same instruction, timing and scheduler results. |
| S3 | Memory and port routing | One route authority; decide bounded indexes/span proofs against existing ordered routing, with dynamic decode and invalidation preserved. |
| S4 | CPU observation/checkpoint and board idle-work review | Preserve fault/interrupt snapshots; retain only justified reductions, resolve held RTC/KBC/DMA candidates or explicitly exclude them with reasons. |
| S5 | Receiving qualification and final architecture audit | Required dual-width suites, sixteen synchronized releases for Shared production changes, guest results and residual limitations reconciled. |

S2-S5 are planning receivers, not active packets or unconditional authorization
for every speculative design. The coordinator may consolidate or reorder batches
from evidence without adding unrelated scope. Each code-changing S still follows
the execution policy's complete delivery and artifact obligations.

## Prior work and acceptance

The combined 8042/RTC candidate and DMA transaction candidate stayed
outside the release. Revisit each independently when it addresses a
measured cost.

Apply the original [guest budgets](../etc/evidence/t591-s4-ob300-dos-baseline.md),
including a one-second DIR-to-prompt result on each host width, with
real-guest boot and native interaction evidence. Record RDP and
Windows observations separately from DOS. Shared production changes
require sixteen receivers and full dual-width unit and integration
qualification. The withdrawn standalone ROM Windows candidate
requires a separate owner decision to resume.

T closure requires every ledger area to have a justified disposition, accepted
changes to retain a single production path, all required receiving verification,
and an honest decision on the inherited guest budgets. Completing the S list or
reducing code size alone does not establish usability or satisfy the one-second
DIR target. If the target remains unmet, report it; stage closure needs owner
direction rather than redefining success.
