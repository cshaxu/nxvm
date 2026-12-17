# M1 T6 Writable DOS boot

[Proposal](../proposals/m1-dos-boot.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 3a8c8c555 |
| S2 | Accepted 1475cb59f |
| S3 | Accepted 8ff98109a |
| S4 | Accepted ca10773a1 after Shared and receiver delivery |

## Coverage ledger at entry

| Owner | Requirement and fixture | Evidence required | Gap |
| --- | --- | --- | --- |
| S1 storage | Generated fixed and damaged images, conflicting opens | First/last/past, size overflow, footer, exclusive lease, close, launch and config | S1 below |
| S2 Board | Disposable image and ATA task file | CHS, CMOS, LBA28, IDENTIFY, IRQ, BIOS size, reset mid-transfer | S2 below. Between sectors passed S3 |
| S3 machine | Local DOS clone, guest commands and failure injection | Original MBR, prompt, errors, flush and reset while leased | S3 below |
| S4 product | Same disposable boot clone and offline Windows mount | Marker across reboot and relaunch, bounds and intact footer, timing and quality | Verified in S4 final evidence |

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

## S4 — Persistence qualification

Preview 0.1.0006 x64 WHP SHA-256
ea9abca6c04c0d2dbd2471f8bf233c8830aed7f117faccda8fb18064ce002223.
Same imports. [Manual checks](../../../app-runos/README.md). The private
DOS 5.00 clone remains selectable without a command line.

### Interim review against b2221f203

1. Input validation is limited to INI syntax, lease and format, controller
   bounds, keyboard repertoire and real fallible calls. The pre-open checks
   geometry without write access. The final lease checks it again because
   another process can replace a file between opens.
2. Product owns lifetime. Board supplies geometry and neutral media binding.
   Storage owns fixed sectors and uses Lib DIRECT. No Core, public ABI,
   raw HDD, Shared or P57 edits.
3. Production +481/-37 lines across 14 files. One public controller, no
   device copy or side channel. Both Machine links use the same objects.
   Test scenarios share the process harness.
4. Release C decision counts below. Added paths implement media, config and
   DOS key entry. The retry path reports whether borrowed storage can close.
5. On join or unresolved teardown failure retain backing until process exit.
   Release registry after Machine and report close errors. Each direct write
   flushes the stream. No guarantee against power loss. Review tightened the
   host marker check to exact bytes and limited paced entry to 24 characters.
6. First baseline below. No comparable DOS path at task entry. Active DOS
   keyboard wait is expensive. Investigate during interactive qualification.
7. Units mirror storage. Product, firmware and offline media scenarios live
   under integration by owner. Large x64 Release inventory 17 unique cases,
   17 passed once on final inputs in 13.99 s, slowest console 3.15 s.
   Deployed PE checks cover stripped output. No failure reruns hidden.

C complexity uses one plus branches, loops, non-default cases, ternaries
and short circuits per changed function. Across these functions decisions
42 to 145, maximum interact 23 to 26 for Enter and running-only guest lines.
No removed functions. Single numbers are new.

| File | Functions |
| --- | --- |
| ata | runos_ata_geometry 4, runos_ata_configure 3, runos_ata_attach 2 |
| media | query 1, result 3, record 3, read_disk 2, write_disk 2, runos_media_create 4 |
| pc, probe | runos_pc_create 3→6, runos_finish_machine 2→3 |
| session | read_command 6→9, key_event 1, tap 2, send_line 6, send_input 3→4, interact 23→26, runos_session 6→6 |
| config | trim 6, disk_value 11, resolve_disk 9, runos_config_disk 14 |
| main | disk_failure 1, start 17, main 6→4 |
| vhd | read_be32 1, read_be64 1, validate_footer 10, inspect_disk 6, runos_vhd_size 4, runos_vhd_open 3, runos_vhd_close 1, runos_vhd_read 2, runos_vhd_write 2 |

### Timings and bounds before large disk translation

Measured preview 85fec796311c6bb14fd8935a84e82eb3d025592dd49be1b1a4ee07896bc48c31.

Ryzen AI 9 HX 370, Balanced, Release preview, serial fresh clones, no
concurrent build or test. Milliseconds to prompt including two simulated
Enter keys. Write includes paced keyboard and prompt return, not IDE
throughput. Quit measured at command prompt. Final active interval process
CPU percentages per logical processor for first and second launch.

| Pair | Boot | Write | Reset | Restart | Quit A | Quit B | CPU A | CPU B |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Warm | 1618.9 | 736.6 | 469.4 | 443.5 | 26.2 | 51.3 | 92.9 | 98.4 |
| 1 | 1777.3 | 845.6 | 479.6 | 439.0 | 32.1 | 29.3 | 99.4 | 97.8 |
| 2 | 1683.0 | 764.1 | 370.3 | 533.5 | 58.9 | 39.6 | 85.6 | 96.2 |
| 3 | 1678.9 | 833.7 | 367.2 | 528.0 | 38.0 | 41.0 | 98.8 | 99.1 |
| 4 | 1702.2 | 845.7 | 482.5 | 680.1 | 67.0 | 41.6 | 97.4 | 89.5 |
| 5 | 1738.6 | 860.0 | 374.4 | 553.6 | 37.3 | 46.2 | 101.2 | 96.3 |
| Median | 1702.2 | 845.6 | 374.4 | 533.5 | 38.0 | 41.0 | 98.8 | 96.3 |
| Range width | 98.4 | 95.9 | 115.3 | 241.1 | 34.9 | 16.9 | 15.6 | 9.6 |
| Nearest rank p95 and max | 1777.3 | 860.0 | 482.5 | 680.1 | 67.0 | 46.2 | 101.2 | 99.1 |

Reset, restart and both quit columns exceeded 25% relative spread.
All launches within 10 s and quits within 1 s. No speedup claim.
Identical post-write clones. MBR and footer unchanged. Reset retained the
lease. Two guest reads and a separate offline FAT16 directory walk verified
RUNOS.TXT (nine bytes including CRLF), SHA-256
eb1f714a251b3e5d3029e93a6744283f776db0ca743527179c205aa44bc24cd5.
Windows OpenVirtualDisk identified a fixed disk. Read-only attach failed
with Win32 1314. Native volume verification is still outstanding.

### Large disk finding

Owner requested a single DOS 6.22 fixed VHD with HIMEM, SMARTDrive and
the supplied English Windows 2000 Professional SP2 OEM installation tree.
ISO SHA-256 de2ac8a6d475912c93bbfd68a4e195ea1738d5874d031183ad141f7a6e4d5232.
Local assets only. Used the owner's DOS 6.22 boot files, HDD boot code,
SMARTDrive 5.0 and a new FAT16 layout. Copied 6135 files into EWIN2K.
Physical 4092/16/63, 4124736 sectors, FAT BPB 64 heads, 1500 MiB free.

The DOS bootstrap ran WINNT.EXE in the guest. With no BIOS translation
AH=08 returned DH=0F and CX=FEFF. Setup hit a SMARTDrive write error.
Disabling write-behind stalled after DOSNET.INF. Moving DOS low and
omitting the cache in diagnostic clones did not prove recovery.
Request SeaBIOS LBA translation through CMOS 39 for more than 1024
complete physical cylinders. Exact capacity remains available via LBA.
The same large fixture now reports DH=3F CX=FDFF. A guest regression
test wrote and read CHS 256/0/1. The host verified the entire sector at
LBA 1032192 and unchanged footer. The original read/write cache profile
then advanced to Setup file copying. This is a DOS disk diagnostic only.
Windows boot, desktop and Setup acceptance remain open.

The unmodified DOS 6.22 read/write cache configuration identified SMARTDrive
5.0 with 8 MiB. The stripped preview on a fresh local clone reached the
Windows 2000 source prompt via cd ewin2k, cd i386, winnt and left its
image byte-identical. Clean VHD SHA-256
1246cadca35ee491e91d9053fb956dc989b0166a36900fea6146373137c969d3.
On a separate clone the Release executable finished the DOS portion of
Setup and requested a restart. The process exited normally at that prompt.
Checkpoint SHA-256
f24cc8d76592fd590769837fe7666ea5316800a6a92ee5df539b50dd3412ce05.
Confirmed original MBR, full installation source cluster range and footer.
The partition boot sector changed. NTLDR, BOOT.INI, BOOTSECT.DOS and the
two temporary Setup directories were present.

Cold boot from a further copy reached Setup is starting Windows 2000.
No visible progress over a 110 s run. Four parked observations showed
0008:803A408A halted. Separate diagnostic using public Machine observation
reported EFLAGS 0046 with IF clear before and after keyboard input.
No cause or Windows compatibility inferred. Preserve this checkpoint
for the later Windows task. Never skip the halt or forge a wakeup.

### Final stripped preview after translation change

Repeated the same exclusive workload with the new hash after the diagnostic
processes exited. Reset and first-session quit were noisy by the predeclared
25% criterion. All functional bounds passed. No comparative inference.

| Pair | Boot | Write | Reset | Restart | Quit A | Quit B | CPU A | CPU B |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Warm | 1497.6 | 781.8 | 369.1 | 428.8 | 54.4 | 51.5 | 98.3 | 98.8 |
| 1 | 1441.1 | 867.5 | 415.4 | 445.6 | 42.8 | 48.9 | 101.0 | 100.0 |
| 2 | 1484.0 | 866.5 | 382.5 | 416.9 | 54.1 | 55.2 | 99.6 | 98.9 |
| 3 | 1574.1 | 760.1 | 383.8 | 516.8 | 39.1 | 48.6 | 98.1 | 97.7 |
| 4 | 1483.7 | 745.7 | 366.5 | 429.0 | 55.4 | 53.4 | 99.9 | 99.3 |
| 5 | 1402.3 | 865.4 | 482.9 | 429.0 | 53.4 | 50.3 | 99.5 | 101.9 |
| Median | 1483.7 | 865.4 | 383.8 | 429.0 | 53.4 | 50.3 | 99.6 | 99.3 |
| Range width | 171.8 | 121.7 | 116.5 | 99.9 | 16.2 | 6.5 | 2.9 | 4.2 |
| Nearest rank p95 and max | 1574.1 | 867.5 | 482.9 | 516.8 | 55.4 | 55.2 | 101.0 | 101.9 |

### S4 native Console and display selection preview

Deployed x64 WHP SHA-256
6a36e41851a8c4a8c9894646ad98f5694c701ab1eb2e3e4afd6222a63a1dccef.
The earlier timing series predates this build. Native Windows Console uses
Emulator Product and KVM input. Redirected streams retain diagnostic dumps.
The pinned VGA ROM supplies packed glyphs for the 80x25 nine-dot mode 3
raster. CAF selects the presentation on the next frame without guest input.
Guest graphics continues to require Window. Custom fonts, other text
geometries and captured pointer interaction remain unqualified.

A disposable DOS 5.00 boot exercised ver, scroll, cls, CAF to a visible
720x400 client and back, CAM without capture, CAD, CAP and monitor quit.
The prompt region contained 66 non-black pixels on this host. The restored
screen contained a single prompt. A separate client capture retained the
ver response. Ctrl+Alt+Delete reached DOS and SeaBIOS wrote 02 then 06 to
CF9. The board system-reset request consumes the Machine cold reset once.
The date prompt returned. No reset is coupled directly to a hotkey.

VGA 3C0 address readback restores display enable after the firmware updates
attributes during cls. Shared x86-nxvm independent tests passed 220/220
per width. App configuration passed 17/17 including both link checks.
Deployed lease test, P57 equality and LF checks passed. All 19 receivers rebuilt. Matched published SHA-256, PE machine and
subsystem, WHP import, banner and revision against the receiver matrix.
Full regression, product probes and offline attach remain outstanding.

On a disposable NT Setup checkpoint, default HAL termination followed a
local APIC version read at FEE00030. The diagnostic at the halt requested
MPS 1.1. Setup F5 exposed Standard PC and the selected row was verified in
the Window client. On one instrumented
Standard PC run, VGA accesses continued beyond the old halt. A white
screen coincided with text snapshots containing FF character and FF
attribute. The VP subsequently halted at 0008:803A6B92 with IF clear.
Other instrumented boots reported Machine error before F5 during concurrent
builds. Retain these failures and repeat in isolation. Neither the new
halt cause nor Setup compatibility has been established.

### S4 DOS pointer regression

A native Windows Console motion event stopped the previous preview at
the DOS prompt on both 5.00 and 6.22. An idle 6.22 control ran 75 seconds.
The live AT executor received INVALID_STATE when the controller AUX port
or PS/2 reporting was disabled. Only this mouse delivery result is now
treated as no packet. Other errors still propagate.

Replaced the local preview with x64 WHP SHA-256
3fef7630069aa4b63577224cccf3f76703f48ebbbbf53ae73615476bbe3b6d73.
The DOS 5.00 native regression moves the pointer before ver and checks
the response, scroll, cls, Window round trip, guest reboot and pause.
On a 6.22 clone a visible test had stray input before ver. Retained that
sample. A hidden Console with 12 motion events returned the 6.22 version,
paused and exited. App tests passed 17/17 including enabled IRQ12 delivery.

Shared x64 verification stopped at verify-core-controller-authority.
The check expects literal lib_i32 for retirement_time_contract_is_valid
while Base configuration.c defines a static lib_bool (e165a2b1b).
No controller or verifier change is part of this App correction.

### S4 fixed VHD access modes

Published preview SHA-256
25a3ae4b0524195419c0ac35096484259b775be3db8fd57f54bb08dc882cfb66.
RunOS uses Storage Direct or Overlay via fixed_disk0_mode. The existing
path-only contract stays Direct. The example selects Overlay explicitly.
The one lease survives guest resets. The read-only base uses shared reads
and private dirty pages, with no merge or sidecar.

App 17/17 and deployed lease checks passed. Two concurrent Overlay handles
saw independent bytes. DOS 5 wrote and read RUNOS.TXT after reset on a
read-only Overlay base. All base bytes including footer matched after exit.
Direct repeated the write and reset and read the marker in a new process.
DOS 6.22 with SMARTDrive booted from a 4124736-sector Overlay clone,
accepted mouse motion and ver, paused and exited with unchanged file hash.
These tests do not replace the outstanding Windows offline mount check.

### S4 VGA cursor and Setup restart investigation

Published local WHP preview SHA-256
4468a207663d47cd5fcf2c99e22a29f9d2fbf99da072c7a908aa68ef2736be0f.
No local disk, INI or firmware replacement. A diagnostic snapshot showed
(0,0), scan lines 6 through 7 in a one-line cell. The color CRTC route
exists before VGA configuration. Changing only the later port list missed
it. With 3CCh readback and paired VGA CRTC OUTW in the shared port writer,
the BIOS sets 16-line cells with cursor lines 13 through 14. Native DOS 5
VER moved the cursor from column 2 through 5 on row 11 to (2,16), zero
based. An isolated desktop avoids interference from interactive typing.
After scrolling and CLS the native check requires a visible cursor after
the sole prompt and a lit underline pixel there in Window. CAF round trip,
mouse, CAM, CAD, CAP and quit passed. App suite 17/17 and deployed lease
passed. Local evidence in build/native75.log and build/shots/window73.png.

On a fresh Direct copy of the DOS 6.22 image, the redirected diagnostic
observed keyboard port consumption and CF9 writes 02h then 06h after
Enter. Native console input on a second copy reached the installation
menu about one second after one Enter, then Setup is starting Windows
2000. This does not rule out an input failure in another session. The
later IF-clear halt remains open. Previous receiver hashes predate the
CRTC change. Shared verification and native offline attach remain required.

Repeat with the published bytes on a fresh 4,124,736-sector Direct clone
(build/enter74.log) reached the restart prompt with the cursor disabled.
One console Enter reached Installation/Upgrade in the second 500 ms sample.
Cold boot of that completed copy in Window showed four seconds remaining.
Window Enter advanced to hardware inspection by 1.35 s, then the blue
Setup starting screen. Local client captures in build/shots/nt74-0.png
through nt74-3.png. This second Enter exercised the boot menu only.
Independent x86-nxvm tests passed on x86 and x64 (three focused cases and
217 remaining per width). Frozen tree diff against 0a3df3fc1 was empty.

### S4 final evidence and T6 review

The earlier counts and profiles above describe intermediate builds.
This review covers b2221f203 through the final inputs, including the
Shared prerequisite and preview corrections. Owner requested delivery
and handoff after this S. No Linux claims or new NT qualification.

1. **Validation — pass.** Check the actual boundary. INI rejects duplicate
   keys and unknown modes. Sector bounds exclude the footer. Probe and
   final lease are separate opens with a real replacement window.
   Unsolicited motion before reporting is ignored only for inactive AUX.
   The authority gate had assumed all five validators returned lib_i32.
   It now checks public lib_i32 and private static lib_bool definitions,
   rejecting misplaced definitions of either type without rejecting calls.
2. **Dependencies — pass.** Product owns handles and input lifecycle.
   Board supplies geometry and the CF9 reset request. Machine owns time
   and reset, Storage uses the Lib lease, Emulator owns host presentation.
   The VGA writer handles the adjacent data byte because the color route
   predates VGA configuration. No C&T or EGA pairing. No backend test
   in consumers. Both Machine links passed. P57 eight-tree diff empty.
3. **Reuse — pass.** One VHD payload path and one IDE device. Overlay
   lives in existing Lib storage. Native UI and redirected monitor serve
   interaction and repeatable diagnostics respectively. Mode 3 Window
   expands glyphs from the pinned ROM, Console retains the cells.
   Added lines implement the disk, display and lease contracts and their
   fixtures. No copied device, second executor or guest loop substitution.
4. **Complexity — pass with cost recorded below.** The INI grammar,
   lifecycle outcomes and two presentation forms account for added
   decisions. Keep mode selection at the product boundary and cursor
   routing local to VGA. Large existing contract tests reuse their tables.
   The board configure function remains at 40 and the video contract
   test loses a decision. Test control flow includes real process waits.
5. **Readability and lifecycle — pass.** Follow start through lease,
   attachment, pause, reset, join and release. Keep backing alive on
   unresolved teardown. The native fixture uses its own desktop and
   checks the prompt, visible cursor and painted underline. The mount
   helper closes on attach failure and detaches even on marker failure.
6. **Performance — pass for this baseline.** No earlier writable DOS
   path at T entry. The following release measurements qualify bounds,
   not speedup. Keep DOS busy-wait CPU cost open for interactive DOS.
7. **Tests — pass.** Storage unit cases mirror source. Integration cases
   map to firmware, product and storage. Final RunOS Release 17/17 in
   14.05 s plus deployed native, lease and disposal probes. Independent
   x86-nxvm 220/220 per width. Full Windows graph checked by name against
   registration, no missing, skipped or duplicated names within a lane.
   x64 build with specialized gates 468 s, x86 505 s. x86 unit 709/709
   in 486 s, x64 unit 715/715 in 519 s, serial x64 integration 65/65 in
   196 s. Independent packaging and deployed tests cover distinct graphs.
   RunOS targets WHP x64 only. No additional x86 RunOS product.

#### Offline volume

The unelevated read-only attach returned 1314. With UAC the original
zero-signature clone reached volume discovery but returned Win32 21.
Changing only bytes 440–443 on another disposable copy allowed discovery,
marker verification and detach. The fixture now initializes that field
in memory before first boot after checking the qualified raw SHA-256.
Guest checks compare the complete prepared MBR and footer. The original
image and the earlier zero-signature boot proof remain unchanged.

The formal Windows check after Overlay reset and discard, Direct write,
reset and relaunch verified RUNOS.TXT by disk number without assigning
a drive letter. Whole VHD SHA-256 before and after read-only mount:
1fbf18c22c4d29e6d4ae936547adf89e04ab0d35b3d283358f220f491a5c1e84.

#### Final performance

Local s4final trial logs. Same stripped preview, serialized runs,
one warmup (0) then five samples. Each trial creates its own signed
clone. Total includes fixture preparation and integrity checks. O and D
mean Overlay and Direct, R is a subsequent Direct launch. Milliseconds
except CPU as percent of one logical core. Nearest-rank p95 equals maximum.
Direct quit spread exceeds 25% of median. No timing failures or retries.

| Trial | Total | O prompt | O write | O reset | O quit | D prompt | D write | D reset | D quit | R prompt | R quit | O CPU | D CPU | R CPU |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | 8389.0 | 1734.4 | 865.1 | 483.4 | 57.0 | 565.1 | 751.6 | 466.8 | 39.3 | 557.7 | 44.4 | 97.4 | 93.1 | 97.6 |
| 1 | 8456.2 | 1732.1 | 833.9 | 482.2 | 46.2 | 546.2 | 848.7 | 383.5 | 41.9 | 542.5 | 53.2 | 98.0 | 98.3 | 98.5 |
| 2 | 8170.7 | 1580.8 | 770.8 | 496.4 | 39.9 | 601.3 | 882.1 | 392.5 | 38.1 | 558.7 | 56.3 | 98.7 | 99.2 | 97.1 |
| 3 | 8180.7 | 1698.8 | 781.0 | 500.0 | 39.8 | 551.6 | 864.0 | 488.6 | 40.4 | 454.5 | 54.0 | 95.4 | 96.3 | 99.4 |
| 4 | 8561.8 | 1651.0 | 783.3 | 501.2 | 41.7 | 532.3 | 833.7 | 499.3 | 55.2 | 557.9 | 51.5 | 99.8 | 95.5 | 97.3 |
| 5 | 8625.5 | 1769.3 | 767.0 | 500.7 | 39.3 | 559.0 | 877.6 | 484.1 | 39.9 | 555.7 | 56.6 | 97.2 | 95.9 | 94.6 |
| median | 8456.2 | 1698.8 | 781.0 | 500.0 | 39.9 | 551.6 | 864.0 | 484.1 | 40.4 | 555.7 | 54.0 | 98.0 | 96.3 | 97.3 |
| range | 454.8 | 188.5 | 66.9 | 19.1 | 6.9 | 69.0 | 48.4 | 115.8 | 17.1 | 104.2 | 5.1 | 4.4 | 3.7 | 4.8 |
| p95_max | 8625.5 | 1769.3 | 833.9 | 501.2 | 46.2 | 601.3 | 882.1 | 499.3 | 55.2 | 558.7 | 56.6 | 99.8 | 99.2 | 99.4 |

#### Size and decisions

Git numstat against b2221f203 plus new source line counts before staging.
Count source, tests and build wiring. Exclude manifests, docs, configs
and generated or binary artifacts. Positive growth buys first writable
boot, controls, display, corrected register access and lifecycle tests.

| Scope | Files | Added | Removed | Net |
| --- | --- | --- | --- | --- |
| app-runos/src | 23 | 781 | 56 | 725 |
| app-runos/test | 13 | 1106 | 9 | 1097 |
| src/x86-nxvm | 4 | 27 | 3 | 24 |
| test/x86-nxvm | 3 | 16 | 5 | 11 |
| cmake | 1 | 10 | 4 | 6 |
| app-runos/CMakeLists.txt | 1 | 4 | 3 | 1 |
| Total | 45 | 1944 | 80 | 1864 |

Changed C functions only. One plus branches, loops, non-default cases,
ternaries and short circuits after excluding comments and literals.
This source estimate includes conditional branches in the text.

| Path | Before → after |
| --- | --- |
| app-runos/src/board/ata.c | runos_ata_geometry new→4, runos_ata_configure new→3, runos_ata_attach new→2 |
| app-runos/src/board/input.c | runos_input 8→9 |
| app-runos/src/board/media.c | query new→1, result new→3, record new→3, read_disk new→2, write_disk new→2, runos_media_create new→4 |
| app-runos/src/board/pc.c | runos_pc_create 3→6, reset_control new→4, runos_pc_install_reset_control new→1 |
| app-runos/src/firmware/firmware.c | runos_firmware_install 7→8, runos_vga_font16 new→1 |
| app-runos/src/machine/console.c | runos_capture 5→16, mode3_pixels new→12 |
| app-runos/src/machine/driver.c | run 11→13, runos_driver 1→1 |
| app-runos/src/machine/probe.c | runos_finish_machine 2→3 |
| app-runos/src/machine/session.c | report 8→5, read_command 6→9, send_input 3→4, interact 23→26, runos_session 6→9, runos_speed new→8, key_event new→1, tap new→2, send_line new→6 |
| app-runos/src/product/config.c | trim new→6, disk_value new→17, resolve_disk new→9, runos_config_disk new→14 |
| app-runos/src/product/main.c | main 6→4, bind_host new→1, release_host new→2, interactive new→2, native_console new→2, disk_failure new→2, start new→20, launch new→4 |
| app-runos/src/storage/vhd.c | read_be32 new→1, read_be64 new→1, validate_footer new→10, inspect_disk new→6, runos_vhd_size new→4, runos_vhd_open new→3, runos_vhd_close new→1, runos_vhd_read new→2, runos_vhd_write new→2 |
| app-runos/test/integration/firmware/check.c | main 1→1 |
| app-runos/test/integration/product/monitor.c | runos_firmware_install 1→1, runos_vga_font16 new→1 |
| app-runos/test/integration/product/probe.c | main 8→8 |
| app-runos/test/storage/vhd.c | __wrap_fwrite new→2, __wrap_fflush new→2, __wrap_fclose new→2, check_storage_faults new→3, main new→6 |
| src/x86-nxvm/board-base/vadp.c | video_register 27→28, video_write 2→7, x86_nxvm_board_vadp_configure 40→40 |
| src/x86-nxvm/chips/video/video.c | x86_video_register_read 31→36 |
| test/x86-nxvm/board-base/board_ega_external_port_smoke.c | main 24→24 |
| test/x86-nxvm/board-base/composition/board_ega_registration_transaction_smoke.c | test_video_registration_routes 24→24 |
| test/x86-nxvm/chips/video/video_contract_smoke.c | main 262→261 |
| app-runos/src/product/controls.c | start_guest new→1, submit new→4, handle_hotkey new→5, note_runtime new→4, runos_configure_control new→1, runos_configure_ui new→3 |
| app-runos/test/integration/product/native.c | capture new→16, expect new→7, tap new→3, move_pointer new→4, scroll_and_clear new→21, find_guest new→5, switch_view new→21, interact new→21, console_test new→6, wmain new→11 |
| app-runos/test/integration/storage/mount.c | query_device new→3, read_marker new→6, find_marker new→6, verify_disk new→5, mount_fixed new→3, failure new→1, wmain new→10 |

#### Receiver verification

Rebuilt from the S4 Shared inputs after f2d16b2df with tools/build.cmd
all --no-pause. Same versions and adjacent INIs. Matched all 19 outputs
against the declared PE architectures, subsystems, banner and revision,
WHP imports, exact filenames and published SHA-256. RunOS remains the
separate preview above. No protected inputs or new third-party code.

NXVM WHP reached DOS in 1453 ms with keyboard echo, two pause acknowledgments
and exit. MyOB300 WHP reached its three lifecycle frames (302f07c5,
105187 ms). MyPC110 DSTN WHP first stopped at POST 102 (481bc974,
21978 ms). The existing [timing issue](../../nxvm/etc/evidence/t598-s2.md)
remains open. It uses C&T video and no changed CPU or refresh policy.
Retained that failed run. One separate isolated repeat with equal input
hashes reached both prompts and desktop 68a22286 at 50955 ms. A subsequent
lifecycle run reached three desktop frames at 90176 ms. No change to
the observation limit or expected pixels. These probes checked the
published binaries and do not establish a change in failure frequency.

| File | Backend | Revision | SHA-256 |
| --- | --- | --- | --- |
| assets/my5160/my5160_0_5_0600_x64.exe | software | 0.5.0600 | 5e04c27922de38732364c3796c3bf978a151b54f5268c5d92e402e077c66d0b8 |
| assets/my5170/my5170_0_5_0600_x64.exe | software | 0.5.0600 | c462bd155cb5182d1666bd05b80289eeffaa42626825388995309ad9c0d27584 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x64.exe | software | 0.5.0600 | fb1fa4653fcda74bc8ef10642ab2f3927c72bf94bbbe03ad658e8bff93983afc |
| assets/nxvm/nxvm_0_5_0600_whp.exe | WHP | 0.5.0600 | f5b52874061ede60b68d63ee1cf65be86cba3fb8a040918685a3c4f56efb0ac6 |
| assets/nxvm/nxvm_0_5_0600_x64.exe | software | 0.5.0600 | 1712ba11c6596c64cb3ba6a2d1f09ff332b7de12e89ab88e443bc61bd3e919d9 |
| assets/mypc110/mypc110_whp.exe | WHP | 0.5.0600 | 7e382a77254e1820925da364cccc571eb5e8ef8614392c06aea19b2b1d559b36 |
| assets/mypc110/mypc110_x64.exe | software | 0.5.0600 | c0253b97ec52a0f997939847cf73db92af7fa5a0b494c838ccc57f0ee75d1c9c |
| assets/myob300/myob300_0_5_0600_whp.exe | WHP | 0.5.0600 | 057a14ded97a8a8d26950cd5f7b376f024807e89d62fc89e4d2d9a47a1b5702e |
| assets/myob300/myob300_0_5_0600_x64.exe | software | 0.5.0600 | cf58fe56f893e8e476ef808e87b31f32cb6c8f01cfe409d0a9fe0c43bba1817a |
| assets/mynes/mynes_0_0_0044_x64.exe | software | 0.0.0044 | 289606f29ebd0d2b5fa4ade6f614caeda8cc7f26d00f277426cacec28b908c2e |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | software | 0.0.0007 | 71d97e598aa18c9af3eb0ff00740bac5401efe662fddfa6c3275ae4894ec421b |
| assets/my5160/my5160_0_5_0600_x86.exe | software | 0.5.0600 | 1e17dfc908ace4fa92496ea84ef0b2f7e069dfdeaa994e67c3be3fc42e2ca9cd |
| assets/my5170/my5170_0_5_0600_x86.exe | software | 0.5.0600 | 92d23cf3906eb8e3e0f32e14f95e5d9b10eb27ca588438560af7b20acab4a552 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x86.exe | software | 0.5.0600 | b05287a3e468df2383733a363f95a1b1330bae2b615a55e831374e7742572559 |
| assets/nxvm/nxvm_0_5_0600_x86.exe | software | 0.5.0600 | c946468bff75671a5315d3e532c39b8155b2baf9d797bcd5e42a1cf5025c22a4 |
| assets/mypc110/mypc110_x86.exe | software | 0.5.0600 | b533509fc7ef42b0588360dd820284185642b081c6e64c56ca61fc48c26d4423 |
| assets/myob300/myob300_0_5_0600_x86.exe | software | 0.5.0600 | cf3fffe29fe69aacbf21611034416bc66d2ed79aaa7c42e5279ed1bf28912549 |
| assets/mynes/mynes_0_0_0044_x86.exe | software | 0.0.0044 | c6e005e4cfe2c82d6c7d3d12ede2382fe81764cb6c0d7685e9704538e2e102a8 |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | software | 0.0.0007 | 44d4f2a59bbbc66a463194b3043979c53d14874814cb223e29de9e0c86a220c1 |

## Acceptance

M1 T6 S4 and T6 closed. Reviewed against the delivered tree and verified
each fast-forward against origin/master. P1 Shared 6c28c469e supplies the
VGA and ownership checks. Receiver builds use those shared sources.
P2 NXVM 457730332, P3 MyNES f4120e379 and P4 MyRaidenII e9afac8e5
publish 15, 2 and 2 binaries. P5 runos ca10773a1 publishes the separate
manual preview, App changes and evidence. P6 records acceptance only.

The offline attach and authority check blockers recorded earlier are
resolved. Retain the MyPC110 timing observation. Transfer interactive
DOS and busy polling to [the queued DOS task](../proposals/m1-dos-interaction.md).
The Windows 2000 HAL halt remains an [installation investigation](../proposals/m1-install.md).
No NT acceptance, next admission or frozen component import in this delivery.
