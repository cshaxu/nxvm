# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S171 closed. S172 active. See [acceptance](../history/M5-T594-x86-execution-latency.md#s171---two-pc-receivers).
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. Scope changed during S171. |
| T594 S169 | [Machine boundary](../etc/evidence/t594-s169-writeback.md) accepted through P87. Closure 98aae98a7. |
| WHP delivery | [S170 AT](../etc/evidence/t594-s170-at.md) accepted through 53ba1698e. On 2026-12-14 the owner restricted WHP integration to default NXVM, MyOB300 and MyPC110. Only these three have host ISA and x87 compatibility profiles. Exact requests remain mandatory. |
| S171 review | [Earlier six PC audit and diagnostic limits](../etc/evidence/t594-s171-receivers.md). MyOB300 and DSTN MyPC110 passed functional qualification. Only PC110 host service may request strict reload. Both PC110 providers are DSTN only. [Display history](../history/M5-T581-pc110-vdisplay.md). My5160, My5170, MyDeskPro386 and MyRaidenII remain software only. |
| S171 qualification | [MyOB300 and standalone](../etc/evidence/t594-s171-receivers.md#shared-checks-after-budget-carry) passed the staged desktop, Word and 857 earlier checks. [PC110 3 ms](../etc/evidence/t594-s171-receivers.md#three-millisecond-pc110-qualification) passed 12 cold PIT traces, empty CMOS, three staged boots and eight repeated F12 cycles. [Cleanup](../etc/evidence/t594-s171-receivers.md#worker-failure-and-final-release) exercised both products. Both PGO profiles refreshed. Both specialized gates passed. |
| Qualification | [Receipts](../etc/evidence/t594-s170-at.json). Standalone 855, units 1,466 and 53 x64 integrations. P57 frozen. See [S171](../etc/evidence/t594-s171-receivers.md#deployment) for replacement builds. Three pairs remain S172, lifetime and publication audit S173. |
| Artifacts | 19 deployed and hash checked. Sixteen software files and three WHP builds. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| S172 first series | [Three x64 pairs](../etc/evidence/t594-s172-pairs.md) measured without PGO and on published products. Keep AT echo and PC110 pre-DOS regressions open. Attribution and behavioral review remain. |
| S172 input | [AT echo and OB300 DIR](../etc/evidence/t594-s172-input.md). Published x64 DIR median 1546 ms Soft and 203 ms WHP. AT echo delay persists with finer sampling. |
| S172 profiling | [Worker and previous builds](../etc/evidence/t594-s172-spans.md). Keep slower PC110 Soft and AT WHP samples. Diagnostic timing cannot yet bound counter overhead. |
| S172 controls | [Fixed work](../etc/evidence/t594-s172-controls.md) showed faster WHP compute and direct RAM, slower port and text VRAM loops. Keep timing perturbation separate from product results. |
| S172 correctness hold | [Device order](../etc/evidence/t594-s172-order.md). AT WHP returned unintended fixed-disk sectors despite the DOS prompt. See the [PIO repair and repeat](../etc/evidence/t594-s172-pio.md). Both links passed. Deployed all three AT files from bf1e7fe2b and reconciled all 19 hashes. The [paired review](../etc/evidence/t594-s172-review.md) resolves the extra floppy traffic under controlled tick changes. Retain input and performance regressions for T review. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| Owner decision | On 2026-12-14 the owner approved technical acceptance per S with full publication acceptance at S173. The later three-product decision supersedes the six-pair and 23-file plan. Require three paired reports and all 19 releases. S171 replaced the preview with production wiring. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S172 continuation. Three x64 pairs. |
| Admission And Approval | Owner authorized through integration, scoped commits and fast-forward publication. S170 and S171 passed their recorded gates. The owner's 2026-12-14 authorization for all WHP compatibility corrections covers the AT PIO divergence discovered on 2026-12-15. Preserve Soft timing. |
| Objective | Compare AT, MyOB300 and DSTN MyPC110 at confirmed Standard. Separate behavior, cost and fidelity. |
| Reference Baseline | S170 and S171 receipts, current and previous binaries. Distinguish the MyOB300 preview and absent prior PC110 WHP. |
| Candidate Proposal | [S172](../proposals/m5-x86-execution-latency.md#s172-three-paired-comparisons). A freeze inputs, B measure and attribute, C reconcile all three reports. |
| Files And ABI Surface | NXVM owns ignored probes, test drivers and reports. Revision on 2026-12-15 admits only NXVM default AT INT 13h final read and write completion, its paired regression, build checks and three replacement AT releases. No ABI change. Admit Shared separately before any common instrumentation. |
| Non-goals | No tuning, new products, Soft timing relaxation, x86 comparison, frozen edits or other release replacement. |
| Applicable Rules | NXVM guide, contributing, execution, documentation, architecture, coding, roadmap, UX and source policy. |
| Verification | Run serially on one host with fresh overlays, matched inputs and recorded environment. One warm-up per side then three pairs alternating Soft first, WHP first, Soft first. Complete no-PGO before published runs. Keep outliers. Record invalid runs separately and repeat the pair. Verify hashes before and after. Require correct back-to-back CHS reads, overlay write/read, status and payloads on both links, x64 integration, both unit and strict matrices, refreshed AT hashes, lifecycle, deployment and paired rerun. Sweep both transfer directions and controller ownership. |
| Expected Markers | DOS A prompt and echo, Program Manager and all eleven Main icons separately, Starting PC DOS and Digitizer separately. Compare controls, IRQ, DMA, faults and timing. |
| Asset Needs | Existing firmware and media, isolated copies in ignored build/t594-s172-pairs, 8 GiB, 2 h per command. Inspect after 300 seconds idle. |
| Reporting Requirements | Raw samples, median, range, paired deltas, timer resolution, host CPU, input response, disjoint spans, exit reasons, overhead, residual and unavailable measures. Retain first DIR and extra floppy traffic. |
| Original Owner Request | Complete WHP integration for the three approved products. Retain all Soft profiles and 19 files. |
| Similar-Issue Sweep | Compare compute, I/O, memory, device, scheduling, display and host paths. Separate Console, Window, lifecycle and diagnostic runs. |
| Stop Conditions | Block on mismatched work, missing endpoints, unconfirmed speed, input mutation or unexplained divergence. No conclusions from overlapping S171 runs. |
| Exit Criteria | Accept all three paired reports in both configurations after scoped delivery and clean review. Then admit S173 lifecycle and release audit. |
