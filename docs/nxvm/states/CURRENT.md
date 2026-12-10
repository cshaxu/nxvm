# M5 T594 - Shared x86 execution architecture and latency

S26 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; S27 is active for refreshed desktop attribution.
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

## S27 active packet

Current research: [desktop attribution](../etc/evidence/t594-s27-desktop-attribution.md)
confirms paged execution during icon population and repeated 386-family page
walks. The dual-width no-PGO mechanism experiment and finite probes support
the documented CPU-owned translation-cache design. Research delivery and
scratch cleanup are complete, pending coordinator review/push. No production
or artifact change is admitted yet; desktop speedup is not claimed.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S27 after accepted S26; one-session coordinator/executor roles. |
| Admission And Approval | Owner's standing instruction to continue meaningful generic optimizations and automatically admit/accept successive S tasks; coordinator admission 2026-12-10. Research only before any new production selection. |
| Objective | Attribute current Windows desktop icon latency on the integrated S26 release, distinguish execution from host presentation/waiting, investigate its release/fixed-work discrepancy and select a fully designed bounded generic reduction if justified. |
| Non-goals | No production, public interface, test corpus, configuration, external media or artifact change; no timing downgrade, OB300/Windows special case, second executor or PGO-only performance claim. |
| Reference Baseline | Clean pushed 0d3eabdae; Shared 4b2834a28 and release b3224e608, all sixteen qualified artifact hashes in the S26 receipt. Earlier S16 samples are historical, not current attribution. |
| Candidate Proposal | T594 proposal S27 and candidate disposition ledger; S25 no-PGO research and S26 adverse/reversed native evidence remain mandatory comparison context. |
| Files And ABI Surface | NXVM task/evidence documents only, estimated 150-250 prose lines plus bounded structured observations. Ignored build/t594-s27 contains research tools/copies. No tracked source/test/API or artifact delta. |
| Applicable Rules | NXVM guide, CONTRIBUTING, EXECUTION packet/role/evidence/cleanup rules, ARCHITECTURE/CODING and their skills, DOCUMENT, NXVM design architecture/layout/roadmap/queue and source policy. Preserve actual ownership and distinguish intrusive profiling from throughput proof. |
| Verification | Hash exact release and original/copy inputs; reuse existing native checkpoint fixture. Separate unswitched native desktop with guest CPU affinity and sampler on a different processor. Record per-thread CPU at graphics/Program Manager/complete-icon checkpoints, sampled PCs, failures and suspension time; map against exact PE symbols. Review source owners for top costs. Any selected algorithm gets finite semantic proof and matched no-PGO fixed-work checks on both widths before implementation selection. Reuse unchanged S26 full-suite qualification; run documentation/LF/diff checks. |
| Expected Markers | Complete icon digest a28eca09, pause/resume/same window and exit zero; phase CPU reconciliation, bounded sampling disturbance, symbol/image identity, explicit candidate dispositions and preserved adverse evidence; unchanged sixteen EXEs and owner assets. |
| Asset Needs | Existing approved external OB300 card/disk and retained CMOS seed only, copied to owned scratch. build/t594-s27 cap 1 GiB; native run 330 seconds, sample output 8 MiB/30000 records, compile/probe steps 120 seconds, fixed-work step 180 seconds. Hidden persistent background tasks, real process handles, no concurrent performance workloads. Retain required results/hashes then formal cleanup. |
| Reporting Requirements | State current bottleneck evidence, what sampling cannot prove, exact generic design and file/diff estimate, equivalence/negative evidence and proposed receiving gate. Do not claim user-visible speedup from sample counts or local probes. |
| Stop Conditions | Reject attribution on mismatched binary/symbols, missing semantic checkpoint, excessive observer disturbance, unaccounted thread cost or original media changes. Diagnose tool defects within this packet; revise scope before any new production/API owner. |
| Exit Criteria | Complete current phase attribution and bounded source investigation; every candidate selected with concrete proof/design or explicitly rejected with reason, no vague implementation handoff; evidence and hash inventory, unchanged release/configuration, task cleanup, actual-change review, scoped commit/push and coordinator closure. |
| Original Owner Request | Windows desktop icons and interaction remain worst; improve generic CPU/Core work rather than treating DIR/cursor alone. Keep useful structural reductions, investigate regressions and continue automatically. |
| Similar-Issue Sweep | Follow each selected cost through its real CPU/Core/Board owner and analogous profiles/callers. Record distinct side effects, invalidators and failure boundaries; do not merge semantically different paths or resurrect already disposed candidates without new evidence. |
