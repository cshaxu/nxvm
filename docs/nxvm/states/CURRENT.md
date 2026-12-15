# NXVM M5 status

M5 T595 S1 active. [Queue](QUEUE.md) retains the other candidates.

| Task | Disposition |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. Scope changed during S171. |
| T594 | Stage closed by owner on 2026-12-15 through [S173](../history/M5-T594-x86-execution-latency.md#s173---release-and-stage-closure). [Three WHP pairs](../etc/evidence/t594-s172-review.md) and [19 releases](../etc/evidence/t594-s173-audit.md) accepted. The [MyOB300 Soft budget](QUEUE.md#myob300-soft-first-dir) remains unmet on both widths. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| T595 S1 | WHP execution and display performance. Measure before production changes. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | New M5 T595 S1 after T594 stage closure a5793a824. |
| Admission And Approval | Owner approved the WHP performance project and autonomous execution on 2026-12-15. S1 is diagnostic only. No exceptions. |
| Objective | Audit the entire [performance ledger](../proposals/m5-whp-performance.md#convergence-ledger), reproduce the PIO and VRAM costs and rank actionable work. |
| Non-goals | No production changes or tuning in S1. No RunOS, new hardware ports, Soft timing changes or public API drift. |
| Reference Baseline | a5793a824 and T594 S172 controls, worker spans and corrected AT firmware. S173 approved inventory. |
| Candidate Proposal | [WHP performance](../proposals/m5-whp-performance.md). S1 consumes the baseline of all rows. |
| Files And ABI Surface | NXVM planning, state, history and evidence only. Local measurement probes in ignored scratch. Read Shared components without editing them. |
| Applicable Rules | NXVM guide, contributing, execution, documentation, roadmap, architecture, coding, UX and source policy. |
| Verification | Serial Standard x64 fixed work with warm-up and alternating repeats. Distinguish worker time, VP, completion and display. Inspect matched guest checkpoints, probe overhead, full dual-width unit suites, governance, LF and P57. |
| Expected Markers | MARK0 through MARK5 with arithmetic and memory checks, 40000 port reads and 40000 text stores. Pause and normal exit. |
| Asset Needs | Local project BIOS and generated probe only. build/t595-whp owned by NXVM. 4 GiB, 2 h per command, inspect after 300 s without progress. Preserve receipts before scoped cleanup. |
| Reporting Requirements | Confirm brief, report baseline and attribution, revise candidate order with evidence, then report pushed result and limitations. |
| Original Owner Request | Resolve WHP performance, especially port and display paths, before returning to RunOS. |
| Similar-Issue Sweep | Audit scalar and string I/O, MMIO, direct memory, mapping, timer, IRQ and presentation callers across three PCs. No defect repair in this S. |
| Stop Conditions | Stop claims on input drift, missed markers, lost events, unconfirmed speed, inconsistent attribution or failed gates. |
| Exit Criteria | Reproducible raw baseline, bounded attribution and a disposition for every S1 ledger row, ranked next experiment, checks and clean pushed review. |
