# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S153 closed. S154 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S153 [Video IRQ level](../etc/evidence/t594-s153-level.md). |
| Qualification | S152 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s152-preview.json). |
| Artifacts | PC 9d0706014, MyNES ed4727121, MyRaidenII e79b58f84. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S154. NXVM, Shared, MyNES, MyRaidenII. |
| Admission And Approval | Standing owner approval for generic performance and X86-NXVM changes at 0c612fe91. Automatic release review. |
| Objective | Remove full video bus reads made only for post-advance IRQ delivery. |
| Non-goals | No timing, media or UX changes. No extra latch, new entry point or alternate path. |
| Reference Baseline | 0c612fe91 and [S153](../etc/evidence/t594-s153-level.md). |
| Candidate Proposal | T594 S154 direct video level. |
| Files And ABI Surface | Shared X86-NXVM video advance returns lib_bool in place of void, Board-Base adapter and display test, manifests, records and sixteen artifacts. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. S152 owner revision for test widths. |
| Verification | Fixed x64 non-feedback differential and cost. VADP, CECG and video contracts. Cached dual release, both unit suites, x64 integration, six standard-speed x64 pairs, PE, manifest, documentation and LF checks. |
| Expected Markers | Matching phases, deadlines, IRQ levels and endpoints. Sixteen PE identities. No skipped cases. |
| Asset Needs | Existing firmware and private media copies as in S152. |
| Reporting Requirements | Executor owns build/t594-s154, 6 GiB, 180 minutes, inspect at 240 s idle. Hidden runs. |
| Stop Conditions | Guest divergence, unreviewed additional contract or unexpected inputs. |
| Exit Criteria | Verify levels, costs and release results. Review, clean, commit and push. |
| Original Owner Request | Optimize shared x86 work incrementally, compare six x64 machines at standard speed only. |
| Similar-Issue Sweep | Reset, disconnected sources, zero ticks, reassertion, CRTC mask and explicit bus observers. |
