# M5 T594 S8 - Combined guest-time and execution reductions

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S7 acceptance and closure P177 1658f38ba. T594 remains open. |
| Admission And Approval | On 2026-12-09 the owner explicitly selected one S8 for the four prequalified changes, with S7 closed first. Coordinator and executor share one session. |
| Objective | Remove the unused private event heap and duplicate tick observations, batch unchanged DMA wait clocks, make PIC refresh conditional on existing signal transitions, and remove the redundant rollback checkpoint from instruction preview. |
| Non-goals | Preserve timing grades, hardware behavior, dispatch, exception restart, host pacing, inputs and presentation. Exclude the PIT deadline cache, unconditional PIC marker write and later compare-string consolidation. |
| Reference Baseline | S7 release 88ed41f43 and accepted closure 1658f38ba. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md) and [combined research](../etc/evidence/t594-s8-joint-research.json). |
| Files And ABI Surface | X86 Core time/trace and DMA contracts, X86 NXVM PIC and Board advance, MyRaidenII COP clock, existing affected tests, four manifests and NXVM boundary checks. Research diff +67/-316 production lines before manifests. Drop unused timeline observation fields; return existing PIC countdown completion; keep a private Board refresh mark. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared execution, architecture, coding and documentation rules, NXVM architecture, roadmap, layout and source policy. MyRaidenII guide applies to the COP receiver. |
| Verification | Verify actual diff, changed manifests, scope and dependency checks. Preserve the fixed-work interval on both widths with PGO disabled. Use stable cached x86/x64 graphs, retrain admitted PGO, run full unit and integration inventories, verify sixteen deployed EXEs and exercise both exact MyOB300 release binaries. |
| Expected Markers | Matching fixed-work guest ticks, final PC and trace; preserved same-tick ordering, exception rollback, MyRaidenII COP state and test counts explained by retired private fixture. Track 60 s x64 / 90 s x86 boot, 1 s first DIR, 250 ms echo and 1 s pause without changing task targets. |
| Asset Needs | Stable Ninja and repository ccache, owner-supplied read-only BYOB inputs, and disposable files under build/t594-s8. Hidden jobs, parallel build 8, 600 s aggregate stages, no progress 600 s and 4 GiB temporary budget. |
| Reporting Requirements | Source and test diffs by owner, explain trace scope, list focused/full qualification, all sixteen identities, receiving data and known exclusions. |
| Stop Conditions | Guest-time or IRQ order mismatch, exception/reset regression, material receiving regression, owner input changes, or unauthorized scope expansion. |
| Exit Criteria | Actual reviewed diff, dual-width full qualification, sixteen current verified deployments, documented receiving results and verified clean remote push. Close the S when its delivery is accepted. |
| Original Owner Request | Close S7 first, then implement the joint improvements as S8, publish and close S8. |
| Similar-Issue Sweep | No remaining callers of the private heap or duplicate tick fields; preserve DMA ready/refresh and PIC poll/delay order; scan tests and current checks for stale references. |

The first x64 unit run passed 715 of 716. The CPU bus boundary negative
rejected Board advancement's direct access to the private PIC endpoint.
The PIC adapter now owns the pending-refresh check and exposes only the
phase operation. Both architectures passed the focused negative after
that correction. The rerun uses the previously sealed PGO profiles
because CPU and memory training inputs have not changed.

## Verified joint release

The single authoritative guest tick, batched DMA waits, conditional PIC
refresh and fetch-only instruction preview passed both cached Release
qualifications after PGO training. Each width ran 716 unit and 48
integration tests. The removed unit exercised only the retired event
heap; reset, same-tick and delivery assertions run through live attachment
callbacks. All sixteen artifact identities are verified.
[Release receipt](../etc/evidence/t594-s8-joint-release-results.json)

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 26.750 s | 2.046 s | 156 ms | 63 ms |
| x86 | 33.937 s | 2.578 s | 172 ms | 344 ms |

T594 retains its original latency targets.
