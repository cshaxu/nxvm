# M2 T33 Shared optical controllers

S1 found device state interleaved with Windows drive identity. Retain the board PCI resource arbiter and identity-RAM checks. Extract bounded interrupt, DMA and yield operations for controller use. The existing executor serializes service and hotplug. See the [ledger](M2-T33-storage-proposal.md#convergence-ledger).

### M2 T33 S1 Optical contract inventory

| Field | Brief |
| --- | --- |
| Identifier Mode | New after T32 S6 at 951cce7e05. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Isolate guest optical hardware and retain T31 behavior. |
| Non-goals | No boot order, new transports, disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T32 S6 release. |
| Candidate Proposal | [Shared storage](M2-T33-storage-proposal.md#convergence-ledger). |
| Files And ABI Surface | x86-nxvm optional chips and matching tests, RunOS adapters and contracts. No guest ABI change. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, standalone tests, NT5 Overlay and Vista boot. |
| Expected Markers | No App dependencies, same registers, buses, media and firmware behavior. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Freeze inventory before migration, close after all rows are reconciled. |
| Original Owner Request | Complete T33 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T33 S2 MMC and ATAPI

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S1. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Share optical commands, sense and ATAPI channel semantics. |
| Non-goals | No boot order, new transports, disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T32 S6 release. |
| Candidate Proposal | [Shared storage](M2-T33-storage-proposal.md#convergence-ledger). |
| Files And ABI Surface | x86-nxvm optional chips and matching tests, RunOS adapters and contracts. No guest ABI change. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, standalone tests, NT5 Overlay and Vista boot. |
| Expected Markers | No App dependencies, same registers, buses, media and firmware behavior. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Freeze inventory before migration, close after all rows are reconciled. |
| Original Owner Request | Complete T33 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T33 S3 PCscsi and PCI services

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S2. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Separate controller state and DMA requests from board routing. |
| Non-goals | No boot order, new transports, disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T32 S6 release. |
| Candidate Proposal | [Shared storage](M2-T33-storage-proposal.md#convergence-ledger). |
| Files And ABI Surface | x86-nxvm optional chips and matching tests, RunOS adapters and contracts. No guest ABI change. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, standalone tests, NT5 Overlay and Vista boot. |
| Expected Markers | No App dependencies, same registers, buses, media and firmware behavior. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Freeze inventory before migration, close after all rows are reconciled. |
| Original Owner Request | Complete T33 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T33 S4 OHCI and USB optical

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S3. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Separate root-port transitions and bulk-only transfers from host discovery. |
| Non-goals | No boot order, new transports, disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T32 S6 release. |
| Candidate Proposal | [Shared storage](M2-T33-storage-proposal.md#convergence-ledger). |
| Files And ABI Surface | x86-nxvm optional chips and matching tests, RunOS adapters and contracts. No guest ABI change. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, standalone tests, NT5 Overlay and Vista boot. |
| Expected Markers | No App dependencies, same registers, buses, media and firmware behavior. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Freeze inventory before migration, close after all rows are reconciled. |
| Original Owner Request | Complete T33 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T33 S5 Integrated delivery

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S4. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Verify optional linkage, hardware semantics and released guests. |
| Non-goals | No boot order, new transports, disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T32 S6 release. |
| Candidate Proposal | [Shared storage](M2-T33-storage-proposal.md#convergence-ledger). |
| Files And ABI Surface | x86-nxvm optional chips and matching tests, RunOS adapters and contracts. No guest ABI change. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, standalone tests, NT5 Overlay and Vista boot. |
| Expected Markers | No App dependencies, same registers, buses, media and firmware behavior. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Freeze inventory before migration, close after all rows are reconciled. |
| Original Owner Request | Complete T33 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |


## S5 joint acceptance

S1 inventory and S2 through S4 migrations delivered together at S5.
Baseline 951cce7e05, technical tip 9aec230184. One qualified release.

- M/A. One MMC engine. Borrowed media reports capacity and generation.
  Independent tests cover same-size swaps, empty media, read error,
  READ(10/12), lock and eject. The board fixture exercises the real
  task file, per-command sense, PIO, DMA, status IRQ acknowledgement
  and reset. Diskless stock SeaBIOS reached Vista x86 Chinese language
  selection on IDE by the 42.125 s capture. No installation.
- S. Board tests retain two targets, selection, DMA, deferred completion,
  FIFO, interrupt and reset. Windows-mounted Vista and Windows 7 DVDs
  appeared together on XP E/F and SP2 D/E. XP listed both bootmgr sizes
  (438840 and 383562). SP2 completed both listings and copying Vista
  boot.wim to NUL. XP first capture was mid-read. Do not count that
  sample as a completed large read.
- U/H. OHCI status and reset plus bulk-only control, short packet,
  tag, sense and reset during transfer now live in the chip test.
  Disconnect clears the transfer before releasing its source. No
  asynchronous provider completion exists. Fresh ports start disabled.
  Host scan remains every 500 ms. Injecting an additional mounted DVD
  at +17 s exercises virtual USB, not a physical drive. Both guests
  reached a second command window conditional on successful 144849680
  byte Vista WIM read and listing bootmgr on the new drive. XP AutoPlay
  obscured the initial timing, SP2 welcome obscured part of the final
  result. Removal preceded close. Physical USB remains owner testing.
- G. Serial release sessions used existing installed disks in Overlay.
  Both desktops responded to Ctrl+Esc by the 21 s observation with
  both discs. Normal exit status zero. No new VHD or guest changes.

## Eight review gates

1. Measured XP guest time 18:18:30.68 to 18:18:51.88, 21.20 s
   including the hot drive lookup, 6.52 MiB/s effective. No matched
   T31 throughput, idle CPU or arrival latency baseline. Do not infer
   speedup or exact enumeration latency from fixed screenshot waits.
   Two-disc SC_CLOSE to exit XP 4.563 s and SP2 0.328 s. After hotplug
   XP 3.703 and SP2 0.297 s versus T32 S6 3.625 and 0.297 without
   this workload. No demonstrated sustained regression. No change to
   scheduling or RAM transfer policy. No isolated idle measurement.
2. Lexical production decisions 457 to 469, peak 44 unchanged in run.
   New allocation failures, unit limits, attachment and DMA ownership
   account for new paths. Tests 43 to 60, peak 15 to 17 for added
   protocol and sense assertions. Ledger below.
3. Shared optional optical target owns guest state. Storage owns
   handles. Board owns routing, provider binding and bus arbitration.
   Constructors copy bindings. Joined or failed setup releases chips
   before drives. Unjoined execution retains live state.
4. Rename-aware production C/H +700/-471, tests +179/-67. Within
   RunOS production +172/-1090 and tests +42/-67. Removed duplicate
   device ownership. Keep guest range checks in protocol and board
   RAM checks at DMA. No host drive handling in the chip.
5. B. Both Ninja link graphs exclude the optical archive from all
   historical products. Only RunOS, its three consumers and the chip
   test link it. Optical uses Lib types, borrows IRQ/DMA/yield services
   and never includes an App header. No reverse edge or new PCI stack.
6. Windows Large run-9376527c-0859-4817-8bbc-d856276269fb passed.
   574 unit selections, three checks, 21 RunOS integrations. 40 JUnit
   batches with 585 cases, 13 additional selections. Excluded 89 other
   integrations. Independent package build and invocation of the new
   transport case x86 3.597 s, x64 1.682 s, separate from App linkage.
7. Eight slots, 87.725 s including build 36.233, discovery 0.815,
   publication 0.320, tests 39.194. No full rerun. Published 13 PC
   releases and RunOS preview via run-ee9de7b0-31f0-4431-8f19-6bc665f199f2.
   Temporary ISO tool needed a local GUID definition at link time.
   Windows detached both images. Cleared owned scratch, retained selected
   screenshots outside build, receipts and caches. Free space above 281
   GiB at checks.
8. Protocol parity retained across three transports. AHCI and boot
   priority are outside scope. Both ABIs passed. Frozen ten trees match
   61d562fa, 404 blobs and 394 manifest entries. No Linux outputs.

T33 closed. Next task inherits existing IDE fallback, seven PCscsi
targets and eight USB ports. No new boot order or firmware support.

### Technical delivery

- 4f58b3fa05 runos M2 T33 S1 P1: Admit shared optical controllers and freeze transport evidence scope
- 0ded5829db Shared M2 T33 S5 P1: Extract optional MMC, ATAPI, PCscsi and OHCI optical hardware and transport tests
- bd1a968f5d NXVM M2 T33 S5 P2: Refresh affected PC releases without linking optical hardware
- 9aec230184 runos M2 T33 S5 P3: Bind host optical providers and board PCI services to shared controllers and publish preview

### Changed function ledger

C/H scores by file from 951cce7e05 to 9aec230184. One plus if, loops,
non-default case, conditional and short-circuit operators. Dash means absent.

- src/app-runos/board/atapi.c | irq 3 -> -, signature 1 -> -, runos_atapi_reset 2 -> -, runos_atapi_complete 5 -> -, next_phase 3 -> -, read_word 6 -> -, runos_atapi_read 11 -> -, identify 2 -> -, command 6 -> -, packet 8 -> -, runos_atapi_write 14 -> -
- src/app-runos/board/ide.c | set_command 9 -> 9, runos_ide_attach 7 -> 10, runos_ide_reset 3 -> 3, runos_ide_service 12 -> 12, packet_irq - -> 2
- src/app-runos/board/mmc.c | number 1 -> -, encode 1 -> -, check 1 -> -, reply 2 -> -, read_blocks 7 -> -, address 2 -> -, toc 7 -> -, capabilities 4 -> -, media_command 10 -> -, runos_mmc_execute 10 -> -
- src/app-runos/board/ohci.c | interrupt 3 -> -, reset_controller 3 -> -, runos_ohci_reset 2 -> 1, runos_ohci_close 2 -> 2, bound 7 -> 7, scan 11 -> 11, port_write 8 -> -, read_mmio 3 -> 1, write_mmio 17 -> 1, dma 2 -> -, payload 4 -> -, find_device 4 -> -, transfer 18 -> -, service_list 11 -> -, frame 14 -> -, runos_ohci_service 8 -> 2, runos_ohci_install 2 -> 3
- src/app-runos/board/optical_pci.c | level - -> 2, dma - -> 2, yield - -> 1, runos_optical_bus_bind - -> 1, runos_scsi_install - -> 3
- src/app-runos/board/scsi.c | update 4 -> -, runos_scsi_reset 1 -> -, signal_bus 1 -> -, execute 5 -> -, select_target 9 -> -, transfer 8 -> -, command 20 -> -, read_chip 12 -> -, read_port 7 -> -, write_port 11 -> -, runos_scsi_service 18 -> -, runos_scsi_install 1 -> -
- src/app-runos/board/usb_disc.c | runos_usb_disc_reset 1 -> -, setup 16 -> -, bulk_command 11 -> -, bulk_read 7 -> -, runos_usb_packet 12 -> -
- src/app-runos/machine/driver.c | reset 5 -> 5, run 44 -> 44
- src/app-runos/machine/session.c | runos_session 25 -> 26
- src/app-runos/product/main.c | start 34 -> 34
- src/app-runos/storage/optical.c | runos_optical_refresh 8 -> 8, runos_optical_read 6 -> -, read_blocks - -> 3, probe - -> 2, runos_optical_source - -> 1
- src/x86-nxvm/chips/optical/atapi.c | x86_atapi_create - -> 4, x86_atapi_destroy - -> 1, x86_atapi_dma - -> 3, irq - -> 2, signature - -> 1, x86_atapi_reset - -> 2, x86_atapi_complete - -> 5, next_phase - -> 3, read_word - -> 6, x86_atapi_read - -> 11, identify - -> 2, command - -> 6, packet - -> 8, x86_atapi_write - -> 14
- src/x86-nxvm/chips/optical/mmc.c | number - -> 1, encode - -> 1, check - -> 1, reply - -> 2, read_blocks - -> 7, address - -> 2, toc - -> 7, capabilities - -> 4, media_command - -> 9, x86_mmc_execute - -> 10
- src/x86-nxvm/chips/optical/ohci.c | interrupt - -> 2, reset_controller - -> 3, x86_ohci_create - -> 3, x86_ohci_destroy - -> 1, x86_ohci_reset - -> 1, x86_ohci_connect - -> 3, port_write - -> 8, x86_ohci_read - -> 3, x86_ohci_write - -> 17, dma - -> 1, payload - -> 4, find_device - -> 4, transfer - -> 18, service_list - -> 11, frame - -> 14, x86_ohci_service - -> 6
- src/x86-nxvm/chips/optical/scsi.c | x86_scsi_create - -> 4, x86_scsi_destroy - -> 1, update - -> 3, x86_scsi_reset - -> 1, signal_bus - -> 1, execute - -> 5, select_target - -> 9, transfer - -> 8, command - -> 20, read_chip - -> 12, x86_scsi_read - -> 7, x86_scsi_write - -> 11, x86_scsi_service - -> 17
- src/x86-nxvm/chips/optical/usb_disc.c | x86_usb_disc_reset - -> 1, setup - -> 16, bulk_command - -> 11, bulk_read - -> 7, x86_usb_packet - -> 12
- test/app-runos/integration/machine/control.c | read_cd 1 -> 1, inquiry 3 -> 3, check_usb_disc 9 -> -, check_scsi 7 -> 7, check_optical 14 -> 17, exercise 15 -> 15
- test/x86-nxvm/chips/optical/transport_smoke.c | probe - -> 1, read_blocks - -> 3, check_media - -> 8, check_usb_disc - -> 11, level - -> 1, check_hub - -> 4, main - -> 1
