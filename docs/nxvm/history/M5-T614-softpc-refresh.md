# M5 T614 SoftPC shared refresh

S1 complete under the active RunOS integration boundary. Reviewed
a110b261dc through 2db5a869dc. Shared P1 8c77f2543c, PC P2 e6693ded9d,
MyNES P3 90485dcc41, MyRaidenII P4 cc4fd0135a and runos P5 2db5a869dc
were pushed and verified in order. The local pin records the upstream
revision and all ten tree IDs. No sibling build dependency.

## Eight gates

1. Performance passed by diff review. The only changed production C
   translation unit drops a redundant include in hotkey_policy.c.
   No new hot path, allocation or timing claim.
2. Complexity passed. Declarations moved between headers. No change
   to function bodies, dispatch or state transitions.
3. Boundaries passed. Command owns command_extensions_interface.h,
   Hotkey owns policy types and Entry receives the combined extensions.
   Monitor and Linear have independent build probes.
4. Simplification passed. No forwarding layer or duplicate definitions.
   Git numstat for src and test excluding Markdown totals 31 paths,
   +303 / -130, net +173 including manifests, isolated build wiring
   and negative tests. MyPC110 accounts for one added include.
5. Dependencies passed after repair. Both widths failed in
   run-a1e810f4-9704-4da3-aefd-0328328d4740. MyPC110 product_context.h
   now includes extensions_interface.h directly. Factory consumers
   still receive it from Entry. No local changes inside the import.
6. Source and test correspondence passed. Compared all 426 files and
   ten Git trees to SoftPC ab197a78. 32 updates and one new header.
   Retained upstream negative probes and local checks.
7. Execution passed. Windows delivery.cmd full with CMake 4.4.1,
   run-6668f6f2-e05b-4949-8475-42c095c1c55c took 183.931 s before Git,
   including 65.460 s build and 104.993 s tests. Matched 1415 unit,
   38 check and 21 RunOS integration registrations to 1387 JUnit
   executions and 87 non-integration equivalences. Zero failures,
   errors or skips. T36 excluded 145 other integrations. This does
   not advance their unrestricted baseline. No Linux products.
8. Consistency passed. Publication run-2ab26d0d-34f4-4413-8fc6-5f479ce57813
   matched 18 candidate and installed SHA-256 values. Both widths
   retained LTO without PGO. RunOS packet unchanged.

## Admission

### M5 T614 S1 SoftPC shared refresh

| Field | Required record |
| --- | --- |
| Identifier Mode | New T614 S1 after T613 at a110b261dc. |
| Admission And Approval | Owner requested the latest ten directories at this baseline. |
| Objective | Import the exact five SoftPC source/test pairs and update the local pin. |
| Non-goals | No sibling edits, Linux products, local forks or guest installation. |
| Reference Baseline | NXVM a110b261dc and SoftPC ab197a78b9a3684f0c15fea9aa2bd7c3e08c32d7. |
| Candidate Proposal | [Shared refresh](../proposals/m5-softpc-refresh.md). |
| Files And ABI Surface | Shared Lib, KVM, Emulator, x86-debug and ibmpc-product. NXVM baseline and necessary consumer bindings. NXVM five PCs, MyNES, MyRaidenII and runos releases by owner. |
| Applicable Rules | Product guides and source policies, Execution, Document, Architecture, Coding and local designs. |
| Verification | Compare ten trees, Windows delivery.cmd full under the active RunOS boundary, installed hashes, documentation, actual diff and remote. |
| Expected Markers | Exact upstream tree IDs, no weakened gates or failed selected tests. |
| Asset Needs | Existing Windows caches, registered fixtures, hardware and release destinations. |
| Reporting Requirements | Eight gates, path totals, exclusions, timings, publication and remote. |
| Stop Conditions | Conflicting writers, tree mismatch, failed gates or unavailable assets. |
| Exit Criteria | Verified scoped acceptance and owner pushes with clean checkout. |
| Original Owner Request | 准入t614 s1再次导入最新softpc公共10组件 |
| Similar-Issue Sweep | Check all ten roots and all local consumers of Hotkey, Command, Monitor and Linear. |
