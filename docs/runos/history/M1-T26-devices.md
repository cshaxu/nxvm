# M1 T26 NT5 hardware recognition

[Proposal](../history/M1-T26-devices-proposal.md). Owner approved at b4b4e0533.

## S1 inventory

Collect live devices on both installed guests before corrections.

## S1 evidence

P1 35bab64c1. b4b4e0533 preview, same default board, read-only
diagnostic kit and installed Overlays at 800x600. SetupAPI present
nodes and Configuration Manager status included legacy services.
XP SP3 returned 67 nodes, LEGACY_SERIAL code 24. SP2 returned 57,
LEGACY_SERIAL and LEGACY_PARPORT code 24. No failed status queries.
Both showed ACPI PC, PCI, ISA, IDE, FDC, PS/2, RTC and RunVid.
Serial trace exists only in the memory ROM fixture. Production
reserves COM1 but exposes neither port. Confirm binding with real
ports before attributing the failures. Closed both disposable VMs
through the monitor. Removed the kit, restored the local selection.
No disk writes or product changes. Seven checks and final verification
remain cumulative at owner direction.

## S2 legacy ports

Continuing after S1. Implement COM1 and SPP with truthful ACPI
resources. Keep the shared UART, no external peripherals attached.
Test actual port behavior, clean reboot and binding. No service changes.

## S3 functional traffic

S2 P1 f0b9c22a3 corrected the active packet chronology. The candidate
uses the existing UART on IRQ4 and a disconnected SPP latch. The
first SP2 trial stopped with C2 after the new AML Scope counted one
extra byte. Corrected its package length and added a boundary assertion.
At 800x600 both installed Overlays then bound PNP0501 and PNP0400
through Microsoft msports.inf with no problem codes (57 SP2 and 69 XP).
No service edits or new drivers. Continue with real IRQ and port checks,
guest drawing under disk traffic and re-enumeration. Combine the technical
commit and preview evidence at S4 per owner direction.

## S4 installed acceptance

Following S3 03878a795. Port loopback, IRQ gate and parallel latch passed
the service probe. Restore the unchanged governance history by comparing
with f0b9c22a3. Qualify the combined receiver once. Use its deployed
preview for S3 workload and S4 cold, rescan, restart and shutdown.

## S4 release evidence

e2c6395ca selected RunOS only from b4b4e0533. Windows delivery
run-4b6cd081-4974-4893-9d17-6210689d830f, publication
run-e74277c2-04f6-44d2-b2f1-63ea79d3380e. 46.689 s including
18.351 build, 0.059 discovery, 0.019 publication and 19.847 tests.
8 unit, 21 integration and 1 governance execution, 15 batches.
No other App integrations. Manual preview 784858 bytes (+7074),
SHA-256 043d2cde117ad3441a5e6793c2f8a2d3515567d197f1045959400adce443aaff.

Installed Overlays only. A temporary FAT12 diagnostic kit used the
existing read-only floppy slot. No Setup rerun or guest installation.
Enumerate DIGCF_PRESENT with all classes after CM_Reenumerate_DevNode.
Check CM_Get_DevNode_Status and problem code for each instance, service
and INF through SetupAPI, allocated resources via Configuration Manager
and loaded images with PSAPI. The local guest displayed the records as
pixel data for host capture. Exclude private instance suffixes from Git.

The same 57 SP2 and 69 XP nodes respectively passed in all three
observations per system (cold, resized, Windows reboot). No new or
missing instances, changed service or INF, unknown devices, failed
queries, DN_HAS_PROBLEM or nonzero problems. Serial and Parport loaded
from Microsoft msports.inf, SP2 5.0.2183.1 and XP 5.1.2600.0.
XP additionally enumerated the LPT raw interface via machine.inf NO_DRV.
Default Monitor uses monitor.inf Unknown.Install, a generic monitor
binding with healthy status. RunVid is the existing add-on, not inbox.
No external serial peer or physical printer was tested.

| Guest | DMA read / written bytes after reboot | Faults | Guest / active seconds | CPU one core |
| --- | --- | --- | --- | --- |
| SP2 | 46191616 / 5382656 | 0 | 65.610 / 65.610 | 22.8% |
| XP | 104237056 / 14156800 | 0 | 61.887 / 61.887 | 22.9% |

