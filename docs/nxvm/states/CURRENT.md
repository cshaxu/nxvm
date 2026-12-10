# M5 T594 - Shared x86 execution architecture and latency

S16 is closed at e2792a50a. S17 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S17 - Primary timing classification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S17. |
| Admission And Approval | Coordinator admits the S16 selected generic reduction under the owner's continuing performance authorization and 2026-12-10 automatic acceptance. Targets: Shared X86 Core; NXVM, MyNES and MyRaidenII release artifacts only as required for the sixteen-EXE qualification. |
| Objective | Flatten the primary timing classifier's late opcode-family chain while preserving its existing early IMUL/MOV route, all returned forms, rejection writes and guest timing. |
| Non-goals | No new decoder, persistent state, API, lookup table, timing level or App special case; no Lib/Emulator/X86-NXVM production change or external media/INI change. Do not claim the desktop latency objective solved. |
| Reference Baseline | S16 implementation 3a10f8ecf and closure e2792a50a; S15 Shared 677f7dc32, sixteen release artifacts e81bc4a18. |
| Candidate Proposal | S17 row, using the exact hybrid classifier screened in [S16 research](../etc/evidence/t594-s16-desktop-execution-research.md). Early full-switch trial is excluded. |
| Files And ABI Surface | src/x86-core/cpu/cpu_timing_model.c and source manifest; expected production +36/-34, no ABI or state change. Reuse existing tests; modify only if a demonstrated coverage gap requires it. Update NXVM evidence/governance and sixteen published assets under their scoped commit targets. |
| Applicable Rules | One encoding classifier and execution owner, source/architecture/coding policies, preserved exception/timing contracts, LF/manifests, one-session coordinator/executor review, cached hidden background builds and scoped complete delivery. |
| Verification | Reconcile exact candidate and 3,801,088-case no-PGO differential proof on both widths. Build and run affected X86 Core tests, then required full dual-width unit/integration groups. Use original stable Ninja/ccache trees and -j8; reuse valid PGO counters when their source inputs are unchanged. Publish and verify sixteen PE widths/versions/hashes, then native Windows icon/lifecycle receiving. |
| Expected Markers | Equal classification return/all output fields, unchanged existing guest timing assertions, all required test counts/results, sixteen exact deployed identities, same icon checkpoint and pause/resume/exit. Separate local classifier cost from native latency. |
| Asset Needs | Own build/t594-s17, at most 2 GiB, logs 64 MiB; inherit build/t594-s16 under its existing bounds for proof reproduction. Build budget 1200 seconds per stage, unit 900, integration 600, native 330, fixed-work 60; check actual live handles before restart. Originals remain external and unchanged. Archive necessary results and reviewed cleanup after exit. |
| Reporting Requirements | Report actual production/test diff, retained path and state owner, dual-width results and failures, artifact/push identity, native versus synthetic scope and unverified RDP boundary. No manual acceptance wait after qualified delivery. |
| Stop Conditions | Differential mismatch, changed ticks/origin/form, stale/incompatible PGO, unknown source/media mutation, unsafe process cleanup or unexplained material regression. Diagnose rather than silently weaken assertions or drop useful reductions. |
| Exit Criteria | Actual-change review, appropriate complete tests, all sixteen published EXEs, evidence and scoped commits pushed, clean workspace and automatic acceptance/closure; T594 remains open for remaining latency. |
| Original Owner Request | Desktop icon population is the worst remaining delay; improve generic execution incrementally, retain useful simplifications and do not focus only on DIR. |
| Similar-Issue Sweep | Review both classifier callers, truncated opcodes, ModRM groups, SETcc and untouched early families. Keep repeat-state and timing-fallback side effects at existing owners; no second mapping or broad speculative bypass. |
