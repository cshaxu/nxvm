# M5 T594 - Shared x86 execution architecture and latency

S17 is closed at 3b6f47e6a. S18 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S18 - Remaining memory and device calculation research

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S18. |
| Admission And Approval | Coordinator admission under the owner's continuing generic performance authorization and automatic S acceptance. NXVM research documents only; no production, shared tests, artifacts or sibling changes. |
| Objective | Resolve the next bounded generic optimization from S16's measured CPU/memory/device hotspots on the S17 baseline, with concrete equivalence, cost and invalidation evidence before implementation. |
| Non-goals | No device skipping, copied live state, new clock, product special case, API or production patch; do not claim desktop latency solved. |
| Reference Baseline | S17 release c7148d142 and closure 3b6f47e6a; S16 exact-code attribution. |
| Candidate Proposal | S18 row. Finite batch: RTC periodic deadline arithmetic, KBC endpoint observation/adapter work, and physical page geometry versus route proofs. Each receives an explicit disposition. |
| Files And ABI Surface | NXVM Current, proposal, evidence/index and history; estimated 120--250 added documentation lines plus measured JSON receipt. Scratch probes only under build/t594-s18; source/test/API and artifact delta zero. |
| Applicable Rules | Single mechanism/state owner, inward dependencies, no-PGO equivalent-work comparison, no gratuitous test duplication, existing source provenance and hidden bounded execution. |
| Verification | Read full affected mechanisms and callers. For any selected arithmetic change enumerate supported register/divider states and representative full-width phases, compare exact results and nonmutation against current source on both widths, then compare no-PGO fixed-work cost. For cache proposals enumerate invalidators and acceptance distinctions; reject semantic conflation. Reuse current tests as named future regression owners. |
| Expected Markers | Equal statuses/output/state, reproducible case counts and fixed-work checksums, positive and negative timing retained, three candidate dispositions with concrete implementation scope or exclusion reason. |
| Asset Needs | Own build/t594-s18, at most 1 GiB and logs 32 MiB; per compiler 120 seconds, fixed probe 60 seconds, no progress 30 seconds. No guest media or native run required for arithmetic research; preserve stable Ninja/ccache. Archive and clean or explicitly transfer scratch. |
| Reporting Requirements | Explain actual work removed, unchanged contracts, dual-width proof and limits, expected production/test diff, and next receiver. No full-suite or published speed claim from a local benchmark. |
| Stop Conditions | Mismatched state/result, unexplained regression, required wider public change or missing invalidation proof. Resolve the design in research rather than passing an unspecified fix to implementation. |
| Exit Criteria | Every finite batch member has a reviewed disposition, any selected design has dual-width correctness/cost evidence and concrete scope, documentation checks and actual-diff review pass, complete research commit pushed and clean; no EXE refresh for unchanged production. |
| Original Owner Request | Windows desktop icons remain slow; improve generic core/device execution and accept useful structural/algorithmic reductions without relying on DIR or hiding problems with PGO. |
| Similar-Issue Sweep | RTC advance/deadline/square-wave consumers and divider encodings; keyboard BAT/repeat/response callbacks; page geometry, live query, write and invalidation paths. Separate existing optimizations from genuine remaining duplication. |
