# M5 T594 - Shared x86 execution architecture and latency

S27 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; no successor packet is active yet.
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
