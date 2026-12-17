# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M0 T2 S1. |
| Admission And Approval | Owner approved all queued work. T1 closed. |
| Objective | Exercise full-speed service, masked halt and ordered wake under the RunOS profile with a finite synthetic guest. |
| Non-goals | No Board, public ABI change, host control driver or external media. |
| Reference Baseline | 9a8a82da4. |
| Candidate Proposal | [Lifecycle](../proposals/m0-execution-and-lifecycle.md). |
| Files And ABI Surface | runos. A owns app-runos/test/integration/machine/wake.c. B owns app-runos/test/integration/machine/busy.c. Main owns src/machine/profile.h, main.c, integration runner, build, docs and Git. C independent review. |
| Applicable Rules | RunOS guide, contributing, shared execution, coding, architecture, documentation. |
| Verification | Large x64 RunOS Release cumulative gates, P57 and LF. Measure integer progress, service ticks and wall time. |
| Expected Markers | Masked HLT no service or IRQ ack. NMI then IRQ markers exactly once. Busy loop runs unthrottled, stops, reports elapsed ticks. |
| Asset Needs | Serial build/.ninja/runos tree. No shared outputs. 60 s cases, 5 min idle, 20 min stage. No automatic retries. |
| Reporting Requirements | Confirm scope, inspect integrated work before acceptance and record seven gates. |
| Stop Conditions | Wrong effect, missing wake, unbounded time, conflict. |
| Exit Criteria | Real hardware proof and pushed P with review. |
| Original Owner Request | Complete queue. |
| Similar-Issue Sweep | Check no historical timing, software fallback, stale markers, duplicate config or false speed claims. |
