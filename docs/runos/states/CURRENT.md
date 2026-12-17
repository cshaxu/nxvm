# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T1 S2. |
| Admission And Approval | Owner approved all queued work. S1 accepted. |
| Objective | Verify synthetic ROM execution at the reset vector twice. |
| Non-goals | No external firmware, Board, disks or Shared changes. |
| Reference Baseline | 456f895d6 and T1 S1 evidence. |
| Candidate Proposal | [App and Machine](../proposals/m0-app-and-machine.md). |
| Files And ABI Surface | runos. A owns src/machine/probe.c only under app-runos. B owns test/CMakeLists.txt only. Main owns probe.h, main.c, App CMake, docs, tests scheduling and Git. C read-only. |
| Applicable Rules | RunOS guide, contributing, shared execution, coding, architecture and documentation. |
| Verification | Large RunOS x64 Release, all App checks, P57 and LF. Measure 7 launches after warmup, QPC and CPU, 5 s bound per sample. |
| Expected Markers | 128 MiB, mapped ROM and reset alias, guest marker and HLT each pass with stale result excluded. |
| Asset Needs | One main build tree build/.ninja/runos, serial, 60 s per case, 5 min idle, 20 min total, no automatic retries. No helper outputs beyond assigned files. |
| Reporting Requirements | Confirm scope, join before build, independent review, seven findings, timing and push. |
| Stop Conditions | Missing marker, unbounded execution, unexpected status, conflict. |
| Exit Criteria | Verify complete P then review and close. |
| Original Owner Request | Execute approved queue. |
| Similar-Issue Sweep | Check reset address, borrowed ROM lifetime, stale signature, time budget and cleanup paths. |
