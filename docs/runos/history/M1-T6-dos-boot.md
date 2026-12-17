# M1 T6 Writable DOS boot

[Proposal](../proposals/m1-dos-boot.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 3a8c8c555 |
| S2 | Active |

## Coverage ledger at entry

| Owner | Requirement and fixture | Evidence required | Gap |
| --- | --- | --- | --- |
| S1 storage | Generated fixed and damaged images, conflicting opens | First/last/past, size overflow, footer, exclusive lease, close, launch and config | S1 below |
| S2 Board | Disposable image and ATA task file | CHS, CMOS, LBA28, IDENTIFY, IRQ, BIOS size, reset mid-transfer | Pending |
| S3 machine | Local DOS clone, guest commands and failure injection | Original MBR, prompt, errors, flush and reset while leased | Pending |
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
