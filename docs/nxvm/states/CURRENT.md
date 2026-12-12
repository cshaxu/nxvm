# M5 T594 - Shared x86 execution architecture and latency

S59 closed at 5c925e5c2. S60 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S60, single session coordinator and executor. |
| Admission And Approval | Owner's ongoing x86 performance goal, automatic optimization sequence and architectural simplification request following S59. |
| Objective | Identify redundant work in the scheduler and Board. Test direct relative deadline selection against the current implementation. |
| Non-goals | No new scheduler, cache, ownership transfer, production changes or product publication in this research step. |
| Reference Baseline | Clean 5c925e5c2, S47 execution-chain counts are historical context only. |
| Candidate Proposal | Compare FPU and CPU WAIT remaining ticks directly, preserve representability, immediate and attachment semantics. Audit related short circuits and defenses. |
| Files And ABI Surface | Scratch X86 Core Machine selector and NXVM research records. No ABI or deployed changes. |
| Applicable Rules | Guide, CONTRIBUTING, execution, coding, architecture, documentation, roadmap, queue, layout and source policy. Preserve singular time and device owners. |
| Verification | Both cached-tree GCC toolchains without PGO, old/new selector output and query order across deadline edges, emitted code comparison, docs and LF checks. |
| Expected Markers | Zero mismatches including V30 retirement, refresh, attachment flags and overflow. Distinguish structure from measured performance. |
| Asset Needs | Repository sources only. No guest media required for isolated selector. |
| Reporting Requirements | Scope, experiments, limitations, dispositions, actual diff review and pushed record. |
| Stop Conditions | Owned build/t594-s60, 64 MiB, 120 seconds per background probe. Stop on mismatch and investigate. Preview cleanup after archival. |
| Exit Criteria | Tested decision on relative selection and explicit disposition of associated shortcuts, evidence saved, reviewed and pushed. Continue implementation separately under T594. |
| Original Owner Request | Optimize x86 simulation, examine direct connections, decoupling, short circuits and unnecessary special cases or defenses. |
| Similar-Issue Sweep | Check both selector callers, V30 advancement, Board deadline conversion, PIT, UART, media wrappers and ordinary bus boundaries. |
