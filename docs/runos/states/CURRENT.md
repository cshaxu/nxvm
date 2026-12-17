# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T2 S2. |
| Admission And Approval | Approved queue, S1 accepted. |
| Objective | Drive real busy and halted guests through Emulator with bounded waits, heartbeat deadlines, pause, resume and stop. |
| Non-goals | No external media, Board, display or Shared changes. |
| Reference Baseline | 1d6f1d57d. |
| Candidate Proposal | [Lifecycle](../proposals/m0-execution-and-lifecycle.md). |
| Files And ABI Surface | runos. A owns src/machine/driver.c, B owns src/machine/heartbeat.c, both under app-runos. C independent review. Main owns private header, integration test, CMake, docs and Git. |
| Applicable Rules | RunOS guide, shared execution, coding, architecture, documentation and contributing. |
| Verification | Large x64 RunOS Release, all App checks, LF and P57. Measure actual elapsed vs guest ticks after warmup. Check paused stability, bounded stop and idle CPU. |
| Expected Markers | Emulator controls real VP and halts park on an event. No unqualified time publication. |
| Asset Needs | One serial build/.ninja/runos. No helper outputs elsewhere. 60 s case and 5 min idle limits, 30 min stage, no automatic retries. |
| Reporting Requirements | Confirm scope, join before build, review integration and seven checks. |
| Stop Conditions | No public mechanism, unexplained timing, unbounded waits or conflicts. |
| Exit Criteria | Integrated proof plus review. S3 owns tail qualification. |
| Original Owner Request | Complete queued tasks. |
| Similar-Issue Sweep | Check callback ownership, input and frame absence, no second time owner, stop races and lifetime. |
