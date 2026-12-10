# M5 T594 - Shared x86 execution architecture and latency

S19 is closed at 213c30445. S20 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S20 - Protected operand range-check research

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S20. |
| Admission And Approval | Owner's continuing generic optimization approval and automatic S acceptance; coordinator admits bounded research after S19 closure. Documentation/research only, no Shared production change. |
| Objective | Decide whether one segment-range owner can replace duplicate Stack/Data limit setup and wide lower-bound arithmetic while preserving complete admission and error behavior. Target the execution work behind Windows icon population. |
| Non-goals | No dropped protection checks, paging shortcut, wider guest bus transaction, new cache/state/API, instruction executor, Lib/Emulator/App/media/INI or artifact change. No desktop speed claim from a local probe. |
| Reference Baseline | S19 closure 213c30445, release 85683838c. Current CPU instruction source and actual private type definitions; S16 execution sampling and existing candidate ledger, including the earlier last-byte draft regression. |
| Candidate Proposal | S20 row; consume the segment validation/range mechanism as one finite batch. This is not revival of the rejected inclusive-last-byte draft. |
| Files And ABI Surface | Read src/x86-core/cpu/cpu_instructions.c and its actual headers/callers/tests; scratch candidate and probes only under build/t594-s20. Commit research evidence, disposition, proposal and task records. Expected tracked source/test delta zero. |
| Applicable Rules | Single segment-validation owner, original exception precedence and Types, no repeated permanent test implementation, no-PGO cost before release PGO, LF and evidence provenance, sequential coordinator/executor review. |
| Verification | Compare full segment result and exception outputs over named segment/profile/mode/access/limit/offset/width cases; retain invalid/empty expand-down and wrap cases. Inspect actual generated code and alternate fixed-work arms on both host widths without PGO. Reuse existing focused fixtures where needed, not real DOS waits for each draft. |
| Expected Markers | Exact semantic equivalence or explicit counterexample; source identities, operation/static-code changes and bounded timing with limitations. Every candidate receives select/retain/reject with a concrete implementation obligation. |
| Asset Needs | Own build/t594-s20, at most 1 GiB, logs 32 MiB. Hidden background compiler/probes, 180-second compile and 60-second fixed-run budgets; original stable cache trees remain untouched. No external media needed. Archive and clean scratch or explicitly transfer only selected candidate to its immediate receiver. |
| Reporting Requirements | Concrete simplified design, estimated actual candidate diff, finite proof coverage, disassembly/cost results, prior-draft distinction and unverified whole-desktop impact. |
| Stop Conditions | Error/status/side-effect mismatch, private-layout mock, unexplained regression or unsafe temporary process ownership. Refine the design or reject with evidence rather than weaken tests. |
| Exit Criteria | Complete research disposition and implementation design, actual-change review, unchanged sixteen artifact hashes and production/test trees, documentation checks and scoped pushed commits; automatic S closure, T remains open. |
| Original Owner Request | Windows desktop icons remain slow; improve generic execution architecture and calculation rather than optimize only DIR or visible cursor behavior. |
| Similar-Issue Sweep | Code/Stack/Data/table segments, real/protected/virtual modes, V30 bypass, legacy IDTR base/limit, force/read/write paths, stack/TS/GP/internal error ordering. Preserve same-page/cross-page and bus lane owners. |
