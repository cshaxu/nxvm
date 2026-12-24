# M2 T34 Transparent optical boot

S1 reviewed T31 and T33. Preserve the storage controller and target through POST and OS takeover.

### M2 T34 S1 Firmware and controller inventory

| Field | Brief |
| --- | --- |
| Identifier Mode | New after T33 at af53a52787. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Keep optical identity through POST, boot, reset and native takeover. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S2 Full firmware and PCscsi

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S1. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Enable ESP SCSI with the reviewed full ROM, retain the VGA window. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S3 USB and media lifetime

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S2. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Bind root ports before POST and preserve device ownership through relettering. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S4 Ordered boot inventory

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S3. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Parse the class order, emit firmware paths and remove sector based transport selection. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S5 LSI controller selection

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S4. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Identify common SCSI PCI matches and firmware support before implementing LSI and verifying hotplug. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S6 Fusion MPT optical transport

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S5. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Implement 53C1030 message transport and board wiring with shared MMC. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S7 Media ownership and reset

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S6. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Keep mounted media stable and qualify live removal and reattachment. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |

### M2 T34 S8 Joint Windows qualification

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S7. |
| Admission And Approval | Owner approved continuous delivery and one joint acceptance after code completion. |
| Objective | Publish once, verify four original Windows environments and document bus and media limits. |
| Non-goals | No Vista installation, host disk projection, persistent disk changes, Linux or frozen tree edits. |
| Reference Baseline | T31 media observations and T33 release. |
| Candidate Proposal | [Boot contract](M2-T34-boot-proposal.md#acceptance). |
| Files And ABI Surface | RunOS Product, Board, storage, firmware, tests and local provisioning. |
| Applicable Rules | RunOS guide and reading set, architecture, coding, performance, media, execution and documentation rules. |
| Verification | Joint Windows Large on affected builds, units and publication with RunOS integrations only, NT5 Overlay and Vista boot. |
| Expected Markers | Ordered drives and stable bus identity through Setup. |
| Asset Needs | Five disks unchanged, local host optical media, 275 GiB free minimum. |
| Reporting Requirements | Eight areas, sizes, timings, coverage, release and remote. |
| Stop Conditions | Unsafe ownership, lost proof, unexplained regression, missing publication or cleanup. |
| Exit Criteria | Prove each transport and document limits. |
| Original Owner Request | Complete T34 autonomously with one combined acceptance. |
| Similar-Issue Sweep | Trace all transports through reset, partial setup, removal, DMA, IRQ and shutdown. |


## Delivery and evidence

S1 established the controller and firmware gaps. S2 added REPORT LUNS,
S3 qualified the E-segment queue exception and S4 ordered firmware
paths without consulting a disk signature. Owner extended S5 to S8
after the Vista handoff failure. Use explicit scsi_controller in each
INI. Do not infer a guest from its disk. No Windows binaries or firmware
are part of the tree.

### Controller selection

- The local SP2 OEM SCSI INF matches 1000:000f but not 0012. SP3 VL
  PNPSCSI includes 0012. Neither early system supplied a 0030 match
  in the SCSI INF inventory. Use Am53C974 for both.
- Vista RTM x86 WinPE enumerated 1022:2020 and reached Setup using BIOS
  reads. No amsint service or driver. DiskPart listed both disk volumes,
  no DVD. IDE and OHCI test bindings each reached the same DVD after
  takeover. Preserve PCscsi for NT5 instead of changing transport at reset.
- The local Chinese x86 Vista 6000 and Windows 7 7600 boot.wim index 2
  both map 1000:0030 in lsi_scsi.inf. Windows 7 lacks sym_hi for 0012.
  A 53C895A alone would not solve the problem. S6 added the SPI subset
  of Fusion MPT in the shared optical target. Windows 7 additionally
  needed writable IOC Page 1 and Manufacturing Page 0. Failure before
  that change left only C and D in DiskPart. The trace identified the
  rejected configuration requests. The final controller test exercises
  readback, manufacturing, split data, failed selection, IRQ and reset.
- Reviewed SeaBIOS rel-1.16.3 boot.c and hw/{esp,lsi,mpt}-scsi.c
  (LGPLv3) for path and PCI protocol behavior and Linux v6.1
  drivers/message/fusion/lsi/mpi headers for MPI field positions.
  No implementation imported. Local inspection with 7-Zip 26.06
  (official ip7z Windows x64 archive, SHA256
  9b697f65ecc2d9b0152f5ee96d72dde522a7827690349d9307935dacf40f42ec).
  Temporary reader removed. Existing Debian SeaBIOS 1.16.3-2 package,
  bios-256k.bin SHA256 fc6d2ea888862e6b26d53fb877ab712324726eb8f44eb6baf076c64a31f1c3fb,
  unchanged VGA. See tools/runos/firmware.cmake. No option ROM added.

### Functional qualification

- SeaBIOS recognized 0030 at 00:06.0. Target zero's REPORT LUNS,
  INQUIRY and El Torito boot completed. Development observations
  were about 0.71 s to the LSI DVD prompt, 0.63 s to PCscsi DVD
  selection and 0.68 s to USB selection. Different observations,
  not a speed comparison. The guest chooses letters.
- Vista with the installed XP disk in Overlay reached Setup after a
  real key. Both disk volumes and E: appeared in DiskPart. The
  pre-Win7-fix release listed the 2323932042-byte install.wim and
  read bootmgr. Final Vista retested with a private blank Overlay
  and original Setup. The DVD remained present as D: and DiskPart
  created a 126 MiB primary partition. No OS installed or keys used.
- Windows 7 x86 final release saw the GRMCULFRER_CN_DVD volume,
  2241974632-byte install.wim and successful binary input redirection
  to NUL for bootmgr and the 190502752-byte boot.wim. The earlier
  COPY to NUL reported a destination error even for bootmgr. Diagnostic
  capture stopped during TYPE after 3990 successful READ(10) requests
  (129316864 bytes including setup traffic). Final read completed
  within 36.85 guest seconds including observation delay, at least
  4.93 MiB/s. The inline second TIME expanded at command parse, so
  only the later standalone observation bounds the read.
- NT5 installed samples ran serially in Overlay. Windows 2000 booted
  hdd first with two SCSI devices, listed D: and E: bootmgr, read
  the second and reached the conditional command window. XP with
  default priority timed out to disk. Windows mounted the other DVD
  at +24.5 s and XP AutoPlay recognized it. Conditional second shell
  after E: and F: checks and F: bootmgr read, partly covered by AutoPlay.
  SC_CLOSE to exit 0 took 250 ms on SP2 and 3563 ms on XP.

- Final release DVD-only Windows 7 firmware trace selected
  /pci@i0cf8/scsi@6/channel@0/disk@0,0 at 605 ms and entered
  0000:7c00 at 610 ms. Vista repeated the blank disk partition,
  WPEUTIL reboot and boot-key path with the same DVD and INI.
  Setup returned by the 132.625 s snapshot on the interactive desktop.
  Temporary backing checked blank after exit. This proves reset and
  optical continuity, not persistence of Overlay writes after exit.
  No physical USB drive tested. No claim for arbitrary controllers,
  chained SGL, RAID, writes or installation. NT6 samples were original
  RTM x86 media. Later service packs require their own qualification.

## Eight review gates

1. T33 hotplug close measurements were 3.703 s XP and 0.297 s SP2.
   Observations above show no obvious shutdown regression. The media,
   transfer lengths and timing boundaries differ. Do not compare WinPE
   reads with the NT5 effective rate or claim exact PnP latency from
   the XP screenshot at 62.218 s. Host discovery remains at 500 ms.
2. Same lexical C decision method as T33, across 55 changed functions.
   Production decisions 214 to 349, peak 44 to 46. disk_value grew
   from 35 to 46 to parse mandatory controller, duplicate keys and
   priority. New MPI configuration pages, queue and scatter/gather
   handling account for distinct hardware paths. Tests 36 to 54,
   peak 11 to 14. Ledger below, dash indicates absent.
3. MPT owns FIFO, SPI replies and interrupt level. Board binds PCI,
   performs DMA and routes IRQ. Storage owns host handles. Product
   parses class order. Firmware consumes paths, never the VHD identity.
4. RunOS production +268/-88, tests +50/-17. Shared production
   +365/-4 and tests +99/-1 including manifests. Reused MMC command
   handling and board memory bounds. Reject invalid INI at parse,
   invalid guest descriptors at transport. Preserve teardown on reset
   and detach. No second image reader or OS detection.
5. Same optional optical library. No App dependency from MPT, no
   change to historical boards or public Machine ABI. Verified ten
   frozen trees at 61d562fa, 404 blobs and 394 manifest entries.

6. Windows RunOS Large passed 598 selections (574 units, three checks,
   21 RunOS integrations), 585 executed and 13 equivalent. No other
   App integration ran. Earlier run-ce0e42b3 failed lease on SeaBIOS
   ATA controller diagnostics. Kept exact ATA guest checks. Changed
   fixture prevented resume (578e8a4a). Focused test 10.39 s then
   f439dd62 passed in 65.623 s before the Windows 7 correction.
7. Final run-fe798bfa-48ca-40fe-9cb4-475238fd0aff took 61.573 s
   (build 11.055, publication 0.597, discovery 0.589). AttachConsole
   error 6 affected graphics, linear and SP2. Unchanged recovery
   run-4e3d74dd-5797-49ba-b5b6-f8fad29d8cbd took 29.958 s including
   22.953 s tests, 33 batches and 578 cases carried, seven ran.
   Total 91.531 s. No second release or timeout change. Local XP
   Overlay with no DVD from +35 s consumed 0.9375 CPU seconds over
   8.015 s, 11.70% of one core for the whole process. No attribution
   to the optical scan. No comparative run. Removed 127 owned files
   (95708113 bytes), verified empty slot. Retained receipts, caches
   and selected screenshots. Five disks unchanged, O above 279 GiB
   at final checks.
8. Same read-only MMC service under IDE, USB, AMD and MPT with
   transport-specific selection and reply semantics. Both Windows
   widths covered. Limits remain seven fixed SCSI targets, two IDE
   positions and eight USB ports, subject to ACPI and availability.
   New hot devices enter through USB, no online replacement of the
   startup controller. Physical pass-through and complete SPI support
   are outside the measured contract.

### Delivery

S1 P1 5c79f4bdad. S2 through S8 combined. S8 P1 Shared 2b729943e4,
P2 NXVM 474bfb5ab7 (13 receivers), P3 runos d5da57c696. Publication
run-6ee51737-1fc2-4b56-a5a0-15535d06c270, preview 827812 bytes,
SHA256 815b141aedd1a20ec715611b60e6807fd08c48c9422804cd098225cd4382bad5.
Delivery review 8dd102f9 conflated pending publication paths with a
pending Git parent. Verified the published array against receiver
hashes, graph and actual remote parent. Used the same handoff API
with those paths named separately for P1 (d17fc3b2), then the normal
entry for P2 and P3. Original evidence unchanged. Tool field collision
remains for separate Shared work. T34 closed. Vista installation is next.

## Changed function scores

- src/app-runos/board/ohci.c | bound 7 -> -, scan 11 -> 12, runos_ohci_install 3 -> 3, retain - -> 5
- src/app-runos/board/optical_pci.c | runos_scsi_install 3 -> 4, runos_scsi_reset - -> 2, in32 - -> 1, out32 - -> 2, query - -> 3, read32 - -> 2, write32 - -> 1, install_mpt - -> 3
- src/app-runos/board/transfer.c | authorize 10 -> 15
- src/app-runos/firmware/firmware.c | reset 1 -> 1, runos_firmware_install 11 -> 13, install_boot_order - -> 10
- src/app-runos/machine/driver.c | reset 5 -> 5, run 44 -> 45
- src/app-runos/machine/session.c | runos_session 26 -> 28
- src/app-runos/product/config.c | disk_value 35 -> 46, runos_config_disk 11 -> 11, boot_order - -> 9
- src/app-runos/product/main.c | start 34 -> 37, launch 6 -> 6
- src/app-runos/storage/optical.c | runos_optical_refresh 8 -> 10
- src/app-runos/storage/vhd.c | runos_vhd_probe 6 -> 4
- src/x86-nxvm/chips/optical/mmc.c | x86_mmc_execute 10 -> 14
- src/x86-nxvm/chips/optical/mpt.c | interrupt - -> 1, x86_mpt_reset - -> 1, x86_mpt_create - -> 3, x86_mpt_destroy - -> 1, take - -> 1, post - -> 2, transfer - -> 1, scatter - -> 11, scsi - -> 12, facts - -> 1, configuration - -> 23, dispatch - -> 8, enqueue - -> 8, doorbell - -> 6, x86_mpt_read - -> 9, x86_mpt_write - -> 10, x86_mpt_service - -> 2
- test/app-runos/board/resources.c | check_memory 4 -> 4
- test/app-runos/integration/firmware/check.c | main 10 -> 10
- test/app-runos/integration/machine/bar.c | runos_check_bar 7 -> 7, check_queue_ram - -> 1
- test/app-runos/integration/product/monitor.c | runos_firmware_install 2 -> 2
- test/app-runos/storage/vhd.c | main 11 -> 10
- test/x86-nxvm/chips/optical/transport_smoke.c | check_media 8 -> 11, main 1 -> 1, memory - -> 4, wake - -> 1, check_mpt - -> 14
