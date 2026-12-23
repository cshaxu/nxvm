# M2 T31 host optical media

## Delivery

S1 P1 5c94fbb593 admitted the vertical path. P2 63e8b4284f delivered
the Windows x64 preview and checks. P3 records acceptance. T31 closed.
Preview SHA-256 a2f696188f0562b2a0b364078a472aa4850664ae58abdcb6e9f9fe2553673205.

Windows mounted two local DVDs read-only. No ISO path went to RunOS.
With 1 GiB RAM, separate Overlay sessions on the installed disks read
both volumes and copied both bootmgr files to NUL. Host F and K serials
C227-4C04 and F2CA-21C3 matched XP E/F and SP2 D/E. Both exited normally
on window close. With no fixed disk, stock SeaBIOS booted the first
DVD LRMCFRE_CN_DVD to Chinese Vista x86 Setup language selection.
No installation or Vista SP2 qualification claimed. Earlier development
checks read sources/boot.wim on SP2 and observed XP not-ready then
AutoRun on host detach and same-letter remount. No physical tray tested.

Limits: first two non-C optical letters at startup including empty units.
A missing binding appears empty until that letter returns. Additional
controllers and live device discovery remain separate opportunities.
Do not assume IDE device hotplug from media change support. Data only.

## Eight findings against 08679a4673 through 63e8b4284f

1. First working baseline, serial functional probes once each, wall/CPU
   seconds including operator delays XP 56.281/18.531, SP2 95.984/20.688,
   Vista 79.843/24.281. Four successful file reads and Setup reached.
   No matching prior optical path, spread, tails or speedup inference.
2. Changed C/H files, lexical complexity sum/max production 314/38 to
   476/38 and tests 142/19 to 161/19. New decisions handle packet phases,
   register widths, media errors and bounded ranges. Existing increases
   select secondary DMA and reset, bind IRQ15, discover and release drives,
   and check firmware and peripheral paths. Function inventory below.
3. Storage owns Windows handles. MMC owns command replies and sense.
   ATAPI owns bus phases. IDE reuses bus master and descriptor handling.
4. Production +592/-49 and tests +82/-6 lines including build and scripts.
   Optical type checked at open, bounds at transfer, host errors visible,
   handles released by owner. No second ISO parser or storage writer.
5. Product discovers drives, machine passes them to board, MMC reads
   storage. No reverse OS callback or shared ABI change. Frozen diff empty.
6. RunOS Windows delivery 30 checks including 21 integrations. Machine
   control covers packet and transfer paths. Firmware and resource checks
   cover RAM and routing. No unrelated App integration.
7. run-964765b9-0066-4f32-8cd4-122771f56c11 took 63.136 s including build
   21.55, publish 0.029 and tests 29.002. Concurrent planning edits
   invalidated the final scan. Isolated drafts and resumed against
   run-246c8a09-751b-4720-a60c-d8240b2fb14a in run-0168b410-15f0-46d2-b4bc-2e29cdef0bd6.
   All 15 batches reused, 10.925 s, no second build. Commit receipt
   run-541c5966-437e-4499-9a71-4ae2d09e5312. Both mounts released,
   installed hashes unchanged, five VHDs, slot empty, 285.48 GiB free.
8. Same command and transfer rules on both units. Shared channel IRQ
   reset with or without ACPI. Primary ATA remains writable under its
   own media policy. Optical eject affects only guest state.

## Changed function scores

One plus decisions, conditional and short-circuit operators. Dash means absent.

- src/app-runos/board/atapi.c | irq - -> 3, signature - -> 1, runos_atapi_reset - -> 2, runos_atapi_complete - -> 5, next_phase - -> 3, read_word - -> 6, runos_atapi_read - -> 11, identify - -> 2, command - -> 6, packet - -> 8, runos_atapi_write - -> 14
- src/app-runos/board/ide.c | read_register 3 -> 3, set_command 6 -> 9, write_register 6 -> 11, runos_ide_attach 3 -> 7, runos_ide_reset 1 -> 3, transfer 7 -> 7, runos_ide_service 7 -> 12
- src/app-runos/board/mmc.c | number - -> 1, encode - -> 1, check - -> 1, reply - -> 2, read_blocks - -> 7, address - -> 2, toc - -> 7, capabilities - -> 4, media_command - -> 10, runos_mmc_execute - -> 10
- src/app-runos/board/pc.c | runos_pc_create 10 -> 11
- src/app-runos/board/power.c | clear_irq - -> 1, reset_irq - -> 2, runos_profile_bind - -> 4
- src/app-runos/machine/driver.c | failed 4 -> 4
- src/app-runos/machine/session.c | runos_session 16 -> 17
- src/app-runos/product/main.c | start 23 -> 26
- src/app-runos/storage/optical.c | runos_optical_close - -> 2, open_drive - -> 4, runos_optical_refresh - -> 7, runos_optical_discover - -> 6, runos_optical_read - -> 6
- test/app-runos/board/resources.c | check_memory 4 -> 4
- test/app-runos/integration/firmware/check.c | verify_acpi 19 -> 19, main 9 -> 10
- test/app-runos/integration/machine/control.c | exercise 15 -> 15, read_cd - -> 1, inquiry - -> 3, check_optical - -> 14

