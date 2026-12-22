# Four fixed-function display candidates

> Historical study. The [current display contract](display-firmware.md) supersedes the adapter recommendations below.

M1 T25 S1 P8, research only. Compare 86C325, 86C375 (shared ID with
385), Rage Pro PCI and NV5 against the [765 baseline](trio64v-plus.md).
Use one immutable primary, one monitor, no guest identification and no
storage input. Assess the hardware before promising a driver.

[P9](rage-pro-pci.md) updates both ATI rows and M1 probe priority.

## Decision

Keep 765 first for the broadest evidenced setup coverage including 95.
Give Rage Pro PCI the first **native 3D feasibility** slot if the owner
prioritizes inbox games over 95. It combines a documented packet format,
a larger desktop and 98/Me/2000 install paths. Require XP SP3 match,
2000 HAL and firmware proof before changing primary. If only Me and XP
matter, TNT2 has stronger high-resolution and batching prospects but loses
the inspected 98 path. Do not ship four devices or switch identity.
Neither S3 3D part justifies the 95 loss and 4 MiB ceiling as the general
upgrade. A DX is preferable to the 325 for a separate S3d compatibility goal.
Keep optional enhanced rendering independent of the primary selection.

## Distribution and API matrix

x86. Each matching cell gives a probe profile then DirectDraw / Direct3D /
hardware OpenGL in order. P = local package evidence specific to the API
(files, imports or labels), not accelerated execution. ? = unproven, including
software fallback. K = Microsoft family record. R = secondary report only.
V = VGA recovery probe 640x480x4 where available, no matched path credited
for any API. U = distribution unverified, all three unknown. No per-board
maximum, refresh or HAL success is certified. A generic driver may offer
other modes. The panel, EDID, ROM, chip revision, pitch, VRAM reservations
and driver mode validation all matter.

| Windows | ViRGE 5631 | DX 8A01 | Rage Pro 4749 | TNT2 0028 |
| --- | --- | --- | --- | --- |
| 1.x / 2.x | U | U | U | U |
| 3.0 | V | V | V | V |
| 3.1 / 3.2 | V | V | V | V |
| NT 3.1 | V | V | V | V |
| NT 3.5 | V | V | V | V |
| NT 3.51 | V | V | V | V |
| 95 examined MSDISP | V | V | V | V |
| 95 OSR2 | U | U | U | U |
| NT 4.0 | U | U | U | U |
| 98 examined | S ?/?/? | D ?/?/? | A P/P/? | V |
| 98 SE | U | U | U | U |
| Me | S P/?/? | D P/?/? | A P/P/? | N P/P/? |
| 2000 SP2 OEM | S ?/P/? | D ?/P/? | A P/P/? | N P/?/? |
| XP | U | U | A P/P/? | K N ?/?/? |
| Vista | U | U | U | U |
| 7 | U | U | U | U |

