# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S58 is coordinator-accepted and closed. No S is active.

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | NXVM S58 P1 aa915131d matched actual remote master at implementation review. |
| Change | MyOB300 chipset uses direct indexed latches and separates port gating from register semantics. Production shrank eight lines, tests grew eight. |
| Qualification | Both specialized gates passed. x64 passed 718 unit and 48 integration cases. x86 passed 717 unit and 48 integration cases. All 1,531 passed without skips. |
| Publication | MyOB300 0.5.0594 Release x64 and x86 deployed from aa915131d. MyPC110 retains 5434d0882. The twelve remaining EXEs retain S55 hashes. Stable caches preserved and S58 scratch removed. |
| Limits | Register dispatch measurements exclude guest boot and whole-machine throughput. |
| Outstanding work | Enhanced SMC command handshake remains unadmitted. Thirteen command-ready timeout loops remain. Overall startup latency remains unresolved. |

[S58 measurements and release hashes](../etc/evidence/t594-s58-ob300-registers.md).
[S57 measurements and release hashes](../etc/evidence/t594-s57-pc110-fm.md).
[S56 native tool decisions and verification](../etc/evidence/t594-s56-native-tooling.md).
[Complete S55 delivery and limits](../etc/evidence/t594-s55-tooling-migration.md).
[Script dispositions](../etc/evidence/t594-s55-script-dispositions.tsv).
[Counted code paths](../etc/evidence/t594-s55-code-change-counts.tsv).
[S54 product receiving baseline](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Open T594 proposal](../proposals/m5-x86-execution-latency.md).
