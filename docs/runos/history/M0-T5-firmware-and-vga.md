# M0 T5 Firmware and VGA

[Proposal](../proposals/m0-firmware-and-vga.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 4e9eca1d1 |
| S2 | Accepted cc72d28f2 |
| S3 | Active |

## Firmware provenance

[Debian 1.16.3-2](https://packages.debian.org/trixie/all/seabios/download),
[corresponding sources](https://deb.debian.org/debian/pool/main/s/seabios/)
and [copyright](https://metadata.ftp-master.debian.org/changelogs/main/s/seabios/seabios_1.16.3-2_copyright).
LGPLv3 firmware with file-specific terms in the package notice. No source
copied or modified. Local execution only. Keep both images out of Git.
[Preparation](../../../app-runos/tools/firmware.cmake) pins these SHA-256 values.

| Input | Digest |
| --- | --- |
| seabios_1.16.3-2_all.deb | 2b590534250b940f43222eeab9a8f57f337a9d9a73fc412a43ab8cd07a7e56f6 |
| bios.bin | 4ee65f3d02c5e37c3c358618334de65c5b161fac6504aaacd39675eb4ecb80ca |
| vgabios-isavga.bin | 812a1ba3b1f5867089d90da22cff3253926cfe915f7c7cf58e267969cb512e47 |

## S1

A wired public VGA, B provided single-CPU PIO fw_cfg discovery, C reviewed
ROM mapping and staging. Main verified package and runtime digests, startup,
the 402h debug stream and B8000 readback. Unaliased high ROM failed on
first fetch. Register its raw reset alias and restore writable E0000 shadow
through the firmware reset hook. The next fault was at FEE000F0 during
SMP discovery. The reserved LAPIC page now uses explicit absent memory
(open bus). PIC-only, no APIC capability claim. No PCI device required.
Monitor and production share the consumer but select different firmware at link.

Scoped Release 14/14. Published AMD64 WHP preview 0.0.0005 SHA-256
d5fe802ac548888ec8b0dd08a0aad9ef5135cb49fbc6777d42f8b4f52f1d9772.
Deployed S1 reached mode 3, delivered 38912 bytes, reported SeaBIOS
1.16.3 and no bootable device on stop. 402h is debug output, not COM1.
S2 must qualify automatic display and keyboard. P57 unchanged.

## S2

Emulator publishes snapshots converted from the Board through the shared
frame adapter. Print changed ASCII text rows from published mode 3 frames
with a VGA prefix, independently of port 402. No graphical paint claim.
The first A produced BIOS word 1E61 but zero-delay serial delivery left
an immediate event at HLT. Time stalled at 3.424 s over 7.946 active
seconds. With 1000 controller ticks between bytes, 5.403/5.409 s.
The event-driven test now requires progress after a second key, and,
following review, an empty BIOS keyboard ring before each first key.

Scoped x64 Large covered all 14 cases. The monitor CMake subprocess chain
hit its 20 s bound. Replaced fixed per-command subprocesses with one Node
controller synchronized to real output. Both revised scenarios passed
(2.99 and 2.41 s). The control test also rematched the targeted filter.
Deployed AMD64 0.0.0005 WHP SHA-256
089370e9ea91cfe1bdfdadc46d9e1a5222bfc3f2bcdd22eaef97b1708c825c25.
Cold and reset POST delivered mode 3, 38912 bytes, no boot device, and
BIOS tail 001E to 0020 to 0022 on both passes. P57 unchanged.
