# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S165 closed. S166 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S165 [Executor and control flow](../etc/evidence/t594-s165-executor.md). |
| WHP delivery | [Six mandatory releases and comparisons](../proposals/m5-x86-execution-latency.md#six-pc-whp-delivery). S165 establishes no delivered WHP App. |
| Qualification | S165 both widths, 1,437 unit and 49 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s165-executor.json). |
| Artifacts | PC a97ae77e2, MyNES a91089884, MyRaidenII bb644440f. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S166 Continuation. |
| Admission And Approval | Owner requires six WHP releases and performance tests after 7731db91b. Standing approval for sequential execution and scoped atomic delivery. |
| Objective | Establish the six-product acceptance matrix. Extract the shared bus transaction boundary, preserve operand writeback order and eliminate duplicate guards. |
| Non-goals | No software fallback, App selection change, guest timing downgrade, x86 performance runs or early WHP product claim. |
| Reference Baseline | 7731db91b and [S165 ownership inventory](../etc/evidence/t594-s165-executor.md). |
| Candidate Proposal | T594 S166 execution and bus ownership. S167 through S171 receive backend separation and all six deliveries. |
| Files And ABI Surface | NXVM records, Shared x86-core, x86-core-base and x86-core-whp sources, tests, manifests and build wiring. Group the port callbacks in Base for both backends. Preserve public Machine behavior. Refresh all sixteen software artifacts for the six PCs, MyNES and MyRaidenII on Shared production changes. |
| Applicable Rules | Guide, contributing, execution, documentation, architecture, coding, roadmap and source policy. |
| Verification | Documentation and LF gates. For implementation, exercise transaction admission, transfer, cancellation and completion including failures, compare control flow and dependencies, cached release, both unit suites and x64 integration including WHP. |
| Expected Markers | Correct operand and device order, exactly one completion or rejection, unchanged software results, no skipped qualification cases. |
| Asset Needs | Existing read-only fixtures and overlay media. No imported firmware or media. |
| Reporting Requirements | Record actual diff, ownership, complexity and verification. Hidden build/t594-s166 owned by S166, 8 GiB, 150 minutes, inspect after 300 seconds idle. |
| Stop Conditions | Replayed operations, changed ordering, wrong release identity or qualification failure. |
| Exit Criteria | Review, verify and push the scoped extraction. Six published hardware Apps and measurements remain mandatory for T closure. |
| Original Owner Request | Deliver and benchmark WHP versions of NXVM, My5160, My5170, MyDeskPro386, MyOB300 and MyPC110. Simplify the core during extraction. |
| Similar-Issue Sweep | Audit port read and write, MMIO, interrupt acknowledge and refresh admission for duplicate checks and conflicting completion ownership. |
