# Display compatibility and host GPU acceleration

Research snapshot at `e0ac49791`. This record informs [hardware selection](hardware.md)
and the [roadmap](../design/ROADMAP.md). It does not select a PCI ID, admit a task,
change an acceptance criterion or authorize a driver or ROM import.

T25 S1 reviewed this snapshot against the current RunVid INF and the
[display decision ledger](../proposals/m1-native-devices.md#display-decision-ledger).
The original survey is followed by an independent S1 media audit. No new binding,
driver redistribution or host acceleration claim follows from this review.

## Recommendation

Keep VGA for firmware, Setup and recovery. For Windows 2000 and XP, test
S3 Trio64 first against the [existing stock-driver requirements](../proposals/m1-native-devices.md).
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
| Windows 7 RTM / SP1 | WDDM 1.1 generation. Mobility 9600 catalog entries do not establish desktop 4150 coverage. | Check each WIM index and x86/x64 independently. Require composition and real 3D for the Aero tier. |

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
`5255:0004`, a linear BAR and a control BAR for [RunVid](../../../src/app-runos/guest/runvid.inf).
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
