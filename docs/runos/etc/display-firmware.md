# Firmware, NT6 and dynamic resolution

RunOS presents a single RunVBE Display Adapter (5255:0004) at slot 3, independent
of disk contents. SeaBIOS and the VGA firmware provide boot display.
The [S8 decision](../history/M1-T25-native.md#s8-standard-display)
supersedes the [early board study](rage-pro-pci.md). Do not apply
its PCI identity, ROM, memory budget or inbox driver assumptions.

## Display contract

RunVBE BIOS supplies the VBE extension. RunVBE NT is the NT5 miniport.
Update the RunGuest Startup copy with the driver before reboot because
the viewport service and mailslot share the new identity.

RunOS owns the VGA handoff and VBE extension. The independent x86 guest
kit contains the RunVBE miniport, INF and RunGuest. Cross-build with CMake script mode
using tools/runos/runvbe.cmake from a private build slot. No driver object
links into the host. Keep low-level layouts in addon/common and NT
interfaces in addon/winnt. Only Windows 2000 SP2 and XP SP3 were exercised.

- BAR0 covers 16 to 256 MiB of direct pixels. Register-only RunVBE can map the guaranteed 16 MiB prefix. The miniport bounds the frame
  against the assigned range and only permits cached aliases on the known
  coherent virtual adapter. The INF binds that adapter. A generic VBE
  parser does not imply tested support for other hardware.
- BAR1 is a 16-byte firmware I/O window for mode, pitch, origin and work
  area. BAR2 is a separate 32-byte I/O region for bank, period, flip,
  retrace and restore validation. Neither region is a pixel aperture.
- Buffered INT 10h discovery reads controller, layout and monitor data.
  Windows 2000 SP2 stopped at the VideoPort service query. On this
  adapter only, OEM 4FF0h with BX 5256h reads the same mode table and
  preferred timing by ordinal without an ES:DI transfer buffer.
  Both paths set linear modes with 4F02h. Drawing bypasses BIOS calls.
- The VBE 3 layout exposes 13 modes. RunVBE offers XRGB8888 at
  640x480, 800x600, 1024x768, 1280x1024 and 1920x1080. A0000 and the
  linear mapping share the same pixels. 4F04h delegates VGA state
  to INT 10h 1Ch and validates extended state before restoring it.
  4F06h handles pitch. 4F07h supports immediate and scheduled mono
  starts. No stereo output, double-scan or interlaced CRTC. 4F0Bh
  clamps the digital pixel clock to 10-150 MHz. Progressive timings
  must produce a 10-40 ms period. The compatibility block and PMID
  are distinct. See the [audit](../history/M1-T25-native.md#s18-display-ownership-and-entry-audit)
  for the baseline. No blanket certification claim.
- Windows host DPI virtualization scales the client. Measure work area
  and chrome in logical units. Recommend a fitting timing via DDC.
  Windows can restore a saved mode instead. Change resolution manually
  in Display Properties or let RunGuest follow a settled viewport.

## Vista and Windows 7

Separate M2 qualification for Vista Ultimate RTM and Windows 7 Ultimate RTM, per 32-bit x86
edition. No matching WIM inspected. [T36 S1](../history/M2-T36-vista.md) observed Vista RTM 800x600x32 by default and 1024x768x32 offered. No verified Vista SP2 mode sample. A [Windows 7 field report](https://learn.microsoft.com/en-us/answers/questions/2437609/windows-7-32-bit-freeze)
shows Standard VGA at 1024x768x32 elsewhere. It does not establish
which firmware path, first desktop, refresh or theme RunOS will get.
[Microsoft on desktop composition](https://learn.microsoft.com/en-us/windows/win32/w8cookbook/desktop-window-manager-is-always-on)
distinguishes Glass from uncomposited Basic. Do not assume the Windows 8
Basic Display Adapter exists on NT6.0/6.1. A non-composited desktop
can also be Classic. No Glass prediction from 32 bpp.

Require normal offline Setup with no display intervention, an active
inbox driver, Basic or better on the first interactive desktop, true
color in 32-bit storage at 800x600 or above and a repeat cold boot.
After recording the untouched desktop, verify manual switching to at
least 1024x768 at 32 bpp. Keep 1280x1024 as a target. Qualify higher
resolutions and dynamic window sizing separately with RunVBE and
RunGuest. WDDM, Glass and 3D require independent evidence.
See the [T39 decision](../history/M2-T39-win7.md#t39-closure).
Retain boot, recovery and shutdown. Record driver,
actual theme name and style, composition, enumerated/current modes,
effective pitch, masks, captured pixels and EDID reads. Correlate requests
with VBE and native traces. A reported 1 Hz placeholder proves no timing.
If Setup misses the minimum despite a good list, distinguish generic driver
filtering from shell policy. Do not force via answer file, saved settings
or guest tools. Keep failures open. 1080p at 32 bpp needs 8294400 bytes
before alignment. BAR0 capacity alone cannot guarantee a Setup mode.

## Window-following desktop

RunOS selects Adaptive at window creation. During drag the shared window
anchors native pixels on screen and clips or exposes black at moving edges.
At rest it centers surplus space on each axis and clips overflow at the
right or bottom. Input follows the same rectangle. While RunVBE has armed display notifications,
keep the window across NT5 text handoffs. A DOS viewport alone must
not prevent switching back to Console. A settled request wakes Machine,
which publishes
the latest extent and asserts display INTA on IRQ11 when armed.
BAR1 offset 12 reads active bit 31 and pending bit 30. Writes 0, 1
and 2 mask, arm with initial synchronization and acknowledge respectively.
RunVBE queues a DPC and a passive worker. The worker sends the latest
size to the local RunGuest mailslot. Before login or with an older
helper it records the size in the registry. After the first successful
delivery it clears that startup hint. RunGuest waits for messages,
registry changes and exit without polling. If Windows rejects the login
mode, a desktop switch wakes the single retry early. The two-second
limit remains for systems without that event. Stop and newer sizes
take priority. The helper does not change the saved desktop mode.

Build the verification kit with `-DRUNOS_VERIFY_ADDON=ON` before
`-P tools/runos/runvbe.cmake`. Cold boot with the kit attached,
resize to 824 by 616 after login and run `A:\check.exe`. Require
Viewport PASS for both installed files, the cleared hint and the
actual desktop dimensions. The normal kit omits this probe.

The host limits the settled client extent to 1920 by 1080. RunVBE
and RunGuest clamp each axis to a minimum of 640 by 480. The driver
keeps five VBE modes and offers up to two temporary 32-bit modes on
RunOS. Preserve the active slot while defining the next one. Standard
modes use VBE. Custom modes use the existing BAR1 scanout port with
packed 32-bit rows. Both draw to the same directly mapped BAR0.

RunGuest requests a session-only switch. The system can retain an
older mode list until enumeration. Check the native dimensions after
a settled size change, the painted frame and the window handle across
maximize, restore and repeated resizing. Do not count host scaling as
a guest switch. The basic VGA and VBE paths require no helper.

Keep testing drag bursts, snap, DPI, pointer mapping, guest refusal,
exclusive applications, guest-initiated changes and idle cost as the
platform expands. Preserve setup, text and VGA without the add-on.
