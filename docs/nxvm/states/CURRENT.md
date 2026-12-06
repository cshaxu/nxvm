# M5 T594 S4 - Execution throughput and receiving latency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: owner accepted S3 on 2026-12-05; S4 is the next planned subtask in open T594. |
| Admission And Approval | Owner requested S3 closure and S4 execution on 2026-12-05, emphasizing generic execution efficiency rather than treating DIR as the optimization target. One session performs coordinator/executor roles sequentially. Target: NXVM research/evidence/governance. |
| Objective | Reconcile ledger A1-A11 after S2/S3; measure fixed guest work through CPU/Machine and actual boot/DIR latency. Separate host CPU time, wall time, retired work, guest ticks and observer overhead. |
| Non-goals | No production, permanent test, public API, model, pacing, INI, media-master or sibling change. No DOS-specific shortcut or new optimizer; no usability claim from correctness tests alone. |
| Reference Baseline | Accepted S3 delivery 52c826aa9, production 39c39047e; sixteen published EXEs; each width passed 717 unit and 48 integration tests. T593 timings remain historical rather than a controlled same-build comparison. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md), [ledger](../etc/evidence/t594-s1-execution-architecture.md), [research](../etc/evidence/t594-s1-research-design.md), [guest budgets](../etc/evidence/t591-s4-ob300-dos-baseline.md). |
| Files And ABI Surface | NXVM Current/proposal/history/indexed evidence; reuse project-owned probes under build/t594-s4. No tracked source/test/ABI change expected. Estimated documentation +120-250/-20-40, plus compact measured JSON. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/DOCUMENT/ARCHITECTURE/CODING, NXVM architecture/coding/roadmap and source policy. No third-party import; owner media remain read-only and uncommitted. |
| Verification | Check sixteen artifact hashes and prior full qualification. Sequential x64/x86 fixed-work probes with identical retired/tick/result checks, wall and thread CPU timing. Existing real-DOS harness with fresh disposable inputs: boot, key echo, pause and DIR. Account for observer overhead before attributing production cost. Reconcile unchanged native-path evidence and report new native/RDP scope accurately. Documentation/LF/diff gates; no duplicate full qualification for unchanged production. |
| Expected Markers | Matching fixed-work semantic results; measured times and failed thresholds preserved. Original boot budgets 60 s x64/90 s x86, DIR 1 s, key echo 250 ms, pause 1 s unchanged. A missed budget is a result, not permission to relax it. |
| Asset Needs | Verified external System Card and owner disk archive only; disposable copies under build/t594-s4, <=2 GiB. Probe <=300 s, link <=180 s, no-progress <=120 s, output <=2 MiB/run. Hidden background jobs and stable Ninja/ccache. Sequential measurement without competing builds. Stop/join, archive metrics/hashes, then delete disposable protected media. |
| Reporting Requirements | Explain generic cost attribution first, receiving latency second; distinguish comparable/historical timings and operation-count/measured-speed evidence. Complete evidence, commit/push clean delivery, return for review. |
| Stop Conditions | Semantic mismatch, unbounded work, unexpected media write or required production change triggers coordinator diagnosis/replan. No speculative production fix or suppressed check. |
| Exit Criteria | Complete fixed-work/real-guest measurements, retained-path review and honest budget disposition; reconcile unchanged full qualification and sixteen releases, review actual diff and push clean delivery. T closure needs owner direction if inherited budgets remain unmet. |
| Original Owner Request | Accept S3, admit S4, verify throughput/startup/DIR. Generic emulator execution is the target; DIR is one symptom, not a special-case optimization target. |
| Similar-Issue Sweep | Register, routed RAM/ROM and board-equipped workloads; distinguish CPU execution, memory routes, timing/scheduling, guest work and host wait/publication. Retain S1 rejected mechanisms unless new evidence justifies a separately admitted correction. |

| Task | Status |
| --- | --- |
| T594 S4 | P1 measurements delivered for owner review: [review](../etc/evidence/t594-s4-performance-review.md), [results](../etc/evidence/t594-s4-performance-results.json). Boot/input/pause pass; DIR 4.436 s x64 / 6.080 s x86 misses 1 s. Internal component percentages remain unmeasured; no performance-goal closure. |
| T594 S3 | Owner accepted and closed 2026-12-05. [Review](../etc/evidence/t594-s3-chip-reductions.md), [verification](../etc/evidence/t594-s3-verification.json); sixteen releases pushed through 52c826aa9. |
| T594 S2 | Owner accepted and closed 2026-12-04. [Review](../etc/evidence/t594-s2-core-reductions.md). |
| T593 | Stage-closed through 50860418a; inherited latency obligations remain in T594. |

