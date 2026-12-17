# M1 T9 WHP execution and device scheduling

[Queue](../states/QUEUE.md) · [T8 controls](M1-T8-sp2.md#s21-preinstalled-acceptance)

Improve the measured Windows 2000 bottleneck under the existing Machine
contract. Keep the same guest, Standard PC, 128 MiB, firmware, PIO, VGA
and boot entry. No PCI expansion, IDE DMA, LBA48, LFB or new edition.
No firmware shortcuts, synthetic polling results or clock acceleration.

| Candidate | Outcome and transfer |
| --- | --- |
| S1 | Cover the missing interval from network preparation to logon. Compare wall, CPU, guest time, exits and capture. Choose the next experiment. |
| S2 | Isolate the dominant cost with a reversible experiment and the same guest-visible checkpoints. Stop on lost time, IRQ or input. |
| S3 | Implement only a demonstrated improvement in its owner. Separate any Shared change, enforce both backend links and verify affected receivers. |
| S4 | Check idle, shutdown, keyboard and stop tails, persistent state, DOS controls and matched Windows performance. Audit the cumulative scope. |

Split by evidence. Do not introduce an optimization if correctness or
improvement is unproven. Keep a short list of remaining measured costs.
Use [performance rules](../design/PERFORMANCE.md#qualification-gates)
and [execution gates](../../rules/EXECUTION.md#task-performance).
