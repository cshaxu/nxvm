# M1 T18 ACPI and power

## S1 acceptance

Admitted d7f3bff64. Temporary build/t18s1 probe linked the existing
RunOS memory integration objects, replacing only its local file count
and test harness. No change to the product, guest media or ROM. First
attempt lacked adjacent ROMs and failed installation. With the verified
pair beside the probe, both boots of the original option ROM printed
E801=3C00/0700 and E820=08000000. Scanning guest memory at 16-byte
boundaries after each boot found RSDP F6810, relocated RSDT F6830,
both sums zero twice. SeaBIOS accepted etc/table-loader (128-byte
allocate, add pointer and checksum commands) and etc/acpi/rsdp.
This proves transport only. An empty root is not OS discovery.
Never hard-code the observed addresses.

Keep VGA and diagnostic ROM slots. Extend the owned fw_cfg list only
for actual table consumers. Put RSDP in F-segment, writable FACS and
tables in firmware-reserved high memory with separate E820 checks.
PM B000-B03F is already reserved. Use SCI IRQ9 independent of ATA14,
RTC8, timer 0 to INTIN2, cascade 2 and keyboard. Preserve CF9 reset.
Do not map the legacy FEE absent page over a native local controller.
Select a coherent profile before Board creation, default to legacy.
No S1 performance claim. S2 fixed control precedes guest exposure.

Preview c6aab289728074e2e04436f006f8804f7a69b6dd4c37126cffdc49a6c132345a
matched T17 S4. No tracked build inputs changed. Reused that shipping
evidence. Removed both copied ROMs and probe executable after exit.
RunOS retains compact sources and logs through M1 review.

## S2 acceptance

e2958c2f7 admitted the fixed hardware path. 815d7f695 delivered
the profile factory and matching service test. Existing Board owns
IRQ9 and advances PM on the guest clock. ACPI-only SCI_EN, 24-bit
3579545 Hz timer, transitions at 2343484438 and 4686968875 ns,
masked status, W1C alongside power button, level withdrawal, S5
type 5 latch and reset checked. Focused service 0.40 s. Profile
selection, real shutdown handling and firmware remain for S3/S4.

RunOS only from 44007f1b6. Windows build 923ddb74-9e09-4174-8040-21a19ce3fde4
40.173 s, publish 5a51ff71-10a3-48b8-8c17-05937115f007 9.579 s,
test b30a66e6-9bc6-486f-a16d-0ef6626b75c6 50.617 s. All 27 checks
in 22 batches passed including SP2 28.017 s. Verified frozen trees,
remote and deployed preview
a54bdd7ee2687943951e0dd7968395b2620f09b8a44aa1f97eb5a6c44cddc779.
No scratch binaries. Keep compact logs and delivery inputs for M1.

## S3 acceptance

689942a09 admitted optional ACPI. Firmware owns installation and
relocation, Board owns fixed state, Machine uses the Emulator stop
path for shutdown. No ROM or disk writes. Default stays PIC. See
[ACPI hardware](https://uefi.org/specs/ACPI/6.5/04_ACPI_Hardware_Specification.html)
and [system tables](https://uefi.org/specs/ACPI/6.5/05_ACPI_Software_Programming_Model.html)
for fixed events, timer and table layout. One local APIC, one I/O
APIC, PCI root, IMCR handoff and S5. No OS takeover claim.

The old memory assertion failed at E801. An isolated serial capture
established E801=3C00/06FF and usable E820 end 07FFF000. Separate
exact assertions preserve the original map and prove the new reserved
page. Two boots scan and checksum the root, FADT, MADT, DSDT and
locate aligned FACS. DOS Overlay reached the date prompt in the new
profile and paused and stopped. 5.926 guest vs 5.928 host seconds,
97.5% single core during this boot and polling sample.

RunOS only from 815d7f695. First build 57aa0185-a122-4ebf-9ab4-593938ae49c6
failed at monitor link (25.840 s). Moved ACPI install behind firmware
selection, monitor explicitly lacks that capability.
Build 50bc4673-e77a-4e7c-9c1d-411c9252dc6b 31.691 s,
publish 7a5e9f26-de09-46c6-904a-207b1ad621d6 10.661 s,
test 91c25517-eb5c-49b2-b502-651802c8fd26 52.224 s.
28 checks, 23 batches, all passed. Legacy 1.251 s, ACPI 0.885 s,
SP2 27.380 s. Verified frozen trees and installed preview
3ec783249e8ec1f205174ef4bee034050743a1571a7ef7146c091a3e42815b62.
Remote verified 92168078d. Removed five temporary images, binaries
and settings after exit. RunOS retains compact diagnostics until M1.

## S4 acceptance

1d689285e admitted end-to-end qualification. A private boot sector
writes a marker in sector two through BIOS, issues CF9, sees the
Overlay marker on the next boot and enters protected mode. It selects
IMCR and level IRQ9, sleeps until PM bit 23 toggles, checks status
and Remote IRR, clears W1C and verifies EOI. It strobes S5. Only a
host STOPPED notification with the shutdown latch ends the check.
The image must remain byte identical. No user disk, ROM, key or
firmware modification. The local trace saw two BIOS starts, PM RESET,
PM SCI then ACPI S5 power off. Second guest 2.360 s vs host 2.367 s,
5.9% single core over boot and sleep. Not a desktop idle sample.

Windows RunOS only from 92168078d.
Build 1bda1f22-4e76-4a88-8d24-de5e1d654ea6 18.683 s,
publish 21227ef3-a498-45b5-a710-1863e023d1f1 8.149 s,
test 981e8f05-902a-47d1-ba2b-1dc86c7b2dc6 45.351 s.
All 28 checks in 23 batches passed. Lease with power 7.246 s,
ACPI 0.655 s, legacy memory 0.743 s and SP2 25.344 s.
Verified frozen trees and deployed preview
2f473923e541198c5ec82853ad605acf40661c4a13100e677088605bedb3db59.

Seven-point review. Controller state stays on the machine thread,
firmware owns the table loader, existing Board callbacks own timing
and IRQs. No new shared or frozen dependency, guest bypass or extra
worker. Small helpers separate event, register and relocation work.
Service exercises boundary states, firmware validates placement and
the product tests real wake, shutdown and storage. Original legacy
checks retained. Costs recorded above. Removed six local temporary
files after exit. RunOS keeps compact logs through M1 review.
Remote verified 4d3b1d46b. T18 closes at the device boundary.
XP must still validate AML interpretation, HAL selection and OS
power transitions. No sleep state beyond S5 advertised.
