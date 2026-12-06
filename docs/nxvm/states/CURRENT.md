# M5 T594 S5 - Decoded memory route geometry

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of open M5 T594 after S4 acceptance in e78609e2d. |
| Admission And Approval | Owner approved generic performance fixes and delegated in-task S planning. S5 follows the active performance objective. One session performs both roles. Shared X86 Core and receiving NXVM, MyNES and MyRaidenII artifacts. |
| Objective | Reuse decoded page geometry to avoid repeated disjoint-device checks while retaining the single resolver and live device queries. |
| Non-goals | No guest timing, device semantics, product special case, caching of device outcomes, public API or media changes. |
| Reference Baseline | S4 source and releases through 2243a35c1. Read the S5 research record linked by the proposal. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md) S5 and [research evidence](../etc/evidence/t594-s5-route-geometry.md). |
| Files And ABI Surface | Three X86 Core Machine files, existing memory-device-registration test, two manifests, evidence and 16 release files. Estimated source +50/-8 and test +43/-1. Private layout only. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION, DOCUMENT, ARCHITECTURE and CODING, NXVM architecture, coding, roadmap and source policy. |
| Verification | Current-source dual-width route regression, two-instance relocation and negative control; check manifests and dependency fences. Fresh cached full Release build, unit and integration on x64/x86; verify all sixteen binaries. Compare fixed work and real guest performance; review actual diff and doc/LF gates. |
| Expected Markers | Same retired work, guest ticks, device precedence and outcomes. Boot 60 s x64/90 s x86, DIR 1 s, key 250 ms and pause 1 s remain unchanged. |
| Asset Needs | Stable Ninja/ccache, read-only BYOB inputs, disposable guest copy under build/t594-s5. Hidden jobs, -j8; per test known policy budget, build <=3600 s and no-progress <=600 s. Task artifacts <=4 GiB. |
| Reporting Requirements | Explain state owner and invalidation, separate correctness, fixed work and DOS responsiveness. Include changed-line counts and receiving identities. |
| Stop Conditions | A route, failure order or timing mismatch, repeated material slowdown, or missing invalidation stops release for diagnosis. |
| Exit Criteria | Bounded implementation and full dual-width verification, sixteen coherent release artifacts, reviewed evidence and clean push. Report inherited misses explicitly before owner acceptance. |
| Original Owner Request | Improve generic x86 execution efficiency, treat DIR as one receiving symptom and preserve exact guest work. |
| Similar-Issue Sweep | Check raw alias, A20-decoded address, stable priority, partial split, immutable ROM, move/disable/remove/rollback, debugger and cache borrow boundaries. |

S5 is ready for owner review. Both widths passed 717 unit and 48 integration
tests, and all sixteen final release identities were verified. Boot, input,
and pause meet their budgets. DIR remains above 1 s on x64 (3.262 s) and
x86 (4.443 s). The benchmark does not close T594.
[Receiving record](../etc/evidence/t594-s5-receiving-results.json)
