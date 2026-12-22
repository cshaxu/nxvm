# Rage Pro PCI on Windows 2000 and XP

> Historical study. The [current display contract](display-firmware.md) supersedes the adapter recommendations below.

M1 T25 S1 P9. Refines the [four-card survey](fixed-function-gpu.md).
One fixed VGA-compatible PCI primary 1002:4749, proposed 8 MiB, no OS or
storage input. Keep 4750, LT, XL, Mobility, Rage 128 and Radeon results
separate. This record covers stock distribution and static evidence.
No RunOS device, live caps, binding or throughput result is implied.

## Windows 2000 Professional SP2 OEM x86

Owner media SP2POEM_EN. In I386 DISPLAY.IN_, the PCI ID matches
atirage3 without a subsystem or revision qualifier. The service section
selects system-start Video miniport atimpab.sys and the display setting
selects atidrab. The OpenGL entry is a deletion. VgaCompatible=0 in the
driver settings does not specify the PCI class or remove the need for
boot VGA.

| DRIVER.CAB member | Bytes | File version | SHA-256 |
| --- | ---: | --- | --- |
| atimpab.sys | 71632 | 5.0.2179.1 | 91944019e5efc71fcb98e764e2816b9f914f3d39116a1d1b7bd355de2e5796ac |
| atidrab.dll | 135184 | 5.0.2180.1 | 2369104bfeb0a3590766d4dd28cf663fec3f347f1983631ab8b7fbe019127e9b |

The display image has a 34-entry candidate DRVFN table (indices with
pointers in executable sections), including 59/60/61 for DirectDraw info,
enable and disable. It contains the D3DCaps, D3DExtendedCaps, D3DCallbacks,
D3DCallbacks3 and D3DParseUnknownCommandCallback identifiers. No claim
that all entries run for 4749 or that a particular format is accelerated.
Static presence strengthens both DD and D3D beyond the P8 name scan.
The miniport imports VideoPortInt10, VideoPortScanRom, VideoPortGetRomImage
and memory mapping functions. Determine which calls are required by the
PCI path before promising compatibility with the current VGA firmware.

## XP Professional SP3 English VL x86

GRTMPVOL_EN matches the [T23 source](../proposals/m1-xp.md) SHA-256
fd8c8d42c1581e8767217fe800bfc0d5649c0ad20d754c927d6c763e446d1927.
I386 ATIRAGE3.IN_ directly matches 1002:4749 with no SUBSYS or REV
restriction and selects atirage3. The driver pair is different despite
the same service name. Do not use the other ATI pair also in DRIVER.CAB
or the Radeon files in SP3.CAB as evidence. The INF DriverVer field
06/06/2001,5.01.2001 is distinct from both PE file versions below.

| DRIVER.CAB member | Bytes | File version | SHA-256 |
| --- | ---: | --- | --- |
| atimpae.sys | 75136 | 5.1.2493.0 | ed3fdf08f20418a35e90257924dca1c00ad1334a626014637a0a65f46fd57582 |
| atidrae.dll | 137216 | 5.1.2493.0 | 439ed443a6626ec88ab4c0e44379e29aa0afe19a878f7af3cefa8b03845570ea |

Both lengths and hashes agree across full-stream extraction (tar reported
an LZX error after emitting both files) and a successful bounded read of
the first 404 complete CAB data blocks through the miniport. Only in-memory
index bounds changed. No assertion about the rest of the archive.
The DirectDraw index sequence and five D3D identifiers above also occur
in atidrae. The XP miniport imports the same three firmware calls.
AllowedPixelDepth, AllowedRefreshRate and AllowedResolution are single
zero bytes in the INF, not mode lists. FastFillDisabled and BlockWriteDisabled
are zero. These settings do not prove that an accelerated path is used.

