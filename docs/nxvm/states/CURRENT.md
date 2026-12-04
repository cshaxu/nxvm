# M5 T594 S1 - Shared x86 execution architecture research

| Field | Required record |
| --- | --- |
| Identifier Mode | New: T593 is closed; T594 S1 is the next NXVM task and subtask. |
| Admission And Approval | Owner selected queue candidate 5 on 2026-12-04 and requested first-principles architecture/performance research in X86 Core and X86 NXVM. One session performs coordinator and executor roles sequentially. This S authorizes NXVM research documents, not production changes. |
| Objective | Complete S1 research before implementation: prove caller/lifetime/invalidation contracts, run bounded dual-width tests and computational-cost experiments, decide each candidate now, and specify exact retained paths, pseudocode, file scopes and regressions. The owner rejected the preliminary inventory as insufficient on 2026-12-04. |
| Non-goals | No tracked production/test/build changes or release refresh; no new production cache/executor, timing downgrade, firmware shortcut or external import. Isolated research copies/probes may be compiled under the task scratch and must not overwrite production or deployed artifacts. |
| Reference Baseline | Clean f08d8a031; production/artifacts through 50860418a. T593 stage results are historical evidence, not new test results. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md). |
| Files And ABI Surface | NXVM Current, proposal, T594 history and evidence index/report/summary JSON only. Read src/test x86-core and x86-nxvm plus actual inward/outer callers. Queue and production unchanged. No ABI change. |
| Applicable Rules | NXVM guide; CONTRIBUTING; shared EXECUTION, DOCUMENT, ARCHITECTURE, CODING; NXVM design ARCHITECTURE, CODING, ROADMAP; source/research policy; local architecture-governance and coding-governance skills. Preserve single owners, actual semantics, LF and unrelated changes. |
| Verification | Source-to-consumer and mutation analysis; existing relevant x64/x86 tests; isolated same-input differential/operation-count probes for proposed simplifications; use existing cached Ninja trees. Compare state, ticks, failures and callback order, not just elapsed time. Record exact runs/hashes and limitations. Run documentation governance and git diff --check; no release inputs change. |
| Expected Markers | Documentation governance passes; clean whitespace check; each ledger row has current evidence, owner, constraint and next disposition. |
| Asset Needs | No external media needed. Scratch build/t594-s1 belongs to this S: 1 GiB total, each child at most 300 seconds, each experiment batch at most 20 minutes; no-progress bound is the child deadline. Hidden workers only. Archive necessary summaries/hashes; remove generated binaries/large traces after workers exit, retain small replay sources/results through owner review and remove at accepted S closure. Existing caches and other tasks' evidence/media remain. |
| Reporting Requirements | Initial task brief, findings with complexity and approximate diff, retained mechanisms, unverified boundaries, actual documentation diff and delivery status. |
| Stop Conditions | Any proposed implementation requires a bounded subsequent S. No Lib/Emulator changes or public contract changes are implied by research admission. |
| Exit Criteria | Every A1-A11 research item has a concluded keep/change/reject decision with source facts, test evidence or explicit static proof, concrete design and verification obligations. No unresolved design is assigned to a later S. All measurements distinguish mechanism proof from product speed. Actual diff review and documentation gates pass; submit the research for owner acceptance, keep S1 open until accepted. |
| Original Owner Request | Admit queue item 5; examine redundant responsibilities, coupling, readability, repeated computations and time/space complexity from first principles to simplify the shared x86 simulator. |
| Similar-Issue Sweep | CPU decode/timing/observation, memory and ports, timeline and board advancement, controller progression, adapter pacing/display, construction/reset and invalidation; reconcile T593 held experiments. |

| Task | Status |
| --- | --- |
| T594 S1 | Open for owner acceptance of consolidated P2 research correction. [Detailed design](../etc/evidence/t594-s1-research-design.md), [test/count record](../etc/evidence/t594-s1-research-results.json), [history](../history/M5-T594-x86-execution-latency.md) and [ledger](../etc/evidence/t594-s1-execution-architecture.md). Six selected local changes; unsafe transaction/observation alternatives rejected. No production implementation admitted. |
| T593 | Stage-closed on 2026-12-01 after S6 delivery through 50860418a. [Closure review](../history/M5-T593-ob300-performance.md) records sixteen published EXEs and complete unit and integration passes on both widths. MyOB300 still misses the one-second DIR budget, now received by T594. |

[Prior status records](../history/M5-T593-prior-current-records.md)
