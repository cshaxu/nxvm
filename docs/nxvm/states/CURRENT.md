# M5 T594 S4 - Execution throughput and receiving latency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: owner accepted S3 on 2026-12-05; S4 is the next planned subtask in open T594. |
| Admission And Approval | Owner accepted S3 and requested S4 execution on 2026-12-05. Standing authorization permits necessary generic performance changes and intra-T planning; owner corrected the redundant approval request and resumed execution. S4 now implements the three evidence-backed Core candidates. One session performs coordinator/executor roles. Targets: Shared X86 Core source/tests; receiving NXVM family, MyNES and MyRaidenII artifacts; NXVM evidence. |
| Objective | Retain S4 measurements and implement the raw-provider lower bound, sorted partial-prefix scan and identity-ratio inverse clock. Verify unchanged semantics, then measure actual receiving performance without App shortcuts. |
| Non-goals | No public API, timing-model precision, pacing, App logic, INI, media-master or sibling changes. Lib/Emulator untouched. No cached dynamic provider decision or new optimizer framework. |
| Reference Baseline | Accepted S3 delivery 52c826aa9, production 39c39047e; sixteen published EXEs; each width passed 717 unit and 48 integration tests. T593 timings remain historical rather than a controlled same-build comparison. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md), [ledger](../etc/evidence/t594-s1-execution-architecture.md), [research](../etc/evidence/t594-s1-research-design.md), [guest budgets](../etc/evidence/t591-s4-ob300-dos-baseline.md). |
| Files And ABI Surface | src/x86-core/machine/{memory.c,memory.h,clock.c}; existing memory registration and rational-clock tests; two manifests. Estimated production +14/-2 before comments, tests +25-50/-8-15. One private lib_u32 raw bound (alignment +8 bytes x64/+4 x86), no public ABI. Publish all sixteen existing-version EXEs in product-scoped commits. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/DOCUMENT/ARCHITECTURE/CODING, NXVM architecture/coding/roadmap and source policy. No third-party import; owner media remain read-only and uncommitted. |
| Verification | Focused dual-width existing memory registration, rational clock and scheduler tests; manifest/dependency gates. Cached complete Release builds, complete unit and integration suites on x64/x86 using stable Ninja trees. Verify and deploy all sixteen artifacts. Sequential fixed-work and actual DOS receiving after build/test completion; retain original budgets. Document native/RDP limits accurately; documentation/LF/diff review. |
| Expected Markers | Matching fixed-work semantic results; measured times and failed thresholds preserved. Original boot budgets 60 s x64/90 s x86, DIR 1 s, key echo 250 ms, pause 1 s unchanged. A missed budget is a result, not permission to relax it. |
| Asset Needs | Existing verified BYOB inputs and stable build/.ninja + build/.ccache. S4 temporary research/release logs <=4 GiB, per probe <=300 s, link <=180 s; full build/test <=3600 s, no-progress <=600 s. Hidden pollable jobs, -j8; integration serial when required by existing labels. Preserve INI/media; remove disposable protected inputs after worker exit. |
| Reporting Requirements | Explain generic cost attribution first, receiving latency second; distinguish comparable/historical timings and operation-count/measured-speed evidence. Complete evidence, commit/push clean delivery, return for review. |
| Stop Conditions | Semantic mismatch, unbounded work, unexpected media write or required unrelated contract change triggers diagnosis. No suppressed check, relaxed budget or speculative new mechanism. |
| Exit Criteria | Three mechanisms and minimal regressions implemented; required full dual-width build/tests and sixteen deployed identities/hashes recorded; actual-change review and clean push. Report latency misses honestly; do not close the overall performance goal from unit success. |
| Original Owner Request | Accept S3, admit S4, verify throughput/startup/DIR. Generic emulator execution is the target; DIR is one symptom, not a special-case optimization target. |
| Similar-Issue Sweep | Register, routed RAM/ROM and board-equipped workloads; distinguish CPU execution, memory routes, timing/scheduling, guest work and host wait/publication. Retain S1 rejected mechanisms unless new evidence justifies a separately admitted correction. |

| Task | Status |
| --- | --- |
| T594 S4 | P12 implementation and fresh receiving qualification active. Historical P1 measurements: [review](../etc/evidence/t594-s4-performance-review.md), [results](../etc/evidence/t594-s4-performance-results.json). Boot/input/pause pass; DIR 4.436 s x64 / 6.080 s x86 misses 1 s. Internal component percentages remain unmeasured; no performance-goal closure. |
| T594 S3 | Owner accepted and closed 2026-12-05. [Review](../etc/evidence/t594-s3-chip-reductions.md), [verification](../etc/evidence/t594-s3-verification.json); sixteen releases pushed through 52c826aa9. |
| T594 S2 | Owner accepted and closed 2026-12-04. [Review](../etc/evidence/t594-s2-core-reductions.md). |
| T593 | Stage-closed through 50860418a; inherited latency obligations remain in T594. |

S4 P1-P11 completed research and scratch qualification; details and limits are
in the linked review/results. The owner corrected the redundant approval
request and resumed the standing authorized work. That agent-created blocker
is withdrawn. P12 implements the three proved candidates at their Core owner.

Current source diff: production +17/-2 including comments, existing tests
+25/-7, two manifests refreshed. No Lib/Emulator/App source or public API change.
Focused dual-width tests pass (3/3 each). Sixteen-product cached publication
completed successfully. Fresh x64 qualification passes 717/717 unit and 48/48
integration tests. Fresh x86 qualification also passes 717/717 unit and 48/48 integration.
All sixteen deployed identities and hashes pass. Actual guest and alternating
x64 recheck are recorded in the S4 review; DIR still misses its original budget.
Earlier S3 passes do not qualify changed production.
Original latency budgets remain unchanged; S4/T594 stay open for delivery and
owner acceptance. Temporary work is owned by build/t594-s4 under the above budget.
