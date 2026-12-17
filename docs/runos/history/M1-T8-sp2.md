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

## S7 Generic VGA planar startup

Use the existing VGA_PLANAR16 kind, four latches, scanout and frame
exchange. Detect 80 groups by 480 lines only on VGA. Translate low
four plane indices via attribute entries and the same DAC conversion
as mode 13h. Do not index the attribute file with status-select bits.
The first raster exposed smeared text. The guest selected read mode 1
with no participating planes for its read-modify-write. Select set bits
on VGA and retain the previous EGA ignore mask. No change to C&T.

New chips/video/vga_mode12 checks the edge pixels, DAC mapping, latch
effects and unchanged capture. First expectation BFh missed the first
pixel preserved by the mask. Plane 1 contains C0h so comparing with
zero must return 3Fh. Corrected the test and ran full validation.

App Large 17/17 in 14.65 s, both links. Stripped WHP x64 0.1.0009
SHA-256 0e9957a6822c22829a36e413cc2f0227a7288df3cbc5d24cdcf470eb5ff2d376.
Native DOS text, mode 13h RGB, pointer, Direct and Overlay passed.
SP2 Overlay cold boot, S5 disk hash retained. Client captures under
build/t8s7/build/shots, every 4.5 s for 38 frames. Frame 0 shows
the loader. The next 37 frames are 640x480. From frame 2 onward
the blue animation changes on lines 416–425 while the lower progress
bar remains empty. Last pause at 171.951 active host seconds, 141.274
guest seconds. Concurrent build, functional evidence only. This fixes
visibility. GUI Setup has not been demonstrated.

Windows Shared Large, logs under build/t8s7. Frozen trees unchanged
from f0b55ea33. Independent builds and 221/221 on both widths
(52.61 s x86 and 121.56 s x64). Specialized gates and strict compilation
525/550 with zero deferred. Full unique registered inventory x86
711/711 in 420 s, x64 717/717 in 484 s, x64 integration 65/65 in
176 s. All 19 PE, revision, INI and release hashes checked. NXVM
WHP controls, MyOB300 cycle, MyPC110 DSTN fresh and cycle all
passed on first attempts.

| File | Backend | Revision | SHA-256 |
| --- | --- | --- | --- |
| assets/my5160/my5160_0_5_0600_x64.exe | software | 0.5.0600 | f3d05050837f9993bf09b8e5ec09300ae7633ba6b5f4c383ac2cf4911eceb5b4 |
| assets/my5170/my5170_0_5_0600_x64.exe | software | 0.5.0600 | eb15f64e3cf5fa26415aa64d7e5f4fc84e80593c86afa3bde978e7b838d79a52 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x64.exe | software | 0.5.0600 | d9e28dd4e9f6f6bd16665474a5ffd654708a762f7ec5a70ac17e9a63ca09ce3c |
| assets/nxvm/nxvm_0_5_0600_whp.exe | WHP | 0.5.0600 | 6fafa14349e73f42a552b5d70693f32e27ca8cfda8cf232dc2b46c5837ee9b9e |
| assets/nxvm/nxvm_0_5_0600_x64.exe | software | 0.5.0600 | b094bf6d722745aa76f74ddc3fd8ccc4827d191b7eb1827c54025bf366723f97 |
| assets/mypc110/mypc110_whp.exe | WHP | 0.5.0600 | 5e8e98baf5feedc35f62fc12f63c8b8a6728b0a299c88efa05b114a6e8d2d121 |
| assets/mypc110/mypc110_x64.exe | software | 0.5.0600 | 72dc2bd69927f281759f88e0bfaaf6c0c032e5708deb83ed4169b5bdfc3354d0 |
| assets/myob300/myob300_0_5_0600_whp.exe | WHP | 0.5.0600 | 611a49999ea21dd26de1948d454b641f69647ceda56afdfc43d88417b6459d39 |
| assets/myob300/myob300_0_5_0600_x64.exe | software | 0.5.0600 | eba53c4d6e861de767fd41af08aec149be21e0f3a6bad427cf81519fc0b6da31 |
| assets/mynes/mynes_0_0_0044_x64.exe | software | 0.0.0044 | 54041a7d76391f8691cae1bacdaa9580dde68019673e817795a4038d968fac73 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | software | 0.0.0007 | cd5a5f11c99c2585d870ec711a4e6a6f8b839e4f22d30cba3c8cad9c9d183d35 |
| assets/my5160/my5160_0_5_0600_x86.exe | software | 0.5.0600 | b6a670394c1bec9ed61b55dc0c968990e0d97fc29dc7765dd00e262fc4d16a00 |
| assets/my5170/my5170_0_5_0600_x86.exe | software | 0.5.0600 | 1458d0f520a681c07c3506fa4f8fafa7886f8976d7f4798c76b886792d5bba55 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x86.exe | software | 0.5.0600 | 66366e03264454e140bf406734b1168719a1b12de6b45b85507ed4f1175988f5 |
| assets/nxvm/nxvm_0_5_0600_x86.exe | software | 0.5.0600 | 15cfcd665689fc05e7c665a84401f82b44f267bd8073b7ec148e1b7fee3c3823 |
| assets/mypc110/mypc110_x86.exe | software | 0.5.0600 | a50fa83c5a166d414c0c2be028491966fcb94c45ad0db0eb2e7f443d0aed9b9a |
| assets/myob300/myob300_0_5_0600_x86.exe | software | 0.5.0600 | ac335cdbe65bac544386f88bb568d77cb3a65123e85529743d264d74633c996f |
| assets/mynes/mynes_0_0_0044_x86.exe | software | 0.0.0044 | efe6ae89c6c01c3e67ec0461546cdd11046428b941d631f7d604a1357ec95292 |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | software | 0.0.0007 | 80e0399eba8f697ff82f198ebfa8a21dc549c0b42e4882d45ddd9064bd7f7a27 |

