# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S167 closed. S168 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S167 [Processor isolation](../etc/evidence/t594-s167-isolation.md). |
| WHP delivery | [Six mandatory releases and comparisons](../proposals/m5-x86-execution-latency.md#six-pc-whp-delivery). S165 through S167 verified isolated probes. Hardware product delivery remains open. |
| Qualification | S167 both widths, 1,437 unit and 49 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s167-isolation.json). |
| Artifacts | PC ba755d854, MyNES 0499309f9, MyRaidenII 31fad8c44. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S168 Continuation. |
| Admission And Approval | Owner requires six WHP releases and performance tests after 9a45df81d. Standing approval for sequential execution and scoped atomic delivery. |
| Objective | Separate Base mechanisms and Software source and test packages. Keep the hardware executor independent. |
| Non-goals | No software fallback, App selection change, guest timing downgrade, x86 performance runs or early WHP product claim. |
| Reference Baseline | 9a45df81d and [S167 isolation evidence](../etc/evidence/t594-s167-isolation.md). |
| Candidate Proposal | T594 S168 package ownership. S169 through S172 receive backend separation and all six deliveries. |
| Files And ABI Surface | NXVM records, Shared x86-core, x86-core-base and x86-nxvm and consumer sources, tests, manifests and build wiring. Migrate x86-core to Base and Soft, align CMake, PGO, consumer include paths, dependencies, test names and tools. Include MyRaidenII callers and PC110 chipset. Preserve public Machine behavior. Refresh all sixteen software artifacts for the six PCs, MyNES and MyRaidenII on Shared production changes. |
| Applicable Rules | Guide, contributing, execution, documentation, architecture, coding, roadmap and source policy. |
| Verification | Documentation and LF gates. For implementation, check route linkage without software, standalone packages, PGO and negative gates, cached release, both unit suites and x64 integration including WHP. |
| Expected Markers | Correct operand and device order, exactly one completion or rejection, unchanged software results, no skipped qualification cases. |
| Asset Needs | Existing read-only fixtures and overlay media. No imported firmware or media. |
| Reporting Requirements | Record actual diff, ownership, complexity and verification. Hidden build/t594-s168 owned by S168, 8 GiB, 180 minutes, inspect after 300 seconds idle. |
| Stop Conditions | Replayed operations, changed ordering, wrong release identity or qualification failure. |
| Exit Criteria | Review, verify and push the scoped extraction. Six published hardware Apps and measurements remain mandatory for T closure. |
| Original Owner Request | Deliver and benchmark WHP versions of NXVM, My5160, My5170, MyDeskPro386, MyOB300 and MyPC110. Simplify the core during extraction. |
| Similar-Issue Sweep | Check Machine public headers, profile queries, debug, retirement and timing consumers for transitive software dependencies. |
