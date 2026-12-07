# M5 T594 S7 - Exact memory device route coverage

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue open T594 after accepted S6 closure in 62bd4d8cf. |
| Admission And Approval | Owner resumed this goal and requested continuation after S6. Standing authorization covers generic optimization and intra-T sequencing. One coordinator/executor session. Targets are Shared X86 Core and NXVM MyOB300, with NXVM, MyNES and MyRaidenII release receivers. |
| Objective | Register the actual active card address ranges on map changes so the existing resolver omits disjoint claims during fetch and data access. |
| Non-goals | No change to card decode, existing notifying route moves, prefetch behavior, instruction or board timing, pacing, guest assets, or other App source. No additional memory resolver or callback-result cache. |
| Reference Baseline | Release 6050af371 and closure 62bd4d8cf. Earlier matched scratch data used f4f26a19c. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md) S7 and [route coverage review](../etc/evidence/t594-s7-route-coverage.md). [S6 receiving](../etc/evidence/t594-s6-receiving-results.json) remains the release comparison baseline. |
| Files And ABI Surface | X86 Core memory range interface and MyOB300 card, board and product composition. Estimated production +165/-65 across ten files, one exported Shared range reindex operation and existing App-local wiring adaptations. Existing Core and MyOB300 tests and Core manifests. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared execution, architecture, coding and document rules, NXVM architecture, layout, roadmap and source policy. |
| Verification | Compare cached and uncached range observations, prefetch witnesses and notifying moves, partial and unaligned spans, reset/reprogramming, independent owners and failed installation. Run focused and full cached dual-width unit and integration qualification and publish sixteen EXEs. Match firmware trace and check real DOS boot, DIR, input and pause. |
| Expected Markers | Prefetched bytes remain valid under the metadata-only path; explicit notifying moves retain their previous behavior. Equal fixed-work results and exact guest ticks. T594 retains boot 60 s x64/90 s x86, DIR 1 s, input 250 ms and pause 1 s. |
| Asset Needs | Stable Ninja and ccache, read-only original inputs and disposable copies. Hidden jobs under build/t594-s7, -j8 build, probe <=300 s, build/test <=3600 s, no progress <=600 s, temporary files <=4 GiB. |
| Reporting Requirements | Record actual deltas, the single resolver and register owner, controlled performance evidence and limits, exact coverage and sixteen artifact identities. |
| Stop Conditions | Callback priority, ownership, prefetch, rollback, or unrelated receiver regression requires diagnosis before release. |
| Exit Criteria | Dual-width regression and verification complete, sixteen coherent deployments, reviewed diff and clean push. Acceptance closes S7 independently of the original T594 latency target. |
| Original Owner Request | Resume after S6 and continue optimizing generic x86 execution. Treat DIR as a receiving check. |
| Similar-Issue Sweep | Verify raw and decoded coverage, route and plain-memory invalidation, stable precedence, contiguous claims, runtime map transitions and installation rollback. |

S7 is ready for owner review. Both widths passed 717 unit and 48 integration
tests. All sixteen deployments and equal fixed firmware checkpoints were
verified. Paired S7 DOS runs reached DIR-to-prompt in 2.901 s on x64 and
3.893 s on x86. Boot, input and pause met their budgets. The original 1 s
DIR budget remains open. [Receiving results](../etc/evidence/t594-s7-receiving-results.json).
