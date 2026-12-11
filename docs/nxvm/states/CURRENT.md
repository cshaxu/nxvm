# M5 T594 - Shared x86 execution architecture and latency

S43 is accepted and closed at research delivery `acb17241a`. T594 remains open;
no S packet is active. [Proposal](../proposals/m5-x86-execution-latency.md).

## Retained baseline and next receiving

- Production and all sixteen publications remain the qualified S42 baseline.
- S43 selects removal of four redundant instruction-entry clears: source design
  net -4 lines, 28 fewer scratch bytes written per reached boundary; no new state.
- 132 existing-fixture executions and 124 fixed-work executions passed. The
  synthetic unpadded x86 slowdown and controlled layout diagnosis are retained;
  actual product responsiveness is not yet proven for this design.
- [Research and exact receiving conditions](../etc/evidence/t594-s43-scratch-lifetime.md)
  and [cleanup](../etc/evidence/t594-s43-cleanup.json) preserve the complete record.
- S44 is the next implementation receiver under standing automatic admission and
  acceptance. It must qualify the real source/build, preserve the necessary local
  producers, and publish sixteen EXEs only after its required full verification.
  Diagnostic padding is not production code. No owner decision is pending.

Generic Windows execution, launch and pointer responsiveness remain the goal;
research closure is not whole-task completion or a new product release.
