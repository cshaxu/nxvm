# M5 T594 - Shared x86 execution architecture and latency

S30 is coordinator-accepted and closed. T594 remains open; no S is active.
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
