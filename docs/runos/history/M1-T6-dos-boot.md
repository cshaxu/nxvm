# M1 T6 Writable DOS boot

[Proposal](../proposals/m1-dos-boot.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 3a8c8c555 |
| S2 | Accepted 1475cb59f |
| S3 | Accepted 8ff98109a |
| S4 | Active |

## Coverage ledger at entry

| Owner | Requirement and fixture | Evidence required | Gap |
| --- | --- | --- | --- |
| S1 storage | Generated fixed and damaged images, conflicting opens | First/last/past, size overflow, footer, exclusive lease, close, launch and config | S1 below |
| S2 Board | Disposable image and ATA task file | CHS, CMOS, LBA28, IDENTIFY, IRQ, BIOS size, reset mid-transfer | S2 below. Between sectors passed S3 |
| S3 machine | Local DOS clone, guest commands and failure injection | Original MBR, prompt, errors, flush and reset while leased | S3 below |
| S4 product | Same disposable boot clone and offline Windows mount | Marker across reboot and relaunch, bounds and intact footer, timing and quality | Pending |

## S1 — Lease and payload

0.1.0006 x64 WHP preview SHA-256 ea291bd285a90608dd67dac7916d613d32a617ac7653b885dd41205bd1b06add.
[Manual check](../../../app-runos/README.md). No guest attachment yet.
App Large Release passed all 17 cases including both Machine links and
unchanged diskless POST. Rechecked stripped PE and imports (bcrypt, kernel32,
msvcrt and both WHP libraries), POST and lease. No Shared or frozen changes.
The 10080-sector fixture verified first and last writes after close, invalid
LBAs, full bytes including footer, second process contention and release.
Malformed checksum, type, 64-bit size mismatch, data offset and duplicate key
failed explicitly. No flush durability claim. C found no blocker.
The local 51609600-byte DOS raw source has an active FAT16 partition at
LBA 63 and 100/16/63 geometry. Only disposable derivatives may be opened.

## S2 — Primary IDE

0.1.0006 x64 WHP SHA-256 f7f0f7b6210b92ad4d00fbe70201b1c15bab35357016f315e5b41cef4b79ff06.
Verified stripped PE, same dependencies, diskless POST and bootable test
MBR in the preview. App Large Release 17/17 including the updated lease
test, both Machine links and teardown injection. P57 unchanged.

Read-only probe for CMOS sizing, then actual exclusive direct lease after
Machine creation with the same validated capacity. Borrow through reset.
Review found a recovered teardown could skip close. Now clear the pointer
on successful retry, close the disk and report the original failure. A live
worker or unresolved destroy retains backing until process termination.

Real SeaBIOS loaded the test MBR from 1F0/3F6. EDD and IDENTIFY both
reported 100800 sectors, CMOS and hardware CHS 100/16/63. INT 13h AH=08
reserves the last cylinder (maximum index 98). IRQ14 arrived on a two-sector
read. SRST after one word restored DRDY and signature. Full image unchanged.
No synthetic seek wait, no PCI bus master or DMA speed claim.

## S3 — Original DOS boot

0.1.0006 x64 WHP SHA-256 92593f432058c893942f81b4922a9c79d0ffbb84aa9858d90f473aa502e72a7e.
App Large Release 17/17, P57 clean, stripped imports unchanged. Deployed
diskless POST and diagnostic MBR passed. The guest observed ERR and ABRT,
IRQ14, then reset both mid-block and after one complete sector with the next
DRQ pending. GNU MinGW test-only injection verified write, flush and close
errors, consumed lease and successful reopen. Independent review passed.

Local owner MS-DOS 5.00 raw HDD SHA-256
61e5cdc0b76151cc65b73eb44094738b9de86052b1b07f20fc03205984cd77e1.
Appended a fixed footer to a new copy. Shipped a template, kept private
selection and disk out of Git. Deployed preview reported Booting from Hard
Disk, accepted Enter twice via KVM, printed version 5.00 and C>. Quit
released the clone. All bytes, including original MBR and footer, matched.
