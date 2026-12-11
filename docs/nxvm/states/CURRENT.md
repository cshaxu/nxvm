# M5 T594 - Shared x86 execution architecture and latency

S42 is accepted and closed at `ad8360cc9`. T594 remains open; no S packet is active.
[Proposal](../proposals/m5-x86-execution-latency.md)

## Retained baseline

- Shared CPU reduction: `b36fcfc1b`, exact S41 refined design, net -12 production
  lines; existing regression net +19 and two manifest hashes.
- Both widths pass all 716 unit and 48 integration tests, zero failures/skips.
- All sixteen EXEs are published and verified; eleven owner inputs are unchanged.
- MyNES `664286dcc`, MyRaidenII `77f9aaca9` and NXVM delivery are pushed.
- [Qualification and actual review](../etc/evidence/t594-s42-crosspage-transfer.md)
  and [cleanup](../etc/evidence/t594-s42-cleanup.json) retain the evidence.

Generic Windows execution/launch responsiveness remains the objective. This
batch does not claim a measured Windows or physical RDP pointer improvement.
Subsequent justified optimization S tasks continue under standing automatic
admission and acceptance; no owner approval is pending for S42.
