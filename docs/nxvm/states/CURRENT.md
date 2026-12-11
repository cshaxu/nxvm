# M5 T594 - Shared x86 execution architecture and latency

S48 implementation, full qualification and sixteen publications are complete.
Shared P1 cd0806597 and receiver P2/P3 563e7a10d/842dd719e are pushed; NXVM
delivery and coordinator acceptance are next. T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S48; one session switches coordinator/executor roles. |
| Admission And Approval | Owner's PC110 boot-to-pen-location objective, standing approval of useful generic reductions and automatic S acceptance; accepted S47 design at 5fd0e1c94, pure closure 3efc407bc. |
| Objective | Align DMA pending-service observation with active-primary continuation, remove proven Core idle service fallback, and skip FDC empty head-unload scans without changing guest timing or functional order. |
| Non-goals | No Lib/Emulator, App source, firmware, INI, CMOS or media change. No permanent cache, new API/state/thread, hardware timing downgrade, guest polling bypass or unsupported Core-only shortcut. |
| Reference Baseline | Clean pushed 3efc407bc; source/publication baseline S46, accepted S47 dual-width fixtures and fixed-work proof. Actual no-PGO x64 receiving 87.012s baseline/80.274s combined prototype, single-observation limit. |
| Candidate Proposal | Integrate the exact paired patches and FDC mask guard in [S47 evidence](../etc/evidence/t594-s47-execution-chain.md); retain all active transfer, secondary-reset, controller-disable, LOCK/READY/HOLD, prefetch and event-order paths. |
| Files And ABI Surface | Shared: src/x86-core/machine/machine_scheduler.c and attachment_interface.h comment; src/x86-nxvm/board-base/dma_bus.c and chips/fdc8272/fdc.c; existing executor/DMA tests and four source/test manifests as needed. NXVM: task evidence and twelve PC EXEs. MyNES/MyRaidenII: their two EXEs each. No layout, signature or exported symbol change. |
| Applicable Rules | NXVM guide/Task Reading Set, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/source policy; coding/architecture governance skills. Inner ownership, one request/service path, no duplicate state; every P has one declared target. |
| Verification | Dual-width owner and inner-component tests, manifest/dependency/Types gates, cached aggregate builds and full registered unit/integration suites, all sixteen publications with hash/PE/version identity. Actual released PC110 prompt and pause/resume/exit with copied inputs; follow an observed cross-run release timing difference with one sequential same-host committed-baseline run per width. Source performance evidence remains no-PGO and separate from release receiving. |
| Expected Markers | No idle DMA callback for a false authoritative request; active primary survives secondary clear, exact transfer still completes; masked idle/disabled controllers remain idle. Four-million-instruction state/tick/service equality already proven by S47. FDC zero-mask scan changes no state; real pen prompt 68a22286. |
| Asset Needs | Existing embedded BYOB firmware and copied PC110 PersonaWare/CMOS for receiving; preserve owner INI/media/snapshots. Sixteen current-version EXEs only, no protected inputs added. |
| Reporting Requirements | Actual source/test diff, preserved paths, code-quality review, full-suite/publication receipts and exact receiving limitations; scoped commits immediately pushed, final clean worktree. |
| Stop Conditions | Hidden persistent jobs, same native handle polled. Stable .ninja/.ccache trees; build/t594-s48 is disposable task-owned scratch. Focused steps 300s, actual receiving 300s; full existing test budgets unchanged, aggregate phase 3600s with output/progress checks. No unrelated process termination. |
| Exit Criteria | Actual implementation review, all sixteen cached builds/publications verified, mandated dual-width full tests pass, manifest/docs/LF/diff checks, original input hashes retained, archived evidence and safe owned scratch cleanup, scoped pushed P delivery then coordinator automatic closure. |
| Original Owner Request | Improve MyPC110 startup until the real pen-location prompt; include justified generic simplification and preserve all products, not a BIOS or PC110-specific shortcut. |
| Similar-Issue Sweep | DMA request versus ongoing service, single/two-controller, mask/master clear, no provider, zero clocks, legacy profiles, wait quanta and failed HOLD; FDC pending/active heads and seeks; verify no stale cache or other phase is skipped. |
