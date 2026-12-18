# M1 T10 PCI and resources

[Queue](../states/QUEUE.md) and [hardware gates](M1-T9-execution.md#hardware-and-remaining-bottlenecks).

One bus-zero owner in the App board. Core remains responsible for physical
memory, ports and execution. Preserve slots 0–2, boot IDE compatibility
decode, fixed IRQ14 and absent functions. No invented production devices.
Do not claim mastering until an actual engine can transfer. Preserve DOS,
SeaBIOS and the installed Standard PC HAL. No change to frozen packages.

| Stage | Evidence and exit |
| --- | --- |
| S1 configuration | Latch, byte/word/dword access, immutable and writable fields, absent functions, reset and real guest enumeration. |
| S2 BAR ownership | Size probes, alignment, command gates, reservation conflicts, move and disable. Exercise a test function through real configuration cycles. |
| S3 IRQ and DMA | Establish physical RAM-only transactions and interrupt wiring with a bounded test device. Verify transfer order, permissions, IRQ lifetime, fault, reset and no writes outside RAM. |
| S4 acceptance | Recheck installed boot binding, timing and reset. Reconcile the gates and transfer to display. Combine with S3 if the same verification covers both. |

Separate implementation, receivers and evidence by owner. Keep each
integrated preview bootable without a command line. S1 P2 supersedes the initial full Windows
publication and unit requirement by owner direction. Follow the
[impact-based queue](../states/QUEUE.md) at every exit. S1 currently
affects RunOS alone. Reassess before any shared change. P2 changes only
the acceptance records and requires no executable replacement. Compare T9 using its serial DOS
controls, timing limits and SP2 preparation marker at T closure. Stop on
a new unexplained regression. No claim of a driver or a faster disk.
