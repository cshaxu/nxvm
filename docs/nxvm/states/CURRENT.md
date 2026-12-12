# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S59 is accepted and closed under the owner's standing
permission for automatic S delivery/acceptance. No S is active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S59 PC110 enhanced FDC handshake: Shared 6b92ad572, NXVM a8881a2b4, MyNES 503084ad4 and MyRaidenII a5a6cd965, all pushed. |
| Qualification | Cached x64 718 unit/48 integration and x86 717 unit/48 integration: 1,531 passed, zero skips; both specialized gates passed. |
| Artifacts | All sixteen Release EXEs published and hash/PE/identity checked. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | Same pen prompt without PGO: x64 50.955 to 45.078 s, x86 63.527 to 59.282 s. Release: 39.043/53.586 s. Single observations, not universal throughput claims. |
| Review | Actual source/test/interface/reset/legacy/default and delivery diff reviewed; [evidence and retained limitations](../etc/evidence/t594-s59-fdc-delivery.md). |
| Cleanup | Owned S59 scratch removed after process exit and evidence archival; stable caches, original inputs and pre-existing unrelated task trees retained. |
| Remaining boundary | Full enhanced FDC/FIFO fidelity remains in the existing TODO. No manual RDP or separate native TFT full-boot claim. No new S or queue task admitted. |