Monitor totals include guest startup and operator delays. Neither
idle CPU nor boot timing follows from this sample. Keyboard commands
opened Run and exercised the guest, the kit ran via FDC and the
monitor confirmed pause, resume and ACPI S5 on both systems.

P2 a470a49bb delivered through run-e003a101-fe2d-4af1-b801-d2b988d1fbb4.
Both installed SHA-256 values matched before and after each official run.
No Direct changes. Without the kit a separate Device Manager observation
on each guest showed COM1 and LPT1 and no warning or floppy categories.
Node counts above include the kit, not the bare profile.

The guest alternated a 512x300 GDI rectangle and checked the center
after each flush. A concurrent worker wrote and compared 4 MiB of indexed
words in 64 KiB unbuffered blocks on the system volume with write-through
and delete-on-close. All six checks completed without pixel or data errors.
Each produced 80 guest draws. Timing includes a 15 ms pacing request.
Concurrency counts are draws begun before worker completion.

| Guest | 800x600 cold ms / concurrent | 1024x768 ms / concurrent | 800x600 reboot ms / concurrent |
| --- | --- | --- | --- |
| SP2 | 1602 / 10 | 1602 / 0 | 1603 / 12 |
| XP | 1602 / 14 | 1603 / 0 | 1602 / 14 |

32 bpp throughout. At 1024x768 host spot sampling counted 68 transitions
in 1625 ms and 76 in 1562 ms respectively, including possible boundary
transitions. This is neither a frame loss counter nor proof of 60 FPS.
The 800x600 SP2 spot sample included idle boundaries and is unsuitable.
The actual improvement is complete native binding from two and one
problem nodes. No speedup inferred. Retain T25 display performance
limits, first-input latency, idle and paired timing for the performance T.
The boot ROM and real-guest integration suite exercise PIO, input, wake,
storage, display and reset separately. This run did not isolate WHP exits,
host conversion cost or per-action mouse latency on NT5.

### Failure record and review

One SP2 probe boot stayed at Starting Windows for 56.782 active
seconds at 98.7% of one core and zero DMA bytes. Reset restored
graphics. Cause unproven. Another bare SP2 trial returned C000013A
before capture, source unknown. Keep both on the next recurrence
list. Neither is counted as a clean pass. The probe originally
imported K32EnumDeviceDrivers and then a UCRT dependency unavailable
on SP2. Used PSAPI v1 and a freestanding build instead. Retained all
status assertions. Host key stream now uses binary offsets, the RunOS
title and logical window coordinates. No deployment of test software.
No claim of exhaustive startup reliability.

1. Validation follows the bus and configuration interfaces, with no
   device suppression or guest registry policy changes.
2. App board owns decode, resources, clock and IRQ gating. Firmware
   publishes matching resources. Machine and shared trees are unchanged.
3. Reuse the shared 16550 and existing board deadlines. No second UART.
4. One bounded provider pair handles the two nonoverlapping ranges.
5. SPP latches and inactive pins are explicit. Corrected the S3 packet
   history edit in S4 P1 against f0b9c22a3.
6. Inactive UART contributes no deadline. Production +140/-11, tests
   +41/-4. No new thread or polling.
7. Matching firmware and Machine tests cover DSDT scope extent,
   loopback, masked and asserted IRQ, acknowledgement, latch and reset.
   Full receipt reused for the single combined delivery.

### Device ledger

Present non-legacy nodes below. Blank service fields include bus-owned
and NO_DRV functions. Resource entries give the assigned bases.
All legacy nodes were also checked for status. No private instance IDs.

### Windows 2000 SP2 bindings

