# Hardware profile

Archived T3 proposal under the [common contracts](../proposals/shared-reuse.md).

**Entry** — Accepted control and time contract plus the measured Machine map.

## Proposed stages

Review the address map, port ranges, IRQ/DMA assignments, reset ordering,
CPUID exposure, CMOS, BIOS discovery, VGA and disk resource reservations.
Check the selected firmware requirements before freezing the layout.

Produce one versioned resource table and conflict tests for overlaps, aliases
and absent devices. Reserve expansion space for PCI BARs, LFB, ACPI and APIC.
Do not enumerate unimplemented hardware.

## Work within the active stage

Review address ranges and IRQ/DMA assignments independently of firmware discovery requirements. Resolve conflicts in one resource table.

**Exit** — Versioned hardware profile with conflict checks and measured check time.
