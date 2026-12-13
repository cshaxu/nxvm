# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S143 closed. S144 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S143 [Keyboard observation costs](../etc/evidence/t594-s143-keyboard.md). |
| Qualification | S142 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s142-dma.json). |
| Artifacts | PC 354a4e9f9, MyNES 7d3ac802d, MyRaidenII 685480076. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S144, single executor and reviewer |
| Admission And Approval | Standing owner approval for X86-NXVM optimizations, full publication and automatic closure. |
| Objective | Deliver the S143 live keyboard signal change, qualify all eight products and compare serial standard-speed Setup. |
| Non-goals | No LED removal, input caching, event order, timing, speed or firmware change. |
| Reference Baseline | 580878156 and [S143](../etc/evidence/t594-s143-keyboard.md). |
| Candidate Proposal | T594 S144 keyboard observation delivery. |
| Files And ABI Surface | X86-NXVM Board-AT, 8042 interface and controller, CMake, contract fixture and manifests. Callback returns keyboard signals in place of duplicate inputs. Rebuild all six PC pairs, MyNES and MyRaidenII pairs. |
| Applicable Rules | NXVM guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. No exceptions. |
| Verification | Check selected hash, both widths before feedback, keyboard cases, cached full build, all unit and serial integration, PE, assets, documentation and LF. |
| Expected Markers | Unchanged PC, tick and sampled hash, working controller observations, stable Setup and Enter including DeskPro both orders. |
| Asset Needs | Private copies of hashed S106 guest media. Preserve all non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s144, 4 GiB, 180 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Changed guest trace, stale input, unexplained repeatable slowdown, unverified deployment or altered media. |
| Exit Criteria | Review actual diff and evidence, clean, scoped commits, atomic push and remote confirmation. |
| Original Owner Request | Improve shared execution incrementally. Standard speed only. |
| Similar-Issue Sweep | All callback implementers and readers, BAT, repeat, command and scan set coverage, dependency propagation. |
