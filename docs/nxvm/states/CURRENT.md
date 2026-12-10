# M5 T594 - Shared x86 execution architecture and latency

S25 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; S26 is active for the selected timing simplification.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| Latest release | S24 release 5664dfa91; Shared c55e150b3, MyNES 7a0ba2ca0, MyRaidenII 6993f5108. Sixteen EXEs remain current and unchanged by S25 research. |
| Latest research | S25 delivery 35470958b, pushed. [Research](../etc/evidence/t594-s25-timing-work-research.md) and [receipt](../etc/evidence/t594-s25-timing-work-research.json) account for checkpoint consumers, timing side effects and exact candidate disposition. |
| Active implementation | S26 installs the screened reduction: skip legacy prefix preparation unused by the 386 ledger and remove the always-complete primary transfer-plan wrapper. Actual production +12/-25, net -13; no API/state or App/Lib/Emulator source change. Sixteen artifacts and both widths' 716 unit/48 integration tests pass; scoped delivery and coordinator closure remain. |
| Proof and limits | Both widths pass 4,194,304 differential cases per draft and real CPU/Core fixed-work checks. Production-section no-PGO RAM cycles change -4.19% x64/-8.00% x86; ROM results range -1.40% to +3.13%. All regressions retained. No new Windows/RDP or release qualification in S25. |
| Preserved contracts | Complete CPU entry snapshots, task-switch checkpoints, evaluator ordering and repeat-reset side effects remain necessary. Timing values, guest ticks and final state stay unchanged. |
| Remaining objective | Windows desktop icon population and general execution latency remain open. S24's single native x64 icon phase was 14.094 seconds; local S25 work cannot establish a new desktop result. |
| Scratch | All S25/S26 processes exited; evidence retained and formal preview/apply removed 256 files/181,953,697 bytes. No user media/configuration changed. Stable caches and older native-probe inputs remain. |

## S26 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M5 T594 S26 after accepted S25; one-session coordinator/executor roles. |
| Admission And Approval | Owner's standing automatic optimization implementation, release and acceptance; coordinator admission 2026-12-10. Implement only the S25 screened generic reduction. |
| Objective | Remove legacy timing preparation unconsumed by the 386 ledger and the always-complete primary transfer wrapper; qualify the actual desktop receiver and deliver sixteen coherent current-version EXEs. |
| Non-goals | No checkpoint removal, timing downgrade, profile-specific product bypass, new API/state, alternate executor, Lib/Emulator or App source edits; no claim that this batch alone resolves Windows performance. |
| Reference Baseline | Clean 6360fe512; S25 research 35470958b and exact candidate in its receipt; S24 release 5664dfa91 remains the reference for native receiving. |
| Candidate Proposal | [T594 proposal](../proposals/m5-x86-execution-latency.md), S26; [S25 design](../etc/evidence/t594-s25-timing-work-research.md) and [candidate ledger](../etc/evidence/t594-candidate-disposition.md). |
| Files And ABI Surface | Shared src/x86-core/cpu/cpu_timing_model.c and source manifest; estimated +12/-25 net -13 production lines. Existing tests reused, no new API or state. NXVM governance/evidence and all sixteen artifacts across NXVM, MyNES and MyRaidenII; each commit has one target. |
| Applicable Rules | NXVM guide/CONTRIBUTING, EXECUTION role/packet/delivery/artifact rules, ARCHITECTURE and CODING with their skills, DOCUMENT, NXVM architecture/source layout/roadmap/queue and source policy. Preserve one timing owner, direct family semantics, source vocabulary, restart/observation/ordering and exact guest work. |
| Verification | Compare actual source to archived patch; verify manifest and static boundaries. Cached x64/x86 complete unit and integration routes include all primary/legacy/prefix/protected/fault/repeat tests. Build and publish all sixteen products using the existing stable trees and cache. Matched native x64 reference/candidate icon checkpoint with CPU/wall and lifecycle, original media hashes and exact EXE identity. The first pair regresses; after suites finish, repeat once in reversed order with process-cycle checkpoints to investigate rather than discard the adverse result. Record unavailable physical RDP/native x86 evidence separately. |
| Expected Markers | Existing suite predicates pass, manifest valid, actual icon digest a28eca09 and pause/resume/exit correct, all sixteen PE/version/hash checks match deployed products, no unexpected source/test/config changes, pushed target-scoped deliveries and clean worktree. |
| Asset Needs | Existing approved external firmware/media only; original user INIs/CMOS/disks unchanged. Scratch build/t594-s26 plus transferred build/t594-s25 owned by this session, 1 GiB cap, build/unit steps at most 900 s, integration at most 600 s, native case at most 330 s. Hidden pollable background work; no-progress 120 s except buffered aggregate steps with inspected live children. Preserve stable caches. |
| Reporting Requirements | Explain actual diff and retained mechanisms, report full verification and adverse results honestly, all sixteen source/version/hash identities, native versus physical coverage, and safe cleanup. No test-count inflation or universal speedup claim. |
| Stop Conditions | Stop delivery on semantic/result/tick mismatch, failed required tests or stale artifact; diagnose rather than weaken assertions or warning policy. Revise packet for any new source/API owner. Do not restart live builds because output is buffered. |
| Exit Criteria | Exact selected implementation, full cached dual-width qualification, native receiving, sixteen verified deployed artifacts, similar-path/actual-diff review, archived evidence, scoped commit/push, coordinator acceptance/closure and clean workspace. Clean S25/S26 scratch only after owned processes exit and evidence is retained. |
| Original Owner Request | Continue generic execution optimization automatically; Windows desktop icon population is the worst remaining experience. Accept meaningful simplification and reduced work without hiding regressions; publish all sixteen receivers. |
| Similar-Issue Sweep | Confirm only the primary transfer wrapper is always complete; string plans, failed evaluator side effects, complete CPU entry and task checkpoints retain their distinct semantics. Inspect all legacy-prefix result consumers and production/test references to the removed helper. |
