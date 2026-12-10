# M5 T594 - Shared x86 execution architecture and latency

S20 is closed at 3f2335ed3. S21 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S21 - Desktop operand and video-memory transaction research

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S21. |
| Admission And Approval | Owner's continuing generic optimization approval and automatic S acceptance; coordinator admits bounded research after S20 closure. No production implementation is selected by this admission. |
| Objective | Attribute and simplify repeated work along actual operand memory transactions behind slow Windows Program Manager icon population, distinguishing RAM, video/MMIO and external-cycle ownership. |
| Non-goals | No dropped guest work, lower display cadence, widened AM386SXLV/V30 bus lanes, timing downgrade, App-name special case, second executor, Lib/Emulator changes, configuration/media/artifact change. No extracted-helper timing presented as whole-desktop improvement. |
| Reference Baseline | S20 closure 3f2335ed3; S19 published release 85683838c. S16 all-thread native sampling, S15 page-proof implementation and current candidate ledger. Reject S20's concrete segment replacements rather than reintroduce them without new evidence. |
| Candidate Proposal | S21 row. One bounded batch: CPU operand bus preparation/publication, Core transaction/routing, and actual CT-VGA memory reception; map consumers before selecting a source reduction. |
| Files And ABI Surface | Read x86-core/cpu/cpu_instructions.c, machine/cpu_bus.c, memory.c, transaction sources/headers; x86-nxvm board memory adapters and chips/ct-vga; existing tests and MyOB300 adapter as receiver. Only documentation and scratch research changes initially; no public API or persistent state proposal. |
| Applicable Rules | Single owner per transaction and state, Types and inward dependencies, preserve observation and failure boundaries, fixed-work no-PGO proof before release PGO, minimal existing fixture reuse, sequential coordinator/executor review. |
| Verification | Trace actual RAM and video read/write call paths including split lanes, SMM, preview, reset fetch, lock, callbacks and unsupported/error outcomes. Count repeated operations or inspect generated work before timing. For a justified candidate, compare exact values, trace/order, status and guest ticks on both widths using existing fixtures; then one appropriate native icon-phase receiver if selected. |
| Expected Markers | Named retained and removable responsibilities, explicit real-path evidence, exact candidate diff, fixed workload/checksum and no-PGO costs, and select/reject disposition with whole-machine limitations. |
| Asset Needs | Own build/t594-s21 only when needed, at most 1 GiB and 32 MiB logs; hidden background compilation at most 180 seconds per tool, probes 60 seconds, native receiver 300 seconds with separate approved disposable media outside caches. Original .ninja/.ccache stay reusable. Archive evidence then clean owned scratch. |
| Reporting Requirements | Separate observed icon-phase facts from algorithm hypotheses, production-code simplification from local throughput, and native from synthetic coverage. Record exact files/diff before implementation admission. |
| Stop Conditions | Any semantic/trace/tick mismatch or unsafe side-effect omission. Refine the owning mechanism or reject the concrete candidate; do not widen scope or weaken assertions to obtain a pass. |
| Exit Criteria | Complete responsibility map and bounded candidate decisions, reviewed evidence and implementation plan if selected, unchanged source/test/artifact baseline for research, documentation checks and scoped pushed commits, clean tree; automatic S closure, T remains open. |
| Original Owner Request | Windows desktop icons are currently the worst perceived phase; continue generic execution optimization automatically, keeping worthwhile simplifications and investigating regressions rather than optimizing only DOS DIR. |
| Similar-Issue Sweep | Read/write and ordinary/locked/preview paths, RAM/ROM/live provider, instruction/data/SMM provenance, external BEGIN/COMMIT/CANCEL, 8/16/32-bit lane owners, CT-VGA paging/plane/latch/write modes, callback and error ordering. |

Initial source review: CPU `_kma_read_bus` publishes external-cycle BEGIN and
COMMIT/CANCEL around the real Machine read provider. That provider separately
owns transaction begin/commit/cancel and dispatches SMM/reset/instruction/data
access. Core routing selects backing RAM, ROM or a live device; MyOB300's
video adapter forwards to the shared CT-VGA memory owner. These boundaries
have different duties and must not be merged merely because both say
transaction. CT-VGA capture work and CT-VGA guest memory work are also distinct;
the low S16 capture sample count does not establish the cost of the latter.
