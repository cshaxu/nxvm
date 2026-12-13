# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S99 closed. S100 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S99 [HDC service delivery](../etc/evidence/t594-s99-hdc.md). Shared b20fee1bb. |
| Qualification | S99 both widths, 1,435 unit and 96 integration passed without skips. Both MyOB300 receivers reached Program Manager. [Receipts](../etc/evidence/t594-s99-hdc.json). |
| Artifacts | PC dd9897121, MyNES 90046c97a, MyRaidenII 4bf307595. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S98 idle advance medians fell 36.81% x64 and 19.83% x86. Whole-system speedup unproven. The original DOS budget remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

- Identifier and mode: NXVM M5 T594 S100, single executor and reviewer.
- Admission and approval: standing latency work after S99.
- Objective: distinguish boot, per-key, directory enumeration and prompt delay on deployed PE files.
- Non-goals: no product change, DOS interception or comparison to an unmatched workload.
- Reference baseline and candidate proposal: 64da982bb, S13 packaged DOS timing and T591 S4.
- Files and ABI surface: private probe and NXVM records only.
- Applicable rules: guide, execution, architecture, coding, documentation, source policy and UI.
- Verification and expected markers: both S99 SHA-256 identities, guest DOS marker, CONFIG.SYS entry then new prompt, pause and unchanged master.
- Asset needs: owner System Card and private read-only DOS fixture from the C disk.
- Reporting requirements: executor owns build/t594-s100, 512 MiB, 145 s per boot, 120 s idle limit and 900 s batch. Kill-on-close child job.
- Stop conditions: changed inputs, wrong desktop or unverified endpoints.
- Exit criteria: identify dominant phase and budget gap, archive hashes and timings, clean and push.
- Original owner request: optimize underlying execution and retain actual DOS responsiveness criteria.
- Similar-issue sweep: boot versus command response and width consistency.
