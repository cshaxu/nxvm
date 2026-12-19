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
