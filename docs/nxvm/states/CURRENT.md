# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S152 closed. S153 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S152 [Retained preview](../etc/evidence/t594-s152-preview.md). |
| Qualification | S152 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s152-preview.json). |
| Artifacts | PC 9d0706014, MyNES ed4727121, MyRaidenII e79b58f84. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S153, NXVM research only. |
| Admission And Approval | Standing owner approval for sequential performance work at 3d74eed60, x64 measurement only. |
| Objective | Verify the cost and necessity of reconstructing bus status on every video advance. |
| Non-goals | No live interface, runtime, asset, media or timing changes. |
| Reference Baseline | 3d74eed60 and [S152](../etc/evidence/t594-s152-preview.md). |
| Candidate Proposal | T594 S153 video IRQ delivery. |
| Files And ABI Surface | NXVM records and private x64 trials of X86-NXVM Video and Board-Base. No published ABI change. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. Private build work only. |
| Verification | Compare actual x64 non-feedback callback sequences and costs on fixed device work. Audit all six PC bindings, writes, reset, PIC resynchronization and deadline behavior. Run documentation and LF gates. |
| Expected Markers | Equal raster, IRQ levels and observation checksums, counts and host cost by connection. |
| Asset Needs | No external inputs. |
| Reporting Requirements | Executor owns build/t594-s153, hidden runs, 512 MiB, 45 minutes, inspect 120 s idle. Distinguish component evidence from release timing. |
| Stop Conditions | Unexpected state mismatch or unreviewed production change. |
| Exit Criteria | Decide implementation scope using measured work and equivalence, review, clean and push. |
| Original Owner Request | Optimize shared x86 work incrementally and compare six x64 standard-speed machines on delivery. |
| Similar-Issue Sweep | Board reset, reconfiguration, register writes, IRQ deassertion, absent routing and zero-tick calls. |