S4 changes governance/evidence only. All sixteen release hashes/PE widths match
S3; accepted 717 unit and 48 integration passes per width are reused, not rerun.
Disposable card/disk copies were removed after worker exit; external masters
and user assets are unchanged. Small replay material remains in build/t594-s4
for owner review under the stated budget. T594 remains open.

S4 P2 qualifies the previously missing call-count boundary: both widths and
three neutral workloads retain 1:1 CPU/retirement publication, with no nested
publication. Intrusive short-interval estimates are rejected as production
percentages. Actual Board scheduler split counts remain the next research
boundary; no new production optimization is claimed or admitted by this result.

S4 P3 completes actual Board operation counts on both widths: one publication
per retirement, about 1.059 scheduler iterations per publication, and zero L1/
blocked fallback. Roughly one deadline scan and two Board phase callbacks per
instruction remain; 5.65% of queries shorten a step. The next design question
is ordinary device-work frequency, not a presumed runaway single-tick loop.
Counts are not exclusive runtime percentages or a new production fix.

S4 P4 identifies an exact identity-ratio inverse-clock candidate and verifies
it against the current C function on one million cases per host width. Existing
overflow/error behavior is retained. PIC phase dependencies rule out simply
deleting periodic refresh. The review records scope and a +4-line production
estimate; no production candidate is merged and no overall speedup is claimed.

S4 P5 obtains 3,827 external native x64 worker-PC samples with target/sampler
exit zero. Routed-read clones account for 12.91% of samples; the scheduler
symbol accounts for 3.03%. These are not component CPU percentages. The review
documents the sampler exit-race correction, source and limitations. Next
research prioritizes memory-route work; no production or artifact change.

S4 P6 counts actual x64 memory work: 1.900 billion raw-provider candidate
checks for 211 million resolutions, with zero raw query callbacks. Negative
page decisions dominate; simply enlarging the plain-RAM cache is not the
answer. The review specifies a private raw-address lower-bound candidate and
its lifecycle proof, pending differential qualification. No source change.

S4 P7 qualifies the raw-bound candidate in standalone matching-layout probes:
987,069 behavior records match per width; queries unchanged, raw candidate
checks down 62.3% in the synthetic matrix. Prospective source diff +8/-1;
private t_ram grows 8 bytes x64/4 bytes x86. Full Machine and guest receiving
remain unverified. Oversized legacy trace logs were digested and removed;
the evidence records that output-budget deviation. Production remains unchanged.

S4 P8 completes matching-layout Machine candidate receiving on both widths:
24 existing memory checks plus raw-overlay public batch rollback probes pass.
Five fixed-work pairs per width retain retirement/ticks/results. Short elapsed
differences do not establish causal speedup; non-ROM probes have no providers.
The raw-bound candidate is sufficiently qualified for implementation selection,
but remains scratch-only. Actual guest candidate and release qualification are
not claimed. T/S remain open pending review and implementation scope decision.

S4 P9 confirms actual x64 guest work reduction: 213,630,405 resolutions,
zero raw candidate checks, successful DOS/input/pause probe and removed scratch
media. Nine-provider scans would require 1,922,673,645 checks for that run.
Decoded/partial scans remain substantial; instrumented elapsed time does not
establish release speedup and DIR still misses 1 s. Implementation selection is
supported, but production and sixteen artifacts remain unchanged.

S4 P10 identifies a second route simplification: reuse the existing sorted
replacement prefix for partial checks (+2/-1, no new state). Both-width streamed
differentials and existing public registration tests pass. Three bounded Core
candidates now total +14/-2 before comments: raw bound, partial order and identity
clock. Live decoded query caching is not justified. Production remains unchanged.

S4 P11 combines all three candidates in scratch: existing registration, rational
clock and scheduler tests pass on both widths (six runs). Implementation scope
confirmation is pending because this packet excludes production changes. No
source/test/manifest or artifact modification is authorized by the probe alone.
