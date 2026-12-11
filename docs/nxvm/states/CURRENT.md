# M5 T594 - Shared x86 execution architecture and latency

S48 closed at f0e7d12c9. S49 investigates remaining dormant FDC work on the
actual PC110 execution chain. T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S49; one session acts as coordinator then executor. |
| Admission And Approval | Owner requests continued generic performance optimization and prioritizes PC110 startup to the pen-location prompt; standing authorization covers automatic S planning and acceptance. S48 source/release baseline f0e7d12c9. |
| Objective | Resolve unnecessary dormant FDC advancement and deadline work without a second clock or cached device state; produce a concrete paired owner-local design and proof before production implementation. |
| Non-goals | No production/source manifest/artifact changes in this research S; no Lib/Emulator or App change, firmware shortcut, timing downgrade, permanent idle flag or suppressed regression. No blind cross-callback keyboard/DMA cache. |
| Reference Baseline | Clean pushed f0e7d12c9, S48 full qualification and sixteen releases; S47 actual counts show 121,957,064 FDC advances with 118,055,583 inactive after head unload. That count alone does not prove skipped work safe. |
| Candidate Proposal | Review all FDC phases and pending gates, then screen at most two cohesive reductions in advance_at and next_due_tick. Preserve elapsed publication, active media observations, pending reset/seek/head/byte/service events and ordering. |
| Files And ABI Surface | NXVM research evidence/CURRENT/proposal/history; disposable current-source FDC equivalents and existing owner fixtures under build/t594-s49. Potential future Shared src/x86-nxvm/chips/fdc8272/fdc.c only; no proposed public signature, type or state. |
| Applicable Rules | NXVM guide reading set, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout and source/research policy; coding and architecture governance skills. Device owns pending facts and exact time, no outward dependency. |
| Verification | Audit every phase and helper, independent no-PGO x64/x86 baseline/candidate existing FDC owner tests, finite state/deadline equivalence and fixed-work timing with equal state/callback outcomes. One actual PC110 comparison only after selection if necessary; keep published qualification unchanged and prove hashes. |
| Expected Markers | Equal full FDC state and ordered callbacks for valid idle/active/reset/seek/head/byte/service paths, unchanged absolute elapsed time and status/out-parameter semantics; reduced proven idle evaluation. No tests removed or assertions weakened. |
| Asset Needs | No firmware/media download or source import. Existing external BYOB only if actual receiving needed, copied inputs and original hashes; all sixteen published EXEs unchanged. |
| Reporting Requirements | Bounded designs, actual temporary diff, preservation counterexamples, source/measurement evidence and limitations; research P pushed then coordinator review/closure. Never label research as published speedup. |
| Stop Conditions | Hidden background jobs with live handles, 300s per compile/test/probe and stated guest limit; stable Ninja/ccache trees retained. Task scratch build/t594-s49 owned by this S, archive necessary receipts before preview-first cleanup. No unrelated process termination. |
| Exit Criteria | Complete disposition of the two FDC candidates, exact implementation/test receiver or explicit rejection, dual-width correctness/fixed-work evidence, actual diff review and docs/LF gates, unchanged production/artifact hashes, owned scratch cleanup and pushed research delivery. |
| Original Owner Request | Improve MyPC110 startup until the genuine guest asks to locate the handwriting pad; favor justified generic work reduction without bypassing guest execution. |
| Similar-Issue Sweep | FDC command/result versus execution/head-load phases, reset and seek completion, media removal, DMA/NDMA gates and overrun, same/backward/overflow tick inputs, deadline output preservation. Review neighbouring KBC/PIC/clock work only to avoid duplicating an existing optimization. |
