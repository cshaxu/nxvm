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
