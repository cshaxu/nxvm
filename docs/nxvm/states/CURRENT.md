# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S172 closed. S173 active. See [acceptance](../history/M5-T594-x86-execution-latency.md#s172---three-paired-comparisons).
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. Scope changed during S171. |
| T594 S169 | [Machine boundary](../etc/evidence/t594-s169-writeback.md) accepted through P87. Closure 98aae98a7. |
| WHP delivery | [S170 AT](../etc/evidence/t594-s170-at.md) accepted through 53ba1698e. On 2026-12-14 the owner restricted WHP integration to default NXVM, MyOB300 and MyPC110. Only these three have host ISA and x87 compatibility profiles. Exact requests remain mandatory. |
| S171 review | [Earlier six PC audit and diagnostic limits](../etc/evidence/t594-s171-receivers.md). MyOB300 and DSTN MyPC110 passed functional qualification. Only PC110 host service may request strict reload. Both PC110 providers are DSTN only. [Display history](../history/M5-T581-pc110-vdisplay.md). My5160, My5170, MyDeskPro386 and MyRaidenII remain software only. |
| S171 qualification | [MyOB300 and standalone](../etc/evidence/t594-s171-receivers.md#shared-checks-after-budget-carry) passed the staged desktop, Word and 857 earlier checks. [PC110 3 ms](../etc/evidence/t594-s171-receivers.md#three-millisecond-pc110-qualification) passed 12 cold PIT traces, empty CMOS, three staged boots and eight repeated F12 cycles. [Cleanup](../etc/evidence/t594-s171-receivers.md#worker-failure-and-final-release) exercised both products. Both PGO profiles refreshed. Both specialized gates passed. |
| Qualification | [Receipts](../etc/evidence/t594-s170-at.json). Standalone 855, units 1,466 and 53 x64 integrations. P57 frozen. See [S171](../etc/evidence/t594-s171-receivers.md#deployment) for replacement builds. S172 and S173 results below supersede these earlier totals. |
| Artifacts | 19 deployed and hash checked. Sixteen software files and three WHP builds. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| S172 first series | [Three x64 pairs](../etc/evidence/t594-s172-pairs.md) measured without PGO and on published products. Keep AT echo and PC110 pre-DOS regressions open. Attribution and behavioral review remain. |
| S172 input | [AT echo and OB300 DIR](../etc/evidence/t594-s172-input.md). Published x64 DIR median 1546 ms Soft and 203 ms WHP. AT echo delay persists with finer sampling. |
| S172 profiling | [Worker and previous builds](../etc/evidence/t594-s172-spans.md). Keep slower PC110 Soft and AT WHP samples. Diagnostic timing cannot yet bound counter overhead. |
| S172 controls | [Fixed work](../etc/evidence/t594-s172-controls.md) showed faster WHP compute and direct RAM, slower port and text VRAM loops. Keep timing perturbation separate from product results. |
| S172 correctness hold | [Device order](../etc/evidence/t594-s172-order.md). AT WHP returned unintended fixed-disk sectors despite the DOS prompt. See the [PIO repair and repeat](../etc/evidence/t594-s172-pio.md). Both links passed. Deployed all three AT files from bf1e7fe2b and reconciled all 19 hashes. The [paired review](../etc/evidence/t594-s172-review.md) resolves the extra floppy traffic under controlled tick changes. Retain input and performance regressions for T review. |
| S173 verification | [Release audit](../etc/evidence/t594-s173-audit.md). MyRaidenII fec27ab8c and a2ad03cc8. All 19 release hashes, three WHP products and six PC Soft checkpoints verified. 736 and 730 units, 60 integrations, 857 independent checks. |
| Performance | S173 first DIR 1500 ms x64 and 1953 ms x86 on deployed MyOB300 Soft. The one-second target remains unmet. Preserve prescribed timing. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| Owner decision | On 2026-12-14 the owner approved technical acceptance per S with full publication acceptance at S173. The later three-product decision supersedes the six-pair and 23-file plan. Require three paired reports and all 19 releases. S171 replaced the preview with production wiring. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S173 continuation. Final lifecycle and release audit. |
| Admission And Approval | Owner authorized integration through delivery and scoped master pushes. S172 three pairs accepted through 6861fb68e. Preserve Soft timing. |
| Objective | Retain MyRaidenII resources on failure, qualify retry and reconcile the 19 final releases. |
| Reference Baseline | S170 to S172 receipts, AT bf1e7fe2b and S171 unchanged products. MyRaidenII 0007 software startup digest db1f73fa40511ae0 at 2000000 instructions. |
| Candidate Proposal | [S173](../proposals/m5-x86-execution-latency.md#s173-lifecycle-and-publication). MyRaidenII owner repairs and tests teardown, publishes its pair separately. NXVM verifies all lifecycle and release gates then reviews T closure. |
| Files And ABI Surface | MyRaidenII core Board, Machine, Product composition, owner tests, build registration, documentation and 0007 pair. App-local status propagation only. NXVM owns cross-product checks and records. No public Machine ABI or P57 edits. |
| Non-goals | No V30 hardware execution, additional ports, timing changes, gameplay qualification or speed tuning. |
| Applicable Rules | Product guides, contributing, execution, documentation, architecture, coding, roadmap, UX and source policy. |
| Verification | Partial acquisition, failed teardown, retry, single finalization, audio wake, reset and restart. Both widths startup and Console. Three real VP failure and recovery checks. Full units, integrations, strict, standalone, links and release matrix per proposal. |
| Expected Markers | Selected-set digest, six software PC checkpoints, both games, three WHP endpoints, no extra or missing artifacts. |
| Asset Needs | Existing local assets and isolated copies under ignored build/t594-s173-audit. Allow 16 GiB and 2 h per command. Inspect after 300 seconds idle. |
| Reporting Requirements | Record ownership, exact failure and retry, checks and hashes per variant, paired results, inherited DIR budget, remaining risks, remote commit and clean tree. |
| Original Owner Request | Deliver WHP for default AT, MyOB300 and DSTN MyPC110. Retain all eight software pairs and verify 19 releases. |
| Similar-Issue Sweep | Inspect all creation unwind and normal destruction callers, audio cancellation and join order. Audit every product link. |
| Stop Conditions | Block on lost ownership, stale callback, unexplained divergence, skipped test or unqualified artifact. |
| Exit Criteria | Require S173 and inherited T gates, truthful technical and publication review, no silent fallback. |
