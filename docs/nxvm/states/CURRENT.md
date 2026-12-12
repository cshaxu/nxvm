# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S57 is coordinator-accepted and closed. No S is active.

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | NXVM S57 P1 5434d0882 matches the reviewed implementation on remote master. |
| Change | PC110 FM key and envelope transitions are explicit. One activity decision per mixing turn, idle-channel skip and immutable gain table. Source and tests +169/-70, net +99. |
| Qualification | Both specialized gates passed. x64 passed 718 unit and 48 integration cases. x86 passed 717 unit and 48 integration cases. All 1,531 passed without skips. |
| Publication | MyPC110 0.5.0594 Release x64 and x86 rebuilt and deployed from 5434d0882. The other fourteen S54 artifacts retain their S55 hashes. Stable caches preserved and S57 scratch removed. |
| Limits | Sparse voice rendering improved. Nine-channel x64 elapsed time rose 0.9 percent. No whole-machine latency claim. |
| Outstanding work | Enhanced SMC command handshake remains unadmitted. Thirteen command-ready timeout loops remain. Overall startup latency remains unresolved. |

[S57 measurements and release hashes](../etc/evidence/t594-s57-pc110-fm.md).
[S56 native tool decisions and verification](../etc/evidence/t594-s56-native-tooling.md).
[Complete S55 delivery and limits](../etc/evidence/t594-s55-tooling-migration.md).
[Script dispositions](../etc/evidence/t594-s55-script-dispositions.tsv).
[Counted code paths](../etc/evidence/t594-s55-code-change-counts.tsv).
[S54 product receiving baseline](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Open T594 proposal](../proposals/m5-x86-execution-latency.md).
