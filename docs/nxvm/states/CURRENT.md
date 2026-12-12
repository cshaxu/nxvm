# M5 T594 - Shared x86 execution architecture and latency

S68 closed. S69 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S69. One coordinator and executor session. |
| Admission And Approval | Owner standing x86 performance, architecture simplification and automatic acceptance approval following b627c325c. Owner authorizes scoped commits with one atomic push for complete cross-target deliveries. |
| Objective | Eliminate redundant 486 cache searches and consolidate per-set validity. |
| Non-goals | No scheduling, public ABI, guest behavior, timing grade, debugger capacity or snapshot changes. |
| Reference Baseline | S68 b627c325c and [POST evidence](../etc/evidence/t594-s68-post.md). |
| Candidate Proposal | Pack the four valid bits per set, short circuit empty sets and skip unused unbuffered write completion lookups. |
| Files And ABI Surface | Shared X86 Core cpu_instructions.h, cpu_instructions.c, cpu.c, existing cache, lifecycle and SMM tests and both manifests. Receive NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII. No public interface change. |
| Applicable Rules | Guide, execution, contributing, queue, roadmap, documentation, architecture, coding, layout and source policy. |
| Verification | Dual-width pre-PGO matched work, preview, lifecycle, debug, timing and exception checks. On adoption retrain, publish all sixteen cached releases and run full dual unit and integration tests. Check identities, manifest, LF, docs, diff and remote. |
| Expected Markers | Matching retired count, ticks and outcome. No material regression or lost preview state. All registered cases pass on adoption. |
| Asset Needs | Existing external inputs and private test copies only. Preserve owner files. |
| Reporting Requirements | Record code and layout deltas, algorithm and release observations separately, test counts, hashes and commits. |
| Stop Conditions | Own build/t594-s69 only. 256 MiB logs, 20 minutes per test or training stage, 40 minutes publish. Stop on drift, mismatch or failure. |
| Exit Criteria | Reviewed implementation or evidence-based rejection, qualification for all changed consumers, scoped pushes and clean scratch. |
| Original Owner Request | Continue PC110 and general x86 optimization, removing unnecessary indirection and defensive checks. |
| Similar-Issue Sweep | Check all private layout users, execution and preview, dispatch binding, initialization, hard and soft reset, checkpoint and debug data consumers. |
