# M5 T594 - Shared x86 execution architecture and latency

S36 is accepted and closed at `6af91bd96`. S37 research is active; T594 remains
open. [Proposal](../proposals/m5-x86-execution-latency.md) |
[Last release](../etc/evidence/t594-s36-dma-request-reuse.md)

## S37 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S37; one-session coordinator and executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's standing authorization to continue generic execution-efficiency research and automatically qualify subsequent S tasks. This S is research only; it does not alter Shared production or release artifacts. |
| Objective | Account for CPU-to-Machine per-instruction preparation, timing/observation copies and retirement publication; identify avoidable work without weakening asynchronous entry, exception restart or debug semantics. Resolve at most three concrete designs with preservation proof rather than leaving vague implementation tasks. |
| Non-goals | No second executor, ISA downgrade, App-specific shortcut, blanket checkpoint deletion, persistent cache, public ABI extension or repeated opcode-inventory audit. No PGO speedup presented as source improvement. No production change or EXE refresh in this research S. |
| Reference Baseline | S36 closure 6af91bd96 and its sixteen-artifact/source receipts. S35's sampled icon interval identifies ExecIns, scheduler, dispatch and execution-refresh locations; samples are not inclusive cost attribution. S33's checkpoint lifetime conclusions remain binding evidence. |
| Candidate Proposal | Trace actual readers/writers and callback boundaries for execution_refresh, timing capture, completed observation, retirement eligibility and publication. Screen redundant calculations or copies only where the same authoritative facts remain valid. Use existing fixed-work workloads before any new guest boot run. |
| Files And ABI Surface | Read src/test x86-core CPU/Machine and relevant x86-nxvm consumer wiring; write NXVM packet/proposal/evidence only. Owned scratch may contain temporary instrumentation and isolated candidates, never an alternate committed production path. Estimated durable research narrative 150-300 lines plus bounded receipts; zero production/test/API diff. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/source policy; coding-governance and architecture-governance skills. One owner, inward dependencies, preserved observable order, existing test owners and no test bloat. |
| Verification | Establish an explicit call/data-lifetime map from current source. Reuse existing no-PGO fixed-work execution and relevant semantic fixtures on both widths for selected candidates; compare guest instructions, ticks, final state and work counts. Inspect generated code when a source reduction changes throughput adversely. Research gates include documentation, LF, whitespace and unchanged production/artifact/input hashes. |
| Expected Markers | Each candidate has exact owner/file/diff estimate, retained boundaries, existing test owner and explicit selected/rejected disposition. No vague performance claim from samples alone; no selected candidate without equality of relevant outcomes. |
| Asset Needs | Reuse stable Ninja/ccache trees and existing code-owned tests. No external media needed initially. Scratch build/t594-s37 owned by this task, cap 512 MiB; native compile/probe 120 seconds each, no-progress 60 seconds, overall experiment bounded by its fixed guest workload. Long work hidden/background. Archive compact receipts and remove owned scratch before closure. |
| Reporting Requirements | Separate structural/work-count proof from measured throughput. Report concrete costs and preservation requirements, actual research/source diff, tested/unverified boundaries, explicit design dispositions and minimal receiving plan. |
| Stop Conditions | Stop a candidate for changed guest state/ticks/access order or evidence requiring an unapproved public contract. Investigate repeatable regressions instead of silently abandoning useful simplifications. Preserve all original inputs and unrelated sessions. |
| Exit Criteria | Completed owner/lifetime map and up to three resolved designs, applicable isolated double-width evidence, actual-change review, research gates, cleanup, committed/pushed evidence and clean workspace. Production baseline and sixteen EXEs unchanged; admit a separate implementation receiver for selected designs. |
| Original Owner Request | Improve the generic core rather than only DIR or a particular App; use manual-backed opcode review and structural/time/space reductions, investigate regressions and integrate useful changes incrementally. |
| Similar-Issue Sweep | Inspect ordinary retirement, no observer, observer enabled, REP continuation, asynchronous interrupt/fault entry, halted/waiting CPU, NEC emulation and debug publication. Distinct data lifetimes remain distinct unless proven equivalent. |
