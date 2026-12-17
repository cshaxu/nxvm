# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T6 S2. |
| Admission And Approval | Owner approved M1 after b2221f203. First queued outcome. |
| Objective | Attach the leased disk through the public ATA PIO controller. Verify capacity, interrupts and reset. |
| Non-goals | No new controller, NT, alternate media or Shared edits. |
| Reference Baseline | 3a8c8c555. |
| Candidate Proposal | [Writable DOS boot](../proposals/m1-dos-boot.md). |
| Files And ABI Surface | A owns App src/board/ata.c and .h, B test/integration/firmware/ata.asm, C independent review. Main owns PC composition, provider, config, builds, tests, delivery and Git. App private only. |
| Applicable Rules | RunOS guide and its shared rules, contributing, design, source policy and reuse review. |
| Verification | App Large x64 Release, serial 60 s cases. Test disposable good/bad images, bounds, conflicts, diskless POST and deployed preview. P57 and governance. Seven gates at T exit. |
| Expected Markers | DOS-size CHS, EDD, IDENTIFY LBA, IRQ and reset. Diskless unchanged. |
| Asset Needs | Main owns build/.ninja/runos, disposable fixed VHD, local pinned firmware. 5 min idle and 30 min batch limit. |
| Reporting Requirements | Record tests, limits, deployed digest, hand test and remote. |
| Stop Conditions | Raw fallback, exposed footer, lease leak or unrelated edits. |
| Exit Criteria | Verified manual preview and stage record before guest DOS. |
| Original Owner Request | Complete M1 in order. Each S brief and runnable release. |
| Similar-Issue Sweep | Inspect capacity rounding, overflow, path interpretation, cleanup and conflicting opens. |
