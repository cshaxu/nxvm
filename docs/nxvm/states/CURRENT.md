# NXVM M5 status

M5 T597 S1 active. [Queue](QUEUE.md) lists the ordered product candidates.

| Task | Disposition |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. Scope changed during S171. |
| T594 | Stage closed by owner on 2026-12-15 through [S173](../history/M5-T594-x86-execution-latency.md#s173---release-and-stage-closure). [Three WHP pairs](../etc/evidence/t594-s172-review.md) and [19 releases](../etc/evidence/t594-s173-audit.md) accepted. The [MyOB300 Soft budget](QUEUE.md#myob300-soft-first-dir) remains unmet on both widths. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| M5 Td S188 | Governance complete. Reviewed Shared 647d9cd3c, [tool order](../../rules/EXECUTION.md#command-and-automation-tools) and matching examples after S187. Zero tracked Python or PowerShell scripts, 66 local matches under T595 at inventory. Kept prior evidence and in-flight verification. Migrated remaining checks and receipts to CMD and Node. Checked both Release graphs, three governance gates, LF and P57. No numeric T, artifact or validation change. [Throughput study](QUEUE.md#verification-throughput-study) separate. |
| T595 | Closed through [S13](../history/M5-T595-whp-performance.md#s13-final-reconciliation). [Three Standard comparisons](../etc/evidence/t595-s13.md) and [19-file audit](../etc/evidence/t595-s13-audit.md) verified. Retain the [execution and presentation limits](TODO.md), original Soft timing and P57. No RunOS admission. |
| T596 | Closed through [S5](../history/M5-T596-memory-mapping.md#s5-final-qualification). PC 0596 delivered. [Local GPA transitions](../etc/evidence/t596-s4.md) and [19-file qualification](../etc/evidence/t596-s5.md) accepted. Retain routed historical video, Soft timing, P57 and [remaining limits](TODO.md). |
| M5 Td S190 | Owner withdrew [former product entries 1, 2, 3 and 5](QUEUE.md#withdrawn-product-candidates) on 2026-12-15. At that point only x87 remained pending. Reviewed the list at 16a337fe1, proposal links, roadmap and historical budget. Governance, LF and P57 passed. No numeric admission or release change. |
| M5 Td S191 | Owner queued [three Shared candidates](QUEUE.md#pending-m5-product-work) ahead of independent x87 on 2026-12-15. Reviewed S190, transferred scoped debt and checked proposal links, governance, LF and P57. No numeric admission or release change. |
| T597 S1 | [Memory routing](../history/M5-T597-memory-routing.md) baseline. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | New M5 T597 S1 after T596 S5 P2 and Td S191 P1. |
| Admission And Approval | Owner authorized continuous T597 delivery 2026-12-15. No exceptions. |
| Objective | Reproduce S39 on current Base. Establish A through D baseline and repair boundary. |
| Non-goals | No product, ABI, frozen tree, guest or timing edits. |
| Reference Baseline | 0bdfa6568 and [S39](../etc/evidence/t582-s39-execution-convergence.md). |
| Candidate Proposal | [Coverage ledger](../proposals/m5-memory-routing-correctness.md#convergence-ledger). |
| Files And ABI Surface | NXVM proposal, queue, Current, history and evidence. Ignored diagnostic only. |
| Applicable Rules | Guide, contributing, execution, documentation, roadmap, architecture, coding and source policy. |
| Verification | Probe actual backing, reads, provider order and callbacks. Both full unit suites, deployed audit, P57, LF and governance. |
| Expected Markers | Identify reproducible placement or callback deviations. Zero unit failures or skips. |
| Asset Needs | Coordinator owns build/t597, cached Release trees, 8 GiB, 2 h per command. Inspect after 300 s without progress. No recorder. |
| Reporting Requirements | Report observed routes, remaining assumptions and handoff. |
| Original Owner Request | Admit and complete T597 with dynamic S planning. |
| Similar-Issue Sweep | Check raw, decoded, alias, priority, direct, reset, DMA, observe, errors and bounds. |
| Stop Conditions | Unresolved semantics, unproved direct access, failed gates or frozen drift block delivery. |
| Exit Criteria | Baseline dispositions reviewed, evidence pushed with next scoped brief. |
