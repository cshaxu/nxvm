# M5 T594 - Shared x86 execution architecture and latency

S18 is closed at fd10e8b86. S19 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S19 - RTC periodic shift representation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S19. |
| Admission And Approval | Coordinator admission under continuing generic performance approval and automatic S acceptance. Shared X86 NXVM production; NXVM, MyNES and MyRaidenII artifacts for required sixteen-EXE publication. |
| Objective | Apply the S18 proven private RTC rate representation, remove the periodic-deadline variable ceiling division and retain all phase/IRQ behavior. |
| Non-goals | No public API, new state, timing model, event suppression, keyboard/cache change, Lib/Emulator/CPU/App source or user media/INI change. No promise of a measured whole-Windows speedup. |
| Reference Baseline | S18 research 1601baade and closure fd10e8b86; S17 production/release c7148d142. |
| Candidate Proposal | S19 row, exact candidate and proof in S18 device calculation research/receipt. |
| Files And ABI Surface | src/x86-nxvm/chips/rtc146818/rtc.c, source manifest; expected +15/-17, no ABI or state. Reuse existing tests unless actual coverage review finds a concrete gap. All sixteen assets plus NXVM evidence and governance. |
| Applicable Rules | Single rate definition and clock owner, Types and component boundaries, no duplicated tests, LF/manifests, scoped commits, single-session coordinator/executor review and cached hidden background qualification. |
| Verification | Match applied source to screened candidate; both widths' existing RTC chip/calendar/board tests and required full unit/integration groups. Preserve S18 no-PGO proof separately. Reuse valid Core PGO counters and stable Ninja/ccache trees, -j8 builds; publish sixteen exact PE widths/versions/deployment hashes. |
| Expected Markers | Equal rate/phase/IRQ semantics, all focused and full test results, unchanged input media/configuration and compatible PGO hashes, sixteen published identities. No new native desktop latency comparison is required for this small arithmetic batch; use existing integration receiving and make no new latency claim. |
| Asset Needs | Own build/t594-s19 and inherit build/t594-s18, combined at most 2 GiB, logs 64 MiB. Builds 1200 seconds/stage, unit 900, integration 600; fixed probes 60. Confirm actual process exit before any restart/cleanup. Archive then clean both temporary directories; retain stable caches. |
| Reporting Requirements | Actual source/test delta, retained helper/consumers, correctness and performance boundaries, complete tests/artifacts/push identity, failures and unverified desktop/RDP boundaries. |
| Stop Conditions | Candidate mismatch, changed guest state/status/ticks, incompatible PGO, unexplained material regression, unsafe process cleanup or unexpected unrelated changes. Diagnose without weakening assertions. |
| Exit Criteria | Actual-diff review, full required dual-width qualification, sixteen published artifacts, scoped complete commits pushed, clean worktree and automatic coordinator acceptance. T594 remains open for remaining latency. |
| Original Owner Request | Reduce generic execution cost affecting Windows desktop icon drawing; retain useful incremental algorithm/structure improvements without relying on PGO or product special cases. |
| Similar-Issue Sweep | All three periodic-rate consumers, surviving oscillator-frequency helper, disabled/aliased rates, arbitrary timebases, wide phase and IRQ edge/calendar callers. No duplicate frequency table or hidden persistent state. |
