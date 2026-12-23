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

## S3 functional traffic

S2 P1 f0b9c22a3 corrected the active packet chronology. The candidate
uses the existing UART on IRQ4 and a disconnected SPP latch. The
first SP2 trial stopped with C2 after the new AML Scope counted one
extra byte. Corrected its package length and added a boundary assertion.
At 800x600 both installed Overlays then bound PNP0501 and PNP0400
through Microsoft msports.inf with no problem codes (57 SP2 and 69 XP).
No service edits or new drivers. Continue with real IRQ and port checks,
guest drawing under disk traffic and re-enumeration. Combine the technical
commit and preview evidence at S4 per owner direction.

## S4 installed acceptance

Following S3 03878a795. Port loopback, IRQ gate and parallel latch passed
the service probe. Restore the unchanged governance history by comparing
with f0b9c22a3. Qualify the combined receiver once. Use its deployed
preview for S3 workload and S4 cold, rescan, restart and shutdown.
