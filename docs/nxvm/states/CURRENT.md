# M5 T594 - Shared x86 execution architecture and latency

S30 is coordinator-accepted and closed. T594 remains open; S31 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md) |
[Latest qualification](../etc/evidence/t594-s30-opcode-reuse.md)

| Progress | Evidence and boundary |
| --- | --- |
| T594 S30 | Accepted and closed under the owner's standing automatic-acceptance authorization. Delivery 5564b528b and Shared source/test 3ef403e6c are pushed. |
| Implemented batch | Bounded BSF/BSR and timing-result reuse; instruction-local descriptor reuse through far transfers, gates and task transitions. Production C +142/-261 (net -119), test C +51/-4 (net +47). No new public interface or persistent cache. |
| Correctness and timing | Both widths pass focused tests, full 716 unit and 48 integration cases each. Corrected cold no-cache TSS16 penalty is 34 instead of the old duplicate 40; existing cache/fault tests remain. |
| Performance evidence | Fixed-work no-PGO results agree across baseline/candidate and show lower elapsed times. These CPU windows do not establish a new desktop speedup. Final PGO is trained separately from the source comparison. |
| Current artifacts | All sixteen final EXEs are published and hash/PE-verified: PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. No tracked non-EXE asset changed. |
| Cleanup and review | Actual changes, manifests, documentation, LF and whitespace checks pass. Both background drivers exited; 71 files / 8,706,089 bytes of owned scratch were cleaned. Stable caches and external inputs remain. |
| Remaining objective | Generic execution latency and Windows desktop responsiveness remain open. No new S30 desktop-latency or physical RDP measurement is claimed; this acceptance does not close T594 or exhaust future optimization opportunities. |
| S31 research checkpoint | Both unchanged release widths reach complete icon digest a28eca09 and pass native pause/resume/exit. Current attribution and matched no-PGO comparison remain in progress; see [desktop reassessment](../etc/evidence/t594-s31-desktop-reassessment.md). |

## S31 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S31 after accepted S30, one-session coordinator/executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's standing authorization to continue generic performance research and automatically admit/accept optimization S tasks. No new production change is admitted by this research packet. |
| Objective | Measure integrated S30 Windows desktop receiving and refresh current execution attribution. Distinguish whole-machine effects of the opcode reuse batch from the fixed-work result, then resolve at most two evidence-ranked generic reductions with concrete ownership, design, expected diff and proof before an implementation receiver. |
| Non-goals | No production/public API change, App-specific speed shortcut, timing downgrade, new executor, media mutation or claim of silicon-exact behavior. Do not revive rejected candidates without new evidence or equate an observer sample with inclusive function cost. |
| Reference Baseline | Pushed 28a036725 closes S30; Shared source 3ef403e6c and sixteen hashes in t594-s30-opcode-reuse.json. For source-effect comparison use the S28 instruction/timing objects with all other inputs identical, not an old differently configured whole product. |
| Candidate Proposal | T594 S31 in m5-x86-execution-latency.md. Previous S27 attribution, S28 receiving and S29 opcode dispositions are evidence inputs, not current hotspots. |
| Files And ABI Surface | NXVM proposal, CURRENT, history and evidence only. Owned scratch may adapt existing project checkpoint/sampling harnesses and compile isolated probes against current source. No tracked src/test/build-configuration or assets change; estimated narrative +100-200 lines plus machine-readable receipts. No ABI surface. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM design architecture/layout/UI, source policy and coding/architecture governance skills. Preserve dependency owners and observer boundaries during scratch experiments. |
| Verification | First hash existing artifacts and inputs. Use identical disposable media/CMOS, complete-icon digest, process CPU/cycles/wall counters and pause/resume/exit. Compare source effects without PGO in the existing stable graph; separately observe the unchanged user release. Profile the exact current executable and report sampling overhead and phase attribution. Reuse existing relevant tests for any selected scratch candidate; no full-suite rerun for unchanged production. Restore stable release PGO configuration, verify sixteen asset hashes unchanged, run docs/LF/diff and clean owned scratch after process exit. |
| Expected Markers | Same guest endpoint and input identity; exact binary/symbol attribution; no conflation of host CPU, wall time and guest ticks. Each selected candidate has a single owner, preserved failure/timing boundaries, explicit invalidators if needed, concrete diff and positive/negative evidence. Unresolved designs do not masquerade as implementation-ready work. |
| Asset Needs | Existing approved external OB300 media and local retained checkpoint seed are read-only inputs; use copies in build/t594-s31. Cap 2 GiB, each native run 360 seconds, sampling 300 seconds, individual compile 300 seconds, no-progress limit 10 minutes. Stable build/.ninja and build/.ccache are reused. All long jobs hidden/background; never switch the user's desktop. |
| Reporting Requirements | Record exact source/artifact/input hashes, phase measurements and sampling limitations, candidate disposition and expected production/test deltas. Report native versus physical RDP boundaries, preserved failures, restored build configuration and untouched sixteen releases. |
| Stop Conditions | Do not change production, user media or published assets. A mismatch in guest outcome invalidates performance equivalence and must be investigated. Native-desktop unavailability is a receiving limitation, not permission to substitute wall-time assumptions or modify host settings. |
| Exit Criteria | Current desktop receiving and bounded attribution completed or precisely evidenced as unavailable; remaining selected mechanisms fully designed and experimentally screened, with no vague candidate bucket. Original failures retained, artifacts unchanged, stable configuration restored, documents reviewed, scratch cleaned, scoped research commit pushed and coordinator acceptance recorded. |
| Original Owner Request | Continue generic execution optimization after noticeable desktop gains; audit supported Intel mechanisms and pursue useful structural/algorithmic reductions without using DIR as the sole outcome or PGO as the source-level explanation. |
| Similar-Issue Sweep | Current CPU decode/execution/timing/translation, Core memory and scheduler handoff, Board keyboard/deadline observation and planar video work across real/protected/paged/REP paths. Preserve prior S29 dispositions unless current evidence changes them. |