| Device | Hardware | Service | INF | Section | Version and allocated bases |
| --- | --- | --- | --- | --- | --- |
| `ACPI Fixed Feature Button` | `ACPI\FixedButton` | - | `machine.inf` | `NO_DRV` | `5.0.2195.2959` |
| `Standard 101/102-Key or Microsoft Natural PS/2 Keyboard` | `ACPI\PNP0303` | `i8042prt` | `keyboard.inf` | `STANDARD_Inst` | `5.0.2195.2959 IO60 IO64 IRQ1` |
| `Printer Port` | `ACPI\PNP0400` | `Parport` | `msports.inf` | `LptPort` | `5.0.2183.1 IO378` |
| `Communications Port` | `ACPI\PNP0501` | `Serial` | `msports.inf` | `ComPort` | `5.0.2183.1 IO3f8 IRQ4` |
| `Standard floppy disk controller` | `ACPI\PNP0700` | `fdc` | `fdc.inf` | `fdc_install` | `5.0.2183.1 IO3f0 IO3f7 IRQ6 DMA2` |
| `PCI bus` | `ACPI\PNP0A03` | `pci` | `machine.inf` | `PCI_DRV_ROOT` | `5.0.2195.2959 IO0 MEMa0000 IOc000 MEM80000000` |
| `System CMOS/real time clock` | `ACPI\PNP0B00` | - | `machine.inf` | `NO_DRV_X` | `5.0.2195.2959 IO70 IRQ8` |
| `PS/2 Compatible Mouse` | `ACPI\PNP0F13` | `i8042prt` | `msmouse.inf` | `PS2_Inst` | `5.0.2183.1 IRQ12` |
| `Microsoft ACPI-Compliant System` | `ACPI_HAL\PNP0C08` | `ACPI` | `acpi.inf` | `ACPI_Inst` | `5.0.2183.1 IRQ9` |
| `Default Monitor` | `Monitor\Default_Monitor` | - | `monitor.inf` | `Unknown.Install` | - |
| `Floppy disk drive` | `FDC\GENERIC_FLOPPY_DRIVE` | `flpydisk` | `flpydisk.inf` | `floppy_install` | `5.0.2183.1` |
| `Disk drive` | `IDE\Disk________________________________________________` | `disk` | `disk.inf` | `disk_install` | `5.0.2183.1` |
| `ISAPNP Read Data Port` | `ISAPNP\ReadDataPort` | - | `machine.inf` | `NO_DRV` | `5.0.2195.2959 IOa79 IO279 IO274` |
| `PCI standard host CPU bridge` | `PCI\VEN_5255&DEV_0001&SUBSYS_00000000&REV_01` | - | `machine.inf` | `NO_DRV` | `5.0.2195.2959` |
| `Standard Dual Channel PCI IDE Controller` | `PCI\VEN_5255&DEV_0002&SUBSYS_00000000&REV_01` | `pciide` | `mshdc.inf` | `pciide_Inst` | `5.0.2195.2959 IOc020` |
| `PCI standard ISA bridge` | `PCI\VEN_5255&DEV_0003&SUBSYS_00000000&REV_01` | `isapnp` | `machine.inf` | `ISAPNP_DRV` | `5.0.2195.2959` |
| `RunOS Enhanced Display` | `PCI\VEN_5255&DEV_0004&SUBSYS_00000000&REV_00` | `runvid` | `oem4.inf` | `Install` | `5.0.0.0 MEMfd000000 IOc030 IOc000 IRQ11 IO3b0 IO3c0 MEMa0000` |
| `Primary IDE Channel` | `5255-0002` | `atapi` | `mshdc.inf` | `atapi_Inst_primary` | `5.0.2195.2959 IO1f0 IO3f6 IRQ14` |
| `Secondary IDE Channel` | `5255-0002` | `atapi` | `mshdc.inf` | `atapi_Inst_secondary` | `5.0.2195.2959 IO170 IO376` |
| `Advanced Configuration and Power Interface (ACPI) PC` | `acpipic_up` | `\Driver\ACPI_HAL` | `hal.inf` | `ACPIPIC_UP_HAL` | `5.0.2183.1` |
| `Logical Disk Manager` | `ROOT\DMIO` | `dmio` | `machine.inf` | `DMIO_DRV` | `5.0.2195.2959` |
| `Volume Manager` | `ROOT\FTDISK` | `ftdisk` | `machine.inf` | `FTDISK_DRV` | `5.0.2195.2959` |
| `Audio Codecs` | `MS_MMACM` | `audstub` | `wave.inf` | `MS_MMACM` | `5.0.2184.1` |
| `Legacy Audio Drivers` | `MS_MMDRV` | `audstub` | `wave.inf` | `MS_MMDRV` | `5.0.2184.1` |
| `Media Control Devices` | `MS_MMMCI` | `audstub` | `wave.inf` | `MS_MMMCI` | `5.0.2184.1` |
| `Legacy Video Capture Devices` | `MS_MMVCD` | `audstub` | `wave.inf` | `MS_MMVCD` | `5.0.2184.1` |
| `Video Codecs` | `MS_MMVID` | `audstub` | `wave.inf` | `MS_MMVID` | `5.0.2184.1` |
| `WAN Miniport (L2TP)` | `ms_l2tpminiport` | `Rasl2tp` | `netrasa.inf` | `Ndi-Mp-L2tp` | `5.0.2175.1` |
| `WAN Miniport (IP)` | `ms_ndiswanip` | `NdisWan` | `netrasa.inf` | `Ndi-Mp-Ip` | `5.0.2175.1` |
| `WAN Miniport (PPTP)` | `ms_pptpminiport` | `PptpMiniport` | `netrasa.inf` | `Ndi-Mp-Pptp` | `5.0.2175.1` |
| `Direct Parallel` | `ms_ptiminiport` | `Raspti` | `netrasa.inf` | `Ndi-Mp-Pti` | `5.0.2175.1` |
| `Parallel Class Enumerator` | `Root\ParallelClass` | `Parallel` | `machine.inf` | `PARALLEL_DRV` | `5.0.2195.2959` |
| `Plug and Play Software Device Enumerator` | `root\swenum` | `swenum` | `machine.inf` | `SWENUM` | `5.0.2195.2959` |
| `Microcode Update Device` | `root\update` | `update` | `machine.inf` | `UPDATE_DRV` | `5.0.2195.2959` |
| `Generic volume` | `STORAGE\Volume` | - | `volume.inf` | `volume_install` | `5.0.2183.1` |

