# M5 T594 - Shared x86 execution architecture and latency

S33 is accepted and closed at `5a6806f18`. S34 is active; T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Research closure](../etc/evidence/t594-s33-closure.md) |
[Receiving design](../etc/evidence/t594-s33-implementation-review.md)

## S34 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S34, one-session coordinator/executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under owner's standing authorization to implement useful generic optimization and automatically qualify/accept subsequent S tasks. S33 accepted; no new public contract. |
| Objective | Implement and jointly qualify the five S33 screened CPU designs; preserve all documented fault/publication boundaries and distinguish structural benefit from measured throughput. |
| Non-goals | No Lib/Emulator changes, new CPU API/state/framework, App-specific execution path, media/INI/CMOS changes, or repeated per-opcode boot benchmark. |
| Reference Baseline | S33 closure 5a6806f18; unchanged S32 production and sixteen release artifacts. |
| Candidate Proposal | T594 S34 receiving plan and t594-s33-implementation-review.md; five archived patches, +49/-109 estimated production lines. |
| Files And ABI Surface | Shared src/x86-core/cpu/cpu_instructions.c, affected existing test/x86-core CPU tests and manifests. NXVM task evidence. All eight consumers (NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES, MyRaidenII) receive dual-width artifacts under their target commits; no public ABI change. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout and source policy; coding/architecture governance skills. One execution/translation/bus owner, Lib Types vocabulary, existing test fixture ownership, LF and target-scoped commits. |
| Verification | Existing stack/paging/fault/transfer/V30, integer divide, flags/prefix, bit/LOCK/prefetch and port/string tests in both architectures; minimal cold BA and permission trailing-byte/page-split regressions. Check manifests/dependencies/docs/LF and actual diff. Compare combined fixed work without PGO and final state/ticks, explicitly accounting for corrected BA/permission service. Then cached full dual-width unit/integration qualification, PGO release separately, all sixteen EXEs verified for PE/version/hash and deployed identity. Accumulated Windows receiving uses existing bounded probes; unexecuted desktop/RDP cases remain explicit. |
| Expected Markers | Five designs installed without redundant old paths; 386 permission behavior retained; 486 two-byte rule and page faults proved; no false global ISA/speed claim; all prescribed qualification passed or explicitly unresolved, not waived. |
| Asset Needs | Existing external inputs read-only. Scratch build/t594-s34, owned by this S, cap 2 GiB; probes 300s, builds 1800s, no-progress 10m. Stable .ninja/.ccache reused; hidden background long work. Archive evidence and clean scratch after tasks exit. |
| Reporting Requirements | Actual production/test diff, changed/retained owners, source performance versus PGO results, full test/artifact receipts, known limitations, pushed commits and clean worktree. |
| Stop Conditions | Stop for new public interface or unsupported timing downgrade, unexpected side effects or unrelated edits; diagnose failed tests without weakening them. Preserve user configuration and media. |
| Exit Criteria | Combined implementation reviewed, scoped and full dual-width checks passed, sixteen artifacts current and verified, target commits pushed, owned cleanup complete and coordinator accepts actual changes. |
| Original Owner Request | Systematically audit Intel opcode implementation for missed optimization and incrementally implement worthwhile generic simplifications; automatically continue optimization tasks and release all sixteen EXEs. |
| Similar-Issue Sweep | Check neighboring width/profile forms, decode callers, permission/read boundaries and timing consumers. Retain whole-frame stack validation, entry snapshots, device lanes and distinct profile rules. No generic dispatch or recovery framework. |
