# M5 T594 S9 - Comparison-string instruction consolidation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S8 closure at 957a39171. T594 remains open. |
| Admission And Approval | The owner authorized incremental integration of proved structural reductions in T594. Execute the bounded next proposal item after verified S8 closure. Coordinator and executor share one session. |
| Objective | Share the existing memory-string control structure with CMPS and SCAS while preserving width, REP termination, memory order, fault checkpoints and timing. |
| Non-goals | Keep dispatch, compare primitives, CPU state, timing, machine scheduling and App behavior unchanged. Leave other instruction families and performance candidates for their own evidence. |
| Reference Baseline | Accepted S8 release 7f5410157 and closure 957a39171. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md), S9. |
| Files And ABI Surface | X86 Core cpu/cpu_instructions.c and its manifest. Estimated +18/-294 C lines. No interface, state, callback or test infrastructure change. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared execution, architecture, coding and documentation rules, NXVM architecture, roadmap, layout and source policy. Existing inward dependency direction remains unchanged. |
| Verification | Review actual diff and manifest. Compare optimized no-PGO machine code on x64/x86 against S8. Reuse existing CMPS, SCAS, MOVS, STOS, LODS, execution-fault and repeat-timing tests, then qualify both full inventories on the stable Ninja graphs. Publish, verify and receive all sixteen release EXEs. |
| Expected Markers | Identical no-PGO instruction object text; unchanged focused behavior and full test inventories; record both MyOB300 DOS receiving results against the inherited budgets. |
| Asset Needs | Stable Ninja and ccache, existing read-only BYOB fixtures, disposable build/t594-s9. Hidden job, eight build jobs, 900 s per full phase and 4 GiB temporary budget. |
| Reporting Requirements | Actual lines, pre-PGO codegen, focused/full results, release identities, guest results and open latency budget. |
| Stop Conditions | A generated hot-path difference without explanation, guest semantic or timing difference, release verification error, or concurrent source change in scope. |
| Exit Criteria | Actual diff reviewed, both full suites passed, sixteen artifacts verified at their release paths, receiving evidence and clean verified remote delivery. Close after acceptance. |
| Original Owner Request | Continue optimizing x86 execution and incrementally integrate proved reductions in code or complexity while retaining correctness. |
| Similar-Issue Sweep | Check MOVS, STOS and LODS specializations, and compare forms' zero-count, REP condition and early fault behavior. |

## Verified comparison-string release

CMPS and SCAS reuse the memory-string control definition with their original
transfer and repeat predicate. Optimized no-PGO object text matches the
S8 baseline byte for byte on both widths. Each width passed 716 unit and 48
integration tests. All sixteen final release artifact identities are verified.
[Release receipt](../etc/evidence/t594-s9-string-consolidation-release.json)

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 27.609 s | 2.046 s | 187 ms | 344 ms |
| x86 | 35.219 s | 2.453 s | 219 ms | 344 ms |

T594 retains its original latency targets.
