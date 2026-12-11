# M5 T594 - Shared x86 execution architecture and latency

S50 executor qualification is complete: both widths pass 716 unit/48 integration tests; sixteen publications and real PC110 receiving pass. Scoped delivery and coordinator review follow. S49 closed at e268fc08e.
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S50; single session coordinator/executor. |
| Admission And Approval | Owner's standing authorization for useful generic work reduction, automatic S acceptance and full sixteen-product delivery; accepted S49 research 3fce9114c and closure e268fc08e. |
| Objective | Integrate proven dormant FDC advance/deadline reductions while preserving exact device behavior, then qualify the published PC110 endpoint and all receivers. |
| Non-goals | No Lib/Emulator/Core CPU/App source, firmware, INI/CMOS/media change; no idle cache, new API/state/clock/thread, timing downgrade or guest boot bypass. No stable whole-machine speedup assertion from local timing. |
| Reference Baseline | Clean pushed e268fc08e; S48 production/publication and full qualification; S49 exact two-site patch, sixteen fixture executions and dual-width finite/fixed-work evidence. |
| Candidate Proposal | Install S49 fdc.c +5/-1 exactly: publish elapsed time before a narrow dormant COMMAND/RESULT return and reject existing no-deadline predicate before minimum evaluation. Retain all asynchronous pending causes and active phases. |
| Files And ABI Surface | Shared src/x86-nxvm/chips/fdc8272/fdc.c, existing test/x86-nxvm/chips/fdc8272/fdc_contract_smoke.c and two manifests. NXVM evidence/governance and twelve PC EXEs; MyNES/MyRaidenII two EXEs each. No exported symbol, type, layout or signature change. |
| Applicable Rules | NXVM guide reading set, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/source policy; coding and architecture governance skills. Chip owns state; one execution and time path. |
| Verification | Existing dual-width FDC tests through complete cached aggregate unit/integration qualification, unchanged budgets; sixteen product publication/hash/PE/version checks. Restore aggregate graph. Actual released PC110 prompt and pause/resume/exit on copied inputs, preserve originals. Source comparisons remain S49 no-PGO, separate from release receiving. |
| Expected Markers | COMMAND/RESULT elapsed time remains current; pending reset/seek/head/service never skipped; active media/DMA/NDMA behavior preserved. INVALID_STATE deadline leaves sentinel unchanged. PC110 real pen-location checkpoint 68a22286. |
| Asset Needs | Existing embedded BYOB and copied PC110 disks/CMOS only; preserve eleven owner inputs. Sixteen current-version EXEs, no protected input added. |
| Reporting Requirements | Actual source/test diff, retained paths, complete qualification/publication and endpoint receipts, honest limits and scoped immediately pushed P commits; coordinator review then clean closure. |
| Stop Conditions | Hidden long jobs polled by real live process; stable Ninja/ccache/valid PGO profiles. build/t594-s50 owned scratch, focused commands/receiving 300s, full qualification existing budgets and 3600s phase budget. Archive then preview-first cleanup after actual exit. |
| Exit Criteria | Exact patch/self-review, dual-width full suites and sixteen qualified publications, original hashes, actual PC110 receiving, manifest/dependency/docs/LF/diff checks, scoped pushed delivery and clean coordinator closure. |
| Original Owner Request | Improve PC110 startup to genuine pen-location prompt with generic architecture/work reduction; do not substitute DIR or presentation-only changes. |
| Similar-Issue Sweep | COMMAND/RESULT with asynchronous causes, active/head-load/pending phases, idle byte flags, backward/same/overflow time, no-event output sentinel; retain KBC/PIC/DMA ownership and avoid cross-callback state guesses. |
