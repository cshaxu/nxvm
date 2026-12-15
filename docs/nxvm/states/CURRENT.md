# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S170 closed. S171 active. S170 closure f9b2f3b52.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. T594 S171 remains active. |
| T594 S169 | [Machine boundary](../etc/evidence/t594-s169-writeback.md) accepted through P87. Closure 98aae98a7. |
| WHP delivery | [S170 AT](../etc/evidence/t594-s170-at.md) accepted through 53ba1698e. On 2026-12-14 the owner restricted WHP integration to default NXVM, MyOB300 and MyPC110. Only these three have host ISA and x87 compatibility profiles. Exact requests remain mandatory. |
| S171 review | [Earlier six PC audit and diagnostic limits](../etc/evidence/t594-s171-receivers.md). MyOB300 and DSTN MyPC110 passed functional qualification. Only PC110 host service may request strict reload. Both PC110 providers are DSTN only. [Display history](../history/M5-T581-pc110-vdisplay.md). My5160, My5170, MyDeskPro386 and MyRaidenII remain software only. |
| S171 local checks | [MyOB300 and standalone](../etc/evidence/t594-s171-receivers.md#shared-checks-after-budget-carry) passed the staged desktop, Word and 857 earlier checks. [PC110 3 ms](../etc/evidence/t594-s171-receivers.md#three-millisecond-pc110-qualification) passed 12 cold PIT traces, empty CMOS, three staged boots and eight repeated F12 cycles. [Cleanup](../etc/evidence/t594-s171-receivers.md#worker-failure-and-final-release) exercised both products. Both PGO profiles refreshed. Both specialized gates passed. |
| Qualification | [Receipts](../etc/evidence/t594-s170-at.json). Standalone 855, units 1,466 and 53 x64 integrations. P57 frozen. See [S171](../etc/evidence/t594-s171-receivers.md#deployment) for replacement builds. Three pairs remain S172, lifetime and publication audit S173. |
| Artifacts | 19 deployed and hash checked. Sixteen software files and three WHP builds. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| Owner decision | On 2026-12-14 the owner approved technical acceptance per S with full publication acceptance at S173. The later three-product decision supersedes the six-pair and 23-file plan. Require three paired reports and all 19 releases. S171 replaced the preview with production wiring. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S171 Continuation. Two remaining WHP products. |
| Admission And Approval | Owner approved execution through WHP integration on 2026-12-14, now limited to the three named products, and separate host ISA and x87 compatibility with per-model disclosure. Owner authorizes WHP compatibility changes within scope. Preserve prescribed Soft timing. Only PC110 currently requests strict reload and bounded polling. Technical acceptance per S. Full release acceptance at S173. Scoped commits and atomic delivery by target. |
| Objective | Reuse AT composition and common execution for MyOB300 first, then MyPC110. Qualify the [two remaining products](../proposals/m5-x86-execution-latency.md#s171-two-pc-receivers). |
| Reference Baseline | f9b2f3b52 [S170 AT](../etc/evidence/t594-s170-at.md). One qualified PC. Preserve its results and the MyOB300 preview pending replacement. |
| Candidate Proposal | [T594](../proposals/m5-x86-execution-latency.md#three-pc-whp-delivery). Shared release policy and common mechanisms first, then NXVM composition, validation and publication by owner. |
| Files And ABI Surface | Shared owns common Core mechanisms and tests, selection and publication. NXVM owns PC composition, timing, Board data, integration, tests and evidence. Commit Shared before consuming PC changes. Refresh affected NXVM, MyNES and MyRaidenII releases by owner. Preserve Base API parity and P57. |
| Non-goals | No per-App backend logic, historical requirement waiver, fallback, private dependency, shadow CPU, RunOS, V30 port, comparison or x86 performance run. |
| Applicable Rules | NXVM guide, contributing, execution, documentation, architecture, coding, roadmap, UX and source policy. Apply [Machine contract](../design/ARCHITECTURE.md#machine-execution-contract) and proposal receiver matrix. |
| Verification | Check every row's timing, alias, fault, bus and interrupt requirements, including real firmware SMI handling and return where required. Pair actual software and VP runs. Check admission failures, x87, object reuse, imports, deployed controls, persistence, pause, resets, stop/restart, teardown and partial failures. Repeat affected standalone, strict, unit, x64 integration, PGO, deployment, hash, frozen, manifest, LF and docs gates. |
| Expected Markers | Program Manager and separately eleven Main icons, Starting PC DOS and Digitizer prompt. Retain three DOS Setup Enter responses as Soft regressions only. Verify real VP, explicit compatibility, original software and no missing gates. |
| Asset Needs | Existing firmware and overlay media. Ignored build/t594-s171-pcs scratch, 8 GiB, inspect after 300 seconds idle, 2 h per command. Preserve inputs, configuration and prior evidence. |
| Reporting Requirements | Report first receiver, milestones and blockers. Record provenance, actual diff, complexity, sweep, per-row evidence, hashes, behavior differences and unresolved requirements. |
| Original Owner Request | Execute through WHP integration. Owner revision on 2026-12-14 after P1 limits WHP to NXVM, MyOB300 and MyPC110. Retain the software releases and historical findings. |
| Similar-Issue Sweep | Trace all PC policies, shared links, clock and budget assumptions, SMI and power paths, aliases, quirks, release roots and failures for affected consumers. |
| Stop Conditions | Block the affected row on unproved mandatory behavior, mismatch, failed qualification or ambiguous identity. Collect independent evidence for remaining rows. Never publish a failed row. |
| Exit Criteria | Two qualified rows in addition to AT, verified deployments, common gates, scoped push and clean tree. Only then enter S172. Retain all 19 releases for S173. |
