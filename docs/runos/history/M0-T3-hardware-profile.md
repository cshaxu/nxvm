# M0 T3 hardware profile

[Proposal](M0-T3-hardware-profile-proposal.md) after ced2caa46.

| Stage | Result |
| --- | --- |
| S1 interactive preview | Accepted bf9afcbfd |
| S2 resource checks | Accepted a39c1525f |

## S1 delivery

The owner requires runnable previews each implementation round. Launch
[runos.exe](../../../assets/runos/runos.exe) directly. The fixed bootstrap
is internal, with no INI, media, argument or path parser. The controller
uses Emulator and the same Machine consumer object as the Soft link gate.
This is a diskless console, not a PC BIOS or OS qualification.

A supplied session lifetime and controls, B the interaction scenario. Main
removed the interim configurable ROM, INI and product switches, integrated
and published. C identified early Running before the VP executed. Wait for
the bootstrap HLT and surface join errors. Replace this readiness condition
when boot firmware changes. Do not generalize HLT to normal OS readiness.

Scoped x64 Release Large passed 12/12 including both links, cleanup, wake,
controls and actual console execution. The stripped AMD64 PE imports kernel32,
msvcrt, WinHvEmulation and WinHvPlatform. Version 0.0.0003 preview SHA-256
2c5431a56a4003a5065626c01d09d7acaa19588a9a17fa444386b204c555d522.
The deployed copy accepted p, r, b, r, q on separate lines and reported
FF00:0000000A halted on pause, reset and stop. CMD echo with trailing
spaces was rejected as malformed input. A clean input file passed.
P57 unchanged. Resource conflict checks remain for S2.

## S2 profile v1

[Resources](../../../app-runos/src/board/resources_interface.h) owns reservations.
Use the public AT leaves selected by RUNOS_AT_DEVICES. Do not bind FDC
IRQ6/DMA2 from the combined table or primary ATA until M1. Keep DMA4 and
IRQ2 for cascade. DMA page ports are sparse. POST 80 and A20 92 stay
distinct. Test the aux route separately from keyboard. Start with A20
enabled. Reset devices and interrupt levels before starting the single
HOST_SERVICE VP. Expose host execution, no historical CPUID promise.

The 128 MiB backing does not itself exclude A0000-FFFFF. Keep VGA separate
from writable option and BIOS shadow. Map the high reset source before VP
start. Qualify low shadow writes and reinitialization in T5. PCI, APIC,
ACPI, linear video, disk and serial reservations imply no live devices.

Review target is upstream SeaBIOS rel-1.16.3 (LGPLv3 source review only).
[CMOS discovery](https://github.com/coreboot/seabios/blob/rel-1.16.3/src/fw/paravirt.c)
needs 0700h in 34/35, zero above 4 GiB and no floppy. With an empty PCI list
[ATA](https://github.com/coreboot/seabios/blob/rel-1.16.3/src/hw/ata.c)
can probe ISA in QEMU builds. For [VGA](https://github.com/coreboot/seabios/blob/rel-1.16.3/src/optionroms.c)
reserve fw_cfg PIO for a vgaroms/ file. Verify the selected binary, BIOS
shadow, timer calibration and actual discovery before claiming POST.

## T3 acceptance review

- Failure handling covers external commands, host errors and bounded waits.
- Product owns entry, Machine owns the session, Board owns the profile.
  No backend includes. Shared AT wiring remains the port authority.
- Reuse existing bootstrap mapping, Emulator and timer. No copied chips.
- Production delta +234/-34 lines from ced2caa46. The 127-line session
  unit isolates attachment, waiting and command handling. The command
  loop has the most decisions. Keep new board behavior out of that loop.
- Explicit labels and post-transition CPU observations separate running
  from paused. Readiness waits for this bootstrap's halt only.
- Scoped Large 13/13 in 6.08 s. Independent review added separate checks
  for the two reserved IRQ numbers. The changed resource case passed in
  0.08 s including process launch. No VM speed inference.
- Board unit mirrors src/board. Product scenario and link checks remain
  distinct. Only the changed test repeated. P57 identical.
- Republished the S1 production inputs as stripped x64 WHP. Only PE time
  and checksum bytes differ (136,137,216,217). SHA-256
  6405ae1683742c18883b0ba760736177e41c7882050626123cac65c738034517.
  Deployed 0.0.0003 passed p/r/b/r/q at FF00:000A, halted after reset.

S2 and T3 accepted at a39c1525f. Profile v1 checked. The interactive preview remains diskless.
