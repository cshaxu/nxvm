# NXVM M5 status

M5 T599 S1 active. [Queue](QUEUE.md) lists the ordered product candidates.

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
| T598 | [WHP exits and scheduling](../history/M5-T598-whp-io.md) closed through S2. PC 0598 [qualification](../etc/evidence/t598-s2.md) complete. Preserve scalar and idle limitations. |
| T599 S1 | [Linear display qualification](../history/M5-T599-linear-display.md). |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | New M5 T599 S1 after T598 S2 P6. |
| Admission And Approval | Owner approves next two queued prerequisites. Second task, no exceptions. |
| Objective | Qualify a mapped linear display prototype through real Machine, Emulator, Window and a full-refresh oracle. |
| Non-goals | No production API or release change, driver, PCI, legacy VRAM shortcut, RunOS, x87 or frozen edit. |
| Reference Baseline | abe118149, [read costs](../etc/evidence/t598-s2.md), [linear writes](../etc/evidence/t596-s2.md). |
| Candidate Proposal | [Linear display](../proposals/m5-linear-display.md) including owner requirements. |
| Files And ABI Surface | NXVM diagnostic test sources, CMake test registration, proposal, evidence and governance. No ABI change. |
| Applicable Rules | Guide, contributing, execution, documentation, roadmap, architecture, coding, source policy and [precedence](../etc/evidence/t585-s6-pcic-memory.md). |
| Verification | GCC Release full units both widths, x64 integration, strict gates, native WHP pixels, device oracle, dirty and routed controls, P57, 19 unchanged hashes, LF, governance. |
| Expected Markers | No lost updates, stale publication or steady mapped device exits. Verified visible client pixels, sparse savings, input tails and explicit limits. |
| Asset Needs | Coordinator owns build/t598/display and cached builds, 12 GiB. 2 h per command, check after 300 s inactivity. No media or recorder. |
| Reporting Requirements | Report modes, lifecycle, limits, costs and reproduction. |
| Original Owner Request | Second WHP and RunOS prerequisite. |
| Similar-Issue Sweep | VP, host, DMA and software writes, slot rotation, delayed consumer, mode, invalidation, reset and teardown. Preserve routed VGA. |
| Stop Conditions | Failed checks, incorrect pixels, unproved ownership, input regression, missing window or frozen drift. |
| Exit Criteria | NXVM prototype, verified evidence and closure commits with remote equality. Split if a separate production change becomes necessary. |
