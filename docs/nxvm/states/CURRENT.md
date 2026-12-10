# M5 T594 - Shared x86 execution architecture and latency

S25 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; no S packet is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| Latest release | S24 release 5664dfa91; Shared c55e150b3, MyNES 7a0ba2ca0, MyRaidenII 6993f5108. Sixteen EXEs remain current and unchanged by S25 research. |
| Latest research | S25 delivery 35470958b, pushed. [Research](../etc/evidence/t594-s25-timing-work-research.md) and [receipt](../etc/evidence/t594-s25-timing-work-research.json) account for checkpoint consumers, timing side effects and exact candidate disposition. |
| Selected next batch | S26 is proposed, not yet active: skip legacy prefix preparation unused by the 386 ledger and remove the always-complete primary transfer-plan wrapper. Estimated production +12/-25, net -13; no API/state or App/Lib/Emulator source change. |
| Proof and limits | Both widths pass 4,194,304 differential cases per draft and real CPU/Core fixed-work checks. Production-section no-PGO RAM cycles change -4.19% x64/-8.00% x86; ROM results range -1.40% to +3.13%. All regressions retained. No new Windows/RDP or release qualification in S25. |
| Preserved contracts | Complete CPU entry snapshots, task-switch checkpoints, evaluator ordering and repeat-reset side effects remain necessary. Timing values, guest ticks and final state stay unchanged. |
| Remaining objective | Windows desktop icon population and general execution latency remain open. S24's single native x64 icon phase was 14.094 seconds; local S25 work cannot establish a new desktop result. |
| Scratch | All S25 background processes exited. Exact candidate and no-PGO comparison inputs under build/t594-s25 transfer to S26 for actual-diff review and formal cleanup; no user media or configuration changed. Stable caches remain. |