## Admission

### M2 T31 S1 host optical media

| Field | Brief |
| --- | --- |
| Identifier Mode | New after M2 T30 and Td S1 at 08679a4673. |
| Admission And Approval | Owner approved host optical only and one Windows qualification after complete implementation. Consolidate discovery, packet device, wiring and boot into one vertical S. |
| Objective | Boot Windows-mounted installation media with stock SeaBIOS and read it from both installed NT5 guests. Use 1 GiB RAM. |
| Non-goals | No ISO parser, host disks, floppy discovery, guest drive letters, guest driver or new configuration. No Vista install. |
| Reference Baseline | T30 S2 preview, T12 IDE and M1 hardware. |
| Candidate Proposal | [Optical](../proposals/m2-optical.md). |
| Files And ABI Surface | RunOS storage, board, machine, product and matching tests. Keep shared ABI and frozen packages. |
| Applicable Rules | RunOS reading set, source and five-disk policy, shared architecture, coding, documentation and execution. |
| Verification | Development probes then one cached Windows RunOS delivery, only RunOS integrations. Serial NT5 Overlay and Vista optical boot. |
| Expected Markers | Correct sectors, IRQ15, DMA and PIO, empty and changed media, Setup screen and clean exit. |
| Asset Needs | Local x86 Vista DVD mounted by Windows. Five disks unchanged. Keep 275 GiB free. |
| Reporting Requirements | Screens, timing, coverage, size, eight areas, release and remote. |
| Stop Conditions | Unsafe host writes, identity drift, missing functional proof or unowned residue. |
| Exit Criteria | Both installed guests read DVD files, Vista boots, absence preserves service, published preview verified. |
| Original Owner Request | Use the actual host optical drives for 2000, XP and Vista Setup before later M2 work. |
| Similar-Issue Sweep | Check diskless launch, resets, removal, drive selection, stale IRQ, transfer bounds and release. |

## S2 USB qualification

P1 0370cf564f and P2 dccfc039ca. Shared MMC, OHCI and bulk-only USB
storage delivered together for the ACPI profile. Receipt
run-5b46c633-e571-48c0-8fae-36c79130b019 covered 30 checks in 39.862 s
including 5.441 build and 22.648 tests. A prior 54.065 s attempt failed
because the PCI probe still expected slot 5 absent. It now checks OHCI
there and retains absent slot coverage at 6. The changed assembly required
rebuild. Delivery review mistook pending output names for an unpushed
parent. Rechecked inputs, published hashes, owner, staged tree, Git
parent and actual remote directly. Preview SHA-256
11f8ee257e7ab83423b08b2d2be5669567dcc1523376136f594be1195977c327.

XP and 2000 development Overlay sessions read both hot-added installation
DVDs via USB. XP reported USBSTOR IDs and zero CD-ROM instances on removal.
XP suspended the empty hub until resume detection was implemented.
One SP2 scripted burst of Enter keys ended in settle status 4 via input.
Separate interactive reads succeeded. Keep the burst issue open.
The release XP session saw IDE E/F and USB G together and read all three
files, 86.938 wall and 30.438 CPU seconds including operator delay.
Neither a physical USB drive nor native SCSI presentation was proven.
Production +648/-60 lines, tests +41/-4. Frozen trees unchanged.
Both installed hashes unchanged, five disks, mounts released, slot empty.

### M2 T31 S2 host optical identity and USB delivery

| Field | Brief |
| --- | --- |
| Identifier Mode | Corrective after T31 S1 at 783126e1f1. |
| Admission And Approval | Owner requested transparent optical mapping including USB. Preserve S1 evidence. |
| Objective | Distinguish host devices and media, share MMC and qualify USB hotplug. Fold the dependent MMC and OHCI candidates into this delivery, leave SCSI separate. |
| Non-goals | No ISO parser, host disks, floppy discovery, guest drive letters, guest driver or new configuration. No Vista install. |
| Reference Baseline | T31 S1 preview and stock NT5 INF matches. |
| Candidate Proposal | [Optical](../proposals/m2-optical.md). |
| Files And ABI Surface | RunOS storage, board, machine, product and matching tests. Keep shared ABI and frozen packages. |
| Applicable Rules | RunOS reading set, source and five-disk policy, shared architecture, coding, documentation and execution. |
| Verification | Development probes then one cached Windows RunOS delivery, only RunOS integrations. Serial NT5 Overlay and Vista optical boot. |
| Expected Markers | Distinct devices, stable assignments, no raw disk projection. |
| Asset Needs | Local x86 Vista DVD mounted by Windows. Five disks unchanged. Keep 275 GiB free. |
| Reporting Requirements | Screens, timing, coverage, size, eight areas, release and remote. |
| Stop Conditions | Unsafe host writes, identity drift, missing functional proof or unowned residue. |
| Exit Criteria | Host enumeration and binding tests, retained device and boot coverage at integrated delivery. |
| Original Owner Request | Map host transports transparently including USB. Owner tests a physical USB optical drive later. |
| Similar-Issue Sweep | Check diskless launch, resets, removal, drive selection, stale IRQ, transfer bounds and release. |
