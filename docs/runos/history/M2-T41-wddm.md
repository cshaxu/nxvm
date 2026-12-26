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
