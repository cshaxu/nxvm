# M5 T594 S56 - Native test tooling consolidation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after accepted S55. T594 remains open. |
| Admission And Approval | Owner approved the proposed native tool audit and consolidation in this conversation at bb0f0b619. No exceptions. |
| Objective | Remove duplicate decoder builds and runs, consolidate common Windows Console lifetime, review fixed orchestration and classify native programs. |
| Non-goals | No product, firmware, runtime ABI, protected input, publication or unrelated queue changes. |
| Reference Baseline | bb0f0b619 and S55 qualification. Both existing output locations per CPU are contracts. |
| Candidate Proposal | Owner-approved S56 plan under the open T594 proposal. One native scan per profile, deterministic CMake copy, common Console setup and release with distinct observation logic. |
| Files And ABI Surface | Shared P1 owns test/x86-core registrations and test manifest, test/setup Console lifecycle for PC Apps and MyRaidenII. NXVM P2 owns deployed diagnostic and registration, audit evidence and status. MyNES and MyOB300 custom diagnostics are review-only. Test-only interfaces. |
| Applicable Rules | Execution, documentation, coding, architecture, NXVM layout and source policy. Maintain package independence, native observations, ownership and LF. |
| Verification | Freeze both outputs on both widths, compare bytes and independent JSON counts, test failure and selective execution, standalone Core registration, Console smoke/observer, full dual-width units, integration, specialized and documentation gates, release hashes and actual Git diff. |
| Expected Markers | Three scans per width, six matching files, clean child exit and retained input handles where applicable, passing gates. |
| Asset Needs | Existing caches and approved test inputs. S56 owns build/t594-s56, 1 GiB, two hours, ten minutes without progress. Preview and remove after exit. |
| Reporting Requirements | Report audit decisions, counts, failures, limitations, commits and remote verification. |
| Stop Conditions | Unexpected ownership, product change, drift, missing proof or required failure. |
| Exit Criteria | Qualified target commits pushed, reviewed, scratch cleared, separate coordinator acceptance. |
| Original Owner Request | Execute the preceding approved C tool audit and simplification in priority order, preserving native tests. |
| Similar-Issue Sweep | Check sibling CPU profiles, Console consumers, timing, firmware, PGO, boot matrices and product diagnostics. |

## Retained progress

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | S55 Shared P1 3fac4bee6, MyNES P2 7a8048ec4, MyRaidenII P3 95e245829 and NXVM P4 43489f6e1; actual remote master matched the complete implementation batch. |
| Change | Retired unused scripts and migrated all remaining Python/PowerShell entries. Current scripts use CMD, CMake or justified JS; native system-observation fixtures remain explicit. Source/test/build/tool count: +4,093/-4,435, net -342 across 114 paths. |
| Qualification | Final x64 721 unit + 48 integration; x86 720 unit + 48 integration: 1,537 passes, zero skips. Both complete specialized-gate targets passed. Focused old/new comparisons, negative contracts and process-tree cleanup passed; failures and unrun boundaries are recorded. |
| Publication | Direct-copy publisher is the sole deployment owner. All sixteen S54 Release EXEs retain their exact hashes: six PC Apps 0.5.0594, MyNES 0.0.0044 and MyRaidenII 0.0.0007. No product source/ABI or owner INI changed. |
| Cleanup | Removed 810 S55-owned temporary files (594,918,716 bytes) after exit verification, reviewed-digest preview and cleanup-tool apply. Stable caches and unrelated prior task directories remain. |
| Retained product baseline | S54 DOR capability and PC110 receiving evidence remain valid; S55's synthetic native checks are migration evidence, not new owner-media, gameplay, physical/RDP or performance qualification. |
| Outstanding work | Enhanced SMC command handshake remains unadmitted. Thirteen command-ready timeout loops remain; overall startup latency is not declared solved. The former proposed handshake S55 was superseded by this owner-directed tooling S. |

[Complete S55 delivery and limits](../etc/evidence/t594-s55-tooling-migration.md).
[Script dispositions](../etc/evidence/t594-s55-script-dispositions.tsv).
[Counted code paths](../etc/evidence/t594-s55-code-change-counts.tsv).
[S54 product receiving baseline](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Open T594 proposal](../proposals/m5-x86-execution-latency.md).
