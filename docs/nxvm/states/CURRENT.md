# M5 T594 - Shared x86 execution architecture and latency

S27 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; S28 is active for 386-family translation reuse.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| T594 S26 | Accepted implementation: Shared 4b2834a28, MyNES df28f774a, MyRaidenII ce27da6f7 and NXVM b3224e608, all pushed. The timing simplification has one production path and changes +12/-25, net -13; source manifest +1/-1. No API, state, test-code, Lib/Emulator or App source change. |
| Latest release | All sixteen x64/x86 EXEs rebuilt, deployed and identity-verified. PC revision 0.5.0594, MyNES 0.0.0044 and MyRaidenII 0.0.0007 remain. Final default NXVM test-build redeployment is included in the recorded hashes. All forty non-EXE assets are unchanged. |
| Qualification | Each width passes all 716 repository unit tests and 48 integration tests. [Release review](../etc/evidence/t594-s26-timing-preparation-release.md) and [receipt](../etc/evidence/t594-s26-timing-preparation-release.json) retain full stage/artifact evidence, initial file-lock failure and bounded continuation. |
| Performance boundary | Both native x64 pairs reach complete icons and pass pause/resume/exit. First pair regresses; reversed icon CPU is +0.80% and cycles +2.54%, without a proven desktop speedup. The structural simplification is retained under owner policy; large first-pair variability remains unexplained. No physical RDP/native x86 Windows claim. |
| Preserved contracts | Complete exception/Debug entry snapshots, task-switch checkpoints, evaluator ordering and repeat-reset side effects remain. Guest timing and final state are unchanged; S25 finite and no-PGO results remain research evidence, not a Windows speedup claim. |
| Remaining objective | Windows desktop icon population and general execution latency remain open. The next bounded research should refresh actual desktop execution attribution on the integrated release, preserve adverse results and investigate the release/no-PGO discrepancy. |
| Scratch | All S25/S26 processes exited; formal preview/apply removed 256 files/181,953,697 bytes after archiving evidence. [Cleanup](../etc/evidence/t594-s26-cleanup.json). Original media, stable Ninja/ccache trees and older native-probe inputs remain. |

## S27 accepted research

Pushed ed7082e22 completes the [desktop research and design](../etc/evidence/t594-s27-desktop-attribution.md).
Actual-change review confirms NXVM documents only, unchanged sixteen release
hashes, dual-width finite/no-PGO mechanism evidence and formal scratch cleanup.
The selected next implementation is the existing CPU-owned TLB for 386/AM386SXLV,
including task, permission, test-register and invalidation contracts. It is not
implemented by this research, and no desktop speedup is claimed. Earlier S26
qualification and adverse observations remain valid evidence for the unchanged
release. There is no owner decision pending under standing automatic acceptance.