Loaded device images include ACPI.sys, pci.sys, pciide.sys, atapi.sys, disk.sys, i8042prt.sys, fdc.sys, runvid.sys, flpydisk.sys, parport.sys, serial.sys.

### Windows XP SP3 bindings

| Device | Hardware | Service | INF | Section | Version and allocated bases |
| --- | --- | --- | --- | --- | --- |
| `Processor` | `ACPI\AuthenticAMD_-_x86_Family_26_Model_36` | `Processor` | `cpu.inf` | `Processor_Inst` | `5.1.2600.0` |
| `ACPI Fixed Feature Button` | `ACPI\FixedButton` | - | `machine.inf` | `NO_DRV` | `5.1.2600.5512` |
| `Standard 101/102-Key or Microsoft Natural PS/2 Keyboard` | `ACPI\PNP0303` | `i8042prt` | `keyboard.inf` | `STANDARD_Inst` | `5.1.2600.5512 IO60 IO64 IRQ1` |
| `Printer Port` | `ACPI\PNP0400` | `Parport` | `msports.inf` | `LptPort` | `5.1.2600.0 IO378` |
| `Communications Port` | `ACPI\PNP0501` | `Serial` | `msports.inf` | `ComPort` | `5.1.2600.0 IO3f8 IRQ4` |
| `Standard floppy disk controller` | `ACPI\PNP0700` | `fdc` | `fdc.inf` | `fdc_install` | `5.1.2600.0 IO3f0 IO3f7 IRQ6 DMA2` |
| `PCI bus` | `ACPI\PNP0A03` | `pci` | `machine.inf` | `PCI_DRV_ROOT` | `5.1.2600.5512 IO0 MEMa0000 IOc000 MEM80000000` |
| `System CMOS/real time clock` | `ACPI\PNP0B00` | - | `machine.inf` | `NO_DRV_X` | `5.1.2600.5512 IO70 IRQ8` |
| `PS/2 Compatible Mouse` | `ACPI\PNP0F13` | `i8042prt` | `msmouse.inf` | `PS2_Inst` | `5.1.2600.0 IRQ12` |
| `Microsoft ACPI-Compliant System` | `ACPI_HAL\PNP0C08` | `ACPI` | `acpi.inf` | `ACPI_Inst` | `5.1.2535.0 IRQ9` |
| `Default Monitor` | `Monitor\Default_Monitor` | - | `monitor.inf` | `Unknown.Install` | `5.1.2001.0` |
| `Floppy disk drive` | `FDC\GENERIC_FLOPPY_DRIVE` | `flpydisk` | `flpydisk.inf` | `floppy_install` | `5.1.2600.0` |
| `Disk drive` | `IDE\Disk________________________________________________` | `disk` | `disk.inf` | `disk_install` | `5.1.2535.0` |
| `ISAPNP Read Data Port` | `ISAPNP\ReadDataPort` | - | `machine.inf` | `NO_DRV` | `5.1.2600.5512 IOa79 IO279 IO274` |
| `Printer Port Logical Interface` | `LPTENUM\MicrosoftRawPort958A` | - | `machine.inf` | `NO_DRV` | `5.1.2600.5512` |
| `PCI standard host CPU bridge` | `PCI\VEN_5255&DEV_0001&SUBSYS_00000000&REV_01` | - | `machine.inf` | `NO_DRV` | `5.1.2600.5512` |
| `Standard Dual Channel PCI IDE Controller` | `PCI\VEN_5255&DEV_0002&SUBSYS_00000000&REV_01` | `pciide` | `mshdc.inf` | `pciide_Inst` | `5.1.2600.5512 IOc020` |
| `PCI standard ISA bridge` | `PCI\VEN_5255&DEV_0003&SUBSYS_00000000&REV_01` | `isapnp` | `machine.inf` | `ISAPNP_DRV` | `5.1.2600.5512` |
| `RunOS Enhanced Display` | `PCI\VEN_5255&DEV_0004&SUBSYS_00000000&REV_00` | `runvid` | `oem3.inf` | `Install` | `5.0.0.0 MEMfd000000 IOc030 IOc000 IRQ11 IO3b0 IO3c0 MEMa0000` |
| `Primary IDE Channel` | `5255-0002` | `atapi` | `mshdc.inf` | `atapi_Inst_primary` | `5.1.2600.5512 IO1f0 IO3f6 IRQ14` |
| `Secondary IDE Channel` | `5255-0002` | `atapi` | `mshdc.inf` | `atapi_Inst_secondary` | `5.1.2600.5512 IO170 IO376` |
| `Advanced Configuration and Power Interface (ACPI) PC` | `acpipic_up` | `\Driver\ACPI_HAL` | `hal.inf` | `ACPIPIC_UP_HAL` | `5.1.2600.0` |
| `Logical Disk Manager` | `ROOT\DMIO` | `dmio` | `machine.inf` | `DMIO_DRV` | `5.1.2600.5512` |
| `Volume Manager` | `ROOT\FTDISK` | `ftdisk` | `machine.inf` | `FTDISK_DRV` | `5.1.2600.5512` |
| `Audio Codecs` | `MS_MMACM` | `audstub` | `wave.inf` | `MS_MMACM` | `5.1.2535.0` |
| `Legacy Audio Drivers` | `MS_MMDRV` | `audstub` | `wave.inf` | `MS_MMDRV` | `5.1.2535.0` |
| `Media Control Devices` | `MS_MMMCI` | `audstub` | `wave.inf` | `MS_MMMCI` | `5.1.2535.0` |
| `Legacy Video Capture Devices` | `MS_MMVCD` | `audstub` | `wave.inf` | `MS_MMVCD` | `5.1.2535.0` |
| `Video Codecs` | `MS_MMVID` | `audstub` | `wave.inf` | `MS_MMVID` | `5.1.2535.0` |
| `WAN Miniport (L2TP)` | `ms_l2tpminiport` | `Rasl2tp` | `netrasa.inf` | `Ndi-Mp-L2tp` | `5.1.2535.0` |
| `WAN Miniport (IP)` | `ms_ndiswanip` | `NdisWan` | `netrasa.inf` | `Ndi-Mp-Ip` | `5.1.2535.0` |
| `WAN Miniport (PPPOE)` | `ms_pppoeminiport` | `RasPppoe` | `netrasa.inf` | `Ndi-Mp-Pppoe` | `5.1.2535.0` |
| `WAN Miniport (PPTP)` | `ms_pptpminiport` | `PptpMiniport` | `netrasa.inf` | `Ndi-Mp-Pptp` | `5.1.2535.0` |
| `Packet Scheduler Miniport` | `ms_pschedmp` | `PSched` | `netpsa.inf` | `PSchedMP.ndi` | `5.1.2535.0` |
| `Direct Parallel` | `ms_ptiminiport` | `Raspti` | `netrasa.inf` | `Ndi-Mp-Pti` | `5.1.2535.0` |
| `Terminal Server Device Redirector` | `ROOT\RDPDR` | `rdpdr` | `machine.inf` | `RDPDR` | `5.1.2600.5512` |
| `Terminal Server Keyboard Driver` | `ROOT\RDP_KBD` | `TermDD` | `machine.inf` | `RDP_KBD` | `5.1.2600.5512` |
| `Terminal Server Mouse Driver` | `ROOT\RDP_MOU` | `TermDD` | `machine.inf` | `RDP_MOU` | `5.1.2600.5512` |
| `Plug and Play Software Device Enumerator` | `root\swenum` | `swenum` | `machine.inf` | `SWENUM` | `5.1.2600.5512` |
| `Microcode Update Device` | `root\update` | `update` | `machine.inf` | `UPDATE_DRV` | `5.1.2600.5512` |
| `Microsoft System Management BIOS Driver` | `root\mssmbios` | `mssmbios` | `machine.inf` | `MSSMBIOS_DRV` | `5.1.2600.5512` |
| `Generic volume` | `STORAGE\Volume` | - | `volume.inf` | `volume_install` | `5.1.2600.0` |
| `Generic volume` | `STORAGE\Volume` | - | `volume.inf` | `volume_install` | `5.1.2600.0` |

