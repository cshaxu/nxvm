# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S112 closed. S113 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S112 [Firmware study](../etc/evidence/t594-s112-firmware.md). S113 selected. S109 Enter and S110 release cost unresolved. |
| Qualification | S108 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s108-pit.json). |
| Artifacts | PC 61caa94af, MyNES e3722b155, MyRaidenII fa1835204. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S113, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Integrate S112 per-space wait envelopes and power-of-two page tags in X86 Core. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | 92b1c4679 and [S112](../etc/evidence/t594-s112-firmware.md). |
| Candidate Proposal | T594 S113 external access cost. |
| Files And ABI Surface | Shared X86 Core machine.c, machine.h, cpu_bus.c, prefetch locality smoke and manifests. Private bounds only. All 16 releases, scoped receipts. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Both widths focused tests, cached Release all products, specialized gates and full unit and integration suites. |
| Expected Markers | Ordered waits at endpoints, holes, overlapping and disabled slots, space separation and page crossings. Zero skips, verified PE identities. |
| Asset Needs | Existing BYOB and deployment roots. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s113, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Semantic divergence, modified owner inputs, unverified receiver or failing gate. |
| Exit Criteria | Review actual diff, manifest, tests, artifacts, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | All wait-window consumers, configuration validation and all page-tag references. |
