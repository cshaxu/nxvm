# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S114 closed. S115 active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S114 [Wait service](../etc/evidence/t594-s114-service.md). S109 Enter and S110 release cost unresolved. |
| Qualification | S113 both widths, 1,435 unit and 96 integration passed without skips. [Receipts](../etc/evidence/t594-s113-wait.json). |
| Artifacts | PC bb9ecc5ac, MyNES 0057fbe42, MyRaidenII bbf5aedc5. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S115, single executor and reviewer |
| Admission And Approval | Standing owner approval for incremental performance changes and full receiver publication. No exceptions. |
| Objective | Integrate S114 private scheduler and idle arbitration reductions in X86 Core. |
| Non-goals | No wait batching, public API, timing grade, guest input or speed changes. |
| Reference Baseline | e61343578 and [S114](../etc/evidence/t594-s114-service.md). |
| Candidate Proposal | T594 S115 idle arbitration. |
| Files And ABI Surface | Shared X86 Core machine_scheduler.c, attachment observation comment, executor-run and prefetch-locality smoke and manifests. No layout changes. NXVM receipts and six PC pairs, MyNES and MyRaidenII artifacts only for mandatory Shared publication. |
| Applicable Rules | NXVM guide, execution, contributing, shared and NXVM architecture and coding, source policy and documentation. |
| Verification | Matched non-PGO DeskPro standard checkpoints, both widths focused tests, cached Release all products, specialized gates and full unit and integration suites. |
| Expected Markers | Unchanged S112 path, no redundant idle query, post-service recheck, preserved HOLD. Zero skips, verified PE identities. |
| Asset Needs | Existing BYOB and deployment roots. Preserve non-EXE assets. |
| Reporting Requirements | Executor owns build/t594-s115, 512 MiB scratch, 120 min batch, inspect 240 s idle, hidden processes. |
| Stop Conditions | Semantic divergence, modified owner inputs, unverified receiver or failing gate. |
| Exit Criteria | Review actual diff, manifest, tests, artifacts, scoped commits, atomic push, clean tree. |
| Original Owner Request | Incrementally optimize shared x86 work with standard-speed comparisons. |
| Similar-Issue Sweep | DMA and refresh observers, failed grants, zero tick callbacks, 486SX service and prefetch gates. |