S7 accepted. Verified Shared 2eab13cd7, NXVM 4772e26d4, MyNES 7e1d892a4, MyRaidenII 2f85beb14 and runos 148965818 on master.

## S8 Loader comparison

Use independent Overlay copies of the S5 disk. Append only the indicated
switch to the existing BOOT.INI Professional entry before launch. Retain
the original disk and unmodified firmware. Compare the S7 original logo
with local build/t8s8 client frames (about 1.94 seconds apart).

- Release /SOS, frames 3–10 show loader, drivers and SP2 build 2195,
  one processor, 128 MB. Lower bar changed at 12, 21, 78, 112, 135 and
  139. At 140 Windows reported C: FAT clean and disk check complete.
  No further visible change except animation for five minutes. Paused
  at 476.798 guest seconds in 578.980 active host seconds. Exit 0.
- Diagnostic /NOGUIBOOT with S6 VP sampling relinked against S7,
  plain/build/shots frames 1–5 loader, 13 pointer, 18 Professional
  background, 36–41 wizard. See plain/sample.txt for CS 8 kernel I/O
  to 1F0h, PIC acknowledgments and VGA writes after idle. The wizard
  artwork appears but the fill and text are incomplete through frame
  54. Stop without choosing an unreadable option. Exit 0.

These are different builds and switches. Neither relative speed nor a
single cause follows. No product default changed. Verify the switch on
the release independently. Trace the missing drawing before continuing
on Direct. No installed desktop or independent Setup credit.

App Large both links, 17/17 in 15.67 s, receiver seal and unchanged
production inputs since 148965818. Retain the S7 x64 WHP preview
0.1.0009 with identical SHA-256 and firmware. S5 digest unchanged.
Local post-run disk SHA-256 for /SOS and /NOGUIBOOT respectively:
508525295c93c736568247b754c0fc0ee6f4f3a10bb92be6228d76bcbf0abb67
and c42f2b333a1aefdcc1d201aeefa40e0c2b49ba1313e50edffa19cd5419e45652.

S8 accepted a235c1c1b. Carry the incomplete wizard into S9.

## S9 Matched wizard drawing

The unmodified preview and a diagnostic link wrapping x86_video_memory_write
used the identical /NOGUIBOOT Overlay base from S8, sequentially. Digest
unchanged. Both reached the pointer and Professional background. Both show
the wizard artwork and button labels without its body at frame 41 in
build/t8s9/{release,diag}/build/shots. Neither trial chose a button.

In diag/draw.log the first rejected planar write is A0000h, width 2,
first byte FFh, GC 00–08 = 06 0F 00 00 03 0B 05 00 FF. Both full and
partial input masks occur, including A350Dh with 01h. The sample at
399190968 shows 134464 failures in 134464 mode 3 calls. At 399239406
the count reaches 196983 of 196983, mode 0 succeeds 239595 times and
modes 1 and 2 have no samples. Mode 3 also occurs with GC01 zero.
The planar query admits the range but x86_video_ega_planar_write
returns unsupported before writing. Test VGA rotation, set/reset,
bit mask, latches and plane selection. Preserve EGA. Verify by rendering
the same page before attributing all missing pixels to this path.

App Large 17/17 in 14.49 s, both links, receiver seal, firmware and
release digests unchanged. Final log filter missed the summary, confirmed
from tests.log and repeated the production diff. Retain x64 WHP 0.1.0009.

S9 accepted aff65c4db. S10 owns generic VGA write mode 3 and receiver verification.

## S10 VGA write mode 3

Use rotated input AND bit mask for VGA only. Expand Set/Reset independently
of Enable Set/Reset and retain the existing plane selection, latch and
logical operation paths. See IBM VGA/XGA Technical Reference, May 1992,
Graphics Mode Register, write mode 3. EGA still rejects the reserved mode.
The mode 12h test now checks the stencil and retained latch pixels.

On the S9 Overlay base the stripped 0.1.0010 release renders a full initial
fill, Please wait dialog, complete readable welcome page and after Enter
the Installing Devices page. Local build/t8s10/release/build/shots frames
12, 20, 37, 43 and 64. No further progress claimed. No firmware, disk
default or loader policy change. Preview SHA-256
97b7dbfb0f7a57bd6c44d79a859971a0e201b6c434aaa5e4a4b89d4a6ded36ec.

Shared Large Windows builds and specialized checks passed. First x86
unit run passed 708. Updated both missing manifest hashes and reran the
two checks and lib.test-boundaries-selftest serially, 3/3. The latter
timed out at 60.37 s then passed in 40.25 s with unchanged limit.
Inventory verified 711 unique x86, 717 x64 and 65 x64 integration
passes. Standalone x86-nxvm 221 each width. App Large both links,
17/17 in 15.05 s and DOS, graphics and native controls passed.

