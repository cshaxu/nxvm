# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T6 S4. |
| Admission And Approval | Owner approved M1 after b2221f203. First queued outcome. |
| Objective | Write a DOS marker via guest keyboard, verify across reset, restart and offline Windows mount. Close T6. |
| Non-goals | No new controller, NT, alternate media or Shared edits. |
| Reference Baseline | 8ff98109a. |
| Candidate Proposal | [Writable DOS boot](../proposals/m1-dos-boot.md). |
| Files And ABI Surface | A owns App test/integration/storage/mount.c, B reviews performance plan read only, C independent review. Main owns console line entry, integration, build, evidence, publication and Git. App private only. |
| Applicable Rules | RunOS guide and its shared rules, contributing, design, source policy and reuse review. |
| Verification | App Large x64 Release, serial 60 s cases. Test disposable good/bad images, bounds, conflicts, diskless POST and deployed preview. P57 and governance. Seven gates at T exit. Exclusive warmup and five DOS launches. Measure prompt, reset, quit and CPU per core. Retain failures. 10 s per prompt, 1 s to quit. |
| Expected Markers | Guest file read back twice, host read after release, original MBR and footer unchanged. |
| Asset Needs | Main owns build/.ninja/runos, disposable fixed VHD, local pinned firmware. 5 min idle and 30 min batch limit. |
| Reporting Requirements | Record tests, limits, deployed digest, hand test and remote. |
| Stop Conditions | Raw fallback, exposed footer, lease leak or unrelated edits. |
| Exit Criteria | Verified preview, T audit including performance, archive. |
| Original Owner Request | Complete M1 in order. Each S brief and runnable release. |
| Similar-Issue Sweep | Inspect capacity rounding, overflow, path interpretation, cleanup and conflicting opens. |
