# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S68 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S68 [PC110 pre-DOS work](../etc/evidence/t594-s68-post.md). Two isolated x64 boots, no product changes. |
| Qualification | S67 both widths, 1,435 unit and 96 integration tests passed. [Receipts](../etc/evidence/t594-s67-layout.json). |
| Artifacts | Sixteen releases in 3b9e138da, 4744cd54d and fc17a5f5b. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | Prioritize 486 cache validity per set and unbuffered completion work before DOS. |
| Review | Original inputs unchanged. Owned scratch removed. No timing-grade change. |
