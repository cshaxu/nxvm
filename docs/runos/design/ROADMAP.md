# RunOS outcome roadmap

The [queue](../states/QUEUE.md) orders M0 and M1 work.
[Candidate contracts](../proposals/shared-reuse.md) define their checks.
Use task history for acceptance evidence. The rows below state goals.

| Milestone | Required outcome |
| --- | --- |
| M0 — Diskless PC | One full-speed WHP machine with bounded controls and a reviewed hardware profile reaches SeaBIOS POST. Verify VGA, keyboard, no-disk outcome, reset and shutdown. |
| M1 — DOS and Windows 2000 | Boot one writable fixed VHD, qualify interactive DOS, prove the installed Windows 2000 SP2 OEM x86 desktop, then qualify PCI, linear display and IDE upgrades. |
| M2 — NT compatibility and throughput | Qualify NT 3.1 through Windows 7 on documented profiles, including PCI, DMA, linear graphics, ACPI and interrupt delivery. |
| M3 — Host integration and delivery | Verify host devices, read-only projection, recovery and packaged delivery across qualified guests. |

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
   graphics contracts below on later guests. Optical Setup belongs to M3.

## M2 — Eight planned outcomes

1. Qualify NT 3.1, 3.5, 3.51 and 4.0 separately.
2. Qualify XP and document the supported service packs and drivers.
3. Extend IDE with LBA48 and PCI IDE bus-master DMA in separate steps.
   Keep CHS, LBA28 and PIO for older guests. Qualify IDENTIFY, extended
   task-file writes, flush, the last LBA28 sector and first LBA48 sector
   through firmware and native drivers before raising the VHD limit.
   Verify PCI enumeration and legacy-port handoff, descriptor and buffer
   bounds, DMA direction, IRQ, cancellation, errors and reset with transfers
   in flight. Compare PIO and DMA on identical data for throughput, exits,
   CPU and control latency. Do not advertise unverified capabilities.
4. Qualify driver-backed linear display with coherent frames. Preserve VGA and PIO.
5. Match ACPI tables, power transitions, local APIC and I/O APIC to actual devices.
6. Verify Vista and Windows 7 separately on the qualified platform.
7. Validate x64 boot, drivers and applications independently of x86.
8. Recheck the guest matrix including Windows 2000. Publish compatibility
   and performance by edition, service pack, HAL, storage and driver set.
   List incompatible and untested combinations explicitly.

Freeze each accepted profile with its fixture. When a guest requires a later
feature, document the failing probe, admit the smallest prerequisite through
the queue and recheck affected profiles without silently changing the HAL.

## M3 — Five planned outcomes

1. Discover optical and floppy devices only when present. Verify denied
   access, insertion, removal and guest optical Setup independently.
2. Project selected host directories and volume roots read-only first.
3. Verify first launch, configuration and interaction across supported profiles.
4. Exercise error reporting and recovery, including interrupted sessions.
5. Verify packaging, documentation and performance against the qualified
   guest matrix. Publish measured results and limits together.

Win9x, Linux and Server editions retain separate follow-up qualifications.
