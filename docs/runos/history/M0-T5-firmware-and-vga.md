# M0 T5 Firmware and VGA

[Proposal](M0-T5-firmware-and-vga-proposal.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 4e9eca1d1 |
| S2 | Accepted cc72d28f2 |
| S3 | Accepted 94579071b |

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

## S3 and M0 acceptance

A observed polled COM1 writes through the shared UART with actual TEMT
completion. B supplied a test-only 512-byte option ROM. Main moved its
INT 15h calls to INT 19h after observing E801 3C00/0600 and E820 07000000
during option discovery. SeaBIOS [prepares the final map before starting
the bootstrap](https://github.com/coreboot/seabios/blob/rel-1.16.3/src/post.c).
Cold and reset now both send MEM START, E801=3C00/0700, E820=08000000.
Every byte is checked. This is the highest usable end below 4 GiB, not
a claim that all memory below 128 MiB is usable. C independently verified
the original handler chain, serial capture and isolation. The option ROM
and COM1 tap are absent from the published machine.

### Measured deployment

AMD Ryzen AI 9 HX 370, Windows 10.0.26300 Balanced, one WHP VP,
128 MiB, x64 Release stripped 0.0.0005, fixed Debian firmware above.
SHA-256 8bb0d86e2aecaae2e5497b3b95dbd2f22d6b2254aa6da40b2831ec7dec633034.
Run node app-runos/test/integration/product/post.cjs assets/runos/runos.exe
six times serially without builds. Timings include controller and pipe
costs. Cold starts before spawn, reset starts before b and includes r.
Both end at the first published VGA no-boot line. Quit starts paused and
ends on process exit. No exclusions other than warmup. Bounds 10 s per
POST and 1 s per exit. No comparative speed claim.

| Run | Cold ms | Reset ms | Quit ms |
| --- | --- | --- | --- |
| Warm | 229.012 | 150.385 | 23.476 |
| 1 | 217.397 | 152.784 | 29.511 |
| 2 | 222.084 | 147.224 | 28.402 |
| 3 | 222.262 | 134.916 | 38.7 |
| 4 | 226.603 | 143.776 | 30.898 |
| 5 | 215.127 | 151.04 | 38.02 |
| Median | 222.084 | 147.224 | 30.898 |
| Maximum and nearest-rank p95 | 226.603 | 152.784 | 38.700 |

Separate [WHP layers](../../../test/x86-core-whp/integration/layers_smoke.c)
diagnostic, same host, five alternating blocks. Machine execution QPC
ticks at 10 MHz, first block warm. Integer 45139, 43533, 43182, 43785,
43199. Sequential 17687, 16809, 16790, 16760, 16778. Permuted 37742,
39271, 37728, 38207, 37653. Shared workloads only, no product IPS claim.

### T5 seven gates and milestone map

1. Verify size and SHA-256 at the external boundary. No alternate firmware
   or software fallback. Published location and staging are in the
   [App guide](../../../app-runos/README.md).
2. Product starts the Machine. Board composes VGA with AT. Firmware owns
   high reset ROM, low shadow and PIO discovery. Frame callback observes
   published snapshots. No backend-private or frozen edits.
3. Reuse VGA, keyboard mapper, frame adapter, WHP and Emulator. One file
   directory serves the VGA image and test-only second entry.
4. Production delta +405/-62 from 4456ff034. Keep bounded selector cases,
   separate digest, transfer and report helpers. Revisit per-command
   branching before expanding the console.
5. Tagged VGA text, BIOS keyboard ring and serial trace identify distinct
   sources. ASCII console only. No pixel, APIC or disk acceptance.
6. All timed runs met limits. [T4](M0-T4-pc-board.md) documents the
   residual idle cost. T2 wake, NMI, busy and masked HLT coverage remains
   in the service and control cases. Clock ratio is distinct from throughput.
7. Scoped Large passed 15/15 in 10.31 s including firmware memory, original
   AT monitor, published-frame POST, link and cleanup tests. The deployed
   path repeated under the separate qualification above. P57 byte-identical.
   No Shared production inputs changed. The 19 formal releases are untouched.

The [roadmap](../design/ROADMAP.md) diskless exit is met by the current
Machine consumer, T3 profile, T4 devices and T5 real cold/reset keyboard
and POST results. Reviewed the packet, P history, proposal and Queue against
execution, coding, architecture and media rules. [Open debt](../states/TODO.md)
covers idle, mapped display and storage extensions. No M1 admission.

S3 and T5 accepted at 94579071b. M0 complete. WHP cold and reset POST, VGA text, keyboard, memory and shutdown accepted.
