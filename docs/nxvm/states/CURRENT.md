# M5 T594 S57 - PC110 FM audio execution

| Field | Required record |
| --- | --- |
| Identifier Mode | Next numbered S after accepted S56, T594 remains open. |
| Admission And Approval | Owner directed investigation and optimization with self-selected targets in this conversation at 847e1a637. No exceptions. |
| Objective | Simplify OPL2 envelope control, lower peak branch complexity, remove redundant per-sample scans and idle synthesis. |
| Non-goals | Exclude all common eight components and all shared source/test trees. No hardware fidelity changes, global cache, startup or whole-machine speed claims. |
| Reference Baseline | 847e1a637 PC110 audio and 0.5.0594 artifacts. |
| Candidate Proposal | Keep live envelopes authoritative. Use named transitions and compute activity once per mixing decision. Skip only idle channels. |
| Files And ABI Surface | NXVM P1 owns src/app-mypc110 audio and OPL2, existing App tests, PC110 Release pair and evidence. No public ABI or layout change. |
| Applicable Rules | Execution, documentation, architecture, coding, NXVM design/layout and source policy. One state owner, C11, unchanged failure and publication boundaries. |
| Verification | Compare old/new PCM and dynamic state on x64/x86, measure fixed workloads, branch counts, targeted smoke, dual Release gates and complete unit/integration suites, publish and hash PC110. |
| Expected Markers | Exact audio/state match, lower peak complexity and less inactive work, no repeatable material slowdown. |
| Asset Needs | S57 owns build/t594-s57 up to 1 GiB, two hours, ten minutes without progress. Preview and remove after exit. Preserve stable caches and original assets. |
| Reporting Requirements | Record sweep, measurements, negative cases, size, evidence limits, hashes and remote. |
| Stop Conditions | Stop for scope drift, changed samples, timing or failure semantics, unqualified binaries or unresolved regression. |
| Exit Criteria | Verified P1 pushed and reviewed, separate acceptance P closes S57 only. |
| Original Owner Request | Investigate architecture, defensive complexity, state machines, cyclomatic complexity, readability and repeated work. Skip the common eight and choose targets independently. |
| Similar-Issue Sweep | Audit PC110 audio consumers, key transitions, reset, silence and buffer handling and compare App-local state and loop patterns. |

## Retained progress

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | S56 Shared P1 5c7891f39 and NXVM P2 4b3c1bee9. The actual remote master matched the complete implementation batch. |
| Change | One decoder scan per CPU supplies both output locations. Native tests and the deployed observer share Console ownership. Seven test/build paths added 147 lines and removed 132, net +15. |
| Qualification | Both specialized gates passed. x64 passed 718 unit and 48 integration cases. x86 passed 717 unit and 48 integration cases. All 1,531 passed without skips. |
| Publication | All sixteen S54 Release hashes are unchanged. Test-only changes require no deployment. S55 direct-copy publication remains current. |
| Cleanup | Removed 81 S56 scratch files after exit and digest review. Stable caches remain. |
| Outstanding work | Enhanced SMC command handshake remains unadmitted. Thirteen command-ready timeout loops remain. Overall startup latency remains unresolved. |

[S56 native tool decisions and verification](../etc/evidence/t594-s56-native-tooling.md).
[Complete S55 delivery and limits](../etc/evidence/t594-s55-tooling-migration.md).
[Script dispositions](../etc/evidence/t594-s55-script-dispositions.tsv).
[Counted code paths](../etc/evidence/t594-s55-code-change-counts.tsv).
[S54 product receiving baseline](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Open T594 proposal](../proposals/m5-x86-execution-latency.md).
