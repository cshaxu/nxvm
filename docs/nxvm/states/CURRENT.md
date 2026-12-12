# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S62 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S62 486 address dependencies. Shared 3c969bde2, NXVM 0eb99cb29, MyNES 70ab3bfd3 and MyRaidenII e7bc1926c pushed. |
| Qualification | x64 718 unit and 48 integration, x86 717 unit and 48 integration. All passed. [Receipt](../etc/evidence/t594-s62-agi.json). |
| Artifacts | Sixteen Release EXEs verified. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | [S62](../etc/evidence/t594-s62-agi.md) reduces classification work. Host measurements mixed. Latest native PC110 pen measurements remain [S59](../etc/evidence/t594-s59-fdc-delivery.md). |
| Review | Actual diff reviewed. Owned scratch removed. No queue or timing-grade change. |
