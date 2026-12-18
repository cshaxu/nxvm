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

## S1 configuration accepted

P3 ea26f5db7 on accepted Windows baseline 33ae58c3a changed only private
RunOS code, tests and preview. The intervening T601 delivery already
qualified the shared graph. No frozen drift or unrelated receivers.
Executor-owned latch and per-function cache-line bytes reset on host
and CF9 system reset. IDE Interrupt Line is metadata, not a PIC route.
DOS checked slot IDs, disabled/absent cycles, widths, read-only command,
and nonzero state cleared across both resets. No new production function.

Delivery build run-1cb049e7-97fc-49b8-b99b-cfd1981bb70d, publish
run-f0387bd8-e746-4f49-b52f-a468336e1851, full RunOS test
run-fa347220-2e45-4c3c-94df-9bdf92e52ec1. Governance 1/1, units including
both links 4/4, integrations 18/18 including PCI, lease, native DOS and
SP2. First commit invocation failed argument parsing, unchanged tree
committed via CMD and pushed with remote ID verified. Deployed x64 WHP
0.1.0015 SHA-256 c602effb16000c8c6faa43c5b368841ffc9fb6b50f4d300a185dcaaffc5b2a2b.
Overlay manual copy reached the SP2 preparation raster in 46.139 s
from boot menu. Single smoke observation only. Actual diff and packet
reviewed. S2 owns BARs and decoding.

## S2 resource admission

P1 admits private Board resource management after S1. P2 implements
BAR state and a test-only endpoint through Machine ports and memory.
P3 records deployed functional evidence. Keep the fixed legacy devices.
Use construction-time I/O window registration and live memory range
changes on the executor. Check stale routes, aliases, overlap, reset,
command gates and partial writes. No DMA or real display yet.

### S2 accepted

616668648 on 15c106248. Private Board, test wiring and RunOS preview
only. A registered standalone test initially had no binary in the root
target set. Reused the service fixture with a separate CTest registration
and verified execution. No shared changes. 32-bit flat WHP code exercised
size and type masks, alignment, a high-word relocation, I/O ownership
conflict, out-of-window legacy port, command gates, and a shared byte via
I/O and routed MMIO. Checked old mapping removal and PCI reset. A blocked
BAR remains readable and inactive until reprogrammed. No direct LFB yet.
I/O aperture C000–CFFF is registered only for populated I/O endpoints.
Production still has only the three original functions.

Build run-cde1db22-70fa-427a-beee-fbf6993c2880, publish
run-277944a5-1976-4a1a-8820-32afca580e19, full RunOS test
run-75c07cb7-de20-45cb-bba5-52c00ad82404. Governance 1/1, units and
links 4/4, integrations 19/19. Frozen diff empty. Reviewed cumulative
scope and verified remote push. Deployed WHP x64 0.1.0015 SHA-256
514f32d773bd3bb6aefd13b2e16d508865280ad0373a8ca3e150e809f95133d0.
Overlay preparation raster at 46.236 s from menu, smoke only.

## S3 bus master and interrupt admission

P1 admits private Board transactions at stopped/paused Machine boundaries,
using public memory query and copy operations and the existing PIC leases.
P2 adds implementation and a bounded test function. P3 reconciles deployment.
No host worker, active IDE mastering, PRD engine, or change to historical
PIC modes. Check both directions, permission revocation, address masks,
reserved ranges, fault atomicity, completion before IRQ, acknowledgement
and reset. Stop if an unchecked alias or a stale completion is possible.
