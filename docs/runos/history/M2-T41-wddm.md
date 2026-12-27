# M2 T41 WDDM display and recovery

[Proposal](../proposals/m2-wddm.md). S1 admitted after e7603cd521.

## S1 feasibility

P1 5610efdcb5. Three parallel reviews covered DDI obligations, prior
architectures and local tooling. Coordinator checked the receivers,
existing qualification and [proposed ownership](../design/WDDM.md).
Public documentation informed design only. No external sources, samples,
binaries, vendor IDs or license grants imported. Use original code.
Recheck license, provenance and redistribution before taking any kit.

### Version and proof ledger

| Target | First binding | Evidence still needed |
| --- | --- | --- |
| Vista Ultimate RTM x86 | WDDM 1.0 NT 6.0 exports only | StartDevice, UMD load, desktop, 9Ex render, reset and rollback on build 6000 |
| Windows 7 Ultimate SP1 x86 | Same source and 1.0 first, 1.1 optional later | Confirm actual DDI version and binding on 7601. Verify modes, render and recovery independently |
| NT5 and offline Setup | Existing RunVBE or firmware and inbox drivers | Keep working without the new package. Retain T39 first-desktop evidence separately |

[Microsoft versions](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/introduction-to-the-windows-vista-and-later-display-driver-model)
and [migration](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/migrating-to-the-windows-vista-and-later-display-driver-model)
support a paired kernel miniport and user display driver. The
[display-only entry point](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dispmprt/nf-dispmprt-dxgkinitializedisplayonlydriver)
starts at Windows 8. No dependency on BasicDisplay, a Win8 KMDOD,
Win7-only GDI acceleration or a modern NT version check in hardware.
One shared binary is a test question. Do not infer acceptance by either
loader from DDI declarations or raising the INF version.

