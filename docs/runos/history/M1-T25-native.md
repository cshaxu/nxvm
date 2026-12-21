# Native display and device qualification

## S1 display first inventory

P12 [firmware, NT6 and resize design](../etc/display-firmware.md) delivered for review. P11 [automatic first desktop](../proposals/m1-native-devices.md#automatic-first-desktop) required alongside automatic driver binding. P10 [NT4 and 9x setup](../etc/rage-pro-pci.md#nt4-and-9x-setup) reviewed. The owner permits replacing RunVid and reinstalling existing samples. No disk action this round. P9 [Rage Pro PCI](../etc/rage-pro-pci.md) confirms both inbox packages. Prioritize 4749 for M1 feasibility pending live proof. P8 [four native 3D candidates](../etc/fixed-function-gpu.md) reviewed at owner request. Keep 765 first for Setup and Rage Pro PCI conditional for native 3D. P7 [classic game transport](../etc/trio64v-plus.md#classic-game-acceleration) evaluated as a future option. P6 [765 selection and extension](../etc/trio64v-plus.md) delivered for review. P2 4dd6f8c8e completed media review. P3 [selection report](../etc/gpu-virtualization.md#s1-virtual-gpu-selection) delivered for review. S1 remains open for installed binding and workload evidence. No new guest trials, product change or speed claim. T24 preview unchanged, SHA-256 7520fdf351b7902c8c6661c5b3993e4920ac55d8bb2eb6c0ac52b0ac688e2628.

| Field | Required record |
| --- | --- |
| Identifier Mode | New. T24 closed at 02124a681. T25 S1 P1 admission and research review. |
| Admission And Approval | Owner expanded S1 to cross-version inbox coverage, storage-independent graphics and GPU virtualization architecture. |
| Objective | Identify stock display paths shared by SP2 and XP SP3 x86. Trace the current desktop before choosing an adapter. |
| Non-goals | No PCI impersonation, WDDM implementation, new ROM, driver import or persistent disk change in S1. |
| Reference Baseline | [S14 delivery](../history/M1-T24-execution.md#s14-delivery), T21 display and T23 devices. |
| Candidate Proposal | [Native devices](../proposals/m1-native-devices.md#display-decision-ledger), [GPU research](../etc/gpu-virtualization.md). |
| Files And ABI Surface | P1 runos packet and research. P2 [media audit](../etc/gpu-virtualization.md#s1-media-audit). P3 architecture and selection report. P4 supersedes disk-based selection. Track the existing diskless PCI gap for S2. Owner requested P5 [per-system feasibility](../etc/gpu-virtualization.md#s1-feasibility-by-operating-system) of multiple adapters with one output. Research only. Retain binding inventory and measurements as pending S1 work. No public API change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, source policy, architecture, coding, hardware, performance and preview rules. |
| Verification | P1 through P12 four documentation checks, RunOS structure, links and diff. For S1 check installed guests serially, inspect setup media read-only and verify matching identity, service, current mode and fallback. Only RunOS integrations. |
| Expected Markers | PCI resources, provider, service, active files, pixel path, IRQ, DMA, input and power. |
| Asset Needs | Five approved assets only, installed disks on Overlay, no copies. Maintain 275 GiB free. |
| Reporting Requirements | Per guest report evidence tier, gaps, timings, build cost, source and test size. |
| Stop Conditions | Ambiguous identity, media risk, unapproved source, incompatible resources or lost VGA recovery. |
| Exit Criteria | Complete S1 inventory on both guests and record comparable workloads and an evidence-backed adapter plan before S2. |
| Original Owner Request | Admit T25 and audit GPU virtualization research with graphics first. |
| Similar-Issue Sweep | Separate installed customization from offline matching on both guests. Check boot, Setup, recovery, desktop and shutdown. |

P13 inventory decision after 7d66c9ebd. Reused [T23](M1-T23-xp.md)
binding and [T24](M1-T24-execution.md#s14-delivery) serial Overlay
observations without rerunning controls. Both installed SHA-256 values
match T24 S14r preview.log (XP b504bce0, SP2 d91ff6f8), not the earlier
XP 9095f5b9 sample. No new live inventory or timing. Both use the
RunOS 5255:0004 RunVid service with framebuf, BAR control and linear
800x600x32, not stock ATI. SP2 RunVid 1.1 path and XP 1.2 with manual
mode selection are custom controls. Retain T24 input/menu, busy IDE DMA,
timer and power workloads, menu references 6.453 and 11.250 s with
the original sample limitations. Compare the same desktop operations
at 800x600 where available and record higher modes separately.

Owner approved clean normal Setup on both systems including F8
and local keys. Reinstallation permitted. No backup, driver injection
or guest identity selection. First qualify fixed 4749 with stock ROM,
trace required BIOS behavior. No change in production or test lines,
build cost or preview. Four doc gates and RunOS check for S1. S1 closed.
