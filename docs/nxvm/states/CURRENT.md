# M5 T594 - Shared x86 execution architecture and latency

S40 is accepted and closed at `98054972a`; S41 research is active.
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md)

## S41 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S41; one-session coordinator and executor. |
| Admission And Approval | Coordinator admission 2026-12-11 under the owner's standing instruction to continue generic performance research and automatically accept completed optimization batches. S40 is pushed and clean before admission. |
| Objective | Resolve avoidable work on the actual non-paged CPU-to-memory path and its generated code, producing concrete bounded designs and preservation evidence for the remaining Windows throughput problem. |
| Non-goals | No mouse multiplier, App-specific CPU path, guest timing downgrade, new persistent cache, production/API/test-tree edit or artifact refresh in this research S. Do not assume standard-mode accesses perform page walks or that source-level tracing names imply runtime logging. |
| Reference Baseline | 98054972a; S40's source and sixteen artifact hashes. S39's exact-release CPU/memory/scheduler observations guide priority. S18's callback/geometry decisions and S20's adverse segment-check experiments remain evidence, not candidates to relabel. |
| Candidate Proposal | First trace the real/non-paged protected read/write/fetch paths and inspect generated x64/x86 code without PGO. Ordinary single-page translation already has a non-paging bypass and trace-entry macros are empty. Investigate remaining handoff, repeated validation and span preparation at their existing owners; resolve at most two useful designs with fixed-work and failure-boundary proof, or explicitly retain a mechanism when no reduction is established. |
| Files And ABI Surface | Read src/x86-core/cpu and machine, relevant x86-nxvm memory/device adapters, and their existing fixtures. Durable changes are NXVM research/proposal/history/current records only; scratch candidates stay in build/t594-s41. Production, public contracts, Shared manifests, all eight Apps and sixteen release artifacts remain unchanged. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout and source policy; existing coding/architecture governance skills. CPU owns translation and exceptions; Core owns routes/transactions; no App or MMIO bypass. No third-party source or media import. |
| Verification | Follow each candidate's actual callers and consumers; inspect both-width generated work. Reuse existing CPU/Memory fixtures and bounded no-PGO equal-work probes with matching final state, tick counts, failure ordering, observer/transaction effects and page/bus boundaries. Retain commands, source identities and limits. No full suite or sixteen-EXE refresh without production changes. |
| Expected Markers | Existing fixture success markers and equal final state/ticks; ordinary RAM, cross-page, protected/real mode and side-effect routes remain distinguishable. Reject claims based only on fewer C lines or a host-PC sample. |
| Asset Needs | Existing stable Ninja/ccache trees and fixture code; no new real guest boot or media copy planned. Scratch build/t594-s41, cap 512 MiB. Hidden compile/link jobs budget 180 seconds each, fixed-work jobs 120 seconds, bounded batch 600 seconds with live progress checks. |
| Reporting Requirements | Explicit already-optimized/retain/select disposition; concrete owner, exact candidate diff and invalidation/failure boundaries. State generated-work reduction separately from measured throughput and Windows responsiveness. Preserve rejected evidence and cleanup receipt. |
| Stop Conditions | No unexplained guest state/tick/exception or callback-order difference; no uninitialized data escaping its valid branch; no production mutation, owner-input change or guessed latency claim. A public-contract requirement receives a separate reviewed implementation design. |
| Exit Criteria | Actual non-paged chain and generated-code review complete; at most two candidates fully decided with necessary both-width proof and ready implementation details. Baseline production/artifact/input hashes unchanged, research gates and actual-change review pass, scoped delivery pushed and owned scratch cleaned. |
| Original Owner Request | Machine execution remains too slow in Windows; mouse heaviness is treated as a symptom, not an assumed OB300-specific scaling defect. Integrate sound generic work/structure reductions absent material regressions, with source comparisons before PGO. |
| Similar-Issue Sweep | Single/cross-page reads and writes, instruction fetch, 16-bit bus lanes, reset/SMM/preview provenance, parity/MMIO/overlays, transaction begin/commit/cancel and trace callbacks. Reuse current source owners and prior decisions; do not create a parallel fast executor. |
