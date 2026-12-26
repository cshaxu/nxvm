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
