# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S170 closed. S171 active. S170 closure f9b2f3b52.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| T594 S169 | [Machine boundary](../etc/evidence/t594-s169-writeback.md) accepted through P87. Closure 98aae98a7. |
| WHP delivery | [S170 AT](../etc/evidence/t594-s170-at.md) accepted through 53ba1698e. Owner authorized distinct host ISA and x87 profiles for six PCs subject to per-machine checks. Exact requirements remain mandatory when requested. |
| Qualification | [Receipts](../etc/evidence/t594-s170-at.json). Standalone 855, units 1,466 and 53 x64 integrations. P57 frozen. Five PCs remain S171, comparisons S172, V30 and publication S173. |
| Artifacts | 18 of 23 present. Sixteen software files, default AT WHP and one unqualified MyOB300 preview. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
| Owner decision | On 2026-12-14 the owner approved technical acceptance per S with full publication acceptance at S173. Keep six comparisons and all 23 releases mandatory. Retain the S169 preview recipe until production wiring replaces it. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T594 S171 Continuation. Five PC receivers. |
| Admission And Approval | Owner approved execution through WHP integration and separate host ISA and x87 compatibility with per-model disclosure. Technical acceptance per S. Full release acceptance at S173. Scoped commits and atomic delivery by target. |
| Objective | Reuse AT composition and common execution for MyOB300 first, then My5170, My5160, MyDeskPro386 and MyPC110. Qualify every row of the [five PC matrix](../proposals/m5-x86-execution-latency.md#s171-five-pc-receivers). |
| Reference Baseline | f9b2f3b52 [S170 AT](../etc/evidence/t594-s170-at.md). One qualified PC. Preserve its results and the MyOB300 preview pending replacement. |
| Files And ABI Surface | Shared owns common Core mechanisms and tests, selection and publication. NXVM owns PC composition, timing, Board data, integration, tests and evidence. Commit Shared before consuming PC changes. Refresh affected NXVM, MyNES and MyRaidenII releases by owner. Preserve Base API parity and P57. |
| Non-goals | No per-App backend logic, historical requirement waiver, fallback, private dependency, shadow CPU, RunOS, V30 port, comparison or x86 performance run. |
| Applicable Rules | NXVM guide, contributing, execution, documentation, architecture, coding, roadmap, UX and source policy. Apply [Machine contract](../design/ARCHITECTURE.md#machine-execution-contract) and proposal receiver matrix. |
| Verification | Check every row's timing, alias, fault, bus and interrupt requirements, including real firmware SMI handling and return where required. Pair actual software and VP runs. Check admission failures, x87, object reuse, imports, deployed controls, persistence, pause, resets, stop/restart, teardown and partial failures. Repeat affected standalone, strict, unit, x64 integration, PGO, deployment, hash, frozen, manifest, LF and docs gates. |
| Expected Markers | Program Manager and separately eleven Main icons, three Setup Enter responses, Starting PC DOS and Digitizer prompt. Verify real VP, explicit compatibility, original software and no missing gates. |
| Asset Needs | Existing firmware and overlay media. Ignored build/t594-s171-pcs scratch, 8 GiB, inspect after 300 seconds idle, 2 h per command. Preserve inputs, configuration and prior evidence. |
| Reporting Requirements | Report first receiver, milestones and blockers. Record provenance, actual diff, complexity, sweep, per-row evidence, hashes, behavior differences and unresolved requirements. |
| Similar-Issue Sweep | Trace all PC policies, shared links, clock and budget assumptions, SMI and power paths, aliases, quirks, release roots and failures for affected consumers. |
| Stop Conditions | Block the affected row on unproved mandatory behavior, mismatch, failed qualification or ambiguous identity. Collect independent evidence for remaining rows. Never publish a failed row. |
| Exit Criteria | Five qualified rows in addition to AT, verified deployments, common gates, scoped push and clean tree. Only then enter S172. Retain all 23 releases for S173. |