All 19 receiver hashes, PE, backend, versions and configurations verified.
NXVM WHP controls, MyOB300 cycle and MyPC110 DSTN fresh passed.
First PC110 cycle probe failed cleanup (3221225786) with incomplete JSON
and the reader stopped. Retained cycle-mypc110-0-whp. Only that cycle
reran, passing three desktop frames in cycle-mypc110-10-whp with identical
input and probe digests. No change to deadlines or acceptance markers.

| Artifact | Backend | Revision | SHA-256 |
| --- | --- | --- | --- |
| assets/my5160/my5160_0_5_0600_x64.exe | software | 0.5.0600 | bd01ce106d1797900fc270bfe52a43d7e8abaadfba92b1c9b6acb2b0d6620b23 |
| assets/my5170/my5170_0_5_0600_x64.exe | software | 0.5.0600 | 72958c1808a81674738811b036c7da6f08b414c0091bf0a71cdfcf0925fe2f02 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x64.exe | software | 0.5.0600 | c85312cabec67613b7af1be5054ce974e49cec20028903e00d3646710bb2c3e0 |
| assets/nxvm/nxvm_0_5_0600_whp.exe | WHP | 0.5.0600 | 9badc4b8658d35dc7ed862539c166392328ab21fe1fb5331b6c6f17f14420d2b |
| assets/nxvm/nxvm_0_5_0600_x64.exe | software | 0.5.0600 | bad93adab49b89fa389286c1064f42ae52de6fcc2de1b44852d3fe49bd283d4e |
| assets/mypc110/mypc110_whp.exe | WHP | 0.5.0600 | 793f9288dfc37ebdff6904f776a901c53ee8a8b41b27532ac61a12043b8bc674 |
| assets/mypc110/mypc110_x64.exe | software | 0.5.0600 | 146382a586b00143283bae6443e23412e6e318ec07212cbfaa700aa27dc008e1 |
| assets/myob300/myob300_0_5_0600_whp.exe | WHP | 0.5.0600 | cb6a42649907bbd958588e748f115ce7882897b83deb31b15f37857ae5575ebf |
| assets/myob300/myob300_0_5_0600_x64.exe | software | 0.5.0600 | 52e7a6f397df987344c4597a15f51baa3ae70a4444b72a2c32086ea53d998b14 |
| assets/mynes/mynes_0_0_0044_x64.exe | software | 0.0.0044 | ada87a6d22d45b8330e8fc2d2777b64698659211d0790dc8b2522fa9cf1fa080 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | software | 0.0.0007 | 671989ce007d7e0d9425758fd6f9e8abecde1959ed2e7bdc1c37a535a64a196d |
| assets/my5160/my5160_0_5_0600_x86.exe | software | 0.5.0600 | 891335f1c222fcd52ff643a762d679480d3ed642fce26ea375f713f1f909d773 |
| assets/my5170/my5170_0_5_0600_x86.exe | software | 0.5.0600 | 29d977db83602e0ea77d040f7042ba1b0016503e65afe956ef64068ee28e95ec |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x86.exe | software | 0.5.0600 | b3f9b8f34876eb637cc44fc92da8fac067f1bdb866b3cf55516fd46cad82922c |
| assets/nxvm/nxvm_0_5_0600_x86.exe | software | 0.5.0600 | 1eeaaa852fe6401f72310f6b93b1a9a81a5301001bd6328cf85237b6636d0e18 |
| assets/mypc110/mypc110_x86.exe | software | 0.5.0600 | 68370a968481d942cb906d1c687e1e0d88dcd55f07d14916f905b9c99366c5af |
| assets/myob300/myob300_0_5_0600_x86.exe | software | 0.5.0600 | 1eccaaafbb50a1ad6a64d5f5449475aa392ad090dae16f2d01b1cf1764c33484 |
| assets/mynes/mynes_0_0_0044_x86.exe | software | 0.0.0044 | aeb00b15107c08fa0949f22a3dba2ad6e91b0206ef90891182a0d5d99fbe26f3 |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | software | 0.0.0007 | ea0edac9b94626c859b6ff7f1895f23156f170db7446691f99f094bdda857f6c |

S10 accepted. Verified 6c095a20b, 89ab187bf, 0e5c1f336, 177e16a8c and 6db72cfcb on master.

## S11 Direct device detection

Independent Direct copies from S8 /NOGUIBOOT input c42f2b33, verified
S10 preview. First trial exited after five minutes of unchanged device UI.
Both FATs agree. SETUPERR.LOG empty. SETUPACT.LOG includes encinst exit 1,
Lodctr exit 0. SETUPAPI.LOG shows device class entries dated 1601-01-01
and an incomplete tail. This interrupted disk is diagnostic only.
Allocated file chains grew from 1031 to 1698 MiB, including 585 EDB
directory entries in WINNT/SECURITY. Check space and errors again
after shutdown. Do not count GUI progress as proof of install health.

Overlay samples in build/t8s11/probe and io show PIC and ongoing primary
PIO writes. Decode CHS with 16 heads and 63 sectors per track, count zero
as 256 sectors. Commands 7500–8999 requested 109035 sectors of writes.
Cluster attribution from the other copy is indicative only. With an
initial 2002-01-01 RTC diagnostic, frame 259 showed progress and 337
Regional Settings. No diagnostic date entered production.

