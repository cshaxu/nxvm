# M5 T594 - Shared x86 execution architecture and latency

T594 remains open. S67 accepted and closed. No S active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Retained baseline |
| --- | --- |
| Latest accepted S | S67 private decoder locality 41eadfb5c. [Review](../etc/evidence/t594-s67-layout.md). |
| Qualification | Both widths, 1,435 unit and 96 integration tests passed. Both MyPC110 releases reached the pen prompt. [Receipts](../etc/evidence/t594-s67-layout.json). |
| Artifacts | Sixteen releases in 3b9e138da, 4744cd54d and fc17a5f5b. PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. |
| Performance | Prioritize pre-DOS repeated stores and refresh polling. [FDC experiment](../etc/evidence/t594-s67-post.md) exposed additional retries. No host affinity or guest workaround. |
| Review | Actual diff reviewed. Owned scratch removed. No timing-grade change. |
