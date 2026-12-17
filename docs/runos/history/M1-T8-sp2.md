# M1 T8 Windows 2000 Professional SP2 OEM x86

Owner selected the supplied English SP2 OEM distribution. Use the
[T6 source and checkpoint](M1-T6-dos-boot.md#large-disk-finding).
No SP4 result implied. All guest media remain private.

| Outcome | Fixture and owner | Evidence required |
| --- | --- | --- |
| S1 startup | App, disposable Setup checkpoint | Default vs F5 selection, client captures and VP boundary |
| Preparation | App and approved device owners | Original guest install, product and HAL identity, clean shutdown and sealed image |
| Boot | App, copy of sealed image | BIOS, NTLDR, kernel, IDE and system volume |
| Desktop | App, same identity | Pixels, keyboard, mouse, files and driver inventory |
| Lifecycle | App, new process | Pause, resume, restart, shutdown, persistence, disk bounds and performance |

Keep independent Setup qualification on a fresh T9 disk.

## S1 Hardware boundary

On the same 4,124,736-sector private checkpoint, SHA-256
f24cc8d76592fd590769837fe7666ea5316800a6a92ee5df539b50dd3412ce05
before and after Overlay boots, press Enter on Installation/Upgrade.
Release client captures under build/nt8preview/build/shots show
inspection at 1.35 s and Setup starting. For the second path press F5
at the F6 prompt, highlight Standard PC and press Enter. Setup starting
at 2.5 s became black at 5 s and remained black at 25 s.

A separate link probe under build/t8s1 observed successful WHP exits,
then read translated guest RAM after Machine returned at IF-clear HLT.
No guest changes. Default 0008:803A408A flags 46, last memory exit
FEE00030 read at 803ADB7D. The board supplies absent memory there.
Standard PC 0008:803A6B92 flags 96 after VGA A2C2B and PIC mask writes.
The saved STOP message reads 0x0000007B (0xF7463848, 0xC0000034, 0, 0)
with ARC multi(0)disk(0)rdisk(0)partition(1) on the stack.

Second Standard PC probe counted CS 8 EIP at least 80000000h.
5280 CF8h and 4384 CFCh accesses, zero 1F0h–1F7h or 3F6h.
These counts exclude loader activity. Investigate enumeration before
changing PIO transfer logic. No conclusion yet about PCI necessity.

App Large x64, both links and 17/17 in 14.93 s. Verified WHP import,
PE and matching manual preview and isolated release SHA-256
14180423556993fb54db9adf6d9a1d1ce530d5a58c5b9e1a8ec4a6353d26f08b.
Firmware hashes 4ee65f3d02c5e37c3c358618334de65c5b161fac6504aaacd39675eb4ecb80ca
and 812a1ba3b1f5867089d90da22cff3253926cfe915f7c7cf58e267969cb512e47.
No production, protected media or frozen tree changes.

S1 accepted e82846fdc. Proceed with isolated PCI discovery comparison.

## S2 PCI discovery comparison

Repeat the S1 Standard PC controls on the same disposable Overlay.
Local build/t8s2 contains probes and client captures. In the instrumented
runs observe resolved read values and count only the same CS 8 kernel
port exits as S1 when halted. Boot clients have a 24 s prompt timeout.

| Diagnostic variant | Observation |
| --- | --- |
| Original | Initial CFC vendor reads zero. 5280 CF8, 4384 CFC, no primary task file. Same 7B stop. |
| All ones on CF8–CFF reads | Firmware booted. 20992 CF8, 12192 CFC. Still no kernel primary access. Same 7B. |
| Synthetic host bridge alone | No HDD boot. SeaBIOS could not read boot disk. F6 wait expired, retained Win32 1460 failure. |
| Host plus legacy IDE class 010100 | Same PIO task file and IRQ14. Boot and F5 succeeded, task register probes appeared and Windows Setup reported no keyboard. No previous HLT during the 25 s observation. See class/build/shots/w69-11.png. |

The local class probe used temporary identifiers and a minimal config
space. It cannot establish a production chipset identity, complete
volume mount, driver correctness or automatic HAL selection. Qualify
host and IDE together, check empty slots, control register overlap,
command decode, reset and no DMA claim. Check keyboard detection
separately including ISA enumeration and actual KBC traffic.

App Large 17/17 in 13.84 s. Both links, release PE, WHP import, original
S1 manual preview SHA-256 and unchanged checkpoint verified. No
production or frozen tree change. The manual release still exhibits
the original startup stops.

S2 accepted 3a6b0be95. Isolate keyboard discovery before choosing the production PCI topology.

## S3 ISA discovery

Two boots of the same local S2 class probe with a switch for a single
PCI ISA bridge (060100) at 00:02.0. Same Standard PC selection, disk
and engine. Log CS 8 kernel reads and writes to 60h/64h and writes to
1F7h. With no bridge the guest issued IDE commands but no observed
keyboard access and reported no keyboard. With the bridge it issued
IDENTIFY, READ and WRITE, enabled the keyboard, received FAh and reached
Windows 2000 Professional Setup, Welcome to Setup. Captures under
build/t8s3 and noisa, build/shots/w69-11.png at 25 s. No change to
KBC, firmware or guest. Do not infer filesystem durability from Overlay.

Admit the host, primary legacy IDE and ISA as one board topology.
No real chipset or DMA claim. Retain the Standard PC selection. App
Large 17/17 in 14.40 s, both links. Verified S1 release and disposable
checkpoint hashes unchanged. Diagnostic binary is local only.

S3 accepted 2dd6c1c2b. Implement the three functions together.

## S4 Fixed PCI topology

Release 0.1.0008, x64 WHP, SHA-256
ada989dda89a94117851126e5f572090fdd90a8321dba9d9e929bc63a418238c.
The [board contract](../design/ARCHITECTURE.md#disk-equipped-pci-profile)
keeps the existing ATA and KBC owners. The translated MBR checks the
three class codes, an offset word, fixed I/O enable, IRQ14, missing
function and disabled cycle before its CHS transfer. No DMA advertised.

Large App Release, both links, 17/17 in 15.41 s. Verified AMD64,
revision, WHvRunVirtualProcessor and matching deployed hash. The
stripped binary passed DOS Overlay discard, Direct reset and reopen,
native VER, CLS, capture, focus loss, CAD, CAP, quit and graphics RGB.
Logs under build/t8s4. Original checkpoint hash unchanged.

From the same checkpoint in Overlay the automatic path still showed
Setup starting at 20 s. F5 at the F6 prompt, Standard PC, reached
Welcome at 25 s. One Window Enter advanced to Windows 2000 Licensing
Agreement by 30 s. Verified captures w69-11.png and w69-13.png.
No license acceptance, partition change, installed desktop or
automatic HAL success in this evidence.

S4 accepted ee9e11406. T8 remains open. Preserve the license decision for the owner.

## S5 Text Setup and first restart

With owner authorization, used F8 in the guest on a new Direct copy
of the S1 checkpoint. Release and firmware hashes matched S4 and S1.
Local isolated desktop captures under build/t8s5/build/shots, w69 indices:

| Frame | Observation |
| --- | --- |
| 31 | 2015 MB atapi disk 0, existing FAT C partition 2014 MB with 1279 MB free |
| 40 | Leave current file system intact, selected with Enter |
| 53, 63, 109, 154 | Disk check, file copy at 12, 56 and 99 percent |
| 158 | Text Setup successful with automatic restart countdown |
| 169 | Microsoft Windows 2000 Professional selected above MS-DOS |
| 170–200 | Black client after loader selection, no GUI acceptance |

The process still used one CPU. Transfer counters stayed at 1594100849
read and 303507096 written across samples about 36 CPU seconds apart.
Stopped via host pause and quit. This checkpoint is not a clean guest
shutdown. First cold boot investigation follows separately.

Offline verification found WINNT. Both FAT copies agreed, partition
entries and MBR signature, length and footer matched the initial disk.
The EWIN2K FAT16 traversal still yielded 6135 files and 379632022 bytes.
SHA-256 of recursively visited short names and logical file bytes
78e4c468ca427b8a7e6489232a611bb9c3468b83b32ae577fadb9b220967d2fc
matched the initial copy. Preserve local work.vhd SHA-256
3b98cc0e2c67e7888f22282f26ba7131a674ca532ab913275c02be43aadc621f.
No media in Git. App Large 17/17 in 15.66 s, both links, PE, WHP
import and unchanged S4 preview verified.

S5 accepted 4a1064beb. Diagnose the post-copy boot independently.

## S6 Post-copy cold boot

On a separate Overlay copy of S5, identical hash after use, release
0.1.0008 selected Professional and printed set VGA mode 12. Pauses
at 11 and 19 s observed CS 8 EIP F7410AE9 and F741118F, halted=0.
A separate diagnostic boot sampled VP exits for 120 s and reached
109.58 guest seconds. Later samples show repeated reads/writes
in A8200–A851F (ten 80-byte scanlines from row 416), VGA sequencer
and graphics controller ports, PIC acknowledgments and no renewed
IDE transfers. No IF-clear HLT. Do not equate animation with setup
progress. See local build/t8s6 release.log, long.log and sample.txt.

A register trace on another cold boot recorded CRTC 01=4F, 07=3E,
12=DF and 17=E3 (80 groups, 480 lines). Board snapshots after the
mode change were still kind 0, 80x25, zero pixel extent and blank
characters. Generic video.c x86_video_ega_display_kind accepts heights
200 and 350 only. The existing VGA_PLANAR16 kind, snapshot capacity
and Machine conversion already support this extent. Address generic
VGA capture in Shared and recheck progress separately.

Both links, App Large 17/17 in 13.30 s, deployed PE and S4 SHA-256
verified. No production, media or frozen tree changes.

S6 accepted 1bb5d2338. Restore visible mode 12h before investigating further startup progress.