For Windows 3.1/3.2 also try generic 800x600x4. Do not assume 9x APIs
on these early systems. [NT4 SP3](https://ftp.zx.net.nz/pub/Patches/Microsoft/WindowsNT/4_0/ussp3/readme.htm)
describes DirectDraw hardware support and software Direct3D. Neither NT4
OpenGL nor a vendor driver download proves an inbox ICD. [KB296538](https://ftp.zx.net.nz/pub/Patches/ftp.microsoft.com/MISC/KB/en-us/296/538.HTM)
lists XP CD TNT2 including M64 and Ultra, GeForce2 MX and Voodoo3.
It is a multi-monitor list, so omission does not disprove primary support.
The [Rage Pro account](https://www.oocities.org/ziyadhosein/rprow2k.htm)
suggests 5.1.2493.0. Confirm the exact XP SP3 section before credit.
No Vista/7 WIM verified. None supplies a credible native shader model 2
Aero path. [Microsoft graphics model](https://learn.microsoft.com/en-us/windows/win32/direct3darticles/graphics-apis-in-windows-vista).

## Probe profiles and limits

These are reproducible targets for matching rows, not selected defaults.
Numbers are bits per pixel. Recheck masks and stride even at identical depth.

| Profile and PCI | Desktop probes | 3D working set and cost |
| --- | --- | --- |
| S [325](https://www.dosdays.co.uk/media/s3/ViRGE/ViRGE_Product_Overview.pdf) 5333:5631 4 MiB | 800x600x24, 1024x768x16, 1280x1024x8. 1024x768x24 is interlaced in the brief. | 640x480x16 first. High engineering cost, low to moderate potential from small S3d draws. |
| D [375](https://www.dosdays.co.uk/media/s3/ViRGE_DX_GX/ViRGE_DX_GX_Product_Overview.pdf) 5333:8A01 4 MiB | Same targets plus 800x600x32 and 1280x1024x16 timing check. | Try 800x600x16. High cost, moderate potential at best. Share S3d research, verify texture filtering, blend and revision differences. |
| A [Rage Pro](https://www.vgamuseum.info/images/doc/ati/rage/prg-215r3-00-10_rage_pro_and_derivatives_programmers_guide_mar00.pdf) 1002:4749 8 MiB | 1024x768 and 1280x1024 at 16/32, 1600x1200x32 conditional. | Try 1024x768x16. Very high cost, medium to high potential with mach64 register FIFO and bus mastering. Validate setup engine, fog, depth and texture precision. |
| N [TNT2](https://www.vgamuseum.info/images/doc/nvidia/rivatnt2_specs.pdf) 10DE:0028 32 MiB | 1024x768 through 1600x1200 at 16/32, 2048x1536 at 8/16 per Me. | Try 1280x1024x32. Highest cost and batching upside. Validate [PFIFO DMA](https://envytools.readthedocs.io/en/latest/hw/fifo/dma-pusher.html), handles, address spaces, [PGRAPH](https://envytools.readthedocs.io/en/latest/hw/graph/intro.html), multitexture and notifications. |

Two RGB16 buffers plus Z16 need 4,718,592 bytes at 1024x768, already
over 4 MiB. At 800x600 they need 2,880,000. At 1600x1200 a single
32-bit desktop takes 7,680,000 before pitch or cursor, leaving just
708,608 on A. N at 1280x1024 with two 32-bit colors and Z32 needs
15 MiB. Textures, offscreen surfaces and queues take additional space.
Do not equate scanout depth with render target support.

## Local evidence

Owner media, private read-only package inspection under the
[source policy](operations/policy/source-policy.md). Retain observations only.
No third-party source, driver, firmware or image imported or adapted.

- 95 MSDISP has none of the four matches. 98 DXS3 and Me MSS3 select
  S3V for both S3s. Shared S3MM lists modes beyond physical limits.
  Me s3v.dll references DDHAL allocation. 98 DXATI selects ATIR3 with
  atir3hal and atir3d3d (DirectDraw and D3D labels). DXNVIDIA lacks 0028.
- Me ATI_9XAE selects MACXW4_PCI_ENU with ati_ddae and ati_3dae.
  NVMS NV5 copies nvdd32 with both API labels. ATOGLRP9 and RIVATNT
  OpenGL entries are deletions, not positive ICD registrations.
- SP2POEM_EN DISPLAY maps both S3s to s3m. s3mvirge has D3D context
  and triangle dispatch labels. 4749 selects atirage3 with atidrab.
  NV4 maps 0028, nv4.dll imports DirectDraw surface locks. No missing
  label is evidence of missing acceleration. No XP disk was inspected.

## One display, two submission paths

Setup binds the fixed PCI function. Its native driver reports capabilities
to the runtime. Hardware translation sees registers and DMA, never original
API calls. Implement only after validating BIOS calls, VGA decode, device
and subsystem IDs, memory straps, clocks, mode changes and recovery.
No fake capability bits. Preserve existing RunVid recovery during evaluation.

1. The board owns IRQ and DMA through the existing Machine. A selected
   adapter owns VGA, FIFO, cursor, VRAM layout and guest-visible completion.
   Snapshot committed commands and referenced data in device order.
2. Coalesce compatible blits and draws into a bounded host submission.
   Carry explicit pitch, masks, clip, raster op, depth, texture and blend.
   Keep small read-dependent operations on CPU. Test exact ROP, overlap,
   color key, palette, stipple, interpolation and depth against known results.
3. Use D3D11 textures for reusable surfaces. Flush overlapping writes at
   lock, read, visible completion and flip. Direct GPA reads cannot trap
   on demand while mapped. Keep guest-readable VRAM coherent before
   exposing completion, or leave that surface CPU-owned. Count readbacks.
   Reset drains work or discards stale completions before reusing resources.
4. A separately approved guest library could negotiate accelerated calls
   without advertising another monitor. Share final output and resource
   ordering. No inbox driver knows this protocol. Keep current frame
   exchange until upstream supports texture handoff. No zero-copy claim.

For each binding capture provider, service, files, actual modes and masks.
Compare DirectDraw HAL versus HEL caps, perform blit, lock, flip and readback.
Enumerate Direct3D hardware separately from software, create a real device,
exercise textured depth, blending and lost surfaces. Record OpenGL pixel
format, ICD, renderer and actual draw. Require correlated guest commands,
host execution, pixels and clean shutdown. Track exits, calls per batch,
CPU/GPU time, transfer bytes, stalls, frame p95 and input latency. No
performance claims before installed tests. Keep S1 open.
