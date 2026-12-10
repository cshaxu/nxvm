# M5 T594 - Shared x86 execution architecture and latency

S22 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; no S packet is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| Latest release | 5a4eb74cf; Shared d6ffffbdb, MyNES d3b4dd93f, MyRaidenII ebad37f33. All pushed; clean worktree before closure governance. |
| Implemented | S21 V2 packed CT-VGA planar arithmetic, one source +29/-15 and manifest +1/-1. No public API, mutable state, permanent test change or Lib/Emulator/CPU modification. |
| Qualification | x64/x86 each pass 716 unit and 48 integration tests plus focused CT-VGA checks. All sixteen EXEs published with PE/version/hash proof; [release](../etc/evidence/t594-s22-ct-vga-release.md). |
| Performance evidence | No-PGO device workloads and exact equivalence precede native receiving. One Windows icon-phase process CPU observation falls 15.609 to 14.328 s; wall scheduling varies, and reference later pause failed. Retained x86 single-plane costs and boundaries are in [research](../etc/evidence/t594-s21-ct-vga-research.md). |
| Remaining objective | Windows desktop icon population and general execution latency remain open. No stable whole-desktop speedup, physical RDP or native x86 Windows qualification is claimed by this batch. Future work needs its next bounded packet. |
| Scratch | S21/S22 workers exited; 204 files and 31,871,930 bytes safely removed. Stable caches, original media/CMOS and older tasks retained; [cleanup](../etc/evidence/t594-s22-cleanup.json). |
