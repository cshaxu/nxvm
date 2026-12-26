# M5 T615 SoftPC test provider refresh

## S1 closure

P1 f26e6c4925, RunOS pause 035cf4e9c8, Shared 9fa990c562,
RunOS 05d1f4cd12, Shared fb44b6f780, PC 4e1ea08a4d, MyNES
c0919d8f26, MyRaidenII d450a9a902, RunOS af6915e1a7.
Reviewed f537c2ed69 through P9. T39 paused between S3 and S4.
No Linux product. SoftPC main c7660ab136373694cda434b94e451f62b82631c8
matched all ten committed trees, 427 files and 417 manifest entries.
No changes to the five production trees or external dependencies.

1. No runtime path change. RunCOM EXE identical and DLL identical
   at the same image base. Release IPO retained without profile data.
2. Manual decisions incl. short circuits: COM number 7 to 7,
   assignment 8 to 8, installer callback 8 to 8. No changed control
   flow in existing tests. New KVM unavailable fixture 4 (three
   conjunctions checking the call contract), Lib leaf main 1.
3. Test bindings split platform and neutral service. Windows exercises
   Linux fixtures with isolated headers. KVM owns its failure substitute.
4. Production +9/-10, tests including manifests and ownership +116/-63.
   No parallel service, speculative guard or new lifetime. Private
   RunCOM helpers follow scope. Four function types local to assignment.
5. Host ports include scalar facade. SDK macros, installer entry and
   cross-test reference registered exactly. No checker logic changed.
6. Both widths passed strict rows 385/373, none deferred. Full scope:
   1417 unit + 38 checks + 166 integration. 1534 JUnit cases including
   all integrations and 87 equivalences. No errors, failures or skips
   in the accepted result. No RunOS-only filter.
7. Eight jobs. Failed direct include gate at 137.692 s in
   run-69443516-3442-4be2-ac01-1ee9b1e03c20 and declaration gate
   at 203.624 s in run-c6c838ef-3953-4710-9e72-56bebdc4b08e.
   Changed source invalidated both. Build 41.282 s, publication
   run-64c78d8c-e7bc-480e-9f84-6ee45dd1abec. In run-0e6d18e2-e102-4207-ae5d-c6060c18bb31
   MyOB300 died before prompt (2.10 s, cause unknown), total 210.907 s.
   Same publication resumed in run-db68d445-c63b-4429-9462-d8c82082c2ca
   without building. Desktop passed 104.085 s, continuation 206.397 s.
   Keep the intermittent exit as a reliability risk.
8. Verified 17 releases plus preview against candidates, owner pushes
   and clean slots. Matching delivery contracts across all consumers.
   Only the registered guest kit uses the Windows co-installer.

## Admission

### M5 T615 S1 SoftPC shared refresh

| Field | Required record |
| --- | --- |
| Identifier Mode | New T615 S1 after T614 at f537c2ed69. |
| Admission And Approval | Owner requested the latest ten directories at this baseline. P1 admission, Shared import, pin, owner releases and final review. |
| Objective | Import the exact five SoftPC source/test pairs and update the local pin. |
| Non-goals | No sibling edits, Linux products, local forks or guest installation. |
| Reference Baseline | NXVM f537c2ed69 and SoftPC c7660ab136373694cda434b94e451f62b82631c8. |
| Candidate Proposal | [Shared refresh](../proposals/m5-softpc-refresh.md). |
| Files And ABI Surface | Shared Lib, KVM, Emulator, x86-debug and ibmpc-product. NXVM baseline and necessary consumer bindings. NXVM five PCs, MyNES, MyRaidenII and runos releases by owner. |
| Applicable Rules | Product guides and source policies, Execution, Document, Architecture, Coding and local designs. |
| Verification | Compare ten trees, Windows delivery.cmd full with all App integrations and RunOS T39 paused, installed hashes, documentation, actual diff and remote. |
| Expected Markers | Exact upstream tree IDs, no weakened gates or failed selected tests. |
| Asset Needs | Existing Windows caches, registered fixtures, hardware and release destinations. |
| Reporting Requirements | Eight gates, path totals, exclusions, timings, publication and remote. |
| Stop Conditions | Conflicting writers, tree mismatch, failed gates or unavailable assets. |
| Exit Criteria | Verified unrestricted acceptance and owner pushes with clean checkout. |
| Original Owner Request | 原样导入softpc公共十组件，整个repo的所有app跑大五件套 |
| Similar-Issue Sweep | Check all ten roots and all local consumers of test fixtures, includes and registration. |
