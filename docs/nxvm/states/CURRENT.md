# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S163 closed. S164 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S163 [Rational clock](../etc/evidence/t594-s163-clock.md). |
| Qualification | S163 both widths, 1,435 unit and 48 x64 integration passed without skips. [Receipts](../etc/evidence/t594-s163-clock.json). |
| Artifacts | PC 96ddc6dd7, MyNES a5b9c44b7, MyRaidenII 4182ba3b4. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S164. NXVM research. |
| Admission And Approval | Standing owner approval for sequential generic performance research at 215403c0a. |
| Objective | Assess a parallel x86-whp backend against the six PC profiles, common time, devices and debug. |
| Non-goals | No published ABI, production, firmware, guest timing, asset or x86 performance changes. |
| Reference Baseline | 215403c0a and the [release decision](../etc/evidence/t594-s163-clock.md). |
| Candidate Proposal | T594 S164 Windows Hypervisor Platform feasibility. |
| Files And ABI Surface | NXVM records, private x64 WHP probe, no public changes. |
| Applicable Rules | Guide, execution, contributing, architecture, coding, documentation, source policy and roadmap. |
| Verification | Read Microsoft WHP contracts and map current owners. Query local capability and test isolated real-mode CPU and x87 if available. Documentation and LF gates. |
| Expected Markers | Explicit host result, compatibility limits and bounded design. |
| Asset Needs | No external guest assets. Self-authored minimal guest only. |
| Reporting Requirements | Hidden build/t594-s164, 2 GiB, 60 minutes, inspect 120 s idle. |
| Stop Conditions | Architectural mismatch, unexplained material loss, or production scope required. |
| Exit Criteria | Report feasibility and proposed sequence, record limits, review and push. |
| Original Owner Request | Investigate x86-whp as a parallel hardware CPU and FPU component. |
| Similar-Issue Sweep | Check port and memory exits, interrupts, pacing, historical ISA and x87 behavior. |