Loaded device images include ACPI.sys, pci.sys, pciide.sys, atapi.sys, disk.sys, i8042prt.sys, fdc.sys, runvid.sys, flpydisk.sys, parport.sys, serial.sys.

### Cleanup and handoff

Manual isolated slot exception under build/current/runos/t26 for the two
installed profiles, shared sequentially. All children exited. Reviewed
40 files, transferred the spent standalone slot to build/runos-device-probe
for scoped clear_build preflight and removal (5809462 bytes). Both paths
absent. RunOS retains xpdm.png and sp2check.png (260873 bytes total) in
build/runos-device-evidence for owner review until the next hardware
qualification. Five VHDs and original INI retained, no compression.
Spot checks above 275 GiB. No successor admission.

## S5 inbox display

Corrective after 07cbe3de7, admission 58469ed92. Owner requested
installed Overlay removal, not new Setup. Use unchanged S4 preview
043d2cde117ad3441a5e6793c2f8a2d3515567d197f1045959400adce443aaff.
S4 release and quality findings still apply. No code, ABI, tests or
artifact changed. RunOS documentation only plus manual guest checks.

One guest at a time, private INI, default board and memory Overlay.
The first XP probe needed an unavailable CRT. Exited without removal
and rebuilt against NT5 imports. For each display devnode check RunVid
and code zero, move its OEM INF out of discovery (XP oem3, SP2 oem4),
call DIF_REMOVE and restart Windows within that Overlay. Leave RunGuest
installed. No replacement driver selected. XP hardware wizard dismissed,
SP2 hardware detection visible. These are observations during fallback,
not final statuses after a complete wizard search or clean installs.

