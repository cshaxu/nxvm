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

### S3 and combined S4 acceptance

P2 35c4a745a from accepted S2 c84c72868. No separate S4 implementation
or replay. Full scoped Windows delivery on the final integrated inputs
covers the T10 union since 33ae58c3a (T601 accepted the intervening
shared tools after T9). Private RunOS only. Build
run-5f7e3919-4d10-4def-b3da-a5e8ad44a0dc, publication
run-425efa10-d3e0-4950-819c-7bb276f0fd8c, test
run-fb906710-3fc7-4ce0-a254-36a093307ddc, push
run-0c335a37-8938-4726-8c12-1da0d341c875. Mandatory checks 1/1, units
including Soft/WHP links 4/4, integrations 19/19 in 86.911 s including
bar, guest-pci, native, SP2 and lease. No skipped or failed cases.
Frozen eight-tree diff empty. WHP x64 0.1.0015 deployed SHA-256
b32e09591bc0b5a2b108092bc8419efd8442e3a09e499f3df56a155230b12437.
Overlay menu to preparation 46.095 wall, 41.828 process seconds.
This checks existing disk binding to the marker, not desktop speed.

### Release comparison

Local build/t10s3 pair.cjs, result.cjs, main and repeat logs, phase-run
and phase logs. A = T9 961586436759, B = S3 b32e09591bc0, same host,
same DOS image, serial alternating AB/BA, one warmup pair and five
measured pairs each. 90 s cap per trial. CHECKED BUSY, MASKED HLT,
16 KiB readback and pixel verification. Flag median increases above
both 10% and 10 ms, idle above five points. Median / min / max
(nearest-rank p95 is max), milliseconds except idle single-core percent.

| Main | A | B | Median change |
| --- | --- | --- | --- |
| Prompt | 1452.14 / 1430.00 / 1500.22 | 1408.65 / 1388.70 / 1420.71 | -43.49 |
| Work | 152.95 / 126.53 / 167.79 | 152.51 / 151.37 / 154.64 | -0.44 |
| Key | 31.91 / 30.66 / 60.11 | 60.04 / 32.36 / 61.17 | +28.12 |
| Idle | 1.69 / 1.53 / 15.50 | 6.26 / 1.46 / 30.85 | +4.56 |
| Reset | 49.56 / 33.21 / 51.70 | 51.26 / 48.12 / 56.61 | +1.70 |
| Quit | 33.36 / 32.98 / 36.15 | 31.91 / 29.75 / 33.67 | -1.45 |
| Paint | 203.07 / 188.58 / 216.13 | 202.00 / 182.24 / 249.87 | -1.06 |
| Graphics wall | 2656 / 2609 / 2719 | 2578 / 2531 / 2656 | -78 |
| Graphics CPU | 984.38 / 921.88 / 1031.25 | 984.38 / 859.38 / 1078.13 | 0 |

Key flagged. Same five-pair repeat 47.81 vs 46.38, pooled 39.86 vs
52.02 still flagged. Repeat idle 13.92 vs 4.60, retained -0.04 estimate
from rounded counters and 49.97 maximum. No idle improvement claim.
Isolated control diagnostic kept both releases and the same guest up to
masked halt, shifted key send by 0/8/16/24 ms after resume, one warmup
and four pairs per offset with reversed order. Median key 48.41 vs
43.76, range 20.8–60.7 vs 22.8–60.5. Resume through VGA 58.41 vs
59.15. Even at zero offset A moved to 58.13 and B to 45.04. Both
show timing clusters without a consistent B penalty. Capture remains
60 Hz and the key path performs no PCI transaction. Treat the initial
difference as sampling sensitivity, not a speedup. All 70 launches
including warmups completed. No claim for driver or disk throughput.

### Seven gates

1. Boundary checks pass. pci.c masks configuration, bar.c checks guest
   apertures, transfer.c checks permission and preflights a complete
   physical RAM span. No alternate CPU or shadow data path. Masked
   addressing is unsupported, never silently redirected.
2. Layering passes. Session owns the executor bus and borrows typed
   endpoints. Driver resets it. Board uses Core public ports, memory
   and existing x86-nxvm PIC leases. No reverse edge, new Core ABI or
   backend conditional. Guest-written IRQ metadata cannot reroute wires.
3. Reuse passes. Git numstat against 33ae58c3a, production +277/-44 net
   +233 for configuration, BAR lifetimes and block access replacing
   static lookup. Test C/ASM/JS +342/-2, CMake +22/-4. Excludes docs
   and receiver. Reused service fixture, guest preparation and ROM
   packaging. Fixed IDE decode and movable endpoints have distinct owners.
4. Complexity reviewed with scores.cjs, same Release sources, Coding
   manual count. No removed functions. PCI read path unique decisions
   7 to 13 (read_lane, selected, configuration). New BAR write path
   write_data, selected, move, available has 31 decisions for guest
   widths, decode, overlap and move failures. Peak touched function
   21 unchanged. No per-tick device scan. Scores before/after below.
5. Readability passes. Checked Board install, command changes, reset
   error propagation and lifetime through teardown. Strict App compiler,
   diff whitespace, governance and both links passed. Query and copy
   are synchronous at a stopped/paused owner boundary only. No worker
   retains a guest pointer. Device completion owns IRQ assertion after
   success. The test PIC returns vector 73h for IRQ11 and source state
   persists until acknowledged or reset. No claim of shared level-mode
   routing or live bus mastering on the legacy IDE controller.
6. Performance passes for the measured workload with the timing
   qualification above. BAR and DMA are fixture-only, no production
   transfer rate to compare. Keep T9 black-screen debt open.
7. Test correspondence passes. Board configuration through DOS guest-pci,
   protected 32-bit BAR probe and transfer through runos.bar, driver
   lifecycle through control and guest reset. Service fixture linked once
   and CTest selects distinct scenarios. Functional probe development
   preceded final publication, no duplicate delivery registrations.

| Changed C functions | Scores (plus denotes new) |
| --- | --- |
| bar.c | lookup +5, io_read +3, io_write +4, runos_pci_ports +3, available +12, runos_pci_move +10 |
| pci.c | configuration 7/12, read_lane 2/2, select_address 2/2, runos_pci_install 3/7, runos_pci_reset +7, selected +2, set_command +6, write_data +11, collect_resources +5 |
| transfer.c | runos_pci_transfer +11 |
| Driver, session, product | reset 2/3, run 13/14, runos_session 12/12, interactive 2/2, start 21/21 |
| Test | read_io +1, write_io +1, query +3, read_memory +1, write_memory +1, check_unmapped +2, check_transfer +2, runos_check_bar +3, service main 1/2 |

Transfer to display for driver, linear mapping and dirty handoff.
IDE must qualify PRDs, real scheduling, fault status, IRQ14, reset
and persistence before advertising mastering. No VHD capacity change.