In direct/build/shots the unchanged release went from welcome 38 to
devices 40, first visible fill around 275, then Regional Settings 348.
No key injection. Roughly 7.5 minutes before first fill. The original
five minute visual cutoff was premature. No performance comparison.
Continue in the live isolated Direct process. App Large 17/17 in 15.04 s,
both links, firmware, deployment and receiver hashes verified, production
unchanged since 6db72cfcb. Keep 0.1.0010. No desktop or T9 credit.

S11 accepted 48f7ab1a1. Continue the same guest without resetting it.

## S12 Graphical Setup blocker

On the S11 live Direct copy accept media-default regional settings and
enter a local test identity. Original Setup accepted the owner-supplied
media key. Keep all credentials private. After the computer and local
account page Setup reported insufficient space. Windows Components showed
30.0 MB required, 1.0 MB available. Preserve defaults and stop. Local
direct/build/shots frames 348, 390, 408 (blank), 556 and 567.

Offline: two equal FATs, 2012.75 MiB allocated versus 1031.09 MiB on
the original input. 903 EDB-prefixed entries under WINNT/SECURITY,
including EDB00366.LOG. SETUPERR.LOG reports system security setup
failure, SETUPAPI.LOG includes error 1450. Never qualify this copy.
No log removal or guest binary changes. App Large both links, 17/17
in 15.87 s. S10 preview, receiver seal and S5/S8 hashes unchanged.

