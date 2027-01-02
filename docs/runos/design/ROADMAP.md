# RunOS outcome roadmap

The [queue](../states/QUEUE.md) orders M0 and M1 work.
[Candidate contracts](../proposals/shared-reuse.md) define their checks.
Use task history for acceptance evidence. The rows below state goals.

| Milestone | Required outcome |
| --- | --- |
| M0 — Diskless PC | One full-speed WHP machine with bounded controls and a reviewed hardware profile reaches SeaBIOS POST. Verify VGA, keyboard, no-disk outcome, reset and shutdown. |
| M1 — DOS, Windows 2000 and XP | Boot one writable fixed VHD, qualify interactive DOS, prove the installed Windows 2000 SP2 OEM x86 desktop, qualify PCI, display, storage, interrupts and power management, then install XP and measure both Windows guests. |
| M2 — Vista and Windows 7 | Qualify each NT 6.x guest separately on the M1 platform. |
| M3 — Early NT | Qualify NT 3.1, 3.5, 3.51 and 4.0 separately on documented legacy profiles. |
| M4 — Host integration and delivery | Verify host devices, read-only projection, recovery and packaged delivery across qualified guests. |

## Task boundaries

Each M represents a usable product outcome. Plan roughly 4–8 T per M,
4–10 S per T and 3–8 P per S where useful. These are planning guides.
Preserve ownership and split on independent acceptance boundaries.
Brief each S and publish the [manual preview](../README.md#preview-delivery).
Keep functional checks at S exit and the cumulative quality and performance
audit at T closure. Only the queue owns admission order. Prepare proposals
before queueing later work and allocate identifiers at admission.

## M1 — Execution and hardware

1. Boot DOS through ATA PIO. Verify writes across resets, exclusive ownership,
   intact VHD bounds and an offline Windows mount.
2. Verify Window and Console, graphics, keyboard and mouse. Pass the full
   [pre-NT matrix](PERFORMANCE.md#qualification-gates) before Windows work.
3. Reach the desktop from a prepared Windows 2000 SP2 OEM x86 VHD. Confirm
   IDE driver takeover, input, persistence, shutdown and cold restart.
4. Qualify execution and redirected controls on the installed image and DOS.
5. Establish PCI resources, interrupts and physical DMA boundaries.
6. Verify driver takeover, direct linear graphics and dirty presentation.
7. Verify PCI IDE DMA and LBA48 separately. Recheck the storage and
   graphics contracts below on later guests. Optical Setup belongs to M4.
   Keep CHS, LBA28 and PIO for older guests. Qualify IDENTIFY, extended
   task-file writes, flush, the last LBA28 sector and first LBA48 sector
   through firmware and native drivers before raising the VHD limit.
   Verify PCI enumeration and legacy-port handoff, descriptor and buffer
   bounds, DMA direction, IRQ, cancellation, errors and reset with transfers
   in flight. Compare PIO and DMA on identical data for throughput, exits,
   CPU and control latency. Do not advertise unverified capabilities.
   Keep driver-backed linear frames coherent and retain VGA and PIO.

### M1 after T12

M1 closed at [T29](../history/M1-T29-acceptance.md). [T12 closure](../history/M1-T12-ide.md#s8-acceptance)
covered storage. Retain the ten frozen trees and shared Machine contract.
Apply the [per-task performance checks](PERFORMANCE.md#m1-performance-acceptance-after-t12)
at each exit, including legacy timer cost, idle CPU and device scheduling.

The first four labels indicate planned order. The [ABCD trials](../etc/m1-vga-access.md#abcd-priority-study)
separate graphical progress from idle cost. Recheck the legacy profile at each exit.

1. **[T13 bounded MMIO and graphical boot](../history/M1-T16-display-proposal.md#t13-bounded-mmio-and-graphical-boot).** Locate startup stalls and Machine errors. Prove
   ordered, restartable WHP completion and translation reuse on real
   and held-out workloads. Verify animation, linear takeover, desktop
   and safe shutdown. Preserve DOS, Setup VGA and linear display.
2. **[T14 board timing and host wake latency](../history/M1-T16-display-proposal.md#t14-board-timing-and-host-wake-latency).** Separate Port B from refresh transactions.
   Reduce unobserved deadlines and time debt while bounding wake
   latency. Protect historical profiles and active performance.
3. **[T15 short accesses and device I/O](../history/M1-T16-display-proposal.md#t15-short-accesses-and-device-io).** Measure short accesses, strings, ports and device
   costs against the accepted paths. Promote only proven subsets.
4. **[T16 display and interactive workloads](../history/M1-T16-display-proposal.md#t16-display-and-interactive-workloads).** Attribute scrolling, conversion, presentation and
   idle costs. Verify dirty state, latches, remapping and complete frames.
   Repeat joint ablation before interrupt hardware changes.
5. **Interrupts and timers.** Verify local APIC, I/O APIC, PIC handoff,
   IRQ routing, masking, EOI and timer delivery across idle and reset.
   Preserve the DOS and Windows 2000 Standard PC paths.
6. **ACPI and power.** Match tables and AML to the implemented devices.
   Check PM timer progression, SCI delivery and acknowledgement, idle
   wake, S5 shutdown and reset. Require real OS takeover evidence in XP.
   Before XP, deliver the [three pre-XP packages](../proposals/m1-pre-xp.md)
   covering bounded VGA execution, direct framebuffer performance and
   real Windows 2000 ACPI takeover after NXVM delivery tooling.
7. **Windows XP.** Record edition, architecture, service pack and drivers.
   Run [Setup in the guest](../proposals/shared-reuse.md#windows-setup)
   on a disposable single VHD. Verify HAL selection, APIC and ACPI use,
   IDE DMA, LBA48, linear display, keyboard, mouse, desktop applications,
   persistence, shutdown, restart and an independent cold boot. Record
   actual driver activity and limits separately from controller tests.
8. **[WHP I/O and VGA execution](../proposals/m1-whp-io-vga.md).** After T23, reduce scalar port costs, extend safe MMIO and port continuations,
   optimize VGA device operations and reduce per-transfer Machine scheduling cost.
   Preserve device order, timing and the shared Machine contract.
9. **[T25 display closed](../history/M1-T25-native.md#t25-closure).** VGA, VBE and RunVid through S28.
   See [follow-up conditions](../states/TODO.md#t25-display-follow-up).
10. **[T26 NT5 device recognition](../history/M1-T26-devices.md#s4-release-evidence).** Both installed profiles qualified.
11. **[T27 interactive console](../history/M1-T27-console.md).** Keep Window help and guest text separate.
12. **[T28 Windows 2000 and XP performance](../history/M1-T28-performance.md).** Use [matched trials](PERFORMANCE.md#qualification-gates)
   per guest for CPU, RAM, storage, display, idle and interaction.
   Isolate bottlenecks, remeasure fixes and publish remaining limits.
13. **[T29 M1 acceptance](../history/M1-T29-acceptance.md).** Recheck DOS and both Windows profiles, stability,
   timekeeping, controls, disk integrity and recovery. Reconcile evidence
   and all eight review gates, verify the manual preview and document gaps.
   Block closure on missing required guest checks or unexplained regressions.

## M2 — Vista and Windows 7

Apply the [NT 6.x memory profiles](PERFORMANCE.md#nt-6x-memory-profiles) throughout M2. Use 2 GiB as the reference and allow 4 GiB when supported.

Plan separate T deliveries in dependency order, allocating IDs at admission.

T31 brings host CD/DVD discovery, media changes and optical boot forward from M4.

1. [Shared SVGA device and VBE BIOS](../history/M2-T32-svga.md) closed as T32 after T31. Preserve independent x86-nxvm device and firmware targets and preserve M1 guests before Vista Setup.
2. [T33 shared optical devices and storage controllers](../history/M2-T33-storage.md) in x86-nxvm with host mapping in RunOS.
3. [T34 optical boot and handoff](../history/M2-T34-boot.md) across ATAPI, PCscsi, LSI MPT and USB OHCI.
4. [T35 host optical throughput](../history/M2-T35-throughput.md) on the Windows optical device path.
5. [Vista Ultimate RTM x86](../history/M2-T36-vista.md#t36-closure) closed as T36 with measured performance accepted and residuals recorded.
6. [Network adapter productization](../proposals/m2-network.md) with host route following and isolated operation.
7. [Installed network startup](../proposals/m2-network-startup.md) with one NAT adapter and no DVD.
8. [Windows 7 Ultimate RTM x86](../history/M2-T39-win7.md#t39-closure) installation, inbox first desktop, boot and recovery closed as T39.
9. [Windows 7 performance](../history/M2-T40-performance-proposal.md) [closed](../history/M2-T40-performance.md#t40-closure) on one VP with timing debt. Keep RTM evidence separate from the T40 S3 in-place SP1 update.
10. T41 [WDDM display and recovery](../proposals/m2-wddm.md). Preserve [offline Setup](../etc/display-firmware.md#vista-and-windows-7), NT5 rollback, dynamic resize and power transitions.
11. T42 [Direct3D 9Ex runtime](../proposals/m2-9ex.md) on Vista SP2 and Win7 SP1 x86. Resolve the probe heap failure and prove actual HAL creation, draw, readback and present.
12. T43 [Desktop rendering and shared resources](../proposals/m2-composition.md). Verify the DWM shader, state and sharing requirements through the same queue.
13. T44 [Aero Glass, GPU performance and recovery](../proposals/m2-glass.md). Verify both desktops, frame tails, input, resize and device loss on the tested adapter.
14. T45 [Single-vCPU execution, clocks and scheduling](../proposals/m2-single-vp-performance.md). [Closed at S8](../history/M2-T45-single-vp.md#t45-closure) with measured limits and assigned follow-up.
15. T46 [WHP nested page fault reduction](../proposals/m2-whp-nested-faults.md). [Closed at S2](../history/M2-T46-nested.md#t46-closure) for pause reduction. Carry total cost into comparison.
16. T47 [Single-VP comparison with QEMU and VirtualBox](../history/M2-T47-comparison-proposal.md). Closed with a network fix and [reference limits](../history/M2-T47-comparison.md#t47-closure).
17. T48 [Single-VP performance gaps by return on effort](../proposals/m2-performance-gaps.md). Use measured deficits to prioritize changes and qualify the remaining gaps.
18. [NT6 combined acceptance and M1 regression](../proposals/m2-acceptance.md). Reconcile single-VP evidence and outstanding limits.
19. [Optional dual vCPU](../proposals/m2-dual-vcpu.md). Keep at the queue tail.

Verify Vista and Windows 7 separately. Recheck firmware, ACPI, interrupt
delivery, storage, graphics, input and power transitions under each guest.
Qualify only 32-bit x86 guest media, boot, drivers and applications.
Keep x86 PAE coverage and existing host ABI checks.
Repeat the M1 regressions and publish per-profile performance.

## M3 — Early NT

Plan one compatibility T per NT 3.1, 3.5, 3.51 and 4.0 release, then a combined acceptance T. Each owns its driver model, adapter binding, color and resolution, VGA recovery and independent qualification. Reuse proven VBE calculations only where applicable. No NT5 binary compatibility assumption. Verify setup, boot,
HAL, desktop, drivers, disk integrity, controls and shutdown with the
required legacy PIC, VGA and IDE paths. Recheck M1 and M2 profiles.

For each milestone publish compatibility and performance by edition,
service pack, architecture, HAL, storage and driver set. Identify
incompatible and untested combinations explicitly.

Freeze each accepted profile with its fixture. When a guest requires a later
feature, document the failing probe, admit the smallest prerequisite through
the queue and recheck affected profiles without silently changing the HAL.

## M4 — Host integration and delivery

1. Discover floppy devices only when present. Verify denied
   access, insertion, removal and regress T31 optical Setup independently.
   Preserve guest service settings across host inventory changes. Test
   absent, present-empty and populated devices, removal during I/O and
   shutdown with Removable Storage automatic. Distinguish a projected
   volume from an emulated removable device.
2. Project selected host directories and volume roots read-only first.
3. Verify first launch, configuration and interaction across supported profiles.
4. Exercise error reporting and recovery, including interrupted sessions.
5. Verify packaging, documentation and performance against the qualified
   guest matrix. Publish measured results and limits together.

## Separate follow-up qualifications

Win9x retains its own future milestone with a display driver T covering
95, 98 and Me Setup, protected-mode transitions, DOS boxes, mode switching,
color, recovery and measured drawing. Reuse compatible calculations only.
Keep Linux and Server qualifications independent. No numbers assigned.
