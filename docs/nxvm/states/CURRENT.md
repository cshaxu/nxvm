# M5 T594 S6 - PIT output deadline aggregation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S5 acceptance P5 b3b2b44fc. T594 remains open. |
| Admission And Approval | Owner accepted S5 on 2026-12-06 and previously authorized generic performance fixes and intra-T planning. One session in coordinator and executor roles. Scope is Shared X86 NXVM and receiving NXVM, MyNES and MyRaidenII artifacts. |
| Objective | Remove repeated Board reads of individual PIT deadlines by reusing the nearest output deadline at its chip owner. |
| Non-goals | No Board countdown cache, pacing, clock ratio, waveform, callback order, timing grade, App source, INI or media changes. No Lib, Emulator or X86 Core changes. |
| Reference Baseline | S5 release f4f26a19c, accepted by b3b2b44fc. Matched archive and same-input DOS tests are recorded in the S6 research review. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md), S6 and [PIT research](../etc/evidence/t594-s6-pit-deadline-research.md). |
| Files And ABI Surface | X86 NXVM PIT source, private state, interface and Board deadline; existing PIT contract regression; source/test manifests. Estimated production +39/-14 and test +25 to +40. Add one aggregate query and one private 32-bit field. Keep the existing per-counter query. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION, DOCUMENT, ARCHITECTURE and CODING, NXVM architecture, coding, roadmap and source policy. |
| Verification | Dual-width PIT waveform, 8253/8254 contract, read-back, mutation during output and two-PIT Board timing. Preserve fixed-work retirement and time traces. Run complete cached x64/x86 Release build, unit and integration qualification and verify sixteen published EXEs. Repeat the receiving DOS check and inspect actual diff, manifests, dependencies and document gates. |
| Expected Markers | Same deadlines, edges, callback order and guest work under fixed inputs. Both widths complete real DOS boot, DIR, input and pause; investigate material regressions. T594 budgets remain 60 s x64/90 s x86 boot, 1 s DIR, 250 ms key and 1 s pause. |
| Asset Needs | Stable Ninja and ccache trees, read-only BYOB inputs, disposable tool files in build/t594-s6; transferred S5 research fixtures under build/t594-s5/pit-deadline-cache and pit-dos. Hidden -j8 jobs; probe <=300 s, complete build/test <=3600 s, no progress <=600 s, temporary files <=4 GiB. |
| Reporting Requirements | Report before/after query work, exact code and test diff, full qualification and sixteen receiving identities. Separate fixed-work speed, real guest latency and remaining T594 limits. |
| Stop Conditions | Unaccounted deadline, waveform or callback mismatch, repeated material receiving regression, media write or scope extension requires diagnosis before release. |
| Exit Criteria | Bounded owner-local implementation, dual-width focused and full verification, sixteen coherent EXEs, recorded actual guest evidence, reviewed diff and clean push. Wait for owner acceptance before S6 closure. |
| Original Owner Request | Improve generic x86 throughput and explain root causes; retain existing machine behavior and deliver coherent dual-width builds for all eight Apps. Pause the performance goal after S6 closes, with T594 still open. |
| Similar-Issue Sweep | Validate cache lifetime across reset, writes, gate changes, read latches, callbacks, zero advance and independent PIT owners. Check Board conversion ownership and both PIT personalities. |

S6 is ready for owner review. Each width passed 717 unit and 48 integration
tests, all sixteen final EXEs were reconciled, and the firmware trace
matched on both widths. DOS boot, input and pause passed their budgets.
DIR measured 3.506 s on x64 and 4.312 s on x86 against the unchanged 1 s
budget. [Receiving results](../etc/evidence/t594-s6-receiving-results.json)
record the release evidence. Pause after owner acceptance and S6 closure.
