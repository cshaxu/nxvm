# M5 T594 - Shared x86 execution architecture and latency

S60 accepted. S61 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S61, one-session coordinator and executor. |
| Admission And Approval | Standing owner authorization for continued performance work, X86 Core simplification and automatic S acceptance after S60. |
| Objective | Apply the selected direct relative delay reduction to the existing Core scheduler. |
| Non-goals | No changes to timing grades, clock ownership, device progression, profiles, ABI, guest shortcuts or new cache. |
| Reference Baseline | da4483bd0, [S60 comparison](../etc/evidence/t594-s60-scheduler.md), retained S59 Release versions. |
| Candidate Proposal | Remove absolute conversion and check the positive minimum once before merging refresh and Board. Preserve immediate and V30 semantics. |
| Files And ABI Surface | X86 Core machine_scheduler.c and manifest, estimated +5/-24 source. All sixteen EXEs for NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII. |
| Applicable Rules | Guide, CONTRIBUTING, shared execution, coding, architecture and document rules, NXVM layout, architecture, roadmap, queue and source policy. |
| Verification | Match S60 tested bytes, cached BuildProducts all, build unit and integration targets and specialized gates, complete CTest unit and integration on x64/x86, PE and hash review and documentation gates. |
| Expected Markers | Exact candidate SHA, all suites pass, no changed configuration, sixteen verified deployed products. Structural reduction only unless performance evidence supports more. |
| Asset Needs | Existing approved local build inputs and test media, no external changes or imports. |
| Reporting Requirements | Scope, source counts, qualification and deployed identities, actual diff, limitations and remote receipts. |
| Stop Conditions | Hidden background build/t594-s61 under 256 MiB, build 1800s, suites 2400s each, investigate failures or no progress. Retain caches and PGO. |
| Exit Criteria | Pushed scoped commits, verified qualification and artifacts, cleanup and coordinator review. Keep T594 open. |
| Original Owner Request | Continue optimizing x86 execution by eliminating redundant computations and unnecessary defensive logic. |
| Similar-Issue Sweep | Both selector users, WAIT advancement, refresh and Board remain covered by the S60 decision. No unrelated shortcuts. |