## S28 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S28 after accepted S27, one-session coordinator/executor roles. |
| Admission And Approval | Owner standing generic performance implementation and automatic S acceptance; coordinator admission 2026-12-10 using the accepted S27 design. No additional public interface is required. |
| Objective | Implement the complete S27 CPU-owned translation cache for 80386 and AM386SXLV, removing repeated page walks while preserving their architectural protection, invalidation and failure boundaries. The discovered 386 GDT/IDT physical bypass is corrected through the existing linear table path, based on Intel PRM LGDT/LIDT. |
| Non-goals | No Lib, Emulator, App-specific fast path, host-pointer cache, second executor, external source import, timing downgrade or PGO-only claim. No complete silicon replacement/timing claim. |
| Reference Baseline | Clean pushed 2ea95877f, S27 ed7082e22 design and S26 qualified sixteen EXEs. |
| Candidate Proposal | T594 S28 receives the selected translation mechanism in t594-s27-desktop-attribution.md and its mechanism receipt; all rejected/retained earlier candidates stay disposed. |
| Files And ABI Surface | Shared x86-core/cpu/cpu_instructions.c, cpu.c only for an evidenced lifecycle gap, existing CPU TLB/task/paging/test-register/descriptor/fault regressions and Machine paging consumer tests including X86-NXVM board task paging, three manifests and narrow capability docs. Estimate production +70-110/-25-45; tests +120-180/-15-35. No layout/API growth. Shared consumers: NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII publication; source changes outside CPU require explicit packet review. |
| Applicable Rules | NXVM guide, CONTRIBUTING, EXECUTION, shared ARCHITECTURE/CODING and their governance skills, DOCUMENT, NXVM architecture/layout/roadmap/queue/source policy, accepted S27 source and receiving matrix. One cache owner and one page walker; private state stays private. |
| Verification | Existing dual-width CPU TLB, paging, task, Debug, preview, reset and AMD SMM tests; older profiles and 486 retained. Matched no-PGO fixed work records data/state and changed page-table traffic rather than requiring old no-cache bus counts. Native exact-build Windows complete-icon comparison before publication, preserving adverse outcomes. Cached all-sixteen build/deploy identity and complete dual-width unit/integration qualification, manifests/dependency/docs/LF/diff checks. |
| Expected Markers | Correct same/different-CR3 behavior, permission and first-write faults, no negative caching, no preview mutation; no new API/state mirror; native complete icons a28eca09 and pause/resume/exit; sixteen current binaries and unchanged owner configuration/media. |
| Asset Needs | Existing approved OB300 media/card/CMOS copied into build/t594-s28 only. Stable build/.ninja and build/.ccache reused. Scratch cap 1 GiB; fixed-work 180 seconds, native 330 seconds per run, unit 900 seconds and integration existing per-test budgets. Hidden persistent background tasks, no overlapping performance measurements; formal evidence/hash cleanup after actual process exit. |
| Reporting Requirements | Actual production/test additions/deletions/net and retained owner, primary-source versus L2 policy, finite/no-PGO/native results separately, sixteen artifact hashes and exact qualification gaps. No local-probe speedup presented as desktop speedup. |
| Stop Conditions | Diagnose correctness/qualification failures before delivery; do not publish incomplete test-register/task integration. Revisit packet if public interface/new state or a different component owner is needed. Preserve original media and unrelated changes. |
| Exit Criteria | Complete selected S27 design and receiving matrix, no-PGO and native evidence, all sixteen coherent releases and required full qualification, actual-diff review, provenance/docs/manifests, scoped commits immediately pushed, clean worktree and scratch cleanup, then coordinator automatic acceptance. |
| Original Owner Request | Improve worst-case Windows desktop icon appearance and general CPU/Core efficiency through correct generic reductions; retain meaningful simplifications and investigate regressions rather than abandoning them. |
| Similar-Issue Sweep | Audit every TLB fill/read/invalidation and CR3 mutation, task checkpoint, Debug candidate/live commit, preview, reset and AMD SMM for all newly cached profiles; retain distinct 486 WP/cacheability/test-register semantics without duplicating the mechanism. |

S28 receiving exposed a pre-existing 386 GDT/IDT physical-read bypass. The
coordinator includes its two existing table helpers in this same CPU translation
mechanism: Intel 80386 PRM LGDT/LIDT (printed 17-94/17-95) defines their linear
bases. The new task test deliberately remaps the GDT and therefore proves the
real incoming descriptor route. No interface, owner or external dependency is
added; earlier profiles retain their existing physical path. Preview also had
a 486-only read-only cache-borrow gate, now expanded without copying state.

S28 [implementation receiving](../etc/evidence/t594-s28-386-translation.md)
records the final-source dual-width Core 196/196 passes, corrected old paging
assertions, no-PGO fixed-work observations and intermediate native receiving.
S28 all-product publication and full dual-width qualification are complete.
The final PGO pair passes desktop/pause/resume/exit. Working-tree artifacts
await scoped delivery pushes and coordinator acceptance; S26 remains the
last pushed release until those complete. No physical RDP validation is claimed.

The all-repository x64 unit run passed 714/716 and exposed two registrations of
one Board-Base task-paging fixture. Its incoming directory maps code but omits
the GDT page, relying on the removed physical-table bypass. The coordinator
includes that existing X86-NXVM test and its manifest: add the required page
mapping without relaxing task/fault assertions or changing board production.

S28 final receiving, actual-change review and formal scratch cleanup are
complete: x86 716/716, x64 714 initial passes plus both repaired repeats, and
48/48 integration on each width. All sixteen artifacts are current; forty
non-EXE assets are unchanged. Next planned S29 consumes the owner request for
manual-mechanism/opcode coverage research after S28 closure.
