# M5 T594 - Shared x86 execution architecture and latency

S36 is accepted and closed after delivery `95b9c07d3`. T594 remains open;
there is no active S packet between this acceptance and the next admission.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Qualification](../etc/evidence/t594-s36-dma-request-reuse.md)

## Retained progress

| Item | Verified state |
| --- | --- |
| Opcode research and implementation | S33 reconciled 512 slots and nineteen grouped owners; S34 delivered all five selected instruction reductions. This is not exhaustive ISA or workload certification. |
| Current production | S36 removes one redundant DMA request observation inside an admitted wait slice; service, withdrawal, locks, READY and guest clocks remain unchanged. Shared implementation `18e233f06`. |
| Qualification | x64 and x86 complete cached builds pass; each width passes 716 unit and 48 integration tests without failures or skips. |
| Publication | All sixteen EXEs have matching per-product publication hashes, expected PE widths and embedded versions. Eleven original INI/CMOS hashes are unchanged. |
| Receiving commits | MyNES `702836d84`, MyRaidenII `76af47232`, NXVM delivery `95b9c07d3`; verified pushed before coordinator acceptance. |
| Cleanup | Owned S36 scratch removed: 26 files, 849808 bytes. Stable Ninja/ccache caches retained. |
| Performance boundary | Fewer request callbacks with equal outcomes is proven. No new whole-Windows-desktop speedup is claimed. S35 retained desktop observations remain the latest measured baseline. |
| Continuation | The broader execution-efficiency goal remains open under standing automatic admission/acceptance. Admit the next bounded S from evidence before further implementation; do not repeat the completed opcode inventory. |