| Evidence | XP SP3 VL | 2000 SP2 OEM |
| --- | --- | --- |
| Loaded graphics images | vga.sys and framebuf.dll | vga.sys and vga.dll |
| Present nodes with probe floppy | 68 | 56 |
| CM status errors / nodes with problems | 0 / 1 | 0 / 1 |
| Only problem | PCI 5255:0004 code 1 | PCI 5255:0004 code 1 |
| First observed desktop | 640x480x32 | 640x480x4 |
| EnumDisplaySettings entries | 15 | 2 |
| CDS_TEST at 32 bpp, 800x600, 1024x768, 1920x1080 | all accepted | all rejected |
| Actual 1280x649x32 request after host resize | BADMODE, stayed 1024x768x32 | BADMODE, stayed 640x480x4 |

XP actually switched to 1024x768x32 with ChangeDisplaySettings.
Its five enumerated 32-bit sizes also include 640x480 and 1280x1024.
1920x1080 was preflight only. Native high color shows usable VBE
functionality, not compliance with every VBE 3 service. SP2 did not
offer the tested high-color modes. The host resize alone did not
supply a matching guest desktop. RunGuest relies on the RunVid viewport
mailslot sender. Even a separate transport cannot make Windows accept
the rejected mode through the same API.

| Screen at capture | Operations per batch | Fill ms | Scroll ms |
| --- | ---: | ---: | ---: |
| XP 640x480x32 | 200 | 7771 | 7641 |
| XP 1024x768x32 | 200 | 9294 | 10805 |
| XP after rejected resize | 200 | 8723 | 9904 |
| SP2 640x480x4 | 8 | 101 | 1762 |
| SP2 after rejected resize | 8 | 120 | 1883 |

Guest GetTickCount around alternating white/black PatBlt 640x480
and overlapping BitBlt 639x479 from (1,1) to (0,0), GdiFlush at
boundaries. Shorter planar diagnostic, no FPS, matched comparison
or host presentation claim.

