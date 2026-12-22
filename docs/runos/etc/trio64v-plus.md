# Trio64V+ compatibility and acceleration decision

> Historical study. The [current display contract](display-firmware.md) supersedes the adapter recommendations below.

T25 S1 P6. Extends the [P5 operating system study](gpu-virtualization.md#s1-feasibility-by-operating-system).
Choose **one 86C765 revision 40h, 4 MiB, fixed VGA function** as the first
qualification candidate. It supersedes the provisional 764 probe order.
Keep 764 as an alternative if 95, 2000 or XP cannot qualify the 765.
No production ID change until both installed M1 systems and recovery pass.
No guessing the OS or inspecting storage. Preserve [display independence](gpu-virtualization.md#display-independence).
The benefit over 764 is stronger 98/Me revision matching, documented NT4
DirectDraw coverage and a defined video engine. Risks include NT 3.51
before SP5, firmware-specific probes and higher emulation cost. No evidence
makes 765 a universal accelerated solution, particularly for Vista and 7.

## Mode evidence

The [S3 product brief](https://vgamuseum.info/images/doc/s3/s3_trio64vplus.pdf)
gives three 75 Hz design points. Test **H** = 1280x1024 indexed 8,
**D** = 1024x768 RGB16 and **T** = 800x600 true color. These are chip
reference modes, neither maxima nor driver results. A 24-bit DAC provides
RGB precision. Packed BGR24 and XRGB8888 have different storage costs.
At 800x600 verify XRGB8888 separately to preserve the existing RunVid
desktop. Record timing, pitch, masks, DAC and palette, not just the panel label.
No new system boot, binding or acceleration measurement in this study.

| Guest x86 | Distribution evidence and default | Inbox target and acceleration boundary |
| --- | --- | --- |
| DOS | VGA BIOS and program-specific output. | Text, 640x480x4 and 320x200x8 VGA probes. VBE needs a separately verified firmware mode list. |
| Windows 1.x and 2.x | No edition-specific 765 evidence. | Test period EGA/VGA drivers where supplied. Do not promise VGA for every release. |
| Windows 3.0 | VGA in the local Setup list. | 640x480x4 compatibility target. An 8514/A entry alone does not qualify S3 acceleration. |
| Windows 3.1 and 3.2 | Each local Super VGA entry declares 800x600x4. | Test 640x480x4 then that optional 16-color mode. No native 765 or 256-color proof. |
| Windows 95 | S3.AddReg requests 640x480x8. Generic 8811 model, no specific 765 proof. | H, D, T in family mode list. Verify detection, GDI operations and cursor. |
| Windows 98 | S3MM_AddReg requests 640x480x8 on the examined package. | H, D, T plus 1024x768x32 probe. Check 2D, DirectDraw and Streams separately. |
| Windows 98 SE | No separate SE determination. | Repeat 98 checks only after confirming its own revision table. |
| Windows Me | Same seven revision matches and same S3MM default in the examined INF. | H, D, T plus 1024x768x32 probe. No Direct3D inference. |
| NT 3.1 | Standard VGA path first. | Try 640x480x4. Early S3 support is not a 765 match. |
| NT 3.5 | No verified 765 distribution. | Same VGA recovery test. Unknown enhanced ceiling. |
| NT 3.51 before SP5 | [KB146819](https://jeffpar.github.io/kbarchive/kb/146/Q146819/) documents a V+ failure. | Plan for VGA 640x480x4. Do not require an upgrade for basic boot. |
| NT 3.51 SP5 | Updated S3 driver, separate from RTM. | Try D and T. Resolution and 2D hooks unverified. |
| NT 4.0 | [NT4 readme](https://jeffpar.github.io/kbarchive/kb/142/Q142642/) lists Trio64V+ for accelerated DirectDraw. | H, D, T probes. Verify exact build, surface type, blit and fallback. |
| 2000 SP2 OEM | s3legacy match. The examined software settings specify the driver, not a fixed mode table. | D and T first, then H and 1024x768x32. Prove actual GDI blits and DirectDraw independently. |
| XP SP3 | [Existing media audit](gpu-virtualization.md#s1-media-audit) found s3legacy for 8811. | Same probes, separate mode and acceleration records. No inheritance from 2000 or from the ATI package. |
| Vista RTM / SP2 | No verified 765 inbox package or WDDM path. | Check generic VGA on each image. No assured resolution or Aero from 765. |
| Windows 7 RTM / SP1 | No verified 765 inbox package or WDDM path. | Check generic output, 800x600 or 1024x768 only if offered. Enhanced WDDM needed for the proposed Aero path. |

## Reproducible constraints

Inspected original local metadata only. 95 MSDISP S3.AddReg names s3.drv
and s3.vxd. 98 DXS3 and Me MSS3 select S3MM_AddReg for REV_40, 42, 43,
44, 52, 53 and 54. Both name s3mm.drv and s3.vxd. See the
[98 compatibility correction](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/188/481.HTM).
INF defaults can change during Setup. An entry allows consideration,
not a mode guarantee. Relevant candidate lists by bits per pixel follow.

| Package | 8 | 16 | 24 | 32 |
| --- | --- | --- | --- | --- |
| 95 generic S3 | up to 1600x1200 | up to 1280x1024 | up to 1280x1024 | up to 1280x1024 |
| 98 and Me S3MM | through 1600x1200 | through 1600x1200 | through 1600x1200 | includes 1024x768, 1152x864 and 1600x1200, no 1280x1024 entry seen |

Calculate aligned pitch times height, then reserve cursor, engine,
offscreen and video memory. These are minimum front-buffer sizes.

| Mode | Bytes | Disposition |
| --- | ---: | --- |
| 800x600x32 | 1920000 | Existing target. Verify actual 32-bit storage. |
| 1024x768x16 | 1572864 | Vendor reference. |
| 1024x768x32 | 3145728 | Fits one surface, not two. Check clocks. |
| 1280x1024x8 | 1310720 | Vendor reference. |
| 1280x1024x24 | 3932160 | Raw fit only. No packed-mode promise. |
| 1280x1024x32 | 5242880 | Impossible on 4 MiB. |
| 1600x1200x32 | 7680000 | Impossible despite the S3MM entry. |

The 135 MHz pixel output limit rules out ordinary 1600x1200 at the
[standard 162 MHz 60 Hz timing](https://kernel.googlesource.com/pub/scm/linux/kernel/git/pinchartl/linux/%2B/refs/heads/drm/du/next/drivers/gpu/drm/drm_edid.c). Never infer refresh from capacity.
The [765 manual](https://www.bitsavers.org/components/s3/DB018-A_Trio64V%2B_Integrated_Graphics_Video_Accelerator_Jul95.pdf)
sections 8.2.4 and 8.2.5 distinguish packed 640x480x24 mode 12
(no internal cursor or acceleration) from mode 13. Confirm mode-specific
Streams restrictions. A video scaler is not a programmable 3D engine.

## Stock hardware contract

Read [DB018-A](https://www.bitsavers.org/components/s3/DB018-A_Trio64V%2B_Integrated_Graphics_Video_Accelerator_Jul95.pdf)
for chip identification, RAMDAC, new MMIO and PCI index 10h. Use one
5333:8811 function, class 0300, REV_40. CR2D/2E must identify the same
chip and CR2F the same stepping. Test CRTC unlock and strap readback,
clock programming, DDC, VGA decode, banking, palette, hardware cursor,
pitch and scan start. A 64 MiB PCI aperture aligned to 64 MiB must not
be backed by 64 MiB of RAM. Decode BAR0 and CR59/5A consistently. Keep
the 4 MiB store authoritative for the legacy and linear views. Respect
CR53 old/new MMIO enables, transfer port at +0x1000000 and register
aliases including PCI, Streams and enhanced registers. Validate address
wrap and endian views. Trap side effects, revoke stale direct mappings
before changing views. No blanket writable mapping of the aperture.

In the original SP2POEM_EN ISO, DISPLAY.IN_ selects s3legacy. Read
DRIVER.CAB folder 35 in memory after the host archive reader failed on
the full cabinet. Verified PE imports of s3legacy.sys (65456 bytes,
SHA-256 prefix b8e612268d31b3cd) including VideoPortScanRom, VideoPortInt10,
VideoPortDDCMonitorHelper and VideoPortVerifyAccessRanges. The DLL
(64624 bytes, 2d9a31c04bb31c99) imports EngBitBlt, EngCopyBits and
EngStretchBlt. Imports do not prove required firmware calls or actual
fallback. Trace boot and mode transitions with the current ISA VGA ROM
before requiring any other ROM. Never fake a ROM signature. No media,
code, drivers or extracts imported into Git. No driver executed. No VHD
access during P6. Me INF scratch removed after digest verification.

## Enhanced interface proposal

1. Keep a single type-0 function and slot. Qualify the stock device first.
   A production hybrid board must present the same resources on every
   boot. The real 765 does not document our extension. Use a legitimate
   distinct subsystem identity and a separately decoded non-prefetchable
   control BAR only after allocation, compatibility and naming review.
   Never steal a reserved legacy register or claim a production ID without
   review. Verify that the new resource does not break PCI sizing, ROM,
   [matching](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/identifiers-for-pci-devices)
   or either stock miniport. Reject a hybrid that fails these tests.
2. The [current bus](../../../src/app-runos/board/pci.c) has six BAR
   entries, no subsystem read at 2Ch and no ROM BAR implementation.
   PCI command gating assumes an I/O BAR for I/O enable. Review VGA
   port decode separately. The [RunVid device](../../../src/app-runos/board/display.c)
   has a different identity, class, pixel BAR and mode control.
   [RunVid](../history/M1-T21-display.md#s1-evidence) explicitly requests
   5255:0004. Do not claim it can bind to 5333:8811. Keep it deployed
   until migration, rollback and boot/display recovery qualify.
3. Default to legacy operation. The inbox driver never needs the extra
   BAR. An optional signed package matches only the virtual subsystem,
   verifies a read-only signature, ABI major/minor, supported formats,
   maximum queue length, memory budget and reset generation. Prove the
   expected [driver ranking](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/how-setup-ranks-drivers)
   on each release. The enhanced driver replaces the display owner.
   Do not have two display drivers program one device concurrently.
4. Use ordinary guest RAM for a bounded descriptor ring. The new BAR
   supplies negotiation, queue address, length, producer doorbell,
   consumer index, completion fence and IRQ acknowledgement. Require
   correct PCI memory and bus master enable for the respective accesses.
   Snapshot submitted commands before execution. Check range, generation,
   pitch, dimensions, handle lifetime and fence order. Never interpret
   device memory as a queue. Batch work per doorbell. Keep enhanced
   texture storage separate from the historical 4 MiB.
5. After negotiation stage a valid surface. Transfer scanout atomically
   only on the first completed present. Until then preserve firmware or
   legacy output. On release, quiesce and restore a valid legacy mode.
   On reset, invalidate the generation, revoke mappings, retire or cancel
   pending GPU work before releasing memory, clear IRQ and restore VGA.
   A lost GPU must signal failure to the driver, not successful completion.
   Windows recovery or a normal restart may be needed to rebind.
6. Start with fill, copy, CPU lock and present. On stock VRAM use CPU
   operations for exact ROP, clipping, overlap and immediate readback
   unless synchronization is proved. On enhanced surfaces keep textures
   resident. RunOS owns D3D11/DXGI translation. Machine owns guest time,
   IRQ and completion ordering. The frozen CPU frame exchange still
   blocks direct texture presentation. Follow the [upstream boundary](gpu-virtualization.md#where-gpu-work-pays).
   XPDM acceleration and WDDM 3D need independent driver qualification.
   No implication of Aero from 2D throughput.

## Admission gates

Record stock offline selection, first usable mode without clicks and
highest user-selectable modes separately. Use BIOS/Setup, guest mode
enumeration, visible pitch and mask patterns, cursor, fills, overlapping
copies, palette, GDI, [DirectDraw capabilities](https://learn.microsoft.com/en-us/windows/win32/api/winddi/nf-winddi-drvgetdirectdrawinfo)
and actual commands. Test display transitions through shutdown, reset,
unplugged storage and driver recovery. Reject timing errors, fallback
reported as acceleration, repeated static frames or a new PCI warning.
Use matched 800x600x32 on both guests plus D, H and higher modes where
available. Report distinct frames, input p95, CPU, GPU, stalls, exits,
transfers and readback. Hardware refresh is not application throughput.
No implementation or performance pass is claimed. Keep S1 open through
installed inventory and owner review.

## Classic game acceleration

P7 research extension. Keep the stock desktop as an independent acceptance
gate. Allow opt-in guest components for accelerated games, starting with
Win9x protocol constraints. This section refines P6. A game client can
leave the S3 desktop driver in service. Only a full replacement display
driver takes over its display function. Never run two display owners.

[QEMU-3dfx](https://github.com/kjliew/qemu-3dfx) describes Glide and GL
forwarding with a VxD for 9x/Me and a kernel component for 2000/XP.
Its enhanced WineD3D package through DX9.0c is a separately offered
benefit. Do not infer availability, license or compatibility of that
package from the GPL-2.0 repository. [VirtualBox 6](https://docs.oracle.com/en/virtualization/virtualbox/6.0/user/guestadd-install.html)
also requires guest installation. Its basic XP Direct3D path requires
Safe Mode. These are precedents, not imported implementations. No guest
system file replacement, installer change or game-specific device logic.

| Transport | Benefit | Blocking check |
| --- | --- | --- |
| Extension on the primary | No second PnP node. First candidate for a replacement XPDM or WDDM driver. | A separate client cannot assume the inbox display owner grants access to its BARs. No double mapping or uncoordinated writes. |
| Non-display PCI accelerator in a free slot such as 5 | Independent resource ownership for a 9x VxD or NT kernel transport. First game experiment if stock ownership blocks the integrated path. | Must implement a real transport, no VGA decode, EDID, monitor or display class. Test unknown-device prompts and offline installation before any default exposure. |
| Second display controller | Can expose another graphics driver. | Reject for automatic single-output operation under the [P5 findings](gpu-virtualization.md#optional-dual-controller-experiment). |

A non-display PCI device is a private command transport. It cannot by
itself supply Aero. The [render-only WDDM driver category](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/wddm-in-windows-8)
arrived with WDDM 1.2. Keep a full WDDM display path for Vista and 7.
Do not depend on Windows 8 hybrid presentation or a Windows 7 desktop
automatically combining a legacy primary with a render-only device.

Share host resource management, validated command snapshots, completion
fences and backend across clients. Use 32-bit-safe fixed sizes and offsets
with no guest pointer retained after submission. Keep API state per
context. Start with D3D11 translation feasibility, preserving GL context,
texture formats, depth and blend semantics. No Vulkan requirement until
a workload demonstrates a need. Keep windowed output clipped and ordered
with GDI. Require explicit fullscreen acquire and present, with release on
focus loss, exit, crash, reset and mode change. No last-writer heuristic.
Test palette restoration, lost surfaces, lock/readback, alt-tab, cursor
visibility, screenshot equivalence, input lag, frame pacing and idle CPU.
Never show a hidden desktop or advance a fence before the work completes.

Candidate sequence for separate admission after the M1 stock gate:

1. Transport and host backend. Verify both no-client installation and
   one round trip with a synthetic rendering workload.
2. Glide 2/3 and OpenGL. Prioritize 98 SE and XP, then Me and 2000.
   Qualify 95 separately. DOS needs its own client and memory model.
3. DirectDraw and early Direct3D through 7, then 8/9. Test surface
   lifetime, exclusive mode, fixed-function state and shaders separately.
4. Qualify unmodified classic games by guest, edition, patch, installed
   runtime and renderer. Compare stock and enhanced coverage as separate
   results. No game compatibility or frame-rate claims yet.
5. Keep WDDM, Aero, 9Ex and later Direct3D work in M2. Protocol design
   now does not admit additional operating systems or move milestones.
