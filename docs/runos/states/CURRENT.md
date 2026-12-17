# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T1 S3. |
| Admission And Approval | Owner approved queue. S2 closed. |
| Objective | Qualify partial VP creation and bounded Machine destruction retry, then close T1. |
| Non-goals | No public ABI, production injection, Board, firmware or disk. |
| Reference Baseline | f6f7ab385 and S2 samples. |
| Candidate Proposal | [App and Machine](../proposals/m0-app-and-machine.md). |
| Files And ABI Surface | runos. A owns app-runos/test/integration/machine/cleanup.c. B owns app-runos/test/CMakeLists.txt. C independent read-only. Main owns src/product/main.c, docs, builds and Git. |
| Applicable Rules | Product guide, shared execution, architecture, coding, documentation and contributing. |
| Verification | Large cumulative x64 Release App. Exercise actual partition with forced VP creation failure, transient and persistent partition deletion errors. Validate failure reporting and retry bound. P57 and LF. |
| Expected Markers | No false success, bounded teardown and repeatable ROM signature. |
| Asset Needs | One tree build/.ninja/runos, no shared outputs for helpers. 60 s cases, 5 min idle, 20 min stage, no automatic retry. One warmup plus 7 timed ROM runs at 5 s cap. Investigate median change exceeding both 10% and observed spread. |
| Reporting Requirements | Confirm, join, seven checks, test evidence, final review and push. |
| Stop Conditions | Missing proof, ownership conflict or timeout. |
| Exit Criteria | Review P and T scope and archive only after acceptance. |
| Original Owner Request | Complete RunOS queue. |
| Similar-Issue Sweep | Audit CLI statuses, shared cleanup contracts, test ownership, stale references and production linkage. |
