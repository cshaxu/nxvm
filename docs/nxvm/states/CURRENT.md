# NXVM M5 status

M5 T598 S2 active. [Queue](QUEUE.md) lists the ordered product candidates.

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
| T597 | Closed through [S2](../history/M5-T597-memory-routing.md#s2-common-transaction-qualification). PC 0597 and [19 releases](../etc/evidence/t597-s2.md) verified. Shared routing and DMA preflight accepted. Preserve Soft timing, P57 and the [queued performance controls](QUEUE.md#pending-m5-product-work). |
| T598 S2 | [WHP exits and scheduling](../history/M5-T598-whp-io.md) production qualification. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T598 S2 after S1 P2. |
| Admission And Approval | Owner approval covers complete T598 and dynamic S planning. No exceptions. |
| Objective | Qualify same-page real-mode read translations for shipped Standard WHP while preserving fault, mapped memory and control semantics. |
| Non-goals | No ABI, timing, device model, wider addresses, RunOS, P57 or rules change. |
| Reference Baseline | [S1 controls](../etc/evidence/t598-s1.md), T597 PC 0597. |
| Candidate Proposal | [Ledger](../proposals/m5-whp-io-scheduling.md#convergence-ledger) A-D, one dependent production batch. |
| Files And ABI Surface | Shared WHP executor.c, tests, manifests and presets. NXVM version 0598, My5160, My5170, MyDeskPro386, default NXVM, MyOB300 and MyPC110. MyNES 0044 and MyRaidenII 0007 releases. NXVM evidence and state. No binary interface change. |
| Applicable Rules | Guide, contributing, execution, documentation, roadmap, architecture, coding, source policy and [precedence](../etc/evidence/t585-s6-pcic-memory.md). |
| Verification | Run dual GCC Release full units, native x64 integration, independent four components where supported, link parity, strict/static/negative, PGO and 16 manifests. Standard T596 S5 protocol, 19 PE and INI identities. Seven measured alternating pairs after warmup on matched product paths per S1. Review actual diff, P57, governance and LF. |
| Expected Markers | Zero skips or failures. Correct RAM and callback trace. Setup, AT prompt, echo, Window, Main, Word, DSTN prompts and desktop, lifecycle and both game controls per [T596](../etc/evidence/t596-s5.md). |
| Asset Needs | Coordinator owns ignored build/t598/s2, cached trees, 24 GiB, 2 h per command, inspect after 300 s inactivity. Reuse T596 licensed external inputs isolated per trial. No raw recorder. |
| Reporting Requirements | Report repair, tests, performance, code delta and publication. |
| Original Owner Request | Complete all T598 stages autonomously. |
| Similar-Issue Sweep | Check read and write flags, other pages, PE, remapped segments, I/O, DMA, register synchronization, diagnosis and product tails. |
| Stop Conditions | S1 gates, any missed callback, timing regression, frozen drift or missing verification block delivery. |
| Exit Criteria | All rows, product gain and separate controls verified. Publish by owner, audit, close and move to linear display. |
