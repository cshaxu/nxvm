# M5 T623 S77 Archive lifecycle

## Admission

| Field | Record |
| --- | --- |
| Identifier Mode | Continuation after S76 at 5afcc39e8d. P1 admission. |
| Admission And Approval | Owner approved archive cleanup and automatic retirement after delivery. |
| Original Owner Request | Keep the latest reliable acceptance, tools, incremental verification and independent App delivery. |
| Objective | Trace accepted and pending evidence, review legacy ownership and retire obsolete settled runs. |
| Non-goals | No product, ABI, Linux, media, quota or sibling changes. |
| Reference Baseline | [S76](../history/M5-T623-S76-softpc.md) and verified push 9ba558b411. |
| Candidate Proposal | Make the cleanup owner prune after settled delivery, preserving dependencies and unrelated work. |
| Files And ABI | Shared tools, tests and operator guide. NXVM packet and evidence. No ABI change. |
| Applicable Rules | Product guide, execution, layout, architecture, coding and documentation rules. |
| Exact Verification | Isolated cleanup and impact tests, dry run, before and after receipt selection, App impact, governance and remote. |
| Expected Markers | Identical accepted base and usable proof after cleanup. |
| Asset Needs | Existing local workspace only. |
| Reporting Requirements | Space, protected inputs, failures, eight review gates and delivery. |
| Stop Conditions | Unknown ownership, active writer or unverified acceptance blocks affected retirement. |
| Exit Criteria | Working retention, verified incremental scope and clean master. Keep T623 open. |
| Similar Issue Sweep | Check partial publication, resumed tests, separate branches, fixtures and tools. |

## Closure

P1 623e18aaf9 admitted the scope. Shared P2 8e660c908d updated the cleanup
owner, delivery hook, acceptance ledger, regressions and operator instructions.
P3 closes S77. T623 stays open.

The reviewed migration retired 1008 superseded runs, two legacy trees and
29 loose files. Review included digests of exceptional fixtures and prior
outputs, original media comparisons and publication settlement. One-time
authorizations were removed from the recurring tool. Archive logical bytes
fell from 2849162872 to 261758799. The 20 protected runs include the S76
1553-result proof and its prerequisites. Tool cache, RunOS research and
installation material, independent workspace entries and temp.ini remain.
No quota was added.

The verified selector returned 9ba558b411 before and after retirement.
Post-cleanup preview returned no candidates. Windows isolated desktop
build_cleanup, impact, application and handoff passed. This is tools-only
verification. No new product build, live App release or Linux run.

## Eight quality checks

1. Performance. Trace live receipts once per traversal and inspect stale runs only.
2. Complexity. Walk App ancestry forward through the newest-first index without recursion.
3. Boundaries. Delivery triggers expiry. The cleanup owner selects and removes files.
4. Simplicity. No age policy, fixed ledger length, migration allowlist or separate quota.
5. Dependencies. Reuse the accepted selector, archive resolver and qualification lock.
6. Coverage. Test consecutive Apps, full replacement, missing predecessors, unknown
   media, unfinished publication, newer receipts and preview without deletion.
7. Efficiency. Exercise actual impact and local Git handoff without rebuilding products.
8. Consistency. One archive planner serves preview, explicit cleanup, successful
   acceptance and closeout. Unknown content stays for owner review.
