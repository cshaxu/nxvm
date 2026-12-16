# RunOS outcome roadmap

The [queue](../states/QUEUE.md) orders the first three milestones.
[Candidate contracts](../proposals/shared-reuse.md) define their checks.
All rows are goals. No RunOS executable or guest has qualified yet.

| Milestone | Required outcome |
| --- | --- |
| M0 — Diskless PC | One full-speed WHP machine with bounded controls and a reviewed hardware profile reaches SeaBIOS POST. Verify VGA, keyboard, no-disk outcome, reset and shutdown. |
| M1 — Usable DOS machine | Boot one fixed VHD through IDE. Verify DOS persistence, Window and Console, input, offline mount and the complete pre-NT performance matrix. |
| M2 — Windows 2000 | First verify a preinstalled SP4 x86 desktop. Then complete guest Setup from the same single-disk topology and qualify sustained operation, shutdown and cold restart. |
| M3 — Earlier NT and XP | Qualify NT 3.1, 3.5, 3.51, 4.0 and XP separately by edition, service pack, HAL, storage and drivers. Record incompatible combinations explicitly. |
| M4 — PCI and throughput | Qualify chipset enumeration, legacy IDE handoff, bus-master DMA and driver-backed linear graphics. Retain working PIO and VGA paths. |
| M5 — Later NT | Match ACPI tables, power transitions, local APIC and I/O APIC to actual hardware before qualifying Vista and Windows 7. Validate x64 separately. |
| M6 — Host integration | Discover optical and floppy devices only when present. Verify access denial, insertion, removal and guest optical Setup independently. Project selected host directories and volume roots read-only first. |
| M7 — Product delivery | Verify first launch, errors, recovery, performance, documentation and packaging across the qualified guest matrix. Publish limits alongside measured results. |

Freeze each accepted profile with the guest fixture. If a guest requires
a later feature earlier, record the failing probe and admit the smallest
prerequisite through the queue. Recheck affected profiles without silently
changing the installed HAL. A blocked single-disk install still blocks
M2. Optical Setup remains a separate test.

The former optional host devices and projection work moves to M6.
The former guest matrix is split across M2, M3 and M5. Keep Win9x,
Linux and Server editions as separate follow-up qualifications.
