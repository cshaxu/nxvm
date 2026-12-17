# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M1 T6 S1. |
| Admission And Approval | Owner approved M1 after b2221f203. First queued outcome. |
| Objective | Select adjacent INI, acquire one exclusive fixed VHD, verify extent and report capacity. |
| Non-goals | No guest attachment yet, no command line paths or Shared edits. |
| Reference Baseline | M0 T5 and b2221f203. |
| Candidate Proposal | [Writable DOS boot](../proposals/m1-dos-boot.md). |
| Files And ABI Surface | A owns app-runos/src/storage/vhd.c and .h. B owns src/product/config.c and .h in App. Main owns composition, tests, assets, builds, docs and Git. C reviews independently. App private API only. |
| Applicable Rules | RunOS guide and its shared rules, contributing, design, source policy and reuse review. |
| Verification | App Large x64 Release, serial 60 s cases. Test disposable good/bad images, bounds, conflicts, diskless POST and deployed preview. P57 and governance. Seven gates at T exit. |
| Expected Markers | Validated capacity or explicit failure. Lease released on quit. |
| Asset Needs | Main owns build/.ninja/runos, disposable fixed VHD, local pinned firmware. 5 min idle and 30 min batch limit. |
| Reporting Requirements | Record tests, limits, deployed digest, hand test and remote. |
| Stop Conditions | Raw fallback, exposed footer, lease leak or unrelated edits. |
| Exit Criteria | Verified preview and stage evidence, hand off to ATA. |
| Original Owner Request | Complete M1 in order. Each S brief and runnable release. |
| Similar-Issue Sweep | Inspect capacity rounding, overflow, path interpretation, cleanup and conflicting opens. |
