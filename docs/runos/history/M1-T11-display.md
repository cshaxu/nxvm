# M1 T11 Linear display

[Queue](../states/QUEUE.md) and [display gates](M1-T9-execution.md#hardware-and-remaining-bottlenecks).

S1 identify installed driver and source permissions, choose a testable
path or record a precise blocker. No firmware or media changes.
S2 qualify the device and actual driver takeover with VGA fallback.
S3 prove direct page mapping, revoke and reset. S4 compare dirty handoff
against full frames and accept integrated performance. Split on distinct
shared owners. No speed claim before guest and frame verification.

## S1 route selected

Read-only FAT16 inventory of the T8 S19 SP2 OEM x86 disk. BOOT.INI
selects /fastdetect /NOGUIBOOT, no forced /BASEVIDEO. VGA.SYS and
VGA.DLL are present. System32 FRAMEBUF.DLL SHA-256 starts 5da1fe7c3cda,
drivers/VIDEOPRT.SYS e976e26b0c41. Neither file proves a loaded
linear driver. DISPLAY.INF lists other vendors. Do not impersonate them.

Select one optional RunOS x86 video miniport with its own PCI ID,
BAR0 4 MiB prefetchable pixel memory and BAR1 4 KiB MMIO controls.
Preserve firmware VGA. Prove registration, actual mode selection and
System32 framebuf compatibility on a disposable copy before claiming
support. Boot and fallback still require no additions. No external
driver, Microsoft file or media in Git. Reference Microsoft
[VideoPortInitialize](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/video/nf-video-videoportinitialize).
Local MinGW GCC 16.1.0 compile-only probe used ntdef.h, ddk/miniport.h,
ntddvdeo.h and ddk/video.h in order. The initial ntddk header mix failed.
Using the W2K structure size and libvideoprt produced a freestanding native
i386 PE 5.00 importing VideoPortInitialize. Never loaded the probe.
Inventory found the named port entry points. No guest ABI claim yet.

Host candidate uses the Core CPU RAM overlay and existing window frame
storage. Recheck high-GPA direct access independently of provider reads.
A writable mapping does not notify each store. Compare the active image
against the last accepted frame before claiming dirty coverage.

S1 evidence only. Read-only review and governance, no new product inputs.
T10 full RunOS results stand. Reverified preview hash
b32e09591bc0b5a2b108092bc8419efd8442e3a09e499f3df56a155230b12437.

## S2 device admission

Split S2 before guest driver development. P1 admits the Board and
scanout contract. P2 implements the device, tests and receiver. P3
reviews deployment. S3 now owns the guest miniport and actual takeover,
S4 direct mapping proof, S5 dirty frame and acceptance. Keep all original
gates. Preserve routed VGA until an explicit mode request. No new Core
interfaces. The display is a distinct function on bus zero.
