# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S168 closed. S169 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S168 [Package split](../etc/evidence/t594-s168-packages.md). |
| WHP delivery | [Six mandatory releases and comparisons](../proposals/m5-x86-execution-latency.md#six-pc-whp-delivery). Isolated hardware probes reached default DOS and advanced My5160 and My5170 Setup via Enter. Timing remains experimental. Port routes shared. Verified page selection and parity synchronization integrated. Machine deadlines and all six hardware products remain open. |
| Qualification | S169 P30 through P34 [hardware pages](../etc/evidence/t594-s169-pages.md), 1,451 unit and 49 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s169-pages.json). |
| Artifacts | Software PC 7c1700c09, MyNES e3037d120, MyRaidenII cf55322df. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S169 Continuation. |
| Admission And Approval | Owner requires six WHP releases and performance tests after eac6113fc. Standing approval for sequential execution and scoped atomic delivery. |
| Objective | Share private route operations, connect bounded hardware execution, port and MMIO completion, reset, IRQ, DMA and A20 to the existing device timeline without a shadow software CPU. |
| Non-goals | No software fallback, App selection change, guest timing downgrade, x86 performance runs or early WHP product claim. |
| Reference Baseline | eac6113fc and [S168 package evidence](../etc/evidence/t594-s168-packages.md). |
| Candidate Proposal | T594 S169 hardware bus and time. S170 through S172 receive backend separation and all six deliveries. |
| Files And ABI Surface | NXVM records, Shared Base, Soft, WHP, X86-NXVM, associated tests, manifests, consumers and build wiring. Maintain opaque Machine ownership and software behavior. Refresh all sixteen software artifacts for Shared production changes. |
| Applicable Rules | Guide, contributing, execution, documentation, architecture, coding, roadmap and source policy. |
| Verification | Documentation and LF gates. For implementation, check hardware routing without software CPU or FPU, standalone packages, PGO and negative gates, cached release, both unit suites and x64 integration including WHP. |
| Expected Markers | Correct operand and device order, exactly one completion or rejection, unchanged software results, no skipped qualification cases. |
| Asset Needs | Existing read-only fixtures and overlay media. No imported firmware or media. |
| Reporting Requirements | Record actual diff, ownership, complexity and verification. P24 and follow-up memory work own hidden build/t594-s169-memory, 8 GiB, 180 minutes from phase start, inspect after 300 seconds idle. Preserve hashes and clear generated output after exit. |
| Stop Conditions | Replayed operations, changed ordering, wrong release identity or qualification failure. |
| Exit Criteria | Review, verify and push the hardware boundary. Six published hardware Apps and measurements remain mandatory for T closure. |
| Original Owner Request | Deliver and benchmark WHP versions of NXVM, My5160, My5170, MyDeskPro386, MyOB300 and MyPC110. Simplify the core during extraction. |
| Similar-Issue Sweep | Check RAM aliases, remaps, device ordering, stop and restart, interrupt windows, unavailable execution semantics and cleanup after partial failure. |
