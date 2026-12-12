# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S61 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S61 relative scheduler deadlines. Shared 388007686, NXVM d8a7196c5, MyNES f5f894bee and MyRaidenII 73b490ae8 pushed. |
| Qualification | x64 718 unit and 48 integration, x86 717 unit and 48 integration. All passed. [Receipt](../etc/evidence/t594-s61-scheduler.json). |
| Artifacts | Sixteen Release EXEs verified. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | [S60](../etc/evidence/t594-s60-scheduler.md) supports structural simplification. Latest native PC110 pen measurements remain [S59](../etc/evidence/t594-s59-fdc-delivery.md), not S61 timings. |
| Review | Actual diff reviewed. Owned scratch removed. No new queue admission or timing-grade change. |
