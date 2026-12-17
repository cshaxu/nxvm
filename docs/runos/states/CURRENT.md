# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New, runos M0 T1 S1. |
| Admission And Approval | Owner approved full RunOS queue on master. No exceptions. |
| Objective | Build one x64 WHP App and verify Machine creation, teardown and provider selection. |
| Non-goals | No boot, media, Shared changes, public ABI changes or release matrix additions. |
| Reference Baseline | 1d8c498de and M0 Td S8. Recheck Td S4 graph after T600. |
| Candidate Proposal | [App and Machine](../proposals/m0-app-and-machine.md). |
| Files And ABI Surface | runos only. A owns app-runos/src/product/main.c. B owns app-runos/CMakeLists.txt and test/CMakeLists.txt. C read-only. Main owns docs, integration and Git. |
| Applicable Rules | Guide, shared execution, architecture, coding, documentation, contributing and product plan. |
| Verification | Large RunOS x64 Release. Build identical consumer object with both providers, verify links, execute WHP create and destroy, check Soft capability handling, run governance, P57 and LF. |
| Expected Markers | WHP success and real cleanup, Soft explicit unsupported for native execution. No media acquisition. |
| Asset Needs | No media. Main alone operates build/.ninja/runos, one build, serial tests, 60 s per case, 5 min idle, 20 min stage, no automatic retries. No helper output except assigned files. |
| Reporting Requirements | Confirm scope, report blockers, join before build, seven findings, test timings and delivery. |
| Stop Conditions | Contract conflict, stale inputs, failure or budget. |
| Exit Criteria | Review actual diff, independent read-only check, scope Large and pushed P then governance. |
| Original Owner Request | Complete ordered queue starting with T1. |
| Similar-Issue Sweep | Inspect App and both providers for private imports, duplicate routing, lifecycle errors and false success. |
