# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S65 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S65 initial opcode reuse 04eda887f. [Review](../etc/evidence/t594-s65-opcode.md). |
| Qualification | Both widths, 1,435 unit and 96 integration tests passed. Both MyPC110 releases reached the pen prompt. [Receipts](../etc/evidence/t594-s65-opcode.json). |
| Artifacts | Sixteen Release EXEs in 95039c6d9, 6e29f2843 and f493800b6. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | Initial byte bookkeeping reduced. Release wall time and CPU time diverged. Separate worker execution and scheduling before assigning further startup cost. |
| Review | Actual diff reviewed. Owned scratch removed. No queue or timing-grade change. |
