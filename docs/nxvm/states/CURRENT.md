# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S170 closed. No active S.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| T594 S169 | [Machine boundary](../etc/evidence/t594-s169-writeback.md) accepted through P87. Closure 98aae98a7. |
| WHP delivery | [S170 AT](../etc/evidence/t594-s170-at.md) accepted through 53ba1698e. Owner authorized distinct host ISA and x87 profiles for six PCs subject to per-machine checks. Exact requirements remain mandatory when requested. |
| Qualification | [Receipts](../etc/evidence/t594-s170-at.json). Standalone 855, units 1,466 and 53 x64 integrations. P57 frozen. Five PCs remain S171, comparisons S172, V30 and publication S173. |
| Artifacts | 18 of 23 present. Sixteen software files, default AT WHP and one unqualified MyOB300 preview. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | S105 release first DIR 1500 ms x64 and 3000 ms x86. The first free-space query reproduces the delay. One-second target remains open. |
| Delivery | Owner grants standing approval for scoped commits and one atomic push of a complete cross-target batch. Verify remote and clean worktree. |
| Owner decision | On 2026-12-14 the owner approved technical acceptance per S with full publication acceptance at S173. Keep six comparisons and all 23 releases mandatory. Retain the S169 preview recipe until production wiring replaces it. |