Local XP I386 VGA.SY_ expanded for import inspection only. Of 28
VIDEOPRT imports two are absent in installed SP2 VIDEOPRT.SYS,
VideoPortAllocatePool and VideoPortFreePool. All four named kernel
imports compared were present. No drop-in transplant or binary changes.
Keep RunVid for both profiles to meet PnP and adaptive requirements.

Both monitor exits clean. Before/after SHA-256 unchanged for SP2
6721b1aea1367ba0ff8be7b2775b5245a6a278f510e3d749c4b9234412aa4b40
and XP 221123a0ef130ca3c80795ea524b7e2c9301be4311e6641c4e990a0435f76898.
Five disks retained, free space spot checks above 275 GiB. Same manual
slot cleanup as S4, inbox to runos-inbox-probe, clear_build reviewed
and removed 24 files (4910970 bytes), both paths absent. RunOS keeps
xp-inbox.png and sp2-inbox.png with S4 local evidence until the next
hardware qualification. Reviewed queue order, proposal, S4 scope and
fallback evidence. No new device support claim or successor admission.

## S6 RunVBE identity

Corrective after 0808281c8. P1 0d0f2b8b9, P2 140a6ce90. Owner approved
the display, firmware, NT kit, channel and installed sample rename.
PCI 5255:0004, VBE 3.0, coherent mapping and the RunGuest executable
name stay fixed. RunVBE BIOS identifies the extension. The vendor remains
RunOS. Install RunVBE Display Adapter with the matching RunGuest.
The earlier RunVid references above describe the releases actually tested.
No automatic replacement at Setup, other guest OS or 3D claim.

Using the S4 preview floppy interface, tested both installed profiles in
private Overlays with the 5.1 kit, a guest-only UpdateDriverForPlugAndPlayDevices
helper and the existing viewport probe. The first XP copy failed on
read-only Startup attribute 0x21. Stopped the listener, cleared that
attribute and replaced the helper. Two surplus XP Overlay launches from
an empty capture command exited cleanly. Separated capture from launch
and selected the named window after an empty auxiliary window produced
a zero extent. XP initially showed 824x616 with an uncleared hint during
startup. The post-login 786x546 to 824x616 transition passed. SP2 was
checked after installer completion, not during the pending update.
Both original hashes matched S5 after Overlay exit.

Updated each installed VHD once in Direct without backups. Both shut
down through ACPI S5. Final published cold Overlay boots with renamed
verification media showed the new service and name, 57 SP2 and 69 XP
present nodes, no problems, installed driver and helper equal to kit,
hint cleared and desktop 824x616 on the first post-login check.
Counts include the floppy. No claim of deleting OS driver caches.
Hashes unchanged after cold checks:

- SP2 f71302df49f1f4521ebfacf14111105901a81fecd7ab3be68e7ea5a7cff9d8bc
- XP e4105a9d606d4d167a96e6575fc952e4a5c75a953479c6ddfe1c50c2b818d875

Initial selector run-e0aa53c0-593b-47ee-bda9-b433472b5d37 stopped before
build on older T608 proof. Used verified S4 push a470a49bb and intervening
RunOS-only docs for Windows App Large run-78628923-8c12-49df-b4a7-ce6a349779ee.
47.945 s total, build 13.555, tests 22.913, discovery 0.099, publish
0.021. All 30 passed (8 units, 21 integrations and one check).
Review run-e65f7fed-e482-43a6-875d-758116feffe9, push
run-a214d282-ac35-4001-8dda-b306121d2dcb.
Preview 784858 bytes unchanged in size, SHA-256
38ec3c4a6ce10cdbbd97e08cb3da3b5d68e42ed84fe2d915e8591d34d336df26.
Normal runvbe.img SHA-256
f2951baf7f32741dffd1064750ed0cea71b72909b25e29e16b2bddb00e42dad0.

Seven gates supplement S4. No extra guards, cross-layer dependency,
duplicate driver or new branch. Matching names and upgrade instructions
cover both sides. Production +57/-56, tests +18/-18. No hot path change
or new speed claim. One matched test suite plus installed checks.
No shared paths changed. Reviewed scope, packet order and references.
Manual rename slot and obsolete generated kit cleared after exit by
clear_build (28 and 4 files). Retain the normal kit for owner use until
replacement and two local device screenshots with S4 evidence. Five VHDs,
unchanged user INI, free space checks above 280 GiB. T26 closed.
