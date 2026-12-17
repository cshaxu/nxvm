# M0 T5 Firmware and VGA

[Proposal](../proposals/m0-firmware-and-vga.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 4e9eca1d1 |
| S2 | Active |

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