Investigate write completion scheduling. Prior independent observation:
[IDE write interrupt timing](https://qemu.googlesource.com/qemu/%2B/60ebac16bca3e3bf07c7ae67a69a7730aaa48712/hw/ide/core.c).
A hypothesis only. Compare existing device deadlines on identical fresh
copies, measure actual guest behavior and keep historical machines intact.

S12 accepted as blocker evidence 1ffa60529 only. Installation remains open.

## S13 IDE service timing experiment

In build/t8s13 and repeat, diagnostic links change only the board HDC
service next_sector_ticks from 0 to 100000 on the nanosecond time axis.
Same S8 input, private Direct copies, no RTC override, no input. The
service is shared by PIO reads and writes. Do not infer a precise
interrupt arrival time or attribute the result to writes alone.

First device frame to rendered regional page by capture timestamps:
S11 direct 40 to 346 about 591 s, trials 37 to 179 and 38 to 178
about 277 and 272 s. First visible progress within four capture intervals
both times. These are functional observations, not throughput samples.
Both trials ended with equal FAT copies, 1138.65625 MiB allocated, three
EDB-prefixed entries including the checkpoint, SETUPERR.LOG empty and
a successful MMDRV entry. S12 was measured later on the component page
with 903 entries and only 1 MB free. Repeat past that page in production.
Use existing RunOS board policy only. Measure shared read/write pacing
cost at T closure. No guest changes, log deletion or Core special case.

App Large 17/17 in 14.01 s, both links, S10 receiver seal, firmware,
S5/S8 inputs and preview 0.1.0010 verified. Diagnostics stay private.

S13 accepted 6b2c7a9df. Qualify the board policy in S14.

## S14 Production sector service

Use the existing board HDC service field and one board time-axis constant.
No new switches, Shared changes or model-specific Core paths. Account for
the shared read/write interval in subsequent I/O measurements.

Release 0.1.0011 SHA-256 8e264063ccd82436c73246ef1ee9594157d66f0fd035d7a5d51d2a8a52663487.
App Large 17/17 in 16.66 s, both links, DOS storage, graphics, native
controls and S10 receiver seal passed. Same S8 Direct input. Local
build/t8s14 frames 35–39 from devices to first progress and 176 regional
settings. The original Setup passed personalization and local account
creation to Date and Time Settings (261) without component removal.
Date initially 1601-01-01, corrected through Setup (294). Time of day
unverified. Track RTC separately. Network installation 314 and component
copy 320–329. Continue the live guest. Verify logs offline before accepting
the installation. No desktop claim.

S14 accepted b8ad27005. Continue graphical Setup in S15.

## S15 Graphical completion and first restart

S14 Direct continuation, client frames 370 components, 387 COM+, 393
Start menu, 433 registration, 499 save, 720 cleanup, 814 Setup success.
Enter on Finish returned to NTLDR (827). Quit through the monitor before
the countdown expired (837), exit 0. Standby observer did not take over
and returned 7 after console exit. S15 App Large 17/17 in 14.48 s,
both links, S14 preview SHA-256 unchanged, receiver seal verified.

Private fixed disk SHA-256
6065280207c130ad54c69915123c59e98a29ae94944a33a500600872f7f3b859.
A separate Overlay preview matches this disk and executable. The two
FATs agree, 1326 MiB allocated and three EDB entries. Both partition
and footer match S5. EWIN2K retains 6135 files and the S5 digest.
SETUPACT.LOG ends with GUI mode Setup finished. SETUPERR.LOG empty.
SETUPAPI.LOG has 39 FILEOP_ABORT media requests, predominantly language
components plus mtstocom.exe and wbemperm.exe. No corresponding short
filenames found outside the source. Check impact before qualification.
HAL, kernel, ATAPI, PCIIDE, FASTFAT, VGA and i8042prt files exist. This
does not establish loaded driver identity. BOOT.INI retains /NOGUIBOOT
and a 30 s menu. No desktop, shutdown or independent Setup credit yet.

S15 accepted 4a440bfe7. Continue on a copy after the first restart.

## S16 First installed session

Fresh Direct copy of S15 under 0.1.0011 with the boot timeout elapsed
went black at frame 26 through 180. Monitor pause and quit succeeded
after 349 active seconds. Do not qualify automatic startup on that run.
Separate Overlay diagnostic with early Enter reached Network Identification
(trace frames 28, 53, 139 and 152). Repeated with the actual preview and
another independent Direct copy, manually selecting Professional.

Local build/t8s16/enter client frames: 28 startup, 57 network preparation,
143 wizard, 168 require explicit logon, 178 Finish, 191 logon, 226 and
251 personal settings. Owner-approved local Administrator sign-in worked.
276 Invalid System Time. Track RTC initialization before cold qualification.
286 Getting Started and desktop, 299 after Alt+F4, 309 Start via Ctrl+Esc.
323 shutdown dialog, 335 save, 373 shutting down, 410 safe to power off.
Monitor quit returned 0. Preserve this clean Direct disk, SHA-256
7d4a9860bc6d4c02aed39492f3cf5a9fe029789835e579c7436aff66e2c225ce.
Both FATs equal. Partition, footer and 6135 EWIN2K files match S5.
Local preview uses an independent matching copy in Overlay. App Large
both links, 17/17 in 21.76 s and unchanged S14 executable and receiver
seal. No automated logon or credential in the repository. Mouse, file
persistence, repeatability, RTC and automatic boot remain open.

S16 accepted 5cdbc8f2a. Keep the cold-boot checks independent.

## S17 Local RTC at power-on

Single host sample before Machine creation. Board RTC capture and restore
preserve controls and alarms. CMOS 32h supplies the century. Integration
asserts 2024-02-29 Thursday 17:36:48 BCD before both firmware boots.
App Large on Windows x64, both links, 17/17 in 16.42 s, DOS, graphics and
native input passed. Published WHP PE 0.1.0012 SHA-256
2ed074f15022675af66a1402c66ff95a09f0f832f89ec549aa2e853d27324cf9.
Receiver seal unchanged. Independent Overlay preview uses S16 disk hash.

Direct copy of the same S16 hash, build/t8s17 frames 5 countdown, 19 loader,
30 startup, 43 network, 136 logon, 168 personal settings after manual login,
173 desktop without Invalid System Time, 180 Start, 191 Run, 227 shutdown,
240 saving, 272 shutting down, 311 safe power-off. Monitor quit returned 0.
SYSTEM and scheduler log FAT writes dated 2026-12-17 12:38:44 local.
Older invalid installation timestamps remain untouched. Equal FATs, S5
partition, footer and 6135 source files intact. This run used a configured
profile. It does not establish the cause of S16 first-run black screen or
replace repeated independent qualification.

S17 accepted 0a3ccb6a1. Verify loaded drivers on a separate boot copy.

## S18 Installed driver identity

Independent S16 Direct clone with matching hash, no NTBTLOG.TXT before
the trial. Add /BOOTLOG only to the clone's existing /fastdetect
/NOGUIBOOT entry. Released 0.1.0012, automatic timeout, local build/t8s18
frames 1 menu, 21 loader, 29 graphical startup, 42 network, 136 logon,
164 expanded options, 172 shutdown confirmation without signing in,
180 shutting down, 224 safe power-off. Host quit returned 0. Equal FATs
and unchanged S5 partition, footer and 6135 source files after exit.

Fresh NTBTLOG.TXT Loaded driver records matched to installed PE
VS_FIXEDFILEINFO versions (5.0 prefix) and first 12 SHA-256 digits.
Standard PC selection agrees with repair SETUP.LOG hal.dll source.

| Image | Version suffix | SHA-256 prefix |
| --- | --- | --- |
| ntoskrnl.exe | 2195.2951 | 46517edd7667 |
| hal.dll | 2168.1 | ad863d1b51d6 |
| pciide.sys | 2195.2104 | 90b56ae04179 |
| pciidex.sys | 2195.2104 | 35769f584496 |
| atapi.sys | 2195.2247 | 2fa85e90de72 |
| disk.sys | 2195.2735 | db3f70c113ad |
| fastfat.sys | 2195.2817 | b52b7cf437a1 |
| i8042prt.sys | 2195.2936 | 2db824fff816 |
| kbdclass.sys | 2164.1 | 08717275e3f9 |
| mouclass.sys | 2139.1 | a4a1c8e63dfb |
| vga.sys | 2134.1 | 313724b279b7 |

The persistent boot log establishes system-volume writes. Module loading
alone cannot identify the bound controller, prove bus-master DMA, or
qualify pointer input. Flpydisk did not load. RunOS exposes no floppy.
Keep unmodified cold trials separate. Windows x64 App Large both links,
17/17 in 14.91 s. Revalidated S17 published preview and S10 receiver seal.

S18 accepted 6b6912087. Exercise the interactive desktop on an unmodified S16 clone.

## S19 Interactive cold boots and persistence

Unmodified S16 clone, 0.1.0012 Direct, automatic timeout. Local build/t8s19
frames 22 loader, 28 graphics, 41 network. Synthetic Window key messages
alone failed to establish pause. Native Console Ctrl+Alt+P returned
Machine paused. Monitor r resumed animation at 79. The capture helper
matched only the normal title and missed paused frames. No frame stability
claim. 145 logon, 178 personal settings, 187 desktop. Closed welcome.
Window capture and right click opened the desktop menu at 197. 206 New,
216 text document, 223 Notepad, 230 runoswhp, Ctrl+S, 239 desktop file,
254 shutdown, 339 safe power-off, monitor quit 0. Exact eight-byte content
in Desktop RUNOS.TXT on disk. Closed SHA-256
cc0036107c38b1782f121d8ae6aa3490799ceb23905082cb12f4abe3a0a9ce9e.

Fresh process and matching copy, build/t8s19b. Manual Enter, 9 loader,
18 startup, 31 network, 122 logon, 159 desktop file. Typing a prefix
without established desktop focus did not open it. Right-clicked file,
181 Open, 189 Notepad displayed the exact marker without retyping.
206 shutdown, 244 safe power-off, quit 0. Marker unchanged offline.
Both trials retained matching FAT copies, S5 partition and footer and
6135 source files. Button response does not measure raw motion.
Windows App Large both links, 17/17 in 17.62 s. Published S17 executable,
firmware and receiver seal reverified. Guest restart and timed work remain.

S19 accepted e29de9aee. S20 owns restart. S21 audits T8 and pauses before the next admission.

## S20 Guest restart

Direct copy of S19 cc0036107c38, unchanged release. External sampler
records frame, PID, elapsed, kernel and user ms in build/t8s20/metrics.csv.
One child handle, PID 7392 throughout. Frames 3 menu, 9 loader, 21 GUI,
35 network, 126 applying settings, 133 logon. Select Restart at 143,
confirm after 148, 152 shutdown, 187 NTLDR without host reset, 194 loader,
207 GUI, 217 network, 313 logon. Set Shut down at 330, confirm after 334,
374 safe power-off and monitor quit 0. Sampling about every two seconds
missed the firmware banner. This is a lifecycle trial including manual
interaction, not a controlled speed comparison.

| Frames | Wall s | Process CPU s |
| --- | ---: | ---: |
| 35–126 | 175.320 | 178.046 |
| 148–187 | 77.123 | 77.984 |
| 217–310 | 179.877 | 183.453 |
| 334–374 | 77.686 | 78.109 |

Desktop marker intact, equal FATs, S5 partition, footer and 6135 source
files unchanged. S18 kernel, HAL and all listed driver version and hash
prefixes matched after restart. App Large 17/17 in 14.86 s including both
links. S17 WHP preview and S10 receiver seal reverified.

S20 accepted 8d4a49ae9. Proceed only to T8 audit and closure.

## S21 Preinstalled acceptance

### Boot chain and performance

Windows x64 WHP, AMD64 family 26 model 36 stepping 0, Balanced, one VP,
128 MiB, Standard PC PIC and compatibility IDE PIO. Same host, serial,
no concurrent builds or tests. External sampling, no production probes.
Local build/t8s21 has the harnesses, sample logs, frame sequences and
metrics.csv files. See S20 for in-process restart and S19 for persistent
writes. Use [manual steps](../../../app-runos/README.md#windows-2000-professional-sp2-oem-preview)
on private copies only.

Trace-only link wraps successful sector calls and WHP returns on the
S19 image. No writes to the base. Correlate the first LBA of each file
from its FAT entry with the 1-based read ordinal in io/io.csv. This
establishes reads, not instruction execution by each file. S18 supplies
independent loaded module evidence.

| First read | LBA | Object |
| ---: | ---: | --- |
| 1 | 0 | MBR |
| 2 | 63 | partition boot |
| 6 | 1636448 | NTLDR |
| 729 | 1401824 | BOOT.INI |
| 1046 | 1504480 | HAL.DLL |
| 1143 | 1066976 | NTOSKRNL.EXE |
| 9047 | 1067168 | PCIIDE.SYS |
| 9923 | 1077280 | ATAPI.SYS |
| 10116 | 1096992 | DISK.SYS |
| 10292 | 1125024 | FASTFAT.SYS |

F000:B113 at those transfers. First CS 8 read at ordinal 11298, LBA 0,
IP 800694F0. Kernel also reads LBA 63 at 18031 and ATAPI at 21523.
Last read at 8:F70EECD0. Trace to the network page including stop:
56502 sectors read, 364 overlay writes, 1012940 memory, 615104 port,
43002 halt and 1916 other VP exits. No claim of device DMA, direct
linear framebuffer support, or a breakdown of the long network wait
from this earlier interval.

First supported SP2 reference. On separate matching cc0036107c38
Overlay clones, Enter at first sampled NTLDR menu to first matching
network preparation client pixels excluding the animation strip.
Process times from GetProcessTimes, about 1.94 s sampling. No login
or shutdown time in this metric. Four exits 0, 120 s per run limit.
Warm wall/CPU seconds 46.796/43.531. Measured 46.559/42.516,
48.976/45.233 and 48.715/44.733. Wall median 48.715, range 2.417,
p95/max 48.976. CPU median 44.733, range 2.717, p95/max 45.233.
No equivalent T7 Windows path. No speed comparison to DOS or Setup.

T7 control comparison against 27be1b077. Same DOS 5 source and firmware,
new clones. One warm pair then five alternating pairs per block on
qualify.cjs and graphics.cjs. All 48 including warmups passed. Median /
min / max, nearest-rank p95 equals max. Milliseconds except host and guest
seconds and CPU percentages. CPU row is graphics client process time in ms.
The short idle estimate subtracts rounded CPU counters and can be slightly
negative. Do not interpret it as a physical CPU rate.

| Metric | 0.1.0007 | 0.1.0012 | Median delta |
| --- | --- | --- | --- |
| prompt | 1841.15 / 1805.18 / 2403.49 | 1846.66 / 1773.46 / 1994.02 | 5.51 |
| work | 212.43 / 199.96 / 214.93 | 211.32 / 200.62 / 214.30 | -1.11 |
| pauseBusy | 15.49 / 15.19 / 15.98 | 15.75 / 15.12 / 31.53 | 0.26 |
| resume | 15.01 / 14.72 / 15.68 | 15.10 / 14.80 / 15.89 | 0.09 |
| key | 124.36 / 117.11 / 125.23 | 123.92 / 87.60 / 127.80 | -0.44 |
| pauseMasked | 15.31 / 11.16 / 15.73 | 15.43 / 14.91 / 15.57 | 0.12 |
| pauseIdle | 15.77 / 14.62 / 16.05 | 15.87 / 2.07 / 16.21 | 0.10 |
| idlePercent | 36.66 / -0.04 / 42.93 | 3.12 / -0.03 / 30.46 | -33.54 |
| reset | 46.70 / 34.19 / 47.74 | 47.02 / 46.70 / 47.46 | 0.32 |
| reboot | 466.65 / 460.35 / 478.89 | 475.82 / 461.61 / 480.24 | 9.17 |
| readback | 539.19 / 534.46 / 556.85 | 539.08 / 533.84 / 542.22 | -0.11 |
| quit | 53.92 / 52.29 / 64.58 | 54.27 / 52.38 / 56.20 | 0.35 |
| runningCPU | 99.00 / 95.10 / 99.70 | 96.50 / 86.90 / 97.30 | -2.50 |
| host | 1.18 / 1.17 / 1.19 | 1.18 / 1.16 / 1.35 | 0.00 |
| guest | 1.10 / 1.08 / 1.10 | 1.10 / 1.09 / 1.12 | 0.00 |
| paint | 189.17 / 172.74 / 233.70 | 205.34 / 188.23 / 209.22 | 16.17 |
| wall | 2922.00 / 2890.00 / 3093.00 | 2953.00 / 2922.00 / 3109.00 | 31.00 |
| cpu | 1031.25 / 1031.25 / 1109.38 | 1187.50 / 1078.13 / 1203.13 | 156.25 |

Confirmation after spread above 25% and graphics CPU median above both
10 ms and 15%. All observations retained including warmups locally.

| Metric | 0.1.0007 | 0.1.0012 | Median delta |
| --- | --- | --- | --- |
| prompt | 1842.33 / 1787.41 / 1871.30 | 1813.41 / 1765.01 / 1934.72 | -28.92 |
| work | 212.33 / 200.78 / 215.54 | 214.64 / 200.81 / 216.09 | 2.30 |
| pauseBusy | 15.72 / 13.16 / 16.12 | 15.54 / 15.24 / 15.89 | -0.18 |
| resume | 14.73 / 3.19 / 15.74 | 15.12 / 14.99 / 15.35 | 0.39 |
| key | 125.08 / 35.42 / 125.99 | 125.84 / 124.48 / 127.17 | 0.76 |
| pauseMasked | 14.79 / 7.06 / 15.70 | 14.76 / 14.70 / 15.04 | -0.03 |
| pauseIdle | 15.60 / 9.37 / 16.29 | 15.78 / 15.40 / 16.63 | 0.18 |
| idlePercent | 27.58 / 1.58 / 47.65 | 22.82 / 0.04 / 47.44 | -4.75 |
| reset | 47.08 / 46.00 / 51.13 | 46.76 / 46.06 / 48.01 | -0.33 |
| reboot | 474.70 / 371.79 / 475.57 | 477.41 / 476.50 / 494.01 | 2.71 |
| readback | 543.02 / 534.06 / 546.32 | 537.61 / 535.86 / 542.05 | -5.41 |
| quit | 55.84 / 41.79 / 56.92 | 54.35 / 53.05 / 65.53 | -1.49 |
| runningCPU | 96.90 / 91.50 / 98.50 | 96.00 / 95.70 / 97.10 | -0.90 |
| host | 1.17 / 1.16 / 1.19 | 1.18 / 1.18 / 1.22 | 0.00 |
| guest | 1.09 / 1.09 / 1.10 | 1.10 / 1.09 / 1.10 | 0.01 |
| paint | 219.02 / 218.19 / 235.29 | 207.30 / 194.57 / 235.37 | -11.72 |
| wall | 2984.00 / 2812.00 / 3031.00 | 3047.00 / 2844.00 / 3578.00 | 63.00 |
| cpu | 968.75 / 796.88 / 1015.63 | 1015.63 / 906.25 / 1078.13 | 46.88 |

The first graphics CPU flag (+15.15%) did not recur (+4.84%). Both CPU
medians increased. Keep this cost visible. No consistent above-limit
regression and no speedup claim. Paint direction changed. High variance
in short waits relative to the host timer step precludes small-effect
claims. The idle estimator cannot establish an improvement. All direct
controls stayed below 1 s and guest work below 10 s. These DOS controls
do not characterize the cost of 640x480 planar Windows painting.

### Cumulative review from 27be1b077

1. **Pass, checks at the owning boundary.** PCI enable, bus, function and
   slot checks encode config-space absence. The FEE00000 hole and fixed
   compatibility decode are deliberate non-APIC hardware behavior. Clock
   seeding propagates Board status and preserves alarms. No new CPU
   fallback, unsupported opcode bypass or repeated VHD validation.
2. **Pass, ownership.** Product samples civil time, Board encodes it.
   Machine session owns the PCI address latch and clears it on reset.
   The Board installs routes on the public port API only with IDE present.
   Fixed IDs and pacing are App decisions. Generic VGA owns latch logic,
   DAC lookup and geometry. No reverse dependency or new shared ABI.
3. **Pass, reuse.** Keep one ATA service interval for reads and writes,
   one DAC expansion for both graphics paths and one planar-height rule
   for blank and visible snapshots. No second RAM or PCI routing framework.
   The two consumers of runos_pc_create share calendar setup. Production C and headers +178/-31. C and ASM checks +141/-1. No test
   fixture or instrumentation linked into the preview.
4. **Pass, decisions.** Windows x64 source before and after, excluding
   comments and literals. One plus if, loop, non-default case, conditional
   and short-circuit operators. Changed functions 13 to 25, decisions
   96 to 130, maximum 20 to 21. Added PCI decisions select the register,
   slot, byte lane and write width, and install routes. The session checks
   IDE presence and setup success. Calendar changes sequence seed and
   failure cleanup. VGA changes distinguish EGA and VGA compare, write
   mode, mask and height. Test increases assert register and pixel values.

| File | Function and score |
| --- | --- |
| app-runos/src/board/ata.c | runos_ata_attach 2→2 |
| app-runos/src/board/pc.c | runos_pc_create 6→7, packed_bcd new→1, seed_clock new→2 |
| app-runos/src/board/pci.c | configuration new→7, read_lane new→2, select_address new→2, runos_pci_install new→3 |
| app-runos/src/machine/driver.c | reset 2→2 |
| app-runos/src/machine/session.c | runos_session 9→11 |
| app-runos/src/product/main.c | start 20→21 |
| app-runos/test/integration/firmware/check.c | main 1→6 |
| src/x86-nxvm/chips/video/video.c | x86_video_ega_color_compare 5→5, x86_video_ega_write_source 6→7, x86_video_ega_planar_write 15→17, x86_video_ega_display_kind 9→12, x86_video_capture_ega_planar_snapshot 18→18, x86_video_capture_vga_mode13_snapshot 8→8, x86_video_capture_blank_ega_snapshot 8→7, x86_video_dac_color new→1, x86_video_planar_height new→3 |
| test/x86-nxvm/chips/video/vga_mode12_smoke.c | set_crtc new→1, check_compare new→3, check_stencil new→1, main new→6 |

Integration JS exercise 9→10 excluding nested functions. The sole new
branch rejoins a split firmware banner only at a monitor Running line.
The firmware still has to emit the complete prefix. No stream change
for DOS scenarios or the monitor check.

5. **Pass, traceability.** Product start handles the partially created
   Machine before releasing the media registry and disk. Engine reset
   clears PCI selection before Core reset. ATA pacing uses one shared
   nanosecond interval through Board configuration. The VGA owner uses
   the same height for active and blank output. See S7/S10 strict builds,
   manifests, S17 RTC assertions and S20 actual reset and teardown.
6. **Pass within the declared limits.** See S21 paired controls and boot
   trace above. Repeatable network delay, host CPU use and slow planar
   redraws remain limitations. S20 shows the wait repeated after reset.
   No claim of fast Windows graphics, full device fidelity or Setup
   repeatability. Preserve manual HAL choice, old timestamps, first-run
   stall and S15 optional file request findings with this specific image.
7. **Pass after correction.** Translated boot code exercises PCI identity
   and real disk I/O. Firmware check owns calendar assertions. Shared
   video test mirrors chips/video. S10 Shared inventory rechecked against
   registered cases: x86 711 (540.80 s plus 41.51 s retry), x64 717
   (504.76 s), x64 integration 65 (171.84 s), standalone 221 each
   (36.77/119.76 s). See S10 for failures, specialized checks and three
   WHP products. No subsequent changes to shared src, test, cmake, tools,
   rules or root build graph. Reverified 19 receivers and their configs.
   The App delta was rebuilt separately. S17 DOS, graphics and native
   controls apply to the identical S21 release. No x86 WHP product.

   Final Windows x64 App Large both links. 17 registered, 16 passed on
   first run (57.16 s). runos.post missed the second banner after the
   monitor inserted Running between Start Se and aVGABIOS. Logs show
   full mode 3 and BIOS output. Preserved failure. Replayed the captured
   split, every byte position and a missing byte. Only this POST branch
   changed. Its rerun took 2.24 s with the original limits. Registered
   list equals 17 distinct passes, no skips. No second execution of
   unaffected tests. S17 preview 0.1.0012 in both deployment and manual
   folder SHA-256 2ed074f15022675af66a1402c66ff95a09f0f832f89ec549aa2e853d27324cf9.
   Diagnostic and all four release Overlay disks retained S19 SHA-256.
   No guest disk, credentials, private captures or firmware added to Git.

Preinstalled SP2 OEM Standard PC accepted within the stated boundaries.
Pause after T8. No independent installation qualification claimed.
