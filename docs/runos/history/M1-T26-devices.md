# M1 T26 NT5 hardware recognition

[Proposal](../proposals/m1-native-devices.md). Owner approved at b4b4e0533.

## S1 inventory

Collect live devices on both installed guests before corrections.

## S1 evidence

P1 35bab64c1. b4b4e0533 preview, same default board, read-only
diagnostic kit and installed Overlays at 800x600. SetupAPI present
nodes and Configuration Manager status included legacy services.
XP SP3 returned 67 nodes, LEGACY_SERIAL code 24. SP2 returned 57,
LEGACY_SERIAL and LEGACY_PARPORT code 24. No failed status queries.
Both showed ACPI PC, PCI, ISA, IDE, FDC, PS/2, RTC and RunVid.
Serial trace exists only in the memory ROM fixture. Production
reserves COM1 but exposes neither port. Confirm binding with real
ports before attributing the failures. Closed both disposable VMs
through the monitor. Removed the kit, restored the local selection.
No disk writes or product changes. Seven checks and final verification
remain cumulative at owner direction.

## S2 legacy ports

Continuing after S1. Implement COM1 and SPP with truthful ACPI
resources. Keep the shared UART, no external peripherals attached.
Test actual port behavior, clean reboot and binding. No service changes.