[UMD loading](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/loading-a-user-mode-display-driver),
[command submission](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/submitting-a-command-buffer),
[operation flow](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/windows-vista-and-later-display-driver-model-operation-flow),
[segments](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/initializing-use-of-memory-segments)
and [preemption](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/nc-d3dkmddi-dxgkddi_preemptcommand)
define separate obligations. An initialized KMD proves neither Direct3D
nor composition. The [Vista DWM account](https://learn.microsoft.com/en-us/archive/msdn-magazine/2007/april/aero-glass-create-special-effects-with-the-desktop-window-manager)
identifies shader model 2.0 and sufficient graphics resources for full
composition. This does not define a universal driver-load minimum.
Resolve required callbacks against kit definitions, actual queried caps
and both guest traces. Never return success for omitted work.

### Build feasibility

Local read-only discovery found VS Build Tools 17.13.35919.96,
VC 14.43.34808, SDK 10.0.22621.0 and SignTool. Known Kits, WinDDK,
VS and WinLibs locations lack a complete set of dispmprt.h,
d3dkmddi.h, d3dumddi.h, x86 dxgkrnl.lib and Inf2Cat. The current
tools/runos/runvbe.cmake uses MinGW and VideoPort. Keep it independent.
[WDK 7.1.0](https://www.microsoft.com/en-us/download/details.aspx?id=11800)
lists both targets. Availability of compatible build tools on this host,
imports, package trust and installation remain open. Do not bypass policy.
Host GCC has D3D11 and DXGI inputs. One active AMD Radeon 890M
(32.0.21030.2001) was enumerated. No runtime acceleration evidence yet.

Check [Vista ranking](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/setting-the-driver-feature-score),
[Win7 ranking](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/setting-the-feature-score-for-windows-7-display-drivers)
and [kernel signing](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/kernel-mode-code-signing-requirements--windows-vista-and-later-).
Record INF FeatureScore, catalog trust, actual SetupAPI selection and
loaded images. An unsigned lab package may lose to the installed driver.
Separate interactive consent from automatic ranking and distribution.

### Alternatives

| Public reference | Useful constraint | Limit |
| --- | --- | --- |
| [VirtualBox 7.1](https://docs.oracle.com/en/virtualization/virtualbox/7.1/user/guestadditions.html) | Vista and 7 Guest Additions with experimental D3D9 are a relevant precedent | No proof for these exact guests or our driver |
| [VMware SVGA study](https://www.usenix.org/legacy/event/wiov08/tech/full_papers/dowty/dowty-sugerman-wiov2008/dowty.pdf) | Batched commands, resource identities and asynchronous execution | Historical XP rendering study |
| [SPICE QXL](https://www.spice-space.org/spice-for-newbies.html) | VGA handoff and completion-driven reclamation | A 2D remote display does not supply a 9Ex UMD |
| [QEMU virtio-gpu](https://qemu.readthedocs.io/en/master/system/devices/virtio/virtio-gpu.html) | Separate guest operations and host renderer | Linux Mesa examples, [Windows driver discussion](https://github.com/virtio-win/kvm-guest-drivers-windows/issues/591) concerns newer DDIs |

No vendor package substitution. A compatibility implementation of
those devices would add a new hardware and version contract.

## S1 disposition

S1 P2 closes documentation review only. T41 remains open. Prefer one
adapter and paired guest drivers with a narrow real D3D11 hardware
path in T41. Expand via the [remaining queue](../states/QUEUE.md).
No downloaded implementation, production diff, ABI changes, guest
work, performance run, package release or runtime claim. Check the
toolchain first at S2 admission. No guest change authorized here.

### M2 T41 S1 WDDM feasibility and design

S1 closed at P2 after 5610efdcb5. [Audit](../history/M2-T41-wddm.md#s1-feasibility) and [design](../design/WDDM.md) complete. T41 open. No S2 admission.

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T40 S11 P2 e7603cd521 and its task closure row. |
| Admission And Approval | Owner approves S1 research, architecture and remaining M2 proposals only. |
| Objective | Determine the NT6 x86 driver floor, host rendering boundary, tool gaps and dependent gates. |
| Non-goals | No driver implementation, build, image edit, new hardware contract, signed package, GPU or Glass claim. |
| Reference Baseline | [T39](../history/M2-T39-win7.md#t39-closure) and [T40](../history/M2-T40-performance.md#t40-closure). |
| Candidate Proposal | [WDDM](../proposals/m2-wddm.md). P1 admit. P2 audit, design and queue. |
| Files And ABI Surface | RunOS documentation. No runtime, public ABI or frozen changes. |
| Applicable Rules | Reading set, execution, documentation, architecture, coding, source policy, display firmware and performance. |
| Verification | Inspect display, add-on, PCI, toolchain and primary sources. Review alternatives, links, governance, RunOS checks, diff and remote. |
| Expected Markers | Version matrix, real submission path, stop conditions, risk and scope by owner, ordered proposals. |
| Asset Needs | Existing source and records, public documentation. No media access. |
| Reporting Requirements | Separate documented facts, measured history, proposed design and missing proof. |
| Stop Conditions | No unsupported compatibility claim or unapproved implementation. Report blockers before S2. |
| Exit Criteria | Deliver feasibility assessment and plan. T41 remains open until implementation and acceptance. |
| Original Owner Request | 多agent并行深入调研WDDM和GPU虚拟化架构，补齐后续T任务的Proposal，完成架构设计和可行性审计后向我汇报。 |
| Similar-Issue Sweep | Check old miniport, viewport, IRQ, BARs, recovery, NT5 and prior WDDM assumptions. |

## S2 disposition

Admission and both design drafts ef163a9e05. With the owner's license
acceptance, used [WDK 7.1.0](https://download.microsoft.com/download/4/a/2/4a25c7d5-efbe-4182-b6a9-ae6850409a78/GRMWDK_EN_7600_1.ISO)
SHA256 5edc723b50ea28a070cad361dd0927df402b7a861a036bbcf11d27ebba77657d.
Extracted headers, free x86 Vista libraries, BufferOverflowK and Inf2Cat
to a temporary media-volume slot. MSVC 14.43.34808 Hostx64/x86, WDK
headers only, /Zl /Zp8, NTDDI_VERSION 0x06000000. Use kernel DDI 0x1052
(not SP1 0x1053) and UMD 0x000C. DxgkInitialize resolves from displib.lib.
Native 6.00 SYS 5632 bytes, eleven ntoskrnl imports. Windows 6.00 DLL
3072 bytes, no imports, only OpenAdapter (E_NOTIMPL ABI probe).
Inf2Cat 2.6.0.0 Vista_X86,7_X86 passed without warnings, unsigned 1447
byte catalog. CLR v2 failed 0x80131700. Selected CLR v4 with legacy
activation locally. INF F6, expect FF unsigned on Win7. No binding,
signature, installation, execution or ranking win claimed.

GCC x64 16.1 -O2 -std=c11 -Wall -Werror with d3d11, d3dcompiler, dxgi
and dxguid. Physical AMD 1002:150e FL11_0, no software or remote path.
Reversed culled winding after 2073600 mismatches. Eight 1080p RGBA8
draws, 16588800 pixels correct. QPC ms init 166.687, ready 177.027,
first submit to map 15.429, next seven median 1.335. Individual medians
submit 0.403, wait 0.738, map 0.150, verify and unmap 6.409. GPU draw
0.234 and copy 0.471 without disjoint. Do not sum medians.

### M2 T41 S2 and S3 Toolchain and configurable display memory

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S1 P2 ada355a3f3. S2 precedes S3, owner authorizes both and combined delivery. |
| Admission And Approval | Independent x86 and GPU probes, common 2 GiB and 256 MiB defaults, all integer VRAM sizes from 16 to 256 MiB. |
| Objective | Prove toolchain and renderer feasibility, deliver memory profile and evaluate S3 queue prototype against actual prerequisites. |
| Non-goals | No installed driver change, Direct, OS detection, full WDDM or acceleration claim. |
| Reference Baseline | S1 design and [T40](../history/M2-T40-performance.md#t40-closure). |
| Candidate Proposal | [WDDM](../proposals/m2-wddm.md). S2 P1 admit and integrate drafts. Record probe results. S3 Shared, RunOS and release by owner then evidence. |
| Files And ABI Surface | RunOS, shared SVGA hardware, firmware, matching tests and manifests, preview, design and history. No frozen changes. |
| Applicable Rules | Reading set, execution, architecture, coding, source policy, performance, display firmware, WDDM. |
| Verification | Targeted probes then one affected Windows delivery after code completion. RunOS integrations, installed Win2000, XP, Vista and Win7 Overlay serial, timings and exit. |
| Expected Markers | Honest package and hardware proof, usable sizes, BAR alignment, unchanged disks. |
| Asset Needs | GPU probe build/current/runos/gpu/slot-0 32 MiB. Media volume private .test-wdk41 and .test-t41 slots only. Clean owned files after exit. |
| Reporting Requirements | Record gaps, memory semantics, performance, code size and release. |
| Stop Conditions | Unavailable kit blocks its proof, not independent memory work. No false closure. Stop on media mismatch or O below 275 GiB. |
| Exit Criteria | Audit S2 and S3 independently. Carry unproven work visibly. |
| Original Owner Request | 落实2GB默认内存和256MB显存，保留4GB，显存允许配置16MB到256MB之间的任意数值。 |
| Similar-Issue Sweep | PCI, firmware, DMA, VBE, enhanced driver and legacy profiles. |

## S3 disposition

S2 P2 2ac216e7af preserves the independent host harness. S3 exercised
its single outstanding 32-byte draw, live target, pitch, rows and ordered
fence. All 32 single-byte mutations, a stale target and replay rejected.
Eight alternating draws, same pixel count, zero errors. Init 186.792 ms,
first 16.984, remaining median 1.134, CPU verification median 2.407.
Only host event completion and resource release proven. A guest IRQ
needs an assigned control BAR, KMD and a real fence consumer. Carry
transport and ISR proof into KMD bring-up before accelerating commands.
No dummy interrupt, new guest ABI or WDDM device enabled.

Shared P1 2c4eeb7017, PC P2 a9b1fc2d43 (13 receivers), RunOS P3
665aafa188. Unchanged frozen trees. Memory defaults apply on omission.
Accept 1024, 2048 and 4096 MiB RAM (3584 low at 4096) and 16..256
whole MiB VRAM. Allocate exactly the requested bytes, round only BAR0.
At 4096/129 SeaBIOS assigned 0xe0000000 with 256 MiB aperture and
VBE reported 129 in both fixture access modes. Also exercised 17 and
77 MiB. Saturate legacy page counts and check bank bounds. Compiled
the separate RunVBE package including the NT5 register-only fallback
mapping limit. No installed driver update.

Shared-impact Windows delivery from 6b04ecf046, RunOS integrations only.
First failure caea46b9 (75.328 s) included wrong PCI test profile and
a transient Machine failure after correct memory markers. Changed test
input prevented resume. Second 7e3dae46 (91.083 s) exposed stale 1 GiB
CMOS assertion. Corrected to 7F00. bf369635 (62.358 s including build
13.072 and publication 0.345) saw DOS reset 1882 ms versus 1000 ms.
Unchanged recovery 68434484-a205-4fed-a254-ba4392b89e8f passed in
18.630 s, 619 total including 22 integrations. Keep timing variability
open, no threshold relaxation or confirmed root cause.

### Installed systems

Preview 0.1.0018 SHA256
44eddb7e67b897132e5d8c7f1e261162f8041b7dbdf3f885a493c17a8014b675.
Serial single VP NAT Overlay. Default 2048/256, PCscsi NT5, LSI NT6.
QPC from process creation, Ctrl+Esc at least 400 ms after taskbar,
first menu image sampled around 100 ms cadence. Process CPU to that
sample. X at taskbar plus 20 seconds to status zero, excluding dwell.
One release sample each. Host busy sampled before launch, no control run.

| Guest | Busy % | Bar s | Start s | CPU s | X to exit s |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2000 SP2 | 47 | 11.092 | 11.720 | 8.969 | 0.422 |
| XP SP3 | 42 | 7.488 | 8.105 | 7.016 | 4.077 |
| Vista RTM | 31 | 19.834 | 20.574 | 18.969 | 6.239 |
| 7 SP1 | 23 | 16.237 | 16.877 | 15.938 | 4.149 |

2000 had a wizard. A separate diagnostic Overlay identified USB Serial,
not display. Cancelled, maximized to 1280x649 and exited. No registration
or driver installation. Very short first exit is not proof of S5 timing.
Older Win7 2 GiB observations 14.582 and 16.054 to Start. This one is
0.823 to 2.295 s slower. Background contention persisted even after
waiting 270 s before Vista. No causal VRAM delta, parity, Windows
usable-memory reading or tail latency claim. Keep startup debt open.

All four SHA256 and modification times matched after exit. Removed both
temporary slots. Retained receipts and build caches. O free 276.16 GiB
after cleanup. Against ada355a3f3 excluding manifests: RunOS production
+58/-21, tests +233/-7 including the independent 206-line probe. Shared
hardware and firmware +79/-38, tests +53/-4. Preview +880 bytes.
Product validates textual sizes and owns allocation lifetime. Board owns
PCI alignment, chip owns byte limits, firmware consumes the capacity.
No OS selection or graphics runtime dependency in the product. Preserve
the cumulative eight-gate audit for T exit.

### S4 development checkpoints

P1 86266aa5e1. The WHP BAR exercise uploads RAM through the PCI DMA
authority, compares framebuffer bytes and checks the completion fence,
IRQ and simultaneous pending bits. This is a transport test only.
The independent x86 WDK build selects the target DDI and matching
displib. A user-mode allocation test substitutes only the pool and
exercises width, page rounding, capacity, overflow and release.

Win7 SP1 Overlay selected the development INF. The Vista-targeted
combination returned C0000059 from DxgkInitialize and Code 37.
Synchronizing just the build macro did not remove the error.
A scratch callback diagnostic explicitly rejected unsupported operations.
Its first stage logger reused the service Start value in that Overlay.
Discarded the Overlay and confirmed Start remained 3 on the next run.
With the Win7 kit target and real callback subset, registration returned
zero, the port was C070, BAR3 FEBFD000, and both aperture and negotiated
capacity were 10000000 hex. Child enumeration received 38 hex bytes.
Observed StopDevice and Code 43. No confirmed QueryAdapterInfo record.
The trace records PASSIVE_LEVEL only. No claim about callbacks at higher
IRQL, a working WDDM desktop, acceleration or performance. All installer
and trace instrumentation is external to the driver sources.

Vista RTM Overlay with WDK 7.1 Vista displib and DDI 1052 returned
C0000059 and Code 37. Changing just the DDI revision to 1053 gave
InitStatus 0, the same BAR and capacity readings, RequiredDmaQueueEntry
16, and 56 child bytes for 56 required with the internal output.
StopDevice and Code 43 followed. The final CMake script selects 1053
for Vista and 2005 for Win7 independently of the OS build target.
Rebuilt both x86 miniports and passed both allocation checks. The
standalone allocation test first required CRT security cookie symbols.
Moving the test fixtures to static storage resolved that link without
disabling compiler protection.

The one-upload transport does not yet satisfy Windows scheduling.
Keep S4 open with S5 resource handling and S6 runtime registration.
Do not sign or publish the incomplete package. The development INF
now attaches settings directly to DDInstall. The
[UMD installation requirement](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/loading-a-user-mode-display-driver)
remains open. No evidence yet that this alone explains Code 43.

The next development build reserves the requested number of slots at
StartDevice. It sends one transfer at a time. The 24-byte request no
longer embeds a guest fence. The hardware count advances after a real
transfer. The driver retains the Windows submission ID until its final
packet. Paging currently supports upload from low, page-aligned MDLs.
No claim for fill, eviction, full scheduling or preemption under load.
Both target builds passed host-run x86 tests for MDL splits, bounds,
queue exhaustion, FIFO, preemption state, duplicate completion and
counter wrap. The test pool first failed when the slot size changed.
The first ISR build after adding preemption failed declaration order.
Corrected both and repeated the affected checks. The real WHP BAR
test passed again with the 24-byte protocol.

Win7 SP1 with this queue requested 32 slots, reached the post-reserve
capacity marker, and reported the same 56 of 56 bytes on the internal
output. StopDevice and Code 43 persisted. SetupAPI selected Install and
processed AddReg. An Overlay reboot with DxgKrnl/Diagnostic enabled
yielded no readable events. Keep the actual PnP rejection unresolved.
The standalone Vista and Win7 SYS builds are 12288 and 12800 bytes.
These are development builds only. Do not compare diagnostic boots to
the accepted preview or infer an accelerated desktop from registration.

### S4 P2 development evidence

The owner expanded T41 to require hardware-backed Aero Glass on both
NT6 guests. Planning commit 461a73f169. S4, S5 and S6 share bring-up.
No installed VHD writes or preview refresh during this investigation.

- Built Vista and Win7 x86 drivers, including a private adapter
  version/capacity query and a display-format-only UMD. Device creation
  in the UMD is explicitly unavailable. No advertised shader model.
- Win7 Overlay with UserModeDriverName still returned Code 43.
  IRQ vector 92h was present. A 56-byte child query went straight to
  stop, remove and unload. A VGA registry hint plus a polled connector
  did not cure it. InstalledDisplayDrivers with a partial callback
  table also stopped before adapter caps. No inference of a missing IRQ.
- A scratch-only expanded callback table returning not-supported for
  unimplemented calls reached one caps query, two segment queries,
  35 modality enumerations, three create/destroy device pairs and
  no VidPN commit. The boot logo stayed visible until guest shutdown.
  An earlier trial with automated typing stopped with Machine status 4
  (clock 4). No evidence establishing its trigger. Diagnostic data came
  from the KMD over the existing trace port, not the published preview.
- The first guest check imported a UCRT DLL absent on Win7. Relinked
  without CRT. The fallback desktop reported DWM disabled. This check
  requires an actual D3D9Ex hardware device, enabled composition,
  nonopaque colorization and reversible visible background changes.
  Thumbnails, GPU execution and recovery remain separate gates.
- WHP BAR guest now submits upload, fill and readback, observing
  interrupts and serial progression. Fixed the harness that expected
  only one yield and retained the terminal HLT and pixel checks.
  Both x86 builds passed backing-store direction, bounds, queue and
  cancel/reset tests after removing a test-only CRT memset dependency.

### NT6 scheduler investigation

On the Win7 development Overlay a Patch/Present/Render-only probe
still stopped after the child query. With the extended diagnostic table
and explicit identity-only rotation and scaling, 208 callback records
included 35 path updates and three device pairs but no context.
After setting [MultiEngineAware](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/d3dkmddi/ns-d3dkmddi-_dxgk_vidschcaps)
and excluding unsupported same-screen blits, the system and GDI devices
each got a context. Two allocations were opened. A negative paging Patch
was followed by reset and Windows recovery. The scratch Overlay was
discarded. Full callback requirements have not been isolated individually.

The development wire format is now 36 bytes with rows and both pitches.
The WHP guest verified upload, fill, two-row copy with different pitches
and readback. Both x86 builds checked patch bounds and placement as well
as insufficient patch space. Windows then reached paging fill, patch,
submission, DPC, describe and discard, followed by another reset.
No desktop or performance credit for this result. The earlier 24-byte
layout is historical and has never been a released interface.

Handling discard of a linear allocation without emitting DMA removed
the observed reset at that point. In 333 trace entries before power-off,
three system desktop attempts made three fill / patch / submit / DPC
sequences and three descriptions. All six allocations were closed and
freed. Each describe was followed by three source and target negotiations
before discard. No CommitVidPn, UMD private query or DWM presentation.
The screen was black, and normal X shutdown delivered monitor and
adapter power callbacks. All four input VHD hashes and mtimes matched
the pre-test inventory. Diagnostics are not a user-installable package.

The Win7 trace described an 800 x 600, 60/1 A8R8G8B8 primary (0x15).
Adding that format alongside X8R8G8B8 reached CommitVidPn, source
address, visibility and a desktop blit. A fragmented 1024 x 768
upload returned insufficient DMA buffer per physical run. The log
ended after 770 submissions and 769 DPCs, then Windows recovery.
No assertion that the last fence caused the reset. The development
device now consumes a bounded list per submission with one ordered
completion. The WHP guest verified single, paired and empty lists.
Both x86 targets passed single-record multipass and two-record MDL
tests, including a discontinuous final page.

Win7 then issued seven paging calls for 768 physical runs. Nine
submissions in total produced nine DPCs before a nonpaging Patch with
flags zero. The debugger screen showed VIDEO_SCHEDULER_INTERNAL_ERROR
0x119 parameter 3. The initial implementation required the Present
flag, so it rejected this relocation before checking the records.
Regression tests now exercise the same validated patch list with and
without the hint and reject a truncated address.

A subsequent nonpaging Patch had two fixups for 36 bytes. All 198
submissions observed at the next checkpoint had matching DPCs, but
only 12 Patch calls and the desktop was black. Present must encode
already-resident addresses as well as producing relocation records.
After adding that path Win7 showed a working desktop and console
(251 presents, 262 submissions and 262 DPCs at the probe checkpoint).
Glass probe returned HAL 8876086C, DWM 0, opaque 1, visible 0.
The diagnostic driver used temporary callback tracing and an external
monitor description. No Glass or performance credit.

Non-instrumented development builds, Win7 SP1 x86 Overlay with the
internal monitor, reboot following installation. Win32_VideoController
reported RunVBE WDDM development adapter, ConfigManagerErrorCode 0,
CurrentHorizontalResolution 1280. Explorer and the command prompt
rendered. The interactive Glass test again reported 8876086C for the
D3D9Ex HAL, DWM 0, opaque 1, visible 0. Window X exited normally.

Vista Ultimate 6.0.6000 x86 Overlay used the separate Vista WDK
build. After restart, Win32_VideoController reported the same adapter,
ConfigManagerErrorCode 0 and width 800. Welcome Center, pointer and
console rendered. HAL 8876086C, DWM 0, opaque 1, visible 0. Window X
exited normally. Both runs used the development executable, 2048 MiB
RAM and default 256 MiB VRAM. No boot or exit timing claim from setup
restarts. Neither result proves mode recovery or a render device.

A Win7 scratch UMD trace restricted to glass.exe recorded successful
private adapter query followed by GetCaps type 13, size 0x130
(D3DDDICAPS_GETD3D9CAPS). Direct3DCreate9Ex succeeded, adapter count
one, GetDeviceCaps 8876086A and HAL CreateDeviceEx 8876086C. No UMD
CreateDevice entry. The first failure is missing render capabilities.
UMD device creation, KMD render translation, actual accelerated resource
and shader execution and both DWM proofs remain open. The existing
offscreen hardware fixture alone cannot justify advertising these caps.

Overlay runs only. The four media hashes and modification times
matched their preflight inventory after the paired desktop tests.
The final Win7 trace also used Overlay and left its mtime unchanged.
All VM processes exited. Removed 712859883 bytes including kit and
cabinet copies, probes, traces and test images. The S4 owner retains
124648966 bytes of extracted build inputs and reusable staging tools
in the approved scratch slot for the next driver build. Remove at S4
handoff. No preview or installed driver update.

### Kernel draw transport

On Win7 SP1 x86 Overlay, a first setup window disappeared with host
Ctrl+C before confirmation. Discarded, no result. On a fresh Overlay,
the WDDM driver accepted three real D3DKMTRender submissions after
restart. Filled a 64 by 32 destination and a 16 by 12 subregion of
a 32 by 32 source at (3,7). Copied that region to (5,8), locked
the destination via Windows and verified every pixel including the
outer area. Zero errors out of 2048. X exited normally. The guest
test was subsequently extended to use the UMD callbacks. This first
result covers only the kernel path and the virtual device's 2D engine.

The next Win7 SP1 Overlay used the linked RunUMD DLL and supplied
adapter, context, allocation, render, lock and unlock callbacks through
the Windows kernel thunks. The guest test reached ColorFill, bound
the source as a render target, cleared a subrectangle, copied with
Blt and read the destination by pitch. verify(copy.hDstResource)
returned 00000000. This is a DDI test with real kernel submissions.
The same session's glass.exe reported Direct3DCreate9Ex 0, one adapter,
GetDeviceCaps 8876086A, HAL 8876086C, DWM 0, opaque 1 and visible 0.
No host GPU execution in this transfer. Real runtime capability checks
remain separate. Normal X exited.

The same DDI test passed on Vista Ultimate RTM x86, 2048 matching
pixels. Direct3DCreate9Ex 0, one adapter, GetDeviceCaps 8876086A,
HAL 8876086C, DWM 0, opaque 1, visible 0. X exited normally.

### Hardware clear checkpoint

BAR3 operation 6 accepts a single rectangle. Machine submits a BGRA
render-target clear on D3D11 hardware only. No WARP or CPU fallback for
this operation. An event query and nonblocking staging map precede
per-row publication. The original GDI fill, copy and paging operations
remain separate. Test transfer.exe was staged as check.exe. Win7 SP1
Overlay returned verify(copy.hDstResource) 00000000 from the same
2048-pixel check. This uses real hardware clears and a virtual 2D
copy, not a textured shader draw. The WHP BAR check also passed
withdrawal of decode before completion, no early fence and unchanged
destination. Development SHA-256 values follow.

    runos.exe 49f93327ba8a9f29eee15ed3091347e4f4735f296d50721cf42daa5f9dfa18c4
    runwdm/vista/runwdm.sys e731faf0312c325524d5e4ffc4daa3f8191b3822ea380af793391d96d8b7db65
    runwdm/vista/runumd.dll eb5d15dd08fd1d68e22b1ddab9dd18c9e16d75152db20d69ca22d6db540d2d4c
    runwdm/vista/transfer.exe 629a325ad8152415035ea72b748eda6494b1483a28fc4a341e2c72157c1f0939
    runwdm/win7/runwdm.sys 831f9f35ebb4ec440226ae5c0adcd5f7afe0117f1dd1421a189c978e9dc3126d
    runwdm/win7/runumd.dll 78dcf3068039f2117c3121e9f5ed3bad38c612d54256573cf5cb778453f5457a
    runwdm/win7/transfer.exe 7967bfc31f9ad59e0961dd062a423a5e039ae9aaae99dcb52165229e0e181609

Vista RTM x86 Overlay also returned 00000000 on the hardware-clear
path. On both systems glass.exe still recorded Direct3DCreate9Ex 0,
one adapter, GetDeviceCaps 8876086A, HAL 8876086C, DWM 0, opaque 1
and visible 0. Both X shutdown paths exited. No shader, Direct3D
device or composition claim. Loading the staged DLL in a DDI test
does not exercise Direct3D runtime validation. Current test scope
is functional. No comparative throughput or cold-start inference.

The final four VHD SHA-256 values and modification times matched
preflight. Cleared 14454238 bytes of scratch images, binaries, captures
and temporary network data after both VM processes exited. S4 retains
125413130 bytes for the paired toolchains (including user mode import
libraries) and reusable launch/packaging helpers until S4 handoff.

### Win7 texture and vector submission

Development only, SP1 x86 on the existing Overlay, 2 GiB RAM and
256 MiB display memory. First, the point stretch operation passed a
two-colour subrectangle with different pitches. A temporary UMD
trace from glass.exe saw D3D9 caps (304 bytes), format and query
counts, gamma caps and format data (40 bytes). There was no
CreateDevice callback. These queries alone do not identify the reason
for rejection.

The next revision lowered a bounded set of vertex and pixel instructions
to register operations. A 36-byte header and 3240-byte payload fit a
single command page. A dedicated x86 DLL test exercises OpenAdapter,
context creation, truncated programs, incorrect operand indices,
unsupported instructions and teardown without a VM. Both target packages
passed that and the kernel allocation fixture. Initial build errors on
MAXULONG, the CRT copy import and the test security cookie were resolved
using the Win32 width constant, the x86 copy intrinsic and the WDK
security startup library. No stack checks were disabled.

Win7 check.exe subsequently returned zero. A four-vertex strip sampled
the source at (3,7), removed the green channel using a guest constant
and wrote to (0,20). All 2048 pixels matched, including the neighboring
1:1 copy, stretch, preserved alpha and untouched target. The test uses
actual UMD callbacks, kernel allocations, scheduler submissions and host
D3D11. It bypasses D3D9 runtime device creation. On the same boot,
glass.exe returned GetDeviceCaps 8876086A, HAL 8876086C, DWM 0,
opaque 1 and visible 0. The VM exited via window close. No performance,
full shader model or Glass claim.

    runos.exe d97e70c8c852bc04787fc63875b6e8aa6dc699a9ce2a5837830b6f59d82f11bc
    runwdm.sys e97ba9036583d51e68053fad0fa5e624863d1af5da63b7933ff91ab54de1b1a8
    runumd.dll b4ff040df60c23ca2aace5afddc43e453edd2af486b6d420e622c1525202658b
    transfer.exe c9658229e0f838215b98b7958856663685cec2f89fd4838589d78afbb8eb8b52

A later Win7 diagnostic added texture and accelerated format flags
for the implemented operations. Queries reached the 40-byte format
table again and did not reach CreateDevice. Format selection alone
does not solve HAL initialization. The traced package exited normally.
The [feature-level reference](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/required-direct3d-9-capabilities)
lists requirements beyond this path. It is not a trace of the
internal Windows 7 adapter acceptance test.

The next x86 DLL test distinguishes runtime resource and device
handles, checks undersized allocation metadata and verifies one
release on the original resource. The first fixture compared against
the device handle and failed at line 36. Using separate identities
fixed the test. Both packages passed. This does not demonstrate
cross-process sharing in DWM. The shared test entry initializes the
security cookie before exercising the UMD. No issued disk changes.

### Win7 blend and vertical blank development

Added render, sampler and clip state within the existing draw payload.
The guest fixture submitted another strip over its first result, enabled
source alpha, restricted writes to green and clipped a six-by-six region.
The first run matched all 2048 pixels including green 34 for source
68 at alpha 128 over zero. Unsupported factors, inverted scissors and
anisotropic filtering were separately rejected by the x86 DLL tests.
The system 9Ex adapter reported 1280 by 1024 format 22. Windowed XRGB,
ARGB texture target and GetDeviceCaps all returned 8876086A.

VSync follows the existing scanout deadline, including while halted.
Extra input samples do not assert it. Masking clears the pending bit.
The KMD checks VSync separately before retiring any DMA fence. The BAR
and scanout checks passed. On Win7 the next build passed the pixel
fixture and 30 successive D3DKMTWaitForVerticalBlankEvent calls in
484 ms by guest GetTickCount after the initial edge. This is not a
measurement of distinct desktop frames. HAL remained 8876086C and DWM
remained disabled. Both VMs exited via X. No new Vista runtime claim.

    runos.exe 4a671e95b198409704ddde63416d8ade08168ee107f982b38264717f04d214fd
    runwdm.sys 17c82397d0a0322e2e454c66d5dbabbea9c5782ca606f8f2a553dcea99ef702f
    runumd.dll cee66845ad0c88f10e21be5cc30721e7cc2407431e46bb978781c9527bbef64c
    transfer.exe f291f2f6b23a8d94c41833232cbe63ca340929c8ed6ece96c5fd01b65e77775a

The subsequent 9Ex probe also requires two distinct texture draws,
constant changes, pixel readback and successful PresentEx before
crediting HAL rendering. That probe compiled but awaits a usable HAL.

### Win7 geometry and viewport investigation

The triangle dispatcher now splits lists and fans and advances strips
in pairs. Checked 16-bit indexed input with a negative base, invalid
negative effective index, packet counts and allocation ordering in
both x86 packages. Raising the geometry limits and grouping ARGB with
XRGB still left the system HAL unavailable before device creation.
No shader-model certification follows from direct UMD draws.

The installed legacy adapter displayed the taskbar in 664 by 521.
With the development driver Windows reported 1280 by 1024 even when
maximized to 1280 by 649. The driver selected a fixed preference
and ignored viewport IRQs. Enabled the independent viewport bit across
VSync mask changes, coalesced delivery through the existing NT worker,
and added active and requested timings to both ends of VidPN.
The first attempt still selected 1920 by 1080. A maximization reached
the registry as 02890500 but RunGuest was absent from tasklist.
Launching the existing Startup copy by hand left it running but
restoring the window did not resize the desktop. The next package
publishes the initial snapshot on start and enumerates modes in the
guest probe. All installation trials used disposable overlays.

Win7 SP1 then started RunGuest automatically. EnumDisplaySettings
listed the five standard geometries and 664 by 521 at 60 Hz.
GetAdapterDisplayMode confirmed 664 by 521, format 22. The taskbar
was fully visible. Maximizing left that desktop centered in the
1280 by 649 window with black borders. A minimized window returned
no pixels, so stale screenshots were discarded. After restore the
command output confirmed a live helper and no 1280 by 649 entry.
A separate Overlay repeated the observation with a helper that could
request SDC_FORCE_MODE_ENUMERATION on DISP_CHANGE_BADMODE. That change
was removed. No return-code trace proved which branch it took.
Both guests exited via WM_CLOSE. Neither a runtime resize nor Glass
is accepted. Next isolate monitor and VidPN refresh in the KMD.

    Win7 runwdm.sys 1ce30a0f5221c2f269384b133dbdae446e3fcace0e4fce2582d70abb0c7e1e73
    Win7 runumd.dll 1edac10499c3bb63fe0541b6b54b0608c7f1fbf469130a94414c11471cacf356

### Win7 viewport and HAL boundary

The raster viewport is independent of the host window. ABI 5 adds the
D3D9 viewport and depth range to draw records. The host rejects invalid
extents and uses viewport pixels for the half-pixel adjustment. Added a
third pass at (1,3), 32 by 16, clipped in surface coordinates. The
x64 BAR and scanout checks passed. x86 test linkage initially failed
on the missing floating-point marker, then its duplicate. Both test
programs now share the marker in their common startup object.

Win7 SP1 Overlay passed all 2048 pixel checks, including the new pass.
30 vblanks took 500 ms in the guest. The scratch-only instrumented UMD
reported the implemented vertex and pixel program versions with the
actual 32 constants and 12 temps for runtime diagnosis. This was not a
full shader certification. CheckDeviceType, CheckDeviceFormat and caps
still returned 8876086A before device creation, CreateDeviceEx 8876086C,
DWM disabled. No diagnostic flags were promoted into release code.
No Vista or full qualification claim. The guest exited normally via X.

    runos.exe c4b5a3c7c4d43e8db2edb90f597706a39d4a9671b46c5a9865a0747963d4ea2a
    runwdm.sys 7761c4a43677bd6101a78e8db8c3ca6001728d701b8792dfb62f81c0f5190428
    diagnostic runumd.dll f3c4e6cadb7ef60f898be1681c4ec62365573aee39d7e257f1db63b545edf3f6
    transfer.exe 6061c0748a5a4c702b763b78f9053717440fdac8cb98af69d0eab930ce50478d

### Ordered event query

Added the D3D9 event query type. Each End queues one private pixel
write after prior work. The guest reads fence readiness with a
nonblocking allocation lock. The busy test expects S_FALSE with no
success value. Negative tests reject Begin and unsupported query types.
Large automatic initializers first introduced unresolved memset in the
freestanding build. Explicit buffer initialization fixed both failures.
The two NT6 packages passed the local x86 tests. Win7 SP1 Overlay then
returned zero from the real kernel transfer fixture, including successful
event read and release, all pixel checks and 30 vblanks in 500 ms.
No debug caps in this package. GetDeviceCaps and format checks still
returned 8876086A and the 9Ex HAL returned 8876086C. DWM remained off.
The initial desktop was 664 by 521. X exited the process successfully.

    runwdm.sys 3854a101b74692be84be7c86abb5deebd8176d10e67049e5c87e8c0fe0ffc78d
    runumd.dll 49eca1fc95e84798a6e307dc746348b5aa8a2f2e2adcc3a21d20caa310537046
    transfer.exe 01b93694b7371867037e489cb8e37136b5a5e80bbe66e5e21829e5cd30da18b5

Both Overlay rounds closed their processes. The two scoped cleanups
removed 10,044,552 and 10,230,798 bytes. T41 retains 125,413,130 bytes
of extracted build inputs and test helpers through adapter development.
No installed image or preview was updated.

### Basic display development after replanning

P3 02aa35d7c9 assigns public 9Ex runtime support to T42 and Glass to
T44. Preserve the bounded renderer and real transfer path. The basic
package must not advertise a 3D display format or a usable 9Ex HAL.

Vista RTM x86 Overlay previously recovered in safe mode after a 0x116
display timeout. A development host recording BAR activity reached
the desktop with over 600 acknowledged completions. The paired transfer
returned zero with 30 vblanks in 484 ms. These facts do not exclude a
timing fault. No timeout was changed. Taskeng reported c0000374 and a
later Vista boot reported sidebar c0000005 in DDRAW.dll after removing
the incomplete HAL capability declaration. Keep these separate from
the earlier offscreen diagnostic. No dumps were collected.

The Vista helper initially changed 800 by 600 to 1280 by 649 but
received DISP_CHANGE_BADMODE on restore. The same 664 by 521 request
worked after monitor discovery. Publishing the size from successful
monitor mode enumeration instead of immediately after hotplug let
ChangeDisplaySettings return zero in both directions. This observation
used a diagnostic helper and does not establish timing percentiles.

Vista RTM x86 Overlay after rejecting unsupported adapter interfaces:
RunWDM running, DHCP 10.0.2.15, Sidebar visible, latest application
event 1000 was an earlier LoadPerf event. No taskeng or Sidebar dialog.
Paired transfer returned zero and 30 vblanks in 500 ms. This is a
functional observation, not proof of the cause of earlier user-mode
failures. RunGuest without tracing switched between 664 by 521 and
1280 by 649. X ended the process with code zero.

At 10 MHz host QPC, key post to visible X in the guest command window
(20 keys) was 23.40 ms p95, 25.04 ms maximum. Alternating maximize
and restore to the Start icon at the target position (20 changes)
was 534.05 ms p95, 535.91 ms maximum. This visible landmark cannot
prove whole-frame completion. The first harness used the wrong window
state and failed to detect its first glyph. The measured run started
with a cleared prompt at the verified restored size.

A two-size cache avoided some hotplug calls but did not improve the desktop visible response. In 20 transitions the first took 486.14 ms, p95 was 516.37 ms and the maximum was 1033.96 ms. Removed the extra cache. X returned zero.

Win7 SP1 Overlay with the retained driver reported RUNNING, transfer
exit 0, 30 vblanks in 500 ms and NAT 10.0.2.15. RunGuest followed
the client across maximize and restore. At 10 MHz QPC, 20 typed glyphs
were 29.33 ms p95 and 39.12 ms maximum after correcting the first
missed glyph coordinate. The first resize predicate also matched blue
wallpaper on restore (4.47 ms). Reject that series. Requiring two
distinct Start icon colors at the destination gave 449.77 ms p95 and
494.85 ms maximum over 20 changes. Neither guest met 200 ms.
WM_KEYDOWN messages lacked actual modifier state. With RunOS in the
foreground the keyboard chord changed the client from 996 by 781
physical pixels to 1920 by 1080 and back. X exited with code zero.
No installed guest image changed. Restart in Overlay includes a mounted
driver floppy and does not establish a no-media cold boot measurement.
