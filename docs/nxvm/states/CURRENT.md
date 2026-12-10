# M5 T594 S10 - Integrated execution and latency review

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after the accepted S9 closure at 1d632045a. T594 remains open. |
| Admission And Approval | Owner standing direction to continue incremental performance work and adjust internal S sequencing, followed by explicit S9 acceptance. S10 uses the approved proposal's existing research boundary. Coordinator and executor share one session. |
| Objective | Reassess the integrated execution path and disposition the next candidates using pre-PGO equivalent-work and real guest evidence. Explain the observed x86 cold DIR slowdown before selecting the next implementation. |
| Non-goals | No production, public ABI, timing grade, guest behavior or release change in this review. No SoftPC work or external asset write. |
| Reference Baseline | Published S9 2353981d3, closed by 1d632045a. Identify isolated combined and live-provider prototype deltas against this baseline. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md), S10. |
| Files And ABI Surface | NXVM current packet, proposal and one review evidence record. Estimate +100 to +180 documentation lines, no production or test diff. Isolated diagnostic source under the temporary evidence directory only. |
| Applicable Rules | NXVM guide; CONTRIBUTING; shared execution, documentation, architecture and coding; NXVM roadmap, architecture, layout, source and research policy. Preserve inward dependencies and existing transaction semantics in every proposed design. |
| Verification | Reconcile fixed-work traces and compare equivalent release-derived inputs without PGO. Reverse the order of the observed x86 cold DOS pair with the same EXE and read-only fixture. Separate elapsed time, thread CPU, retired instructions and guest ticks; use narrow attribution if the regression reproduces. Check published identities and documentation links. |
| Expected Markers | Identical fixed firmware retirements, ticks and trace digest; observed DOS prompt, VER, DIR, key echo and pause. Record the original one-second DIR budget separately from the candidate result. |
| Asset Needs | Reuse the sealed diagnostic EXEs and stable Ninja/ccache when recompilation is necessary. Active scratch build/t594-s10, with read-only prior S9 evidence and verified read-only BYOB inputs. Hidden jobs, 140 seconds elapsed and 115 seconds no progress per DOS run, 4 GiB scratch budget. |
| Reporting Requirements | Identify exact measured coverage, confirmed and unresolved regressions, candidate disposition, next bounded implementation and unverified release or desktop cases. |
| Stop Conditions | Guest semantic mismatch, evidence or fixture hash change, concurrent in-scope modification, or diagnostic exceeding its stated budget. |
| Exit Criteria | Fixed and real workloads collected, material regression attributed or bounded by contradictory measurements, next candidate and its qualifying tests specified, durable evidence and ledger updated, governing documentation validated, pushed review packet ready for acceptance. |
| Original Owner Request | Continue optimizing shared x86 execution, include proved structural reductions, and investigate any apparent regressions instead of discarding the work. |
| Similar-Issue Sweep | Review shared scheduler and CPU costs, route proof, parity and host pacing separately. Audit alternative consumers and preserve trace, IRQ, DMA, cache, reset and partial-placement boundaries. |

The [integrated review](../etc/evidence/t594-s10-execution-latency-review.md)
records the dual-width fixed-work result, real DOS runs and the proposed
S11 and S12 receivers. The faster x86 DOS startup reproduced after
reversing the order. The earlier first-DIR regression did not reproduce.
S10 is ready for review, and no production change was made.
