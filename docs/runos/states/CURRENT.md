# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T6 S3. |
| Admission And Approval | Owner approved M1 after b2221f203. First queued outcome. |
| Objective | Boot the owner's disposable DOS clone via original MBR. Verify error paths and between-sector reset. |
| Non-goals | No new controller, NT, alternate media or Shared edits. |
| Reference Baseline | 1475cb59f. |
| Candidate Proposal | [Writable DOS boot](../proposals/m1-dos-boot.md). |
| Files And ABI Surface | A owns test/storage write failure injection, B test/integration/firmware/ata.asm, C independent review. Main owns DOS interaction, composition, builds, fixtures, docs, tests and Git. App private only. |
| Applicable Rules | RunOS guide and its shared rules, contributing, design, source policy and reuse review. |
| Verification | App Large x64 Release, serial 60 s cases. Test disposable good/bad images, bounds, conflicts, diskless POST and deployed preview. P57 and governance. Seven gates at T exit. |
| Expected Markers | Original MBR prompt, keyboard response, controller error and reset recovery. |
| Asset Needs | Main owns build/.ninja/runos, disposable fixed VHD, local pinned firmware. 5 min idle and 30 min batch limit. |
| Reporting Requirements | Record tests, limits, deployed digest, hand test and remote. |
| Stop Conditions | Raw fallback, exposed footer, lease leak or unrelated edits. |
| Exit Criteria | Verified manual DOS preview before persistence qualification. |
| Original Owner Request | Complete M1 in order. Each S brief and runnable release. |
| Similar-Issue Sweep | Inspect capacity rounding, overflow, path interpretation, cleanup and conflicting opens. |
