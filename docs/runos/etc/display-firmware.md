# Firmware, NT6 and dynamic resolution

[S8 implementation](../history/M1-T25-native.md#s8-standard-display) supersedes the historical ATI design below.

M1 T25 S1 P12, architecture only. Extends [Rage Pro PCI](rage-pro-pci.md)
and [automatic first desktop](../proposals/m1-native-devices.md#automatic-first-desktop).
No new ROM authorization, adapter selection, driver delivery or guest pass.
Research references only under the [source policy](operations/policy/source-policy.md).
SeaBIOS rel-1.16.3 (LGPLv3), vendor interface documentation and Windows
documentation were consulted without importing or adapting code or firmware.

## S10 display contract

RunOS owns the VGA handoff and VBE extension. The independent x86 guest
kit contains only RunVid INF and SYS. Cross-build with CMake script mode
using tools/runos/runvid.cmake from a private build slot. No driver object
links into the host. Keep low-level layouts in addon/common and NT
interfaces in addon/winnt. Only Windows 2000 SP2 and XP SP3 were exercised.

- BAR0 is 16 MiB of direct linear pixels. The miniport bounds the frame
  against the assigned range and only permits cached aliases on the known
  coherent virtual adapter. The INF binds that adapter. A generic VBE
  parser does not imply tested support for other hardware.
- BAR1 is a 16-byte firmware I/O window for mode, pitch, origin and work
  area. No dedicated mode MMIO or BAR2. Older RunVid drivers need the
  previous host to upgrade before using this release.
- Buffered INT 10h discovery reads controller, layout and monitor data.
  Windows 2000 SP2 stopped at the VideoPort service query. On this
  adapter only, OEM 4FF0h with BX 5256h reads the same mode table and
  preferred timing by ordinal without an ES:DI transfer buffer.
  Both paths set linear modes with 4F02h. Drawing bypasses BIOS calls.
- The VBE 3 layout exposes 13 modes. RunVid offers XRGB8888 at
  640x480, 800x600, 1024x768, 1280x1024 and 1920x1080. 4F04h saves
  extension state only (CX 8), 4F06h handles logical scanlines, and
  4F07h changes display start immediately. No scheduled flip, retrace
  synchronization or blanket conformance claim.
- Windows host DPI virtualization scales the client. Measure work area
  and chrome in logical units. Recommend a fitting timing via DDC.
  Windows can restore a saved mode instead. Change resolution manually
  in Display Properties. There is no login helper or forced resize.

## What blocks the existing path

- At 23b9fb457, tools/runos/firmware.cmake pins Debian 1.16.3-2.
  The 38912-byte ISA VGA image matches [T5](../history/M0-T5-firmware-and-vga.md).
  Retained T23 ata8.log reports the DISPI probe falling back to stdvga.
  No DISPI device found in app-runos or x86-nxvm. No new boot was run.
- [Bochs setup](https://github.com/coreboot/seabios/blob/rel-1.16.3/vgasrc/bochsvga.c#L290-L359)
  probes the interface, reads caps and filters the [mode catalog](https://github.com/coreboot/seabios/blob/rel-1.16.3/vgasrc/svgamodes.c).
  [Ports 01CE/01CF and default physical address E0000000](https://github.com/coreboot/seabios/blob/rel-1.16.3/vgasrc/bochsvga.h)
  do not describe a freely relocated Rage BAR. The PCI path sources
  EDID via the 1234 vendor case. [4F15](https://github.com/coreboot/seabios/blob/rel-1.16.3/vgasrc/vbe.c#L383-L406)
  needs populated EDID for a successful support query. Merely implementing
  DISPI cannot supply that data in the current ISA arrangement. Do not add
  a fake vendor, another adapter or a stale fixed alias.
- board/display.c exposes 5255:0004, 4 MiB plus a control BAR. The
  scanout path expects 800x600 and guest/runvid.c declares no DDC.
  Preserve VGA boot and reuse PCI relocation and direct RAM mechanisms.
  Replace the fixed mode contract. Install PCI display without has_ide.

## S2 original firmware approval

Following [both native probes](../history/M1-T25-native.md#s2-firmware-probe), the owner approved original VGA firmware with the same system SeaBIOS. First try a guest option extension through fw_cfg genroms. Preserve the verified legacy image and chain standard INT 10h to its original handler. There is still one adapter and one monitor. Keep the live PCI apertures authoritative. Do not claim a mode or save mechanism until implemented. Require reset and boot checks, stock binding, monitor traffic, real rendering and both clean first desktops before release. This supersedes the S1 single replacement image restriction only for this extension.

## Fixed board contract

One 1002:4749 primary, one monitor, one VRAM owner and one scanout.
Power-on and reset restore VGA. BIOS mode sets and native CRTC programming
both update the same validated start, pitch, format, palette, cursor and
extent. Native ownership follows actual device writes. Permit return to
VGA on shutdown and mode changes. Disable stale mappings on BAR move,
decode disable and reset. Recompute bounds including stride, offscreen
reservations and any MMIO alias. No OS, disk or driver-name switches.

1. With the pinned ROM, trace installed driver initialization on a real
   candidate before changing firmware. Record ROM probes, INT 10h and far
   calls, PCI decode, I/O, MMIO, DDC traffic and first rejected operation.
   Check both native NT miniports. Imports alone do not prove a call.
2. [ATI programming guide, Appendix A](https://www.dosdays.co.uk/media/ati/Mach64%20and%20Rage%20Pro/PRG-215R3-00-10.pdf)
   defines AH=A0h and a ROM far-call path. Prioritize device and capability
   queries 06h-09h and 12h, aperture 05h, clock 0Ah, mode 00h-02h,
   CRT DDC 13h and save/restore 14h. Trace required ROM structures too.
   Standard VBE alone cannot answer these. Test unsupported services
   honestly. Stop if required firmware behavior is absent. Propose a
   separately reviewed clean implementation in one replacement VGA ROM
   only if necessary. Keep system SeaBIOS fixed. No host INT interception,
   borrowed ATI image or patching a signed or pinned image.
3. For a future firmware implementation, expose 4F00 controller and
   enumerated modes, 4F01 masks, stride and live LFB address, 4F02/03
   set/query, 4F04 state, 4F06 stride, 4F07 display start and 4F15 DDC.
   Verify legacy banks and palette where advertised. Honor BIOS queries
   after relocation and test 32-bit physical accessibility during boot.
   No advertised set-mode success without matching pixels.
4. Publish one stable 128-byte EDID 1.3 base block with checksum,
   real limits and preferred detailed timing. Feed the same bytes through
   DDC2B I2C address 50h, VBE and ATI A013h when supported. Test offset
   writes, repeated start, ACK/NACK and reset. [Windows monitor stack](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/monitor-class-function-driver)
   depends on adapter support. No EDID churn on window drag. Test a
   conservative 1280x1024x32 60 Hz timing and 1024x768x32 fallback with
   the same monitor. Color depth comes from the adapter mode.

## Vista and Windows 7

Separate M2 qualification for Vista SP2 and Windows 7 SP1, per edition
and architecture. No matching WIM inspected. No verified Vista mode sample. A [Windows 7 field report](https://learn.microsoft.com/en-us/answers/questions/2437609/windows-7-32-bit-freeze)
shows Standard VGA at 1024x768x32 elsewhere. It does not establish
which firmware path, first desktop, refresh or theme RunOS will get.
[Microsoft on desktop composition](https://learn.microsoft.com/en-us/windows/win32/w8cookbook/desktop-window-manager-is-always-on)
distinguishes Glass from uncomposited Basic. Do not assume the Windows 8
Basic Display Adapter exists on NT6.0/6.1. A non-composited desktop
can also be Classic. No Glass prediction from 32 bpp.

Require normal offline Setup with no display intervention, an active
inbox driver, Basic or better on the first interactive desktop, true
color in 32-bit storage, minimum 1024x768, target 1280x1024 and a
repeat cold boot. Retain boot, recovery and shutdown. Record driver,
actual theme name and style, composition, enumerated/current modes,
effective pitch, masks, captured pixels and EDID reads. Correlate requests
with VBE and native traces. A reported 1 Hz placeholder proves no timing.
If Setup picks a low mode despite a good list, distinguish generic driver
filtering from shell policy. Do not force via answer file, saved settings
or guest tools. Keep failures open. 1080p at 32 bpp needs 8294400 bytes
before alignment, leaving 94208 bytes in 8 MiB. No promise for 1080p.

## Window-following desktop

Owner requirement for subsequent host integration. Prove actual guest
dimensions independently from scaling. Keep this separate from clean
installation. [VirtualBox's comparable feature](https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/guestadditions.html)
also uses guest cooperation.

- Frozen lib/kvm-window/win32/component.c handles WM_SIZE internally and
  enforces aspect. Current public window and emulator UI interfaces lack
  a free-resize client-pixel event. Request an opt-in upstream SoftPC
  contract for physical client extent, user versus programmatic resize,
  free aspect and preserving the client when the frame size changes.
  Preserve existing App defaults. No private HWND hook or second window.
- On user drag, fit the last valid frame and invert that same viewport
  for input. Coalesce to the last stable nonzero client extent on release
  or settled snap, DPI or full-screen changes. Ignore minimize and
  self-generated resizes. Machine owns pending generation and completion.
  Never mutate VRAM geometry behind Windows.
- First test stock guest behavior. For supported modes, an optional future
  guest helper could consume size hints through an approved transport,
  enumerate modes, test and apply a temporary change through
  [ChangeDisplaySettingsEx](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-changedisplaysettingsexw).
  Confirm with guest state and a matching painted frame. Only a capable
  enhanced driver can promise arbitrary safe dimensions beyond the list.
  No helper dependency for startup. No automatic helper installation.
- Prefer exact fit, else aspect-compatible supported fit with explicit
  reporting. Scaling alone is fallback. Preserve exclusive games, setup,
  text and VGA modes. Cancel stale requests on reset or disconnect.
  Verify drag storms, snap, restore, DPI, guest refusal and guest-initiated
  mode switches. Record requested and achieved sizes, latency to first
  matching paint, stale events, pointer accuracy and idle cost.
