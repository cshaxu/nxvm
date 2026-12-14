# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S168 closed. S169 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S168 [Package split](../etc/evidence/t594-s168-packages.md). |
| WHP delivery | [Six mandatory releases and comparisons](../proposals/m5-x86-execution-latency.md#six-pc-whp-delivery). Isolated hardware probes reached default DOS and advanced My5160 and My5170 Setup via Enter. An experimental MyOB300 VP reached all eleven Main icons with matching software pixels. Timing remains experimental. Machine deadlines and all six hardware products remain open. |
| Qualification | S169 P40 through P45 [card and operand handling](../etc/evidence/t594-s169-machine.md), 1,451 unit and 49 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s169-machine.json). |
| Artifacts | Software PC 49df7a0dc, MyNES 29a64a93e, MyRaidenII 8b8d6a810. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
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
| Reporting Requirements | Record actual diff, ownership, complexity and verification. P40 onward owns hidden build/t594-s169-machine, 8 GiB until 10:40 local, inspect after 300 seconds idle. Preserve receipts then clear scratch. Review high real-mode MMIO with native tests and extract Machine operations at the link boundary. |
| Stop Conditions | Replayed operations, changed ordering, wrong release identity or qualification failure. |
| Exit Criteria | Review, verify and push the hardware boundary. Six published hardware Apps and measurements remain mandatory for T closure. |
| Original Owner Request | Deliver and benchmark WHP versions of NXVM, My5160, My5170, MyDeskPro386, MyOB300 and MyPC110. Simplify the core during extraction. |
| Similar-Issue Sweep | Check RAM aliases, remaps, device ordering, stop and restart, interrupt windows, unavailable execution semantics and cleanup after partial failure. |
