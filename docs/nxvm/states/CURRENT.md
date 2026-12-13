# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S107 closed. S108 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S107 [PIT study](../etc/evidence/t594-s107-pit.md). S106 DeskPro footer and Enter response unresolved. |
| Qualification | S105 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s105-advance.json). |
| Artifacts | PC 9bb6f7579, MyNES 299228bb1, MyRaidenII bf669b809. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S108, single executor and reviewer |
| Admission And Approval | Owner standing approval for shared optimizations and publication as of b518a2c46. No exceptions. |
| Objective | Integrate S107 B, preserve valid chip and Board deadlines during count and read-back latching. |
| Non-goals | No change to rates, I/O order, ABI, firmware, media, display or input. |
| Reference Baseline | b518a2c46 and S107 B digest |
| Candidate Proposal | T594 S108, reuse S105 Core profiles only with unchanged inputs and hashes. |
| Files And ABI Surface | X86-NXVM PIT, existing chip test, two manifests, NXVM records, all sixteen NXVM family, MyNES and MyRaidenII executables. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation and source policy. No UX change. |
| Verification | Both cached widths, PIT tests, full unit and integration, strict matrix and SHA/PE identity. |
| Expected Markers | Latch projections survive, mode and count writes invalidate, all receiver gates pass. |
| Asset Needs | Existing BYOB inputs and disposable overlays only. |
| Reporting Requirements | Executor owns build/t594-s108, 1 GiB, 2400 s per stage, inspect 300 s idle, 7200 s batch. |
| Stop Conditions | Digest mismatch, gate failure or changed original. |
| Exit Criteria | Review, archive, clean and atomically push verified batch. |
| Original Owner Request | Improve startup on My5160, My5170 and DeskPro386. |
| Similar-Issue Sweep | 8253 ignored read-back, 8254 count and status, gate, callback, reset and auxiliary PIT. |
