# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S55 is coordinator-accepted and closed; there is no active
S packet. Further implementation requires the next admitted subtask.

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | S55 Shared P1 3fac4bee6, MyNES P2 7a8048ec4, MyRaidenII P3 95e245829 and NXVM P4 43489f6e1; actual remote master matched the complete implementation batch. |
| Change | Retired unused scripts and migrated all remaining Python/PowerShell entries. Current scripts use CMD, CMake or justified JS; native system-observation fixtures remain explicit. Source/test/build/tool count: +4,093/-4,435, net -342 across 114 paths. |
| Qualification | Final x64 721 unit + 48 integration; x86 720 unit + 48 integration: 1,537 passes, zero skips. Both complete specialized-gate targets passed. Focused old/new comparisons, negative contracts and process-tree cleanup passed; failures and unrun boundaries are recorded. |
| Publication | Direct-copy publisher is the sole deployment owner. All sixteen S54 Release EXEs retain their exact hashes: six PC Apps 0.5.0594, MyNES 0.0.0044 and MyRaidenII 0.0.0007. No product source/ABI or owner INI changed. |
| Cleanup | Removed 810 S55-owned temporary files (594,918,716 bytes) after exit verification, reviewed-digest preview and cleanup-tool apply. Stable caches and unrelated prior task directories remain. |
| Retained product baseline | S54 DOR capability and PC110 receiving evidence remain valid; S55's synthetic native checks are migration evidence, not new owner-media, gameplay, physical/RDP or performance qualification. |
| Outstanding work | Enhanced SMC command handshake remains unadmitted. Thirteen command-ready timeout loops remain; overall startup latency is not declared solved. The former proposed handshake S55 was superseded by this owner-directed tooling S. |

[Complete S55 delivery and limits](../etc/evidence/t594-s55-tooling-migration.md).
[Script dispositions](../etc/evidence/t594-s55-script-dispositions.tsv).
[Counted code paths](../etc/evidence/t594-s55-code-change-counts.tsv).
[S54 product receiving baseline](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Open T594 proposal](../proposals/m5-x86-execution-latency.md).
