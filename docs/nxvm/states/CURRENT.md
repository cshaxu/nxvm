# M5 T594 S58 - MyOB300 chipset register dispatch

| Field | Required record |
| --- | --- |
| Identifier Mode | Next S after accepted S57. T594 remains open. |
| Admission And Approval | Owner requested an independently scoped investigation and optimization at 76305bc6e. No exceptions. |
| Objective | Remove linear latch searches and repeated index dispatch. Separate port gating from indexed semantics, reduce peak complexity and preserve unsupported accesses. |
| Non-goals | Skip all common eight and shared component edits. No fidelity changes, firmware edits, new mutable cache, other App changes or whole-system latency claims. |
| Reference Baseline | 76305bc6e and deployed MyOB300 0.5.0594. |
| Candidate Proposal | Direct indexed latches with explicit supported addresses. Keep card ownership and dynamic inputs, simplify configuration state transitions. |
| Files And ABI Surface | NXVM P1 owns src/app-myob300 chipset, test/app-myob300 board smoke, both MyOB300 Release artifacts and evidence. App-private layout only. |
| Applicable Rules | NXVM design, layout and policy plus execution, architecture, coding and documentation rules. Keep C11, one owner per latch, no new dependencies. |
| Verification | Compare old/new indexed traces over 256 indices, gate states, synthetic inputs and resets on x64/x86. Measure fixed operation CPU and wall time, branch counts, board smoke, both complete builds, specialized gates, units and integrations. Verify published hashes. |
| Expected Markers | Equivalent statuses, readbacks and side effects, bounded direct lookup, lower peak complexity, no material timing regression. |
| Asset Needs | S58 owns build/t594-s58, 1 GiB, two hours, ten minutes without progress. Preview and remove after exit. Preserve stable caches and original assets. |
| Reporting Requirements | Record sweep, measurements, code size, failed and unrun checks, artifacts, remote and acceptance. |
| Stop Conditions | Unexpected ownership, unexplained drift, regression, missing evidence or failed required gate. |
| Exit Criteria | Verified P1 pushed and reviewed, separate governance commit closes S58 only. |
| Original Owner Request | Investigate architecture, defensive complexity, state machines, cyclomatic complexity, readability and repeated work. Skip common eight and choose targets independently. |
| Similar-Issue Sweep | Compare five PC Apps and inspect every startup register, special read, lock transition and card fallback in MyOB300. |

## Retained progress

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | NXVM S57 P1 5434d0882 matches the reviewed implementation on remote master. |
| Change | PC110 FM key and envelope transitions are explicit. One activity decision per mixing turn, idle-channel skip and immutable gain table. Source and tests +169/-70, net +99. |
| Qualification | Both specialized gates passed. x64 passed 718 unit and 48 integration cases. x86 passed 717 unit and 48 integration cases. All 1,531 passed without skips. |
| Publication | MyPC110 0.5.0594 Release x64 and x86 rebuilt and deployed from 5434d0882. The other fourteen S54 artifacts retain their S55 hashes. Stable caches preserved and S57 scratch removed. |
| Limits | Sparse voice rendering improved. Nine-channel x64 elapsed time rose 0.9 percent. No whole-machine latency claim. |
| Outstanding work | Enhanced SMC command handshake remains unadmitted. Thirteen command-ready timeout loops remain. Overall startup latency remains unresolved. |

[S57 measurements and release hashes](../etc/evidence/t594-s57-pc110-fm.md).
[S56 native tool decisions and verification](../etc/evidence/t594-s56-native-tooling.md).
[Complete S55 delivery and limits](../etc/evidence/t594-s55-tooling-migration.md).
[Script dispositions](../etc/evidence/t594-s55-script-dispositions.tsv).
[Counted code paths](../etc/evidence/t594-s55-code-change-counts.tsv).
[S54 product receiving baseline](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Open T594 proposal](../proposals/m5-x86-execution-latency.md).
