# NXVM M5 status

M5 T595 S7 active. [Queue](QUEUE.md) retains the other candidates.

| Task | Disposition |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. Scope changed during S171. |
| T594 | Stage closed by owner on 2026-12-15 through [S173](../history/M5-T594-x86-execution-latency.md#s173---release-and-stage-closure). [Three WHP pairs](../etc/evidence/t594-s172-review.md) and [19 releases](../etc/evidence/t594-s173-audit.md) accepted. The [MyOB300 Soft budget](QUEUE.md#myob300-soft-first-dir) remains unmet on both widths. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| T595 S7 | [S6](../history/M5-T595-whp-performance.md#s6-common-architecture-review) accepted. Measure independent guest work before modifying production. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T595 S7 after S6. |
| Admission And Approval | Owner approved independent measurement and continuous execution. Shared test-only and NXVM evidence. No exceptions. |
| Objective | Build a reproducible checked x64 WHP benchmark independent of firmware and separate matched VP, Executor, Machine and minimal device work from product costs. |
| Non-goals | No production or product build change, runtime dispatch, synthetic firmware, new API, release speed claim, second executor, frozen edit or RunOS. |
| Reference Baseline | [S6 review](../etc/evidence/t595-s6.md), S3 releases, S4 census and S5 timing. |
| Candidate Proposal | [S7](../proposals/m5-whp-performance.md#s7-independent-diagnostic-benchmark), A–F measurement with G controls. Shared fixture and cost probes, NXVM evidence then governance. |
| Files And ABI Surface | Shared test/x86-core-whp integration, local CMake registration, manifest and root CMakeLists.txt WHP integration-test dependencies only. NXVM docs/nxvm evidence, history and states. No product inputs or ABI changes for six PCs, MyNES or MyRaidenII. |
| Applicable Rules | NXVM guide, contributing, execution, documentation, architecture, coding, source policy, UX and roadmap. Use public Base interfaces and existing SDK linkage. |
| Verification | Standalone and root strict x64 test builds, component registration, manifests, paired real VP runs, x64 integration and both full unit widths. Check same-object ABI, unchanged release inputs and 19 files, P57, LF, governance and remote. |
| Expected Markers | Check integer and memory results, I/O and MMIO effects, HLT and wake, control latency and mapping activity. Identify unmatched layers. Compare plain and observed runs separately. |
| Asset Needs | Local WHP x64 and cached Release and standalone trees. Ignored build/t595-whp scratch. 12 GiB, two hours per command. Inspect after 300 s without progress. |
| Reporting Requirements | Retain raw clock and CPU measurements, exit and service attribution, matched workload and serial alternating samples, tails and limits. Count changed code paths and lines. |
| Original Owner Request | Separate native service cost from historical polling, timing and firmware and guide the remaining qualified changes. |
| Similar-Issue Sweep | Check timing and cleanup for each layer, stable and changed mappings, active and idle, read and write, observer overhead, cancellation and reset. Preserve negative controls. Reconcile all registered WHP smoke targets against the root test aggregate after the missing layers executable in the first integration run. |
| Stop Conditions | Wrong results, leaked state, skipped checks, changed products, hidden coverage gaps or frozen dependencies block acceptance. |
| Exit Criteria | Deliver independently repeatable comparisons, justified exclusions and next measurements, no production inference. Review, commit by target, push and verify clean before S8. |
