# Display compatibility and host GPU acceleration

> Historical study. The [current display contract](display-firmware.md) supersedes the adapter recommendations below.

Research snapshot at `e0ac49791`. This record informs [hardware selection](hardware.md)
and the [roadmap](../design/ROADMAP.md). It does not select a PCI ID, admit a task,
change an acceptance criterion or authorize a driver or ROM import.

T25 S1 reviewed this snapshot against the current RunVid INF and the
[display decision ledger](../history/M1-T25-native-proposal.md#display-decision-ledger).
The original survey is followed by an independent S1 media audit. No new binding,
driver redistribution or host acceleration claim follows from this review.

## Recommendation

[P6 selection and per-guest modes](trio64v-plus.md) supersede the earlier
probe order. Qualify 765 REV_40 first. Retain 764 as an alternative.

Keep VGA for firmware, Setup and recovery. For Windows 2000 and XP, test
S3 Trio64V+ first against the [existing stock-driver requirements](../history/M1-T26-devices-proposal.md).
Keep RunVid as the known working comparison path. For Vista and Windows 7,
prioritize a paravirtual GPU with a guest WDDM driver and a host Direct3D
backend. The proposed M2 objective is genuine, responsive Windows 7 Aero Glass. Evaluate a custom
driver under separate M2 approval. Prefer automatic installation, and
report any extra driver source even if installation requires no clicks.

A user should change only `[media] fixed_disk0` to boot another prepared
VHD. A given VHD should also cold boot on another qualified host without
changing its guest graphics driver. Those are separate tests. Neither
requires live migration. No proposed 3D path has run in RunOS yet.

## What the installation media prove

Read-only inspection of the [local setup disks](operations/policy/source-policy.md#local-test-disks)
covered the I386 display INF files and cabinet directories. Keep four
results separate for each edition, service pack and architecture: package
present, automatic offline selection, successful device start and measured
acceleration. An installed VHD can already contain a third-party driver.

| Guest | Evidence | Consequence for a fresh offline install |
| --- | --- | --- |
| Windows 2000 Professional SP2 OEM x86 | `DISPLAY.IN_` matches Cirrus `1013:00B8` and S3 `5333:8811`. `DRIVER.CAB` contains the cirrus and s3legacy SYS/DLL pairs. No RV350 match or corresponding ATI package found. | Test stock Cirrus or S3. Radeon 9600 PRO needs another driver source for acceleration. |
| Windows XP SP3 x86 | Same Cirrus and S3 matches and files. `ATIIXPAG.IN_` version 6.14.10.6462 matches `1002:4150` and secondary `1002:4170` without a subsystem restriction. `SP3.CAB` contains ati2mtag.sys, ati2dvag.dll, ati2cqag.dll, ati3d1ag.dll, ati3duag.dll and ativvaxx.dll. | Candidate package only. Confirm the complete selected install section and its dependencies offline. No proof of a successful driver start. |
| Vista SP2 | Radeon 9600 WDDM records include 7.14.10.8333. No target install.wim inspected. | Unknown. Check the exact client edition and architecture. |
| Windows 7 RTM and SP1 | Historical AMD driver leads are 8.56.1.15 and 8.56.1.16 respectively. No target install.wim inspected. | Unknown. Neither a version nor a Microsoft driver name proves that the image matches this board. |

For each missing image record its digest, image index, edition and bitness.
Check the decorated INF models and subsystem restrictions, catalog, services,
kernel and user-mode files including WOW64 where applicable. Then verify
offline Setup selection, installed driver logs, first desktop, restart and
composition on an Aero-capable edition. Separate inbox, Windows Update,
vendor, staged custom and generic VGA results. Follow the disk policy before
allocating any media. Keep keys, images, driver binaries and ROMs out of Git.

Windows 3.x needs a real 256-color mode. The [GD5446 manual](https://vgamuseum.info/images/doc/cirrus/cl-gd5446technical.pdf)
lists historical driver coverage, which does not prove inclusion on Windows
3.x, 95, 98, ME or NT 3.x/4.0 media. Verify each independently. The
[Bochs VBE interface](https://www.qemu.org/docs/master/specs/standard-vga.html)
can expose linear modes. VBE alone provides no accelerated Aero compositor.
Mode selection, EDID preferences, guest resize on window changes and host
pixel scaling are four different capabilities.

Driver evidence and limits: [Microsoft matching rules](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/step-2--a-driver-for-the-device-is-selected),
[Windows 7 inbox naming](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/appending-information-to-the-friendly-string-names-for-windows-7-displ),
[9600 driver inventory](https://treexy.com/products/driver-fusion/database/display-adapters/ati-technologies/radeon-9600-series/)
and [historical Windows 7 version discussion](https://bugzilla.mozilla.org/show_bug.cgi?id=1272822).

## S1 media audit

T25 S1 expands the P1 survey at owner request. Evidence is per examined
edition, language and service level. A Windows-supplied driver may need
a manual choice. Track package, automatic offline binding, successful
start, visible mode and measured accelerated operation separately.
Setup VGA, Windows Update, a staged package and an installed vendor driver
are four different outcomes. The new rows establish **no new runtime pass**.

| Guest | Evidence | First useful path and limit |
| --- | --- | --- |
| DOS and Windows 1.x / 2.x | Outside NT qualification. No PCI driver claim. | Preserve firmware VGA and existing text paths. Check specific historical driver and video modes before promising more. |
| Windows 3.0 | English SETUP.INF offers VGA, Video Seven and 8514/A. | VGA first. The other two require their own compatible hardware. |
| Windows 3.1 / 3.2 | English 3.1 and localized 3.2 Super VGA entries specify 800x600 at 16 colors. | Verify firmware mode and banking. A 256-color desktop remains unproved. Neither a VBE mode nor this entry proves a 256-color Windows driver. |
| Windows 95 | Local MSDISP.INF maps 5333:8811 to S3 and 1013:00A8 to Cirrus. 00B8 observed under 102C, not 1013. | Prefer Trio64. Do not infer GD5446 from a device number without its vendor. |
| Windows 98 | DXCIRRUS.INF maps 1013:00B8 and DXS3.INF lists 5333:8811 including board variants. | Check generic vs board matches, revision, selected DRV and VxD. |
| Windows Me | MSCIRRUS.INF maps 1013:00B8. MSS3.INF has generic 8811 and revision-specific entries including REV_40. | Verify the exact selected S3 engine. |
| NT 3.1 x86 | [Setup notes](https://jeffpar.github.io/kbarchive/kb/103/Q103285/) describe S3 and ET4000. | VGA fallback. No proof of Trio64 detection or a PCI match. |
| NT 3.5 x86 | [Driver library](https://jeffpar.github.io/kbarchive/kb/100/Q100209/) lists Cirrus 54xx separately. | External availability does not prove CD inclusion. Check the actual Setup list. |
| NT 3.51 x86 | [KB146819](https://jeffpar.github.io/kbarchive/kb/146/Q146819/) documents a Trio64V+ problem and an SP5 update. | Separate RTM and SP5. Test 764 separately from 765. |
| NT 4.0 x86 | [NT 4 readme](https://jeffpar.github.io/kbarchive/kb/142/Q142642/) lists Trio64V+ and V2 for DirectDraw acceleration. | Do not transfer that claim to plain Trio64 or assume successful probing. |
| 2000 SP2 OEM and XP SP3 x86 | Independently read both DISPLAY.IN_ files. 1013:00A8 and 00B8 select cirrus, 5333:8811 selects s3legacy. Each DRIVER.CAB directory has both SYS/DLL pairs. | First qualify a common S3 personality. Verify mode, palette, hardware cursor and actual drawing separately. |
| XP SP3 x86 additional | ATIIXPAG.IN_ maps 1002:4150 to RV350. SP3.CAB lists the miniport and graphics files. | Investigate only if stock XP 3D justifies the command processor cost. |
| Vista RTM / SP2 | [WDDM 1.0](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/windows-vista-display-driver-model-design-guide) generation. [Radeon catalog](https://catalog.update.microsoft.com/Search.aspx?q=radeon+9600) has Vista packages. | No examined install image. Test inbox first, then enhanced WDDM. |
| Windows 7 RTM / SP1 | WDDM 1.1 generation. Mobility 9600 catalog entries do not establish desktop 4150 coverage. | Check each selected 32-bit x86 WIM index independently. Require composition and real 3D for the Aero tier. |

Only historical documentation was available for NT 3.x/4.0 and no
target Vista/7 WIM was present in the examined media. Inspect decorated
INF entries and catalogs offline, then require Setup logs, selected service,
mode, drawing and repeat boot before changing any status. No source, driver
or firmware imported. External references are informational only.

### Reproduction and evidence

SHA-256 prefixes below identify inputs or decoded metadata, not whole editions.
Read local Setup listings, CAB directories and selected INF records only.
For 95/98, expand could not start from the second volume. Decoded the
self-contained folder from PRECOPY2 with system tar in memory, preserving
its compressed blocks and the file offset. Checked 40857 bytes for 95
and 14102 / 21310 for 98. Me used expand on PRECOPY1. The two temporary
INF files were removed. Read both setup VHD FAT16 partitions without
mounting. Use the I386 directory and decode compressed INF in memory.

| Input | SHA-256 prefix in row order |
| --- | --- |
| 3.0 / 3.1 / 3.2 SETUP.INF | 22e800d40da74925 / 6ec98d9a1ea4d679 / 805b7adcba3ce80a |
| 95 MSDISP / 98 DXCIRRUS and DXS3 | d5a5b0cdf25a250e / 08c6e73f4b59d5dd / 39439887be4e4e14 |
| Me MSCIRRUS and MSS3 | 251e56b9ea74fd87 / 4163c296ceeb6dbe |
| 2000 and XP DISPLAY.IN_ / XP ATIIXPAG.IN_ compressed | 003e5495e70cdcf6 / 37481d353a4278ff / a34d6cd2e854d64b |

## S1 feasibility by operating system

P5 research decision. Preserve **one stable display identity and one
connected output** for normal installation. Keep the multiple-controller
design as a bounded feasibility test only. Do not switch IDs, select by
guest, inspect storage, or depend on a helper in the guest. The operating
systems below are evidence categories for test planning only.

Read "inbox" as available on the original distribution. Distinguish
automatic matching, a manual choice from that distribution, and additional
software. No new installation or binding run was performed. See the
[media audit](#s1-media-audit) for exact local package observations.
For NT 3.x, NT 4, Vista and 7, the target media remain unverified.
The scope is x86 through Windows 7. No x64 inference.

| System | How Setup can obtain a driver | Primary and secondary behavior | Feasibility for a single visible output |
| --- | --- | --- | --- |
| DOS | BIOS VGA and application mode calls. | Firmware output, no Windows selection. | Preserve VGA. No dual-card dependency. |
| Windows 1.x / 2.x | Period Setup driver lists need edition checks. | No evidence for PCI selection. | Check supported legacy mode per release. Unknown. |
| Windows 3.0 | Setup list includes VGA and 8514/A. | One configured desktop driver. | VGA target. No basis for automatic PCI takeover. |
| Windows 3.1 | [Setup](https://jeffpar.github.io/kbarchive/kb/083/Q83502/) and SETUP.INF. | Super VGA selection still requires compatible hardware. | Verify 800x600 at 16 colors. No automatic 256-color claim. |
| Windows 3.2 | Local SETUP.INF lists the same 16-color option. | No independent second-adapter evidence. | Same test as 3.1, separate result required. |
| Windows 95 | [Setup detection](https://techshelps.github.io/MSDN/DNWIN95/HTML/S70E0.HTM) and MSDISP.INF. | Target the boot adapter. No supported automatic cross-card promotion identified. | Verify generic 8811 binding on 765. The examined 95 INF lacks the 1013:00B8 match. |
| Windows 98 | [Display.txt and errata](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/188/481.HTM) describe controller detection. | BIOS chooses primary. Both cards need suitable multi-monitor support. | Test 765 revisions listed in KB188481 with S3MM and GD5446 with CIRRUSMM. A plain 764 single-card match grants no such proof. |
| Windows 98 SE | [KB182930](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/182/930.HTM) covers multiple displays. | A secondary monitor can be disabled separately. | Verify the actual SE package and BIOS primary. No promotion guarantee. |
| Windows Me | MSCIRRUS and MSS3 model sections include generic and revision-specific matches. | Same KB covers secondary activation. Do not infer identical 98 revision handling. | Single S3 first. Two-card use conditional on both drivers. |
| NT 3.1 | [Setup notes](https://jeffpar.github.io/kbarchive/kb/103/Q103285/) require Custom Setup or later configuration for non-VGA. | No modern INF ranking assumption. | VGA first. Check earlier S3 or ET4000 separately. |
| NT 3.5 | [Setup probing](https://jeffpar.github.io/kbarchive/kb/124/Q124035/) can misidentify a DAC. | Probe the boot card, not a presumed modern PnP topology. | VGA recovery. No supported dual promotion found. |
| NT 3.51 | [KB146819](https://jeffpar.github.io/kbarchive/kb/146/Q146819/) distinguishes the original S3 driver and SP5. | A 765 can fail even in a single-card setup. | Test 764 and SP5 765 separately. Reject dependence on secondary rescue. |
| NT 4.0 | [Setup](https://jeffpar.github.io/kbarchive/kb/126/Q126690/) uses initial VGA support. Check actual vendor driver choice. | Vendor spanning cannot establish generic heterogeneous promotion. | Explore 765 for [DirectDraw](https://jeffpar.github.io/kbarchive/kb/142/Q142642/). |
| 2000 SP2 | PCI enumeration and DISPLAY.INF model selection per device. | [KB238886](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/238/886.HTM) warns Setup can use either adapter. Generic VGA cannot establish multiple monitors. | Require a working primary alone. Never depend on an invisible second head. |
| XP SP3 | [Independent enumeration](https://ftp.zx.net.nz/pub/Patches/ftp.microsoft.com/MISC/KB/en-us/296/538.HTM) with two stock families plus an RV350 package lead. | [POST and desktop primary](https://flylib.com/books/en/2.922.1.74/1/) can differ. Secondary needs non-VGA operation and driver support. [User selection](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/307/873.HTM) is possible. | Best M1 dual probe, optional only. S3 plus RV350 does not imply accelerated primary or a connected secondary. |
| Vista RTM / SP2 | [Driver ranking](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/how-setup-ranks-drivers) applies per device. | [Vista WDDM](https://arstechnica.com/information-technology/2009/10/windows-7-the-review/) requires a shared driver for a multi-adapter desktop. | Reject a legacy XPDM primary plus unrelated WDDM secondary as a composition strategy. Qualify one WDDM path. |
| 7 RTM / SP1 | Same per-device distinction. Inspect each actual distribution. | Heterogeneous WDDM configurations are possible. [CCD](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/querydisplayconfig-summary-and-scenarios) distinguishes possible, active and persisted paths. | Best M2 dual probe with suitable WDDM drivers. Do not infer XPDM plus WDDM coexistence, Aero or automatic promotion. |

References describe specific releases or driver models. The absence of a
documented rule is not a claim that no particular pairing can ever work.
Neither driver ranking nor display enumeration documents a universal
performance ordering. The exact tie-break among two fresh-install heads
is unverified where not specified. Keep it out of correctness decisions.

### Identity and output are separate

1. Firmware must be able to show Setup before any guest display driver.
   Route legacy VGA decode and ROM initialization to A alone.
2. [PCI IDs](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/identifiers-for-pci-devices)
   describe a function. Subsystem and revision refine it. Compatible class
   IDs broaden matches but cannot list unrelated vendor and device pairs.
   Each additional controller needs genuine resources and behavior.
3. A matching INF names a driver for that controller. Installation, start
   and enabling a connected display remain separate. An unknown secondary
   can still prompt or fail even with no cable.
4. EDID describes a monitor. It cannot select an INF for another adapter,
   nominate the login screen or make an application choose a rendering GPU.
   A host window showing B cannot move the guest primary, cursor or dialogs.
   Connecting one sink to both controllers can still expose two targets.
5. Two installations can issue the same modesets for A and B yet choose
   different primary desktops. A host observing register writes alone
   cannot distinguish them reliably. Never switch on last write, most
   dirty pixels, timing, EDID tricks or guessed Setup progress.

### Optional dual-controller experiment

No code admission here. Keep A as the sole boot VGA and attached monitor.
The [PCI decoder](../../../src/app-runos/board/pci.c) accepts function
zero only. If an experiment is admitted, use separate slots, independent
BARs, VRAM, interrupts and reset state. Slot 3 currently holds RunVid,
class 0380. Replacing that device requires a migration plan. B must work
without legacy VGA access. Do not advertise a different class unless the
implementation and unmodified driver support it. Share only the rendering
backend. Never alias the two register files or display memories.

| Driver outcome | What the experiment must establish |
| --- | --- |
| Neither starts | A remains visible in firmware, Setup and recovery. Record warnings and degraded mode. |
| A only | Full usable desktop on A. Record any prompt or unresolved B. No claim of enhanced rendering. |
| B only | Confirm the sole monitor actually receives Setup, login and primary desktop without user action. A disconnected B cannot be assumed to rescue A. |
| Both start | Record both adapter states, attached targets, desktop origin, active primary, actual rendering device and output. A hidden extended desktop fails. |
| Reset, driver loss or shutdown | Check the recovery display without relying on an interrupt or modeset from the failing controller. |

Only test outcomes arising naturally from unmodified media and real
hardware support. Record unavailable combinations as unproved. No forcing
failure or patching INF. Observe POST, text and graphical Setup, reboots,
first login, mode change, restart and power off. Correlate PCI reads,
BAR enables, DDC, completed modesets and scanout with the guest's Setup
logs, service status and primary indicator where available. Use guest
observations for qualification only. No guest identity input to the product.

A hardware mux is eligible only with an explicit transfer understood by
both sides and a proven recovery path. Generic inbox drivers provide no
common transfer protocol established by this review. Keep one primary
and expose optional acceleration through a real compatible interface.
Compare performance only after visible correctness, zero extra driver
steps and unambiguous primary ownership. Track first usable desktop,
guest render and present rates, CPU and GPU time, stalls and input p95.
No product speed or universal inbox claim follows from this design.

## Hardware and driver tradeoffs

- **RV350.** XP's ati2mtag.sys imports VideoPortGetRomImage,
  VideoPortScanRom, VideoPortQueryServices and PCI access functions.
  These imports show possible probes. They do not establish a mandatory
  ROM, AGP bridge or secondary function. Trace actual startup, memory
  apertures, GART, interrupts and command submission before selecting a
  bridge. [Linux R300 initialization](https://codebrowser.dev/linux/linux/drivers/gpu/drm/radeon/r300.c.html#1503)
  illustrates alternative memory paths, not Windows behavior. The
  [AMD R3xx register reference](https://www.x.org/docs/AMD/old/R3xx_3D_Registers.pdf)
  covers only part of the device. Translating PM4, shaders, tiling and
  synchronization would add substantial work before Aero. Keep this as a
  candidate only if verified inbox coverage justifies it.
- **WHP and Hyper-V.** [WHP vPCI](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvallocatevpciresource)
  assigns available resources. It does not give Windows 7 a driver for a
  modern shared GPU. Whole-device assignment sacrifices normal host sharing.
  [GPU partitioning](https://learn.microsoft.com/en-us/windows-server/virtualization/hyper-v/gpu-partitioning)
  does not list Win7, and [Microsoft GPU-PV](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/gpu-paravirtualization)
  depends on newer graphics kernel interfaces. Use host graphics APIs from
  runos.exe for the proposed path.
- **VMware SVGA3D.** Study command and resource semantics. The
  [VMware Tools terms](https://www.vmware.com/docs/vmware-product-guide-november-2023#page=17)
  restrict use on other hypervisors. A [Catalog listing](https://www.catalog.update.microsoft.com/Search.aspx?q=vmware+SVGA+3D+driver)
  establishes neither inbox availability nor rights to use or ship the
  package. Do not depend on proprietary binaries without applicable rights.
- **VBoxSVGA.** [Oracle documents Aero with Guest Additions](https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/guestadditions.html).
  Compare the [2021 WDDM source](https://github.com/VirtualBox/virtualbox/blob/6a5e3c2f1c113b403d9c4c9d2d03f943ca995c10/src/VBox/Additions/WINNT/Graphics/Video/mp/wddm/VBoxMPWddm.cpp#L5086-L5169)
  with the [later VGPU10 check](https://github.com/VirtualBox/virtualbox/blob/9bdaee97765206d907d6cc9268161ea33eeee003/src/VBox/Additions/win/Graphics/Video/mp/wddm/VBoxMPWddm.cpp#L5555-L5588).
  The latter disables 3D without the DX capability. A 2021 snapshot is
  not a verified release binary. Pin the exact driver build and matching
  user-mode libraries. Check BAR order, VGA capability queries, HGSMI,
  VBVA, FIFO, fences and which VBoxGuest/VMMDev services are actually
  required. Compare retaining the guest command protocol against writing
  a smaller driver. Review per-file GPL versions, dependencies, distribution
  obligations and signing separately under the [source policy](operations/policy/source-policy.md).

## One adapter across guest generations

The current [display device](../../../src/app-runos/board/display.c) uses
`5255:0004`, a linear BAR and a control BAR for [RunVid](../history/M1-T21-display.md#s1-evidence).
The [PCI bus](../../../src/app-runos/board/pci_interface.h) has one function
per slot. [Firmware](../../../src/app-runos/firmware/firmware.c) loads an ISA
VGA ROM. Replacing an ID does not implement another card.

Evaluate one stable legacy-compatible function with a distinct subsystem
identity and discoverable 3D extensions. Require the stock legacy driver
to tolerate the resource layout and the enhanced driver to match only
the intended virtual hardware. Prove exclusive scanout ownership through
VGA, linear mode, accelerated mode, reset and shutdown. Never select an
identity by inspecting VHD contents, filename or guest version.

Cirrus, VBoxSVGA and VMware SVGA II normally match different IDs
(`1013:00B8`, `80EE:BEEF`, `15AD:0405`). One PCI function cannot expose
all three identities simultaneously. [VBox separates ID and BAR choices](https://github.com/VirtualBox/virtualbox/blob/9bdaee97765206d907d6cc9268161ea33eeee003/src/VBox/Devices/Graphics/DevVGA.cpp#L6919-L7036),
but its unmodified INF will not bind to Cirrus. A changed INF requires
[a new signed package](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/catalog-files).
A second function risks duplicate display enumeration and uncertain
primary ownership. Test that alternative only if the single-function
design fails. Do not retire RunVid until existing disks have a proven
transition and recovery path.

## S1 virtual GPU selection

Original P3 order, superseded by [P6](trio64v-plus.md). Use one Board, one
active display function and one scanout owner. Keep firmware and Setup VGA.
Select two ways to feed the same display, depending on the installed driver.
The [media audit](#s1-media-audit) changes the first stock probe from Cirrus
to **S3 Trio64 (86C764)**. It has a common family match across all five
examined PCI-era packages. No throughput win has been measured.

1. **Stock path.** Start with the [764 reference](https://www.bitsavers.org/components/s3/DB014-B_Trio32_Trio64_Graphics_Accelerators_Mar1995.pdf)
   and a documented 4 MiB organization. Prove chip ID and revision,
   VGA decode, CRTC unlock, clock and DAC, BIOS mode assumptions, PCI
   aperture alignment, bank selection, stride, palette, hardware cursor,
   engine busy and FIFO status. Trace guest fills, source and destination
   pitches, overlap direction, raster operations, masks and CPU data
   transfers. Compare against reference pixels including clipping and
   read-after-write. Keep MMIO and bank effects off direct pixel pages.
   Give the device one authoritative VRAM view for VGA and the linear
   aperture. Do not map two independent copies or claim a vendor BIOS.
   Prove the present ISA ROM can initialize the required modes. If it
   cannot, stop and review firmware provenance before changing it.
2. **Enhanced path.** Choose a versioned paravirtual command interface
   with the D3D11/DXGI host backend below. Reuse the existing RunVid linear
   path as the compatibility baseline. For 2000/XP evaluate an XPDM
   drawing driver and miniport only after measuring stock limitations.
   The existing framebuf driver by itself supplies no virtual 3D protocol.
   Vista/7 need WDDM submission, memory management, scheduling and recovery
   for the accelerated tier. Establish D3D9Ex, resource sharing and fences
   before Aero. No runtime replacement, DLL interception or guest API patch.
3. **Alternatives.** Evaluate [765](https://www.s3graphics.com/drivers/Legacy/8811Trio64VPlus_765drv/765drv.html)
   separately for NT4 DirectDraw. Never mix its revision with a 764 engine.
   Probe [GD5446](https://bitsavers.org/components/cirrusLogic/_dataSheets/385446-002_CL-GD5446_Technical_Reference_199611.pdf)
   when S3 cannot bind, initialize or sustain required modes. GD5434
   and GD5446 have different PCI IDs. Defer RV350 until exact inbox
   coverage and command costs justify another complete device.
   [Virtio GPU](https://www.qemu.org/docs/master/system/devices/virtio/virtio-gpu.html)
   separates 2D and accelerated backends, but supplies no evidence of
   stock 3D on these guests. [VirtualBox](https://docs.oracle.com/en/virtualization/virtualbox/7.1/user/guestadditions.html)
   illustrates the guest driver requirement. No VBox or VMware binary
   dependency. Use the protocols as comparison points only.

### Display independence

The Board defines the display hardware independently of storage.
No disk presence, IDE attachment, VHD name, identifier, metadata, content,
installation record, sidecar or guest detection participates in selection.
No disk registry or profile migration. The same machine exposes the same
display function even without storage. PCI identity, revision, resources,
VRAM, ROM and supported operations are invariant. Firmware can assign BAR
addresses and drivers program modes through normal hardware interfaces.

Adapt by protocol. Firmware and Setup use VGA. A compatible inbox driver
uses the implemented legacy registers. An enhanced driver may discover
and negotiate an extension on the same device. Switching modes or
resetting the device never changes its identity. A missing driver leaves
the supported basic path available. S3 and Cirrus are competing board
designs to qualify, never identities selected at boot by guest software.
Do not claim simultaneous compatibility with conflicting PCI IDs.

The existing [session](../../../src/app-runos/machine/session.c) still
gates the PCI display and bus on has_ide. Legacy VGA is unconditional.
Before qualifying the adapter, register display and PCI independently
of IDE. Make [PCI](../../../src/app-runos/board/pci.c) publish slot 1
only for a real controller. Preserve [power](../../../src/app-runos/board/power.c)
decode through firmware handoff and reset. Test enumeration with no
disk, DOS and both installed Windows guests. Compare display capabilities
and BAR sizing before programming, check VGA recovery and mode reset,
verify absent IDE stays absent and exercise power and interrupt routing.
This is an open implementation requirement, not a runtime result.

### Where GPU work pays

[Display](../../../src/app-runos/board/display.c) exposes class 0380,
slot 3, 4 MiB RAM BAR0 and a 4 KiB control BAR1. The current linear
mode is 800x600 XRGB. 1024x768x4 takes 3 MiB before pitch padding,
cursor and offscreen buffers. 1920x1080x4 takes 8294400 bytes for one
surface. Enlarging a historical chip beyond its addressing contract
is not a solution. Budget enhanced surfaces independently.

For stock drawing, direct guest reads and CPU stores must see completed
blits in order. Begin with synchronous CPU operations on coherent VRAM
for read-heavy or small transfers. GPU submission per register or full
readback per blit can cost more. Without tracked ownership and CPU access
synchronization keep GPU writes off directly mapped guest pixels. Upload
only changed regions if measured beneficial. This accelerates presentation,
not guest Direct3D.

For enhanced drawing, negotiate formats and queue bounds, submit immutable
command snapshots with generation-scoped resource IDs and monotonic fences.
Validate once at consumption, batch notifications, retain textures on GPU
and synchronize explicit CPU locks. Complete only after GPU work is visible.
On device removal fail pending work, invalidate handles and recover under
the selected driver contract. No silent software acceleration claims.

The frozen [frame interface](../../../src/lib/kvm-window/frame_interface.h)
publishes CPU pixels. The [Windows surface](../../../src/lib/kvm-window/win32/component.c)
uses a DIB. Direct GPU presentation needs an independent SoftPC proposal
for a texture lease with acquire, synchronization, resize, drop and release
semantics. Keep existing exchange ownership, capture, input and window
lifetime. No second window, freeze bypass or upstream edit in T25.
A CPU readback prototype can test correctness only.

Predeclare matched 800x600 and the highest common mode, pixel checks for
text, scroll, overlapping blits, repaints, mouse and mode transitions.
Record guest throughput, CPU, GPU time, queue depth, upload and readback,
p95 input latency and distinct visible frames. Require zero redundant
static submissions and challenge 60 distinct frames/s on dynamic content.
Retain T24 boot, power and input observations. No performance result follows
from the selection itself.

## Host GPU path and portability contract

RunGPU is a working name. Start with a Windows host using D3D11 and DXGI.
Expose a versioned device protocol, fixed minimum graphics capabilities,
guest-visible memory limits, formats and feature negotiation. Keep the
guest's Direct3D runtime. The WDDM user and kernel drivers submit bounded
batches through shared guest RAM. Map ordinary queue storage directly
where coherent. Keep side-effecting notifications trapped. Validate
descriptors, resource ranges and lifetimes at the host boundary before
asynchronous execution. Never expose host pointers, graphics handles or
vendor shader binaries as durable guest state.

The renderer owns host resources and translates batches. Machine owns
guest-visible completion order, interrupts and time. Bound outstanding
work, preserve fences and revoke access before freeing mappings. Drain
or cancel in-flight work on reset, mode change and shutdown. Ignore stale
completions from an old generation. Keep the existing process and shared
window/input lifecycle. A dedicated renderer thread needs measured benefit.

Keep textures on the GPU through presentation. The current
[CPU scanout](../../../src/app-runos/machine/scanout.c) compares pixels
and copies changed frames. Preserve that path for legacy modes. Audit
texture presentation and synchronization at the existing exchange before
proposing an upstream SoftPC change. Do not bypass or edit the frozen trees.
Count readback for explicit captures separately from steady-state display.

On cold boot rebuild host allocations and invalidate incompatible caches.
Qualify the same prepared VHD on at least two different GPU vendors with
the same virtual ID, resources, driver and minimum capabilities. Check
that no driver reinstall or hardware setting is required. Record unsupported
hosts explicitly. A basic display recovery path cannot count as accelerated
success. Vulkan, Metal and other host operating systems would require their
own backends and platform qualification.

## Evidence needed before selection

1. Confirm image and package provenance, signing and minimum guest services.
   Demonstrate driver start without a full integration suite or document
   exactly which extra services the selected build requires.
2. Prove accelerated Direct3D device creation, drawing, fencing and visible
   presentation. On Windows 7 confirm DWM composition, transparency,
   thumbnails and Flip 3D. Check for software rendering and hidden fallback.
3. Challenge 1920×1080 at 60 distinct presented frames/s during sustained
   motion. Report frame-time p95/p99, input-to-visible latency, idle CPU,
   VM exits per batch, upload and readback bytes and stalls. Require zero
   routine full-frame GPU readback as a design goal. Record actual workload,
   host GPU and driver. These are proposed measurements, not achieved results.
4. Verify manual mode changes, resize notifications, cursor, pause, reset,
   guest shutdown and repeated VGA handoff. Repeat cold boots across hosts
   separately from changing guest disks on one host. Preserve existing
   [performance evidence](../design/PERFORMANCE.md) and installation gates.