All four PE checksums agree. Both miniports contain the same three
candidate sets of adjacent width, height, depth and apparent pixel clock
limits. Independent timing-like records include 60 for 640x480, 800x600,
1024x768, 1152x864, 1280x1024 and 1600x1200. In all three sets the first
five have 8/16/24/32 entries. 1280x1024 at 32 has apparent ceilings of
112/112/162 MHz, above the 110 MHz reference. Only the third set has
1600x1200 at 24/32. Its apparent 32-bit limit is 160 MHz, close to the
156 MHz reference. Do not assume the selected chip, memory or timing
uses that set. 1360x768 has depth entries but no equivalent 60 timing
confirmed. No 1920x1080 pair found by this scan. No tables copied.

## Desktop and games

[ATI XPERT 98 8 MB table, printed pp. 46-47](https://ftp.infania.net/pub/Windows%20Drivers/ATI/ati_rage_fury_max/online.pdf#page=46)
supports the following hardware reference points at 60 Hz. This board
family reference does not identify a specific Windows driver mode list.
Test both OS builds independently. Report 8 indexed, 16 by RGB masks,
24 packed and 32 with 24 bits of color separately. 32 does not imply alpha.

| Mode | Reference depths | One 32-bit surface | Two RGB16 plus Z16 |
| --- | --- | ---: | ---: |
| 640x480 | 8/16/24/32 | 1228800 | 1843200 |
| 800x600 | 8/16/24/32 | 1920000 | 2880000 |
| 1024x768 | 8/16/24/32 | 3145728 | 4718592 |
| 1280x1024 | 8/16/24/32 | 5242880 | 7864320 |
| 1600x1200 | 8/16/24/32 | 7680000 | 11520000 |

Bytes excluding alignment, cursor, offscreen allocations, textures and
command storage. 1280x1024x32 is the desktop target. 1600x1200x32
leaves 708608 bytes. At 1024x768 with two 32-bit buffers and Z16,
7864320 bytes fit but only 524288 remain. With Z32 the same workload
needs 9437184. Start games at 800x600x16 and 1024x768x16. No widescreen,
shader or OpenGL acceleration promise.

## Qualification boundary

- Split PCI and display registration from has_ide in session.c. Preserve
  one fixed primary and verify enumeration even without media. RunVid
  expects 5255:0004 class 0380 on the current path. Do not relabel its
  BARs, expose competing VGA decoders or silently reuse its driver.
- Require real setup selection and clean start. Trace PCI resources, VGA
  handoff, ROM probes, clock, memory size, DDC, interrupt and reset.
  Keep the present firmware intact. A mandatory unavailable ROM service
  blocks the candidate. Do not import another board's firmware.
- Record provider, service and loaded files. Enumerate and set each mode,
  verify pixel masks, pitch, visible pixels, palette, cursor, fullscreen
  switch, return to desktop and shutdown. Keep setup and upgrade separate.
- Check [DirectDraw hardware and HEL caps](https://learn.microsoft.com/en-us/windows/win32/api/ddraw/nf-ddraw-idirectdraw7-getcaps)
  separately. Exercise local video memory fill, overlapping blit, color key,
  flip and locked readback. For Direct3D enumerate the hardware device,
  create it without software substitution, test depth, texture, blend and
  lost surfaces. Verify actual device traffic and image correctness. A
  software vertex path can still have hardware rasterization.
- [DrvGetDirectDrawInfo](https://learn.microsoft.com/en-us/windows/win32/api/winddi/nf-winddi-drvgetdirectdrawinfo)
  and [D3DHAL global data](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dhal/ns-d3dhal-_d3dhal_globaldriverdata)
  define the runtime check. Public [DDI identifiers](https://github.com/microsoft/win32metadata/blob/main/generation/WinSDK/RecompiledIdlHeaders/um/ddrawint.h)
  used for identification only. Driver caps still do not prove host GPU
  use. Correlate batch submissions, exits, readbacks, GPU completion and
  CPU-visible writes with frame time and input p95. Preserve single output.

## Recommendation

Promote 4749 to first feasibility candidate for the M1 pair. Both stock
packages exist. The older [driver report](https://www.oocities.org/ziyadhosein/rprow2k.htm)
warns about 2000 D3D reliability. It is a risk signal, not a benchmark.
Keep 765 as the broad setup alternative for 95 and earlier NT, evaluated
separately. This supersedes P8 probe order for M1 only. No production
selection until both guests pass. If 3D fails, report a 2D-only result
and revisit the native-game candidate separately. Respect the
[source policy](operations/policy/source-policy.md). No disk, binary,
driver code or firmware changes.

## NT4 and 9x setup

M1 T25 S1 P10. Keep the same PCI 1002:4749 (GI) across all guests.
Count a clean offline setup as automatic only if no adapter selection,
driver prompt or external package is needed for the accelerated driver.
The original setup medium can remain accessible. A manual display mode
change is separate. Record first desktop, mode list and hardware caps.
No guest boot or binding test in this read-only survey.

| Guest | Evidence | Decision for setup |
| --- | --- | --- |
| Windows 95 build 950 | Local winver.exe and kernel32.dll 4.0.0.950. MSDISP maps 4758, 4358 and 4354 to ATI64, not 4749. | Expect VGA. No accelerated automatic path established. |
| 95 OSR2, 2.1, 2.5 | No matching local edition. [KB178972](https://jeffpar.github.io/kbarchive/kb/178/Q178972/) describes the 2.5 base and OEM distinction. | Unverified. OEM additions cannot establish retail or generic OSR coverage. |
| NT 4.0 x86 | [KB142642](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/142/642.HTM) lists Mach64 DirectDraw support without GI identification. [ATI manual p.9](https://drivers.amd.com/manuals/online.pdf#page=9) expects 640x480x4 VGA and specifies SP3 or later and a separate enhanced package. | Plan for VGA. An ATI installation CD or preloaded OEM driver fails the inbox test. No exact NT4 CD checked. |
| 98 first edition | Setup 4.10.0.1998. DXATI.INF matches 4749 directly to ATIR3. All 15 named copy sources present. | Strong automatic candidate. atir3.drv and atir3.vxd. |
| 98 SE | [Microsoft Display.txt](https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/234854) maps GI/GP to ATIR3.drv in the multiple-display list. [GI hardware identification](https://lists.debian.org/debian-powerpc/2003/08/msg00221.html) confirms PCI 4749. | Strong documented candidate. No local SE INF or automatic primary test. |
| Me | Setup 4.90.0.3000. ATI_9XAE.INF matches 4749 directly to MACXW4_PCI_ENU. Six named copy sources present across its install sections. | Strong automatic candidate. ati_drae.drv and ati_vxae.vxd. |

98 and Me each set 640x480x8 in the selected registration path. The
All-In-Wonder alternatives use compatible-ID fields. Do not select those
manually or advertise TV hardware. Filename presence is independent of
installed driver success. [KB187343](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/187/343.HTM)
confirms a 98 inbox path and cautions about missing vendor game libraries.
[KB199811](https://ftp.zx.net.nz/pub/Patches/ftp.microsoft.com/MISC/KB/en-us/199/811.HTM)
describes AGP and OEM staging. It cannot prove PCI support from SP3 alone.

Read-only local INF SHA-256 in row order for 950, 1998 and 3000.

- MSDISP d5a5b0cdf25a250ecebbd11e9f95aabc42e09af1b30c2c5676e9d59fc353e998
- DXATI 1381fef91080a8eb99c15146465871d1281c60e90b9e6f167ef81068abb1dd06
- ATI_9XAE dcf3ad8a5565003f76b58bf13e87c8ed7a6885838524fe492bcbe9868cfe5579

Prioritize 4749 for 98 through XP. If accelerated NT4 and 95 setup becomes
mandatory, evaluate the 765 separately before committing the primary.
Never alias an older Mach64, infer an OS or inject drivers into Setup.
The owner permits retiring RunVid and replacing installed samples through
normal setup. Preserve boot VGA, setup, reset, shutdown and disk limits.
