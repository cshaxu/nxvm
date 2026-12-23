# Native display and device qualification

## S1 display first inventory

P12 [firmware, NT6 and resize design](../etc/display-firmware.md) delivered for review. P11 automatic first desktop (S1 proposal, superseded at S8) required alongside automatic driver binding. P10 [NT4 and 9x setup](../etc/rage-pro-pci.md#nt4-and-9x-setup) reviewed. The owner permits replacing RunVid and reinstalling existing samples. No disk action this round. P9 [Rage Pro PCI](../etc/rage-pro-pci.md) confirms both inbox packages. Prioritize 4749 for M1 feasibility pending live proof. P8 [four native 3D candidates](../etc/fixed-function-gpu.md) reviewed at owner request. Keep 765 first for Setup and Rage Pro PCI conditional for native 3D. P7 [classic game transport](../etc/trio64v-plus.md#classic-game-acceleration) evaluated as a future option. P6 [765 selection and extension](../etc/trio64v-plus.md) delivered for review. P2 4dd6f8c8e completed media review. P3 [selection report](../etc/gpu-virtualization.md#s1-virtual-gpu-selection) delivered for review. S1 remains open for installed binding and workload evidence. No new guest trials, product change or speed claim. T24 preview unchanged, SHA-256 7520fdf351b7902c8c6661c5b3993e4920ac55d8bb2eb6c0ac52b0ac688e2628.

| Field | Required record |
| --- | --- |
| Identifier Mode | New. T24 closed at 02124a681. T25 S1 P1 admission and research review. |
| Admission And Approval | Owner expanded S1 to cross-version inbox coverage, storage-independent graphics and GPU virtualization architecture. |
| Objective | Identify stock display paths shared by SP2 and XP SP3 x86. Trace the current desktop before choosing an adapter. |
| Non-goals | No PCI impersonation, WDDM implementation, new ROM, driver import or persistent disk change in S1. |
| Reference Baseline | [S14 delivery](../history/M1-T24-execution.md#s14-delivery), T21 display and T23 devices. |
| Candidate Proposal | [Native devices](../history/M1-T25-native-proposal.md#display-decision-ledger), [GPU research](../etc/gpu-virtualization.md). |
| Files And ABI Surface | P1 runos packet and research. P2 [media audit](../etc/gpu-virtualization.md#s1-media-audit). P3 architecture and selection report. P4 supersedes disk-based selection. Track the existing diskless PCI gap for S2. Owner requested P5 [per-system feasibility](../etc/gpu-virtualization.md#s1-feasibility-by-operating-system) of multiple adapters with one output. Research only. Retain binding inventory and measurements as pending S1 work. No public API change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, source policy, architecture, coding, hardware, performance and preview rules. |
| Verification | P1 through P12 four documentation checks, RunOS structure, links and diff. For S1 check installed guests serially, inspect setup media read-only and verify matching identity, service, current mode and fallback. Only RunOS integrations. |
| Expected Markers | PCI resources, provider, service, active files, pixel path, IRQ, DMA, input and power. |
| Asset Needs | Five approved assets only, installed disks on Overlay, no copies. Maintain 275 GiB free. |
| Reporting Requirements | Per guest report evidence tier, gaps, timings, build cost, source and test size. |
| Stop Conditions | Ambiguous identity, media risk, unapproved source, incompatible resources or lost VGA recovery. |
| Exit Criteria | Complete S1 inventory on both guests and record comparable workloads and an evidence-backed adapter plan before S2. |
| Original Owner Request | Admit T25 and audit GPU virtualization research with graphics first. |
| Similar-Issue Sweep | Separate installed customization from offline matching on both guests. Check boot, Setup, recovery, desktop and shutdown. |

P13 inventory decision after 7d66c9ebd. Reused [T23](M1-T23-xp.md)
binding and [T24](M1-T24-execution.md#s14-delivery) serial Overlay
observations without rerunning controls. Both installed SHA-256 values
match T24 S14r preview.log (XP b504bce0, SP2 d91ff6f8), not the earlier
XP 9095f5b9 sample. No new live inventory or timing. Both use the
RunOS 5255:0004 RunVid service with framebuf, BAR control and linear
800x600x32, not stock ATI. SP2 RunVid 1.1 path and XP 1.2 with manual
mode selection are custom controls. Retain T24 input/menu, busy IDE DMA,
timer and power workloads, menu references 6.453 and 11.250 s with
the original sample limitations. Compare the same desktop operations
at 800x600 where available and record higher modes separately.

Owner approved clean normal Setup on both systems including F8
and local keys. Reinstallation permitted. No backup, driver injection
or guest identity selection. First qualify fixed 4749 with stock ROM,
trace required BIOS behavior. No change in production or test lines,
build cost or preview. Four doc gates and RunOS check for S1. S1 closed.

## S2 firmware probe

P2 fb79692a9 moves IDE enumeration to attachment. PCI and display
remain present without storage. The CF8/CFC guest checks absent slot 1
and present slot 2 before programming the display. Pipe publication
dereferenced the text payload on a graphics frame (native exception
C0000005 in runos_print_frame at mode 12h). Select the text payload only.
Production +11/-10 and tests +13/-1. Development build 14.308 s,
bar 146 ms, service 186 ms. Cached CTest referenced an expired Node
path and did not run guest-pci. The registered script with current Node
passed in 3.979 s including CF9 and host reset. Refresh discovery before
joint acceptance. No release or speed claim.

P3 diagnostic only. Keep the pinned firmware, replace the diagnostic
slot 3 with 1002:4749 class 0300, BAR0 16 MiB, BAR1 256 I/O, BAR2 4 KiB.
Trace PCI and register operations with the existing firmware debug
stream. Both installed systems booted separately with Overlay. The
first probe with unimplemented chip ID and the subsequent probe with
4749 at BAR2 + 4E0h reached the same three unimplemented INT 10h
services in order. A008 CX=0 requests query header length, A014 BX=0
is a controller state service, A009 CX=0 DX:BX=BF00:0000 requests the
device header. See the original firmware contract in the S2 revision of display-firmware.md.
Both guests read FEBFF4E0 and FEBFF42C and wrote FEBFF42C.
No native mode programming observed in captured accesses. Paused
XP at 26.944 guest seconds and SP2 at 33.954, both VGA 640x480 with
desktop visible. These are observation intervals, not startup times.
No assertion of working acceleration, driver binding or sole cause.
The probe has no real timing generator, DDC or pixel aperture.

Hold native qualification for separate VGA firmware review. Require
one VGA ROM, system SeaBIOS unchanged, preserve legacy POST and INT 10h,
derive query data from implemented capabilities and validate save/restore
before attempting native modes. No successful stub or host interception.
Retain only the probe sources, logs and two PNGs under build/t25 for
RunOS S2 until firmware retest. Removed temporary objects, test trees,
firmware copies and executables. No installed disk change.

### S2 indexed scanout diagnosis

With the P5 guest extension and development adapter, XP restarted into
1280x1024 with stride 1280 and CRTC control 03000600h. SP2 restarted into
640x480 with stride 640 and control 03000200h. Drawing completed but the
extended palette was black. After the mode write, SP2 made 7075 writes to
3C8h and 3C9h. Applying those actual DAC writes to the captured indices
recovered the personal settings screen. These are overlay device probes,
not clean Setup results. Reuse the board VGA DAC under the existing stopped
or paused display contract. Keep six-bit expansion and the pixel mask in
the video component. Only indexed output needs the copy.

The first targeted run built the test object but lacked the registered
video suite executable. After building that suite, the mode 12 check passed
in 0.11 s. Draw and scanout passed in 0.09 and 0.45 s respectively.

### S2 binding evidence

P4 229ebe2e8 approved original guest extension, P5 0cf8f5c69 implemented
services and DDC, P6 477649114 recorded palette diagnosis, Shared P7
dfbf646e4 exposed the VGA DAC and P8 5b6a94020 wired direct VRAM, reversed
byte lanes, I/O and MMIO, drawing and native scanout. P8 changed 17 files
(+407/-82). BAR coverage passed in 0.15 s. System SeaBIOS and boot VGA
images unchanged. No protected binary imported. Development build only.

XP programmed 1280x1024x32 after device discovery and reset. A smaller
8 MiB BAR prevented takeover. Use a 16 MiB aperture over 8 MiB physical
memory. SP2 Settings observed a Plug and Play Monitor on ATI Technologies
Inc. 3D RAGE PRO PCI, GT-C, internal DAC, 8 MB, 1002-4749-00-0000-0000.
The list included 1280x1024x32 at 60 Hz and 24-bit modes. Cancelled all
dialogs. Actual extended desktop remained 640x480x8. No selected mode
was applied. [KB 255826](https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/255826)
describes the absence of a Setup picker, not a guarantee of initial depth.
Both were existing installations with disposable changes. Clean installation,
automatic first mode and release performance remain unqualified. Joint
acceptance pending. RunOS owns the small trace scripts, logs and review
screens under build/t25 until clean-install qualification. Removed raw
frames, copied ROMs, objects and development executables after exit.

### S3 raster evidence

P1 8df244fd1, P2 86b1f83d7 (+108/-11 across five files).
[ATI programming guide](https://www.dosdays.co.uk/media/ati/Mach64%20and%20Rage%20Pro/PRG-215R3-00-10.pdf)
sections on packed 24-bit operation and hardware cursor, and the
[related XL/XC register report](https://www.dosdays.co.uk/media/ati/Mach64%20and%20Rage%20Pro/XLXCREGRE.pdf)
on GEN_TEST_CNTL and CUR_CLR support the layout review. Derivative
documentation does not establish every GI operation. Preserve the 8-bit
drawing path separately from packed 24-bit scanout.

The diagnostic called the actual frame writer at pause on Overlay.
XP 1280x1024 format 6 displayed the pointer with cursor enable clear.
SP2 640x480 format 2 enabled the cursor at 310,230. Both second captures
returned OK with no new frame. These are static duplicate checks, not FPS
or desktop speed. Probe includes the compositor before the XRGB row
specialization. Initial targeted build 9.634 s, scanout 0.41 and BAR 0.15 s.
Final XRGB row specialization and RGB555/565 checks built in 4.290 s,
scanout 0.54 s. Qualification still requires normal clean Setup, actual
first mode, drawing, lifecycle and joint release. No disk replacement.

### S4 Setup fault

Starting WINNT in I386 from stock SP2 DOS Setup on Overlay reproduced
status 6, reason 7 after the NTFS loading message. A second attempt
identified the physical memory offset check, linear FB114h. A diagnostic
stack at linear 803AD100h traced GPA FEE00080h through whp_store_next,
scalar_transfer, commit_operand, memory_transfer and RAM resolution.
The byte failure was the retry after a wider failed access. The local
APIC belongs to the VP. A non-backed translation alone does not license
a speculative device access. Retain the original native instruction
and decline before committing any prefix. Preserve original failure
logs until joint review. Neither the last displayed filename nor the
last saved linear address establishes a storage fault.

### S4 DMA write completion and Setup discovery

After f25446fc4 the text phase completed. Both FAT and NTFS trials ran
out of space during graphical Setup. On FAT, a read-only directory
listing in the guest showed 904 files, 946880512 bytes under WINNT/security,
294912 bytes free (local setup111.png). The first keyboard probe missed
the intended driver instrumentation. Exclude it from timing conclusions.
The linked diagnostic subsequently verified in driver.c gave each DMA
write one guest run capped at 100 us before completion. No sleep, change
to the guest clock, or change to DMA reads. During device discovery the
same directory had six files, 5259264 bytes and 929923072 bytes free
(edb118.png). These are different progress points. A single run does
not establish a minimum delay or an internal database cause.

8af545521 unifies byte and whole-register GPIO sampling. The DDC check
passed, including all EDID bits. 739a710bd scopes the write turn to the
controller with stop and reset handling. The initial control test link
lacked runos_display_reset. Sharing the display object group fixed the
link. Incremental build 7.048 s and runos-control-check 0.822 s passed.
The two commits add 29 and remove five production lines in total.
The live diagnostic predates both commits and cannot qualify a release.

In the original SP2 graphical wizard, the guest reported atidrab.dll
135184 bytes and atimpab.sys 71632 bytes (ati128.png). SETUPAPI.LOG
matched PCI VEN_1002 DEV_4749 to display.inf atirage3 with Microsoft as
provider and selected that section without manual driver selection
(ati130.png). The installer was still in VGA. Verify driver startup,
first interactive mode and persistence separately.

### S4 first clean SP2 desktop

In the same Overlay diagnostic, Setup passed the account and disk-space
checkpoint with default components. SETUPERR.LOG was empty and free space
was 811991040 bytes during registration (final162.png). From the first
saving-settings capture to all four check marks took 468 seconds, a
sampled interval including observation pauses. The wizard reported
success (finish182.png). No display intervention, driver package or
answer file. First boot switched from boot VGA to extended format 4
before Network Identification. The interactive desktop had pitch 1280,
1280x1024 RGB565 (desktop195-hi.png). Only then did Display Properties
confirm the ATI 3D RAGE PRO PCI and High Color 16-bit (settings200-hi.png).
The same size offered True Color 32-bit (depth201-hi.png). Cancelled
without applying. Start menu restart returned through graphical boot
to the same 16-bit mode (restarted207-hi.png). No persistence claim
across process exit. The stock default differs from the upgraded SP2
image and cannot qualify 32-bit. The firmware consumes the caller's
format. Changing scanout alone would misinterpret the guest surface.

The probe exited and the temporary build, firmware copies and frame
buffers were cleared by reviewed hash. Keep selected images, logs and
diagnostic harnesses with RunOS until T25 review. The five disk names
and installed samples were preserved. Investigate initial mode selection
before replacement or release. Clean XP and combined qualification remain
open.

### S4 stock SP2 depth selection

The owner accepts 16-bit only for a demonstrated Windows 2000 default.
The original SP2 OEM EWIN2K I386 DESK.CP_ on the setup asset expanded
byte-identically to the inspected DESK.CPL. SHA-256
4b4fbef889daaa4a5a8acb450a390385742d24d3753716bf7d6326b200e1469e.
No guest changes. Offsets below are RVAs for that image only.

- The clean display selection at 14C9Eh requests the preferred mode
  (158DCh), with 159A1h as the default path and 146C9h for matching.
  The preferred path takes nonzero width, height and refresh fields.
  At 15974h through 15980h it writes a fixed depth target of 15.
  The default path also requests 15, but at 640 by 480. Resource
  IDs 3394 and 3395 distinguish these cases.
- At 147A2h through 14824h the matcher takes the depth candidates
  for the chosen dimensions, stops at equality or minimizes absolute
  distance from the depth target. Resource 3372 identifies the
  substitution. At 1280 by 1024 the observed 16-bit format has distance
  one, versus nine for 24 and seventeen for 32. This is a static
  explanation corroborated by the clean Setup result, not a recorded
  instruction trace. It is specific to this edition and setup path.
- The ATI miniport and display driver supply modes. The driver offered
  32 at the same resolution. No need to hide 16-bit modes, reinterpret
  RGB565 as XRGB or alter driver settings. The query header matches
  [ATI Table A-6](https://www.dosdays.co.uk/media/ati/Mach64%20and%20Rage%20Pro/PRG-215R3-00-10.pdf#page=185)
  for ASIC 475Ch, size code 5 (8 MiB), DAC 0 and PCI 7. The monitor
  advertises 108 MHz over 1688 by 1066 totals, about 60 Hz. A 32-bit
  surface consumes 5242880 bytes. The extension uses caller timing and
  format, with no EEPROM mode list or independent PLL simulation.
  This does not establish all ATI BIOS functions or a physical clock test.
  No firmware restriction explains the preference for 16 in this case.

Apply the exception only to the first desktop color depth on SP2.
Retain the 32-bit mode, original XP requirement and real device gates.

### S4 installed media replacement

Before replacement the existing SP2 desktop was also exercised in
Overlay. Selecting true color in Display Properties produced format 6
at 1280 by 1024 with stride 1280. The mode change dialog and subsequent
screen were captured locally. This proves the selectable depth separately
from Setup's automatic format 4. No manual selection counts toward the
first desktop gate.

The owner discarded both old installed samples and approved recreating
each installed target directly from its corresponding setup asset with
no backup. Before starting WINNT, full SHA-256 readback matched the
source for both targets.

| Source | Bytes | SHA-256 before Direct installation |
| --- | ---: | --- |
| win2k_setup.vhd | 2111865344 | 09665539a6e0dfe386a87d843d4f9e21d8e89691f3bd4926a5ff9163a97d6464 |
| winxp_setup.vhd | 4294967808 | 400b724e607dec3a23c51aac34bc8a05192a6c4c548f17b6796eefe45aed63a2 |

Only the installed targets receive Setup writes. The prior XP Overlay
copy was stopped before installation and receives no acceptance credit.
Keep five assets, the 275 GiB free-space floor and Overlay for later
checks. Replace the installed test pin only after clean shutdown.

### S4 Direct SP2 and cold persistence

Stock SP2 OEM WINNT on the verified installed target, existing FAT,
normal restarts, English defaults and automatic local logon. No added
driver or display choice. Setup completed all four final tasks. The
unchanged 640 by 480 VGA path gave way to native 1280 by 1024 RGB565
before network identification. First Explorer, pointer motion and
Start succeeded. Shutdown returned to text and signalled ACPI S5.
The diagnostic input controller exited zero after power off.

Overlay cold boot retained the original boot menu, automatic logon,
Plug and Play Monitor and ATI Technologies Inc. 3D RAGE PRO PCI in
Display Properties. A focus error opened the registration wizard in
the disconnected guest, which reported failure and was dismissed.
No persistent change. Full installed SHA-256 before and after Overlay
d41e90d109d067096a550e0e663230c5f8a1b218d5c364a2083811b8ddebea32.
Two settled captures agreed on the dimension-prefixed leftmost 96
columns, including six desktop icons and Start. Update the matched
integration gate with that digest and preserve the growing splash bar.
Concurrent XP installation and paused diagnostics preclude speed claims.

### S4 XP installation and scanline

P11 9c26adfc6 pinned the SP2 desktop. XP SP3 VL Direct normal Setup
from the untouched local source used the existing DOS partition and
full NTFS on the remainder. Owner confirmed license and registration.
The stock driver switched to 1280x1024 XRGB before interaction. First
startup faulted with 100000EA. After restart Luna and Display Properties
showed Plug and Play Monitor, ATI 3D RAGE PRO PCI and Highest (32 bit)
without driver installation or a mode change. Keyboard, pointer and S5
worked. Installed SHA-256
0869907cb6bc107b0e8ec0a353f390ab57d1be230445226d448844631776aaeb.

The local dump puts atidrae.dll +A7B8 and +AFB9 above dxg.sys +5D64.
The loop samples the high scanline field at BAR2 +410, formerly static.
P12 4db62da1a derives line and blank from the same guest frame clock
and vertical geometry, preserving the comparison field. Added live lane,
blank and wrap checks. Overlay cold restart showed stock 5.01.2493.0000,
atimpae.sys and 8 MiB. DirectDraw sampled rows 786/179/454/812 of 1066
and rendered rectangles, windowed motion, a fullscreen white square at
640x480 and restored 1280x1024x32. Only one fullscreen moving-object
frame captured. No affirmative fullscreen answer or 3D claim. Initial
DirectShow enumeration faulted separately and DxDiag offered to isolate
it on relaunch. This diagnostic did not replay first-start video. Keep
that distinction in qualification. DMA faults zero at 479.876 s.
### S5 native display qualification

P1 435b60c59, P2 72c2a9a0f retired the old private package and its
packaging test. Shared graph selection needs explicit draw and DDC
targets. Initial run 4df74fed stopped before publication (143.514 s).
768cc3ee stopped on a missing T24 decoder edge (33.296 s). Its attempted
continuation cdf4fb92 rejected the changed verifier (2.949 s). Limit
the private WHP header to the public decoder declaration and retain
the ALU violation check. 35f524fa failed on generated rage.inc (46.753 s).
Separate generated C data and a private sized declaration retain identical
2048 bytes, sum zero, SHA-256
f2d1911a545b432770831851dae0eaf780cd59209298a8a3e65b15e426f88798.

e2cee0a5 (240.332 s) exposed two failures. The sixth fw_cfg slot holds
the memory probe alongside VGA, ATI and three ACPI files. Both probe
boots passed. The 1280x720 test desktop clipped the 1280x1024 client
at (308,87). Reposition on the private desktop and read visible bands
1:1 without changing the SP2 hash, progress test or timeout. Observed
blue samples 0 through 18. Diagnostic color detection on the login
background and RGB565 taskbar was unreliable. Use the SP2 strip hash.

Windows RunOS Large run-91df1a7b-1e4d-4f33-b73b-e3ab6b0657e4,
publication run-f64f6fd8-13bf-49f8-9180-4a1b367631de. Missing or changed
pending output proof at 65ebdcb3a expanded builds, units and publication
to all 17 receivers and preview. Only RunOS integrations, all 21.
1415 covered, 1333 JUnit cases, no historical verifier reuse.
127.609 s including build 8.047, publish 0.335, tests 108.912.
SP2 59.06 s includes input verification. Preview 759682 bytes,
SHA-256 f2cc7272fc0458a42fc25392f95861b739adc40c7fc0cc881ef9027c88109c39.

Serial Overlay, default hardware and unedited boot menus. Measure
process creation to substantial Start repaint (over 18000 changed
pixels in a 160x200 region). Capture on a private desktop. One cold
start each. Nine subsequent pairs after the first pair, median and max
in ms. Wall and process CPU include the full ten pairs and pauses.

| Guest | VGA s | ATI s | Start s | First ms | Open median/max | Close median/max | Wall/CPU s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 1280x1024x32 | 31.094 | 44.062 | 74.828 | 1324.690 | 38.902/107.168 | 18.373/191.451 | 86.578/80.719 |
| SP2 1280x1024x16 | 33.266 | 41.516 | 55.000 | 634.836 | 164.336/229.903 | 42.201/70.139 | 67.781/67.922 |

Both screenshots show Start. XP uses the Luna button, so a diagnostic
comparison with SP2 returned zero as expected. Both hashes unchanged.
The earlier 800x600 installations, HAL and boot policy differ. A 30 s
menu explains only part of the gap. No matched speedup claim. Retain
the first-start movie fault for direct retest, separate DirectShow issue,
matched XRGB work and measured host cost as open. No 3D acceptance.
RunOS retains local logs, PNG and timing source for that review.

P3 Shared ead60c21c, P4 NXVM a6a6a694d, P5 MyNES 330685eed,
P6 MyRaidenII 7804524ff and P7 runos bc3803be1 accepted and verified
on master. Versus T24, RunOS src +750/-315, tests +278/-46.
No new dependency into an App or alternate decode implementation.
Public Machine ABI unchanged. Diagnostic artifacts cleared except
measurements, source and screenshots. S5 hands open defects to S6.

## S6 startup correction

P1 27c7ee083. P2 57c5deca5. Both new installations had a 30 s
NTLDR menu. Changed only its timeout to zero on detached installed
volumes, retaining boot entries and animation. XP reached 640x480 at
1.187 instead of 31.094 s. Both installed the Microsoft uniprocessor
APIC HAL. WHP diagnostics saw 7,903,190 nested intercepts (25.175 s)
and 7,668,129 TPR accesses on XP, 1,716,797 (5.760 s) and 1,612,934
on SP2. Counters overlap. SP2 overlapped compilation, attribution only.
XP compatible Microsoft ACPI PC tested on Overlay then on the installed
disk, two restarts and confirmed S5. SP2 lists only APIC UP and MP
as compatible. Left SP2 unchanged after the timeout edit.

In addition to the S4 scanline fix, playback of the installed XP OOBE
intro WMV exposed an uncomposited color key. Actual ATI writes selected
640x480 planar video and a keyed desktop. Added bounded scaled YUV420
composition before cursor, RGB565 rows and whole rectangle transfers.
Observed moving frames via mplay32 in Overlay, not a fresh OOBE rerun.
Retain review of transparent animation backgrounds.

Windows run-4f7836dc-8087-481e-9279-45b46adb55b4 passed in 54.703 s
(build 6.975, tests 36.824), 21 RunOS integrations. Preview 764838
bytes (+5156), source and tests +160/-15. Serial release Overlay seconds
to logo / ATI / interactive Start: XP 1.141 / 7.797 / 11.938,
SP2 3.640 / 13.172 / 23.344. Ten menu cycles each. No attribution of
whole-system gains to drawing alone. Historical targets missed by 5.485
and 12.751 s. T25 remains open. Local screenshots and timing logs retained.
Removed temporary binaries and raw frames, five disks, 278 GiB free.

### S6 live scanout and interrupt attribution

P4 de71b9ae6, RunOS only, +92/-10 source and test lines, preview
765528 bytes (+690). No board identity, HAL or media edits. Windows
app runos run-6a59eead-be71-41b4-85a0-9aea5626d71d passed in 41.829 s,
build 4.264, tests 28.858, 21 integrations included, none excluded.
Preview 90c8705643bae19f6acbbc9e752336075279ceabdaed404b840a7f4461db154f.

Prior phase diagnostics: XP TPR count zero after PIC switch. SP2 at
22 s had 2250066 TPR accesses and 7.050 s nested intercepts (overlap),
1.799 s scanout and 0.034 s draw. Pixel arithmetic was secondary.
CRTC 1024 visible lines of 1066 gives 657 us blanking at 60 Hz.
Sampling only on settlement missed entire edges (2968 polls without
blank in one 100 ms bin). Read the active clock without publishing time
or advancing events. Checked pause and pending beats. SSE2 switches
only on plain RGB565 rows. Tested every color, pitch, tail and change.

Serial release Overlay to logo / ATI / interactive Start, seconds:
XP 1.032 / 6.813 / 10.000, SP2 3.109 / 11.484 / 19.031.
Improvement 1.938 and 4.313 s over P2. Gaps 3.547 and 8.438 s.
Candidate 9.797 and 19.703 excluded. Subsequent nine open/close
medians ms 28.932/12.623 and 40.523/9.778. XP open max 198.264.
Retain p4 menu PNG and logs. Probes and raw captures cleared.

XP read six complete 128-byte DDC blocks in 2.501 s. The diagnostic
erased high EEPROM half caused 18 reads and was rejected. GPIO MOV
state/decode/validation cost about 0.79 s of that phase in a separate
trace. Never bypass the monitor protocol. SP2 HAL outside the compatible
list remains untested. T25 open.

### S6 Overlay PIC and native APIC investigation

P6 diagnostics only on P4. No changes to product, tests, release or
installed disks. Owner authorized SP2 Overlay only. Measured SHA-256
cc294b08664ed773683ecbddb112e221ef274922ad4b797ef6ff0dec2b2b605a
before and after. In the Microsoft wizard the compatible choices were
APIC UP/MP. Show all hardware offered ACPI PC with a warning. Two
normal restarts succeeded in one session. Device Manager reported
working ACPI PC, ATI 3D Rage Pro PCI and dual channel IDE. On second
restart, request to text 1.407 s, logo 3.953, 1280x1024 9.500, matched
desktop 13.969. Ctrl+Esc opened Start. Confirmed ACPI S5 and guest
exit 0. This includes shutdown and excludes process creation, and
cannot qualify cold startup. The Overlay has been discarded.

Original SP2 APIC disk, separate diagnostic samples near first Start.
WHP counters sampled on cancellation or after 100 ms at a VP return.
Nested intercepts overlap APIC activity and include other sources.

| Diagnostic | Menu s | TPR | APIC EOI accesses | EOI exits to executor | Nested s |
| --- | ---: | ---: | ---: | ---: | ---: |
| xAPIC | 20.406 | 2349986 | 7295 | 7 | 7.484 |
| x2APIC capability | 21.531 | 2330330 | 7318 | 7 | 7.567 |
| Preferred processor | 20.063 | 2402139 | 7243 | 6 | 7.052 |
| Single logical processor | 19.781 | 2443761 | 7252 | 6 | 6.641 |

Decline all three candidates. Changing host mode cannot make this HAL
issue synthetic TPR MSRs. Keep LAPIC state and priority ordering with
WHP. No RAM alias or guest patches. XP per-site MMIO backoff allowed
longer chains but 10.282 s to Start. A frequent stop at 806d13cb was
CPUID. Preserve serialization. Diagnostic 8.719 s is not a release.
Raw frames and temporary executables removed. Retain logs and selected
PNG for S6. Five disks, 278.2 GiB free. P4 timing and gaps stand.
T25 remains open.

### S6 native TPR and monitor transfer limits

P7 investigation after dccfe355f. No product, ABI, test or release
changes. Original installed media in Overlay only. Startup here means
process creation through the first visible Ctrl+Esc response. These
are diagnostics and do not replace the P4 release measurements.

* With LAPIC disabled in a separate diskless 32-bit WHP VP, alternate
  32,768 pairs of zero stores and loads to unbacked FEE00080. Verify
  every address, direction and RIP, return zero, advance RIP and run
  to HLT. 65,536 exits cost 10.2806 us each on average even without
  interrupt arbitration. Extrapolation to 2,349,986 accesses is 24.16 s,
  not a measured boot. Reject per-access user-mode TPR handling.
  The [synthetic TPR MSR](https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/tlfs/virtual-interrupts)
  requires a guest instruction. Do not replace the APIC page with RAM.
* In the prior xAPIC trace TPR rose from 759,721 to 762,352 between
  about 9 and 11 s. Do not charge that interval to TPR alone. A new
  SP2 GPIO trace showed three pairs of offset 0 and 128 reads. Each
  reached its 128-byte boundary. Read phases took 406, 390, 391, 375,
  391 and 375 ms at host tick resolution. Total including gaps 2.406 s,
  ATI 11.594 s, Start 19.047 s. This resembles XP's 2.501 s. No proof
  of a failed transaction causing repetition.
* XP firmware trace included 4F00 and sixteen 4F01 requests but no
  4F15 or A013. The native driver uses GPIO. Adding BIOS handlers
  alone would not accelerate these requests.
* Through the last recorded GPIO MOV counts (XP 98,305 and SP2
  12,289), zero exits supplied a valid GVA. Sampled instructions
  included 8A 02 and 88 02. Keep full translation checks. Start was
  9.609 and 19.609 s. Restricting VP register reads for just these
  operands outside continuations gave XP 10.328 s. No demonstrated
  benefit to justify a decoder special case. Reject it.
* Removed temporary probes, compiled objects, raw captures and copied
  firmware. Retain diagnostic logs and two menu PNGs for S6. Free
  space 278.14 GiB. T25 remains open. Even subtracting the entire
  observed monitor interval from P4 would leave gaps of approximately
  1.05 s for XP and 6.03 s for SP2. This arithmetic is not a speedup.

### S6 stock display decision

P8 after 0b827e24b. Research only. Retain 1002:4749 and the S4 native
Setup results. No new boot, guest change, performance or closure credit.
The T24 minima span different rounds, HALs and 800x600 installations.
A different driver cannot remove SP2's TPR traffic by itself.

Rechecked both owner media I386 DISPLAY.IN_ matches for 5333:8811 and
1013:00B8. Read PE import directories of these DRIVER.CAB miniports.
Each imports VIDEOPRT.SYS VideoPortDDCMonitorHelper. SHA-256 prefixes:

| Media | ATI | S3 | Cirrus |
| --- | --- | --- | --- |
| SP2POEM_EN | atimpab 91944019e5ef | s3legacy b8e612268d31 | cirrus 9d5f3add8d08 |
| GRTMPVOL_EN | atimpae ed3fdf08f204 | s3legacy ed3f054b7546 | cirrus 09435a83a5dc |

The [Microsoft helper](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/video/nf-video-videoportddcmonitorhelper)
uses per-bit callbacks. Imports prove neither invocation nor equal cost.
The [Trio64V+](https://www.vgamuseum.info/index.php/companies/item/359-s3-trio64v)
and [GD5446](https://bitsavers.org/components/cirrusLogic/_dataSheets/385446-002_CL-GD5446_Technical_Reference_199611.pdf#page=25)
4 MiB limit precludes the current XP 5 MiB XRGB primary. No demonstrated
stock VBE first desktop matching both systems. ATI Table A-13 I2C_Type
describes the AMC connector. No evidence it redirects CRT DDC. Reject
speculative ROM switches and disabling the monitor.

Next decision gate: separate first mode, monitor transactions and
first usable menu. Preserve timing and all GPIO edges. Attribute remaining
time to VP execution, guest waits, exit handling and scanout without
adding nested intervals. Require measured net gains at current modes.
Check SP2 APIC separately. No reduction in isolation or HAL change.

If the owner admits an enhanced driver, reuse T24 b0391c571 VideoPort
and FRAMEBUF contracts with the existing ATI aperture and CRTC. Old
5255:0004 control writes cannot be reused. Require positive RunOS device
identification before programming it, one active driver, Overlay opt-in,
normal reboot, 1280x1024, input, mode restore, video and power checks.
Do not claim ATI acceleration or stock installation timing for that path.
No second display device. Preserve stock fallback and both installed disks.

No imported material retained. Temporary extracts cleared, 278 GiB free.
App and test delta zero. Release unchanged. T25 open.

### S7 optional RunVid

P1 794c1dd7c admitted a second driver on the same ATI PCI function.
P2 8ee470d22 added the optional guest kit, read-only FDC, matching
ACPI resources and the MMIO aperture signature. Without the kit the
board stays unchanged. No disk inspection, alternate PCI ID or automatic
installation. Follow the [manual steps](../README.md#optional-runvid-for-windows-2000-and-xp).
This x86 VideoPort driver reuses FRAMEBUF and the existing aperture,
one fixed 1280x1024x32 mode. No ATI blitter, overlay or 3D claim for it.

XP initially lacked A: with only the CMOS change. With PNP0700 both
guests installed from A: through Device Manager in Overlay, restarted,
reported RunOS Enhanced Display at 32 bits, opened Start and reached S5.
On Overlay exit both original hashes matched and both stock desktops
returned. The owner then authorized permanent installation without
backups on both installed samples. No HAL changes or edits to Setup
media. The direct SP2 controller missed the boot prompt. Reattached to
the live desktop, finished installation, confirmed S5 and quit normally.
Retain that controller failure separately from the cold timings.

Serial cold starts on P2 without the floppy, Overlay, normal animation.
Seconds from process creation to the first visible menu. Last columns
in ms, first open then median of nine more open and close operations.

| Guest | Driver | Logo | Mode | Start | First | Open | Close |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | ATI | 1.047 | 6.953 | 10.000 | 83.085 | 29.695 | 10.067 |
| XP | RunVid | 1.047 | 4.844 | 7.063 | 234.477 | 10.413 | 10.447 |
| SP2 | ATI | 3.422 | 11.797 | 19.219 | 372.705 | 40.472 | 10.728 |
| SP2 | RunVid | 3.234 | 9.156 | 17.500 | 365.235 | 28.990 | 9.928 |

SP2 taskbar-only calibration sent input before icons appeared and
timed out after 4 s. Rejected. Inspected the completed desktop and
matched the exact icon and Start strip before sending input. The 4 s
delay after the first close in every run belongs to the harness.
SP2 stock first desktop detection was 110 ms later than S6 and first
open cost 74 ms more. No stable regression or speedup inferred from
that variation. XP first open worsened despite earlier availability.

One sample per installed path. Start improved 29.4% and 8.9% at the
same geometry, SP2 also changed from 16 to 32 bits. Both miss the
800x600 T24 minima by 0.610 and 6.907 s. SP2 retains APIC costs.
No isolated DDC speedup or historical parity claim. Carry first-input
latency, APIC and matched measurements to paired performance. Keep
original Setup automatic ATI support independent of this optional kit.

RunOS Windows Large run-13073eb9-d1cd-4c86-a900-9801471a5f58 passed
52.794 s, build 14.702, tests 28.214. Measured P2 preview SHA-256
813a78a502d9dea6b84c75ce95427f5feb21ae973dc69800ed44433a41431013.
P3 f4c144720 updated only SP2 media and pixel pins after maintenance
plus the mandatory preview refresh. Medium run-fcb9514b-9b46-4bd6-b6f8-650c47337750
passed 48.213 s, build 6.979, tests 28.020. Both covered all 21
RunOS integrations, no other App. Release 768905 bytes, SHA-256
bbb1aeb5e8db1bf8599ca9042375ced2eb298c4963d12346c63c538e9a19df21.
Nine differing bytes confined to PE timestamp, checksum and build time.

P4 review. T24 exit to S7 source +1072/-129, tests +342/-48.
S7 source +360/-22. No Machine ABI, frozen component or other App
change. No duplicate display owner or fallback. Optional kit discovery
and firmware branching stay outside the frame loop. Retain real guest
and BAR checks separately. Five disks, 277.51 GiB free. Cleared probes,
raw frames and temporary copies. RunOS retains logs and PNG evidence,
plus the local driver kit until superseded. T25 display scope closed.

## S8 standard display

P1 205e7af8e, P2 95a6ac486. Owner replaced the native ATI requirement
with VGA, VBE and an independent RunVid. One PCI identity, unchanged
SeaBIOS and VGA images. The 2 KiB extension chains legacy INT 10h.
VBE 3.0 data layout, limited services. Controller, mode list, linear
set/get, current pitch, fixed origin, six-bit DAC, palette and EDID.
No bank switching, custom timings, panning, state save or protected
mode entry claim. No NT6 or automatic NT5 high-color Setup claim.

The DOS integration visits all twelve modes, indexed, RGB565 and
XRGB8888 at 640x480, 800x600, 1024x768 and 1280x1024. It checks pitch,
DAC roundtrip, VGA handoff, visible RGB bands and CF9. An intermediate
text switch invalidated a window handle (1400). Reacquire by guest PID.
Separate descriptor and color tests check the actual ROM timing and
all 65536 RGB565 inputs. No duplicate production object or Machine
change. Removed ATI I2C, blitter and scanout paths. Single mode owner.
Source +524/-773, tests +249/-295, tooling +1/-1 with rename detection.

Windows run-36663cb0-0d9c-4b9c-8d8f-bbad201c1a18 stopped at stale
DDC and draw targets before publication (28.234 s). Bound those checks
to firmware and pixel conversion. RunOS Large
run-ccf1fa9d-9710-44d0-9272-15e23dee072f passed 29 including all 21
integrations, no other App. Total 47.415 s, prepare 4.280, build 16.563,
discovery 0.267, verification 2.766, publish 0.020, tests 20.332.
Preview 755699 bytes, SHA-256
4143bbc130dc34e5895a10d9e1687992bd2c864aed350a3fb0115ebc3be69c53.

Published DOS COM REP STOSD, same 64000 bytes repeatedly with final
byte readback. VGA 13h eight fills 30463632 TSC ticks, VBE linear
101h 256 fills 920580 ticks. Means 3807954 and 3596 ticks. This is
a hot write workload, not display FPS. Controller 277.715 ms including
DOS input and mode changes.

Both local installed samples now use RunVid 3.0. With explicit approval
SP2 moved permanently to Microsoft ACPI PC (PIC) after the S6 Overlay
trial, without backup. Both retain ACPI S5. No HAL selection by disk.
Installed SHA-256 SP2
bd361266a1f6f6b298538eb31e613b4f4e35d4f7c154a3da574675363b28402b,
XP 7575256339cab92c21f51e474567a550cf26dee8d28cb5121909c87be622a46a.

Serial published Overlay observations, 1280x1024x32, visible boot.
Measure process launch to visible Start menu and final confirmation
to observed S5. Leave 30 seconds after first menu close before opening
the shutdown dialog. Historical minima span different runs, 800x600,
different installed states and variable desktop settling intervals.

| Guest | Linear s | Interactive s / goal | First open ms | Power s / goal |
| --- | ---: | ---: | ---: | ---: |
| XP SP3 | 4.609 | 6.672 / 6.453 | 19.432 | 5.228 / 4.156 |
| 2000 SP2 | 6.375 | 10.313 / 10.593 | 38.515 | 8.053 / 20.718 |

SP2 APIC development 15.750 / 22.643 s, PIC 10.531 / 20.521 s.
XP development 6.765 / 8.154 s. These used 8 seconds after close.
XP diagnostic 8.341 s with about 3.3 process CPU seconds. At 30 seconds
settling, diagnostic 5.192 s with the shutdown screen visible at 3.25 s.
Do not attribute the settling difference to code. Single observations.
Keep S8 open for XP. RunOS retains local logs, selected PNGs and kit
through performance review. Removed 151 temporary files after exit.

### S8 XP timing investigation

P3 c73926d13 records the released build. These are development
measurements only, no new qualification, product change or comparison
build. Same XP installed Overlay, 30 s desktop settling after close.

* 5.117 s S5 diagnostic. In the final twenty complete quarter-second
  intervals, display and input callbacks accounted for about 0.11 s.
  The 1280x1024x32 latch stayed active. This alone cannot account for
  the 1.072 s release gap. VP intervals include time spent halted.
* 5.181 s exit trace. Long entries frequently ended at FC51DD3E.
  In a separate 5.240 s activity trace, inspect HaltSuspend on returns
  lasting at least 300 us. Four early intervals had no such halt.
  Five later intervals showed 217 to 231 ms per interval inside calls
  ending halted. This bounds neither exact sleep nor the time of HLT
  within a call. Do not identify a Windows service from an address.
* A VP preferred-core hint on a two-efficiency-class host gave
  6.922 / 5.255 s. A 256 MiB RAM candidate gave 7.500 / 5.251 s.
  Last approximately five seconds of DMA reads were 4922 KiB versus
  5970 KiB in the normal-size diagnostic. Neither candidate justified
  a change. Keep host scheduling policy and 128 MiB. No guest changes.
* T24 S4 confirmed at 16.390 s after launch and reached S5 at 20.546 s.
  Same confirmation endpoint, different installation and desktop age.
  Preserve the target. Further attribution needs guest-side visibility
  into the active logoff interval and pending timer or I/O waits.
  No accelerated clock, skipped shutdown, or adjusted time origin.

Removed 54 more scratch files after exit. RunOS retains the final
observer until the next installed timing review, local RunVid kit
until replaced, logs and selected images as evidence. S8 stays open.

## S9 workspace modes

P1 6d6b3e838 admitted the owner extension. P2 c8ee141c7 restored
the active heading missed during P1 before qualification. P3 0e1eba818
delivered the preview. P4 records S9 closure. S8 timing remains open.

XP originally reported RunOS Enhanced Display 1280x1024x32 only.
The DPI-unaware client at 150 percent occupied 1920x1536 physical pixels,
outer 1944x1595 on a 1920x1008 work area. At 144 DPI the aware client
instead occupied 1280x1024 with outer 1302x1080. Both updated samples
cold booted at 1024x768 with outer 1046x824. Sizing uses the primary
work area at startup. No resize service, live monitor migration or guest
detection. VGA and VBE stay independent.

RunVid 4 exposes exactly 640x480, 800x600, 1024x768, 1280x1024 and
1920x1080 at 32 bpp and 60 Hz. BAR2 offset 8 reports usable width in
the low word and height in the high word. Recommend the largest fitting
mode first, fallback 1024x768 on absent data. Keep mode IDs stable,
stride four bytes per pixel, visible length per mode and one 16 MiB
mapping across views. Resize clears unless explicitly preserved.

An active driver copy in XP Overlay failed and left VGA until discard.
Use Windows device installation with the local INF and restart. Removed
a newer CRT dependency from the disposable test tool. Updated both
approved disks directly without backup, SP2 file comparison matched,
XP required selecting 1024x768 once in Display Properties after Setup
chose 640x480 despite the recommendation. No login tool by owner choice.
Both S5 shutdowns confirmed. Overlay cold tests left SHA-256 unchanged.
XP bb0bb8d62f2924db2d7f9617be7caebf7f2689ae5525674459eb4ada223f1cb0
SP2 e05955dd1485409143e1290b40a05149b06c56ae1ec2a2753cf38afd9b3c60fb

With process-only DPI compatibility (1280x672 logical), both recommended
800x600. SP2 selected it (1224x959 physical outer), XP retained the
saved 1024x768 (1560x1211 outer). Manual selection remains available.
A temporary SP2 resolution change left the taskbar at the old boundary.
Display Properties at 1920x1080 placed it across the full lower edge.
Both guests read back four corners and opened Start by clicking 23,754
at 1024x768. These guest-side coordinates do not prove physical raw
mouse tracking. Posted legacy motion is ignored by the relative backend.

### S9 results

Development GDI probe, 300 full-screen DSTINVERT operations and flush,
ms. XP 640x480 130, 800x600 190, 1024x768 261, 1280x1024 490,
1920x1080 761. XP 800 and 1920 were before enumeration reordering.
SP2 800x600 121, 1920x1080 621. No FPS inference. No comparison run.

Published Overlay without driver kit, S8 endpoints and 30 s settle.

| Guest | Linear s | Start s | First menu ms | S5 s |
| --- | ---: | ---: | ---: | ---: |
| XP SP3 | 4.906 | 6.875 | 141.906 | 5.371 |
| 2000 SP2 | 6.579 | 10.438 | 37.138 | 8.061 |

The XP observer shares a legacy SP2 footer. Identify the guest by
the selected medium, menu pixels and XP readiness predicate. SP2
matched the icon and Start digest. Single observations. XP misses
6.453 and 4.156. Neither sample beats S8 on both measures.

RunOS Large run-bc2a2c37-f58e-44ab-abbb-f055c53b28db passed one
check, seven units and 21 integrations. The first attempt
run-9efe2aad-c5d7-43d2-9462-01977d6a6517 failed before tests on
missing SDK declarations in the observer. Align its API target.
Total 38.878 s, build 8.938, publication 0.018, tests 20.144.
Preview 757069 bytes, SHA-256
1539a4f52299d0fce6fdb85994d3130f10b516c6aabd1355a2fbbd42d15e2309.

Seven checks reviewed. Keep sizing at the host edge, one board hint,
one guest mode table, local validation of guest indices and lengths,
linear bounded enumeration and no new per-frame dispatch. App source
+80/-25, tests +39/-10. Keep complementary integration pixel and mode
checks. The expected strip digests include dimensions. Background row
extension reproduces three observed sizes. The 640 and 1920 test
digests are derived and not cold qualification claims. No Shared change.
The modes slot is empty after removing 52 temporary files. RunOS owns
22 selected local PNGs and logs in build/t25/s9 (4296789 bytes) until
the next display review. Five VHDs, 276.92 GiB free. No helper retained
in the guest or release.

## S10 independent VBE add-on

P1 d9665b3b4 admission. P2 73428d6ad restored Windows scaling and
logical work area sizing. P3 165e1f8c4 ships the [display contract](../etc/display-firmware.md#s10-display-contract).
P4 records acceptance. S8 timing remains separate.

Both installed disks updated through guest PnP in Direct after Overlay
trials. The disposable A: inspector read the installed SYS and compared
all 7168 bytes to the kit after restart. No helper installation, HAL
change, new disk or backup. The production kit has only SYS and INF.
Rebuild via tools/runos/runvid.cmake in an independent output slot.
Five VHDs remain. Installed SHA-256 after S5:

- XP a911fdeee522da53cbf6cad7e0fbf9586216b6d2d6d770d9078823862dc00a4d
- SP2 93ee5bea7638d5d8109c025f8653be10735c13b5ca4d518f27d45404e7aeb76d

Development before BAR removal. Five 32-bit choices at 60 Hz. Both
systems reached 1920x1080 and returned. XP restored 1024x768 despite
800x600 recommendation. SP2 chose 800x600. Work area 1920x1008 at
144 DPI, logical 1280x672. No login override. First 300 full-screen
DSTINVERT plus flush in ms on updated disks:

| Guest | 800x600 | 1024x768 | 1920x1080 |
| --- | ---: | ---: | ---: |
| XP | 160 | 251 | 741 |
| SP2 | 120 | - | 601 |

XP repeat at 1024 on return was 291 ms. Single readings vary. S9
corresponding 190/261/761 and 121/-/621. No sustained FPS inference.

Published preview, serial cold Overlay without kit after BAR2 removal.
Animated boot to first visible Start menu, close, settle 30 seconds,
shutdown confirmation to ACPI S5. Same S9 thresholds.

| Guest | Linear s | Start s | Open ms | Close ms | S5 s |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP 1024x768 | 4.203 | 6.015 | 14.438 | 9.875 | 5.321 |
| SP2 800x600 | 6.906 | 10.765 | 71.553 | 8.589 | 8.050 |

XP improved by 0.860 s to Start and 0.050 s to S5 vs S9. S8 XP
shutdown 4.156 s remains unmet. SP2 Start was 0.327 s later, already
present at linear takeover. Linear to Start stayed 3.859 s including
a slower first menu response. S5 was 0.011 s faster. Changed DPI and
guest sizes limit attribution. Keep SP2 variance and XP power in S8.
XP uses its own button predicate, not the SP2 strip or legacy probe footer.
SP2 matched the desktop digest and moving boot bar. The first XP observer
missed y754 on the 720 logical pixel desktop. Record timeout at 144.032 s,
move only its viewport up 96 pixels and retain original thresholds.

Qualification run-3eb0d17e-9790-44fc-9206-60859789cdcc passed
1 governance, 8 unit and 21 integration cases in 41.603 s. Build
11.440, publication 0.018, tests 20.344. Only RunOS integrated.
Earlier discovery failures run-0ede8868-8036-430f-a2a7-3b7ff21677cd
(25.554 s) and run-322e58e9-fe95-4909-bd17-d6870bf444dd (16.337 s)
exposed the qualification target list. Share the existing DDC test binary
with a separately registered mode reader test. First commit attempt
run-66440563-74ef-420d-a55a-7675bccabdc0 required pushing P2 first.
Reused the same review, verified P3 on master.
Preview 757298 bytes (+229), SHA-256
1f45b311ec7343702d20a9f86c5d2976e8924c53e120ff6b0843ade264c11957.

Early SP2 Overlay still had old SYS. One subsequent restart stopped
with Machine error, not localized or observed in the updated release.
A separate VGA fallback reproduced through the service query, then
the register bridge trace reached five 32-bit layouts, set and map.
No claim for another adapter or exact XP query branch without tracing.
DOS linear initially timed out when measuring physical pixels under
virtualization. Matching logical units verified page flip, padded
pitch, state restore, RGB and CF9. BAR probing confirms no control BAR,
no pixel exits, real remap and revoke. No change to frozen trees.

Seven-point review covered layout bounds, OS isolation, shared timing
table, bounded enumeration, observable return statuses, above costs and
matched test ownership. Against P1 source +631/-314, tests +131/-22,
tools +5/-5. Removed 63 scratch files. Empty modes, linear, runos-linear
and vbecheck slots. RunOS retains 15 local captures and logs (2174337
bytes) under build/t25/s10 until next display review. 276.51 GiB free.

## S11 monitor reenumeration

Continuation after S10 and NXVM T608. P1 758390018 admitted the owner
request to test dynamic EDID and monitor reenumeration inside the driver
only. P2 records this investigation. No production code or ABI change,
user tool, saved base-disk settings change or delivery claim. S8 remains open.

### Method

On d554d0688 use a diagnostic host derived from the Windows x64 graph
and the S10 x86 RunVid miniport. Kit SYS SHA-256
7454877d649fc4482c35e275337027887554fef879bf63f76574ce7a47c5ea7b.
Install only into the running Overlay from a read-only floppy by renaming
the mapped SYS and copying the probe to its original path. Restart inside
the same process. Initial XP overwrite was denied. No PnP package or
helper installed. Observe initialization, child requests and successful
VBE mode sets through a temporary diagnostic port. Supply discrete test
hints at the driver boundary, not actual host window drags.

The HwTimer callback invokes [VideoPortEnumerateChildren](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/video/nf-video-videoportenumeratechildren)
once per change. Child 1 returns a checksum-balanced EDID with a preferred
detailed timing. For disconnect return no children, then reconnect with a
different child ID, product and serial. Unlike the production fixed
monitor, each active test display supplies its own descriptor. No
forced VBE writes or desktop calls by the probe.

### Observations

| System | Initial desktop | First ID | Disconnect and second ID | Manual selection | Further preference |
| --- | --- | --- | --- | --- | --- |
| XP SP3 | 1024x768 | 800x600 | 800x600 | 800x600 | 1024x768 then 1280x1024 |
| 2000 SP2 | 800x600 | 1024x768 | 1024x768 then 1280x1024 | 1024x768 | 800x600 |

All ten reenumerations returned zero and generated child callbacks.
All eight attached requests delivered the new preferred timing.
Neither desktop changed automatically. Each trace has two successful
mode sets, startup and manual. Settings showed Plug and Play Monitor
and 32-bit color. XP kept 800x600 after the last two hints. SP2 kept
800x600 after reconnect, then accepted 1024x768 manually. No claim
about unobserved failed requests, every NT5 driver or an end-to-end
resize. Use a session-level mode request if separately approved.
Do not ship the timer or synthetic hotplug for this purpose.

The two monitor quits returned RunOS exit 0. The external observation
wrapper returned 1 on both because it expected guest power-off. Initial
XP capture and input failed. Recovered via isolated window capture and
directed keys. This was not S5 or performance qualification. Both VHD
hashes matched S10 before and after. Removed 34 scratch files. RunOS
retains three screenshots and two event traces (1045240 bytes) in
build/t25/s11 until the next mode review. Trace markers I initialize,
C child index and capacity, E identity and preferred width, R hint,
V return, M successful width and height. Disk free stayed above 275 GiB
at checks. No change to frozen trees, App LOC, preview or installed kits.

## S12 peer library audit

P1 5c1df3c9e queued RunGuest as S13 and admitted this audit after S11.
P2 records the owner-requested decision. Compare the clean SoftPC
feature/window-viewport checkout c2ebfb5d1e07c71961ac7e47c5c1214b5a3d56a6
with NXVM 06bfab729 and the [T608 pin](../../../tools/nxvm/shared_baseline.json).
Last library change 5ef7dd5f. Recommend unchanged peer import in a
separate shared delivery. No code, ABI, pin, guest or preview change here.

All 330 checkout files matched Git blobs. All 322 SHA-256 manifest
entries matched. Cross-repository diff check passed. Lib only, 23 files,
+837/-679 including manifests. Candidate trees:

- src/lib d9a6aaac8d97f5314825a1883fa1090a3510454e
- test/lib 564fced82f699a306b33674c59a46d6fcbad1f7b

Emulator, x86-debug and x86-ibmpc source and test trees already match.
The viewport header and modal regression retain take semantics A.
No new third-party notices or App dependencies observed.

### Seven gates

1. Internal initializer delegates sink checks to the only two production
   constructors. Both still validate before allocation. Failure tests
   cover missing sinks.
2. Win32 geometry and surface ownership stay in Window. No guest mode
   negotiation enters Lib. The worker header change is a comment.
3. Three MIDI registrations link audio-midi for common parsing. Native
   fixtures keep deliberate source seams for capture and fault injection.
4. Existing 38 win32_window functions matched by name and whitespace
   normalized body across the split. Peer S50 estimates production peak
   72 to 66, aggregate 2577 to 2591. The aggregate did not decrease.
5. PCM separates control, idle and partial submission. Console retains
   retry coverage on clipped writes. Dirty rows compare against the last
   rendered surface and honor source stride across dropped publications.
6. SoftPC M9 T106 S48 reports x86 QPC ms/frame at 1920x1080 over 96
   frames per case. Static 3.220 to 1.887, single pixel 3.045 to 1.335,
   rewrite including generation 6.819 to 1.208. Uncontrolled host load.
   No NXVM runtime or audio improvement inferred.
7. The candidate registers presentation.c, retains modal and fixture
   identities and includes presentation in both white-box harnesses.
   SoftPC S50 records 20 checks, 193 units and 19 integrations on Windows.
   Configure 1.413 s, build 3.567 s and tests 24.896 s. Peer evidence
   only. No NXVM build or test rerun for this source audit.

Recheck exact trees at import and qualify both Windows ABIs, all
receivers, integrations, 17 releases and preview under NXVM ownership.
Include MyNES, MyRaidenII and MyPC110 audio, fixed and adaptive Window,
console retry, MIDI linking and Session handoff. Suspend the RunOS-only
selector at handoff. This review grants no S13 installation or release.

## S13 interactive resolution

P1 4a880c24d admitted S13. Owner selected Ctrl+Alt+A with the shared
trees frozen and approved RunGuest and RunVid in both Overlays followed
by deployment on both installed disks. P2 1be7d6c24 delivered the host,
guest tools, matching tests, docs and preview. P3 records the evidence.
S8 remains pending.

### Contract and deployment

Session alone selects adaptive presentation on the hotkey. A second
toggle withdraws the single atomic hint and restores fixed presentation.
This does not restore the previous resolution. The window sends settled
sizes. The display exposes the tagged dimensions through BAR1 + 12.
VBE masks the tag. The old workspace is available again on withdrawal.
No Core, shared tree or LFB mapping changes. Fixed is the startup policy.

RunVid checks once per video timer tick. Only a changed value queues
passive work. RunGuest waits for volatile registry notifications, uses
enumerated modes, and never requests a saved mode change. RunGuest exit
does not change host policy. Use the hotkey to leave adaptive mode.
Win2000 reported 640x480 through both display and monitor APIs with
640x452 work area but retained a taskbar at y=572..602. A display
broadcast, work area update and explicit reset alone were ineffective.
Bounded Explorer settings notifications restored the taskbar at 452..482.

Both guests first ran the upgrade in Overlay with normal restart and
S5. Direct replaced the loaded SYS via temporary rename and placed
RunGuest in the guest user's Startup folder. Removed both temporary
driver names. The SP2 shell correction was trialed in Overlay before
updating the installed helper. No backup or additional VHD. SHA-256:

- SP2 758b74b47cd9136ed2de4c8e076fd0de96cfd2640d29bcfb4c8a6fc2543a72c8
- XP 09986bf77b65b28ccc0222612fce1420bb203b70e0143e9b3bc0c6252e6560a4
- SYS 9e04f45d5ff260bda0d3d2515a297a509c52d099aa4e60e705e41e8ff8461966
- RunGuest 47f3846b33b7b60e92a9fc8c4d79445ce5b622470c30e52c53b484303be067a6

### Windows qualification

RunOS run-b7a4519c-08a3-41ff-b2d4-d0eb9f6d67dd covered 30 checks
including 21 integrations, no other App. Build 6.395 s, tests 21.316 s,
total 38.089 s. Publication run-394d191e-395f-41d0-85b9-4d93405b0891,
accepted run-464bb879-f9bf-47ec-b6c6-900a906108f6, preview SHA-256
725ae9a3b01b289bf42372e22789aa2dbd4121fce03421185388d081fed7d1a4.

Cold boots with the published EXE, Overlay and no kit. The isolated
desktop harness sent resize begin/end around real client size changes,
then disabled adaptation to read native dimensions. Every requested
size matched. Start menus opened, pointer centered after modes, S5
confirmed. Pause/resume exercised during development. XP at 640x480
reported limited menu space. No exhaustive physical mouse edge sweep.
One SP2 diagnostic boot stopped with Machine error before launching
the probe. Cause unknown. Later boots and the release check passed.

Last observed change in a sampled desktop icon region after resize end
(ms), with RunOS CPU ms across each 2.25 s observation. Single samples
include timer phase and guest repaint, not full-frame latency or FPS.
The isolated desktop clipped large screenshots. No comparison runs.

| Native size | SP2 ms | CPU | XP ms | CPU |
| --- | ---: | ---: | ---: | ---: |
| 640x480 | 422 | 250 | 484 | 219 |
| 800x600 | 609 | 109 | 750 | 234 |
| 1024x768 | 375 | 203 | 484 | 250 |
| 1280x1024 | 156 | 188 | 312 | 359 |
| 1920x1080 | 937 | 203 | 1110 | 500 |
| 800x600 return | 750 | 219 | 828 | 375 |

Seven checks: no duplicate host mode validation, Session to board to
NT only, one portable fit routine, bounded linear selection, explicit
timer and passive work ownership, measurements above, mirrored unit
coverage of unsorted candidates, absent mode and minimum. Source
11 files +223/-7, tests +13/-1, tools +10/-5, EXE +562 bytes.
All lab processes exited. Cleared 13,225,636 scratch bytes. RunOS
owns four PNGs, hashes and logs including failure.log in build/t25/s13
until T25 evidence review. Stable caches and receipts retained.

## S14 dynamic desktop

P1 ef9e4d22f admitted the owner's maximization repair and both NT5
updates. P2 72101a153 delivers the ten RunOS files. P3 records closure.
S8 remains pending. NXVM peer audit 3bf893752 is separate.

### Diagnosis and contract

XP normal startup reproduced a new window at 664x521 about 0.3 s
after maximizing to 1280x649. Forcing window mode early masked the
problem. Render transitional mode 3 as pixels while a viewport is active.
Retain the same window and placement. The five standard modes keep VBE.
Two bounded RunVid slots protect the current mode while staging a new
BAR1 geometry. Pixels still use directly mapped BAR0.

Selecting the largest fitting mode gave 800x600. A direct request,
resetting the current mode and enumerating only index zero all failed
to pick up new sizes consistently. An Overlay trace showed an old list
followed by successful exact requests. RunGuest enumerates to the end
and requests the target itself without saving it. No intermediate switch.
An interrupted XP control run and the SP2 lab power helper's missing
runtime are excluded. Used the built-in SP2 restart and shutdown menu.

### Delivery

Both guests first exercised the final kit under Overlay. Direct replaced
the two approved files in each installed disk, restarted, compared bytes
with the kit, removed the temporary name and shut down via ACPI S5.
No disk backups. No helper floppy on the released cold boots.

- RunVid d618033a121895d123f09cd60a1a8bacb75fb9487264742769b3361733bf9bf5
- RunGuest 288488ddb26b9da9a2a6b14fea2d33c99560d190a880fd4f352551e3427184e1
- SP2 790aea44e80032b7dfc1cfcf594ec8ca63f192f6c31b4942106a1a5fcae74c01
- XP 537d1ecbdc5ec7073a9c96ac0c3ea6fe47b75a184fbc0376f1adc8811cf49669

### Release and measurement

RunOS Large run-54c79957-b36d-4122-8601-2c53fa1b5d56 passed 30 checks
including all 21 integrations. No other App. Publication
run-002413f8-9e1e-4771-9c7e-e22642a87e7f, acceptance
run-a4bb92ac-3090-4c4f-9e01-3bea4f833ade. Total 59.241 s including
build 25.103 s, publish 0.019 s and tests 22.490 s. S13 was 38.089 s
with 6.395 s build. No controlled comparison or speedup claim.
Preview 8f456d085494aa11b7100bfa34eeff931569663aef2e4958f3d270ab402b8ad4.

Cold Overlay, normal startup without forcing Window. One HWND per OS
through maximize, restore, maximize and three live sizes. Both kept
zoom until explicit restore or toggle. Fixed native readback matched
1280x649, 1101x571, 996x615, 800x600 and a burst ending at 1024x768.
Start menus worked at 996x615. XP can warn about low resolution.
Effective NT5 sizes, no physical DPI or exhaustive pointer edge claim.
Both completed S5. Disk hashes unchanged by Overlay.

Last observed desktop icon region change in ms and process CPU ms per
2.25 s sample. Includes timer phase and repaint. One sample each.
Not full-frame latency or FPS. XP first maximize saw only the initial
sample, so no transition timing. Large captures clipped on the test
desktop. Do not infer the time of native mode completion from host size.

| Event | SP2 ms | CPU | XP ms | CPU |
| --- | ---: | ---: | ---: | ---: |
| Maximize | 795 | 234 | unknown | 219 |
| Restore initial | 348 | 141 | 666 | 297 |
| Maximize again | 903 | 313 | 196 | 344 |
| 1101x571 | 164 | 203 | 477 | 375 |
| 996x615 | 601 | 266 | 916 | 250 |
| 800x600 | 736 | 203 | 635 | 422 |
| Burst to 1024x768 | 1009 | 203 | 948 | 359 |

Seven checks: one host policy, separate guest and board ownership,
obsolete fit algorithm removed, bounded two-slot selection, named
portable geometry function, measured timing above, mirrored unit and
real guest checks. RunOS source +51/-36, tests +11/-12. EXE unchanged
in length at 763032 bytes. Frozen trees unchanged. All lab processes
exited. Removed 7193090 scratch bytes. RunOS retains two menu captures
and six logs in build/t25/s14 until T25 review. Five disks only and
276.88 GiB free at cleanup. Reviewed packet, queue, guide and evidence.

## S15 event-driven viewport

P1 d9591f2dc, P2 9b64ba335 and this evidence close S15.
[Joint T608 S4 delivery](../../nxvm/history/M5-T608-viewport.md#s4-peer-refresh-and-native-adaptive-painting)
covers Windows builds, releases, counts, scope, timing and peer identities.
Preview SHA-256 1facb3646c7a7ce4bfaa297bb78574b559abd8cf3fd83e32bf1fd2669e1827b1.
Overlay first, then Direct kit update, reboot, binary comparison and S5.
Release Overlay preserved both installed hashes.

- SP2 2ebd0ed4f2689ae056f7ce3c9825fbf3b69f0da3e67b5694abf05cd18dc7890b
- XP 572b793c805c537f02194fa83e367fc98ebb171152ea65fdda762c9a2137fe50

Diagnostic QPC milliseconds from end-of-drag dispatch, cumulative.
The last column is first capture of the new mode, not completed drawing.

| Guest and extent | Session | Machine | ISR ack | Mode write | Capture |
| --- | ---: | ---: | ---: | ---: | ---: |
| SP2 930x635 | 0.268 | 1.463 | 1.737 | 27.968 | 28.976 |
| SP2 966x598 | 0.727 | 0.918 | 1.382 | 30.119 | 40.134 |
| SP2 1033x585 | 0.940 | 1.176 | 1.473 | 30.861 | 39.568 |
| XP 930x635 | 1.466 | 1.720 | 1.940 | 32.640 | 37.448 |
| XP 966x598 | 0.806 | 1.051 | 1.249 | 32.910 | 38.543 |
| XP 1033x585 | 1.017 | 1.306 | 1.511 | 41.058 | 43.013 |

Both guests held the 96x128 icon region unchanged while dragging from
800x600 to 625x442 and out to 930x635. Zero nonblack pixels outside
the old frame. No intermediate viewport request. On the release EXE
pixel (845,583) changed from black after 47.564 ms SP2 and 84.094 ms
XP. Separate single samples, not complete frame times or percentiles.
The XP boot window exceeded the test desktop. Measurements used
visible regions. Both kept the HWND and zoom through maximize, restore
and maximize. Native readback 1280x649, 1101x571 and 996x615, working
Start menu, return through 800x600 and burst to 1024x768, ACPI S5.
Process CPU ms per 2250 ms observation in that order including restore
and second maximize: SP2 188/156/219/156/219/188/188,
XP 281/422/328/250/266/250/234. No idle or speedup claim.

Seven checks: no periodic driver work, one Machine owner for IRQ,
reuse registry notification and worker, bounded latest request,
explicit enable and acknowledgement, measured above, matching ACPI
and board regression with one joint gate. RunOS src +78/-22, tests
+31/-1, EXE 763032 to 765221 bytes. Removed 6206151 scratch bytes
after exit. RunOS retains two captures and eleven logs in build/t25/s15
until T25 review. Five VHDs, 276.16 GiB free. S8 remains pending.

## S16 mouse capture

P1 20ac67cb0, P2 7ffd997bf after adc03da77. One UI initializer
enables retention. No new branch, shared change, guest code or INI.
The existing window owns button, modifier and motion reset and actual
capture loss. The private desktop test posts focus loss while Shift
is held, observes Ver, checks retained capture after paint and exercises
manual release. No physical foreground takeover test.

90d2df62 and aa1f5f53 timed out waiting for mode 13h colors. Isolated
graphics passed. The probe now locates and exposes replacement windows
as in linear mode, with unchanged RGB, guest checkpoints and deadlines.
Exact original race unconfirmed. No duplicated rendering or new test.
Windows RunOS b7f9d783-36c7-433f-bf49-61ff501823be passed all 21
integrations plus units and governance in 37.539 s, build 6.149 s,
tests 20.796 s. Native 4.392 s, graphics 3.380 s. Preview SHA-256
274bbc9d834e02a389d035ad346dcf3c9c8724577c5d6bdf2fb23794948aa5f7.
No other release, disk or test scope changed. Git handoff interpreted
a pending output array as an unpublished parent. Verified receipt inputs,
digest, index, parent, tree and remote directly without changing evidence.
No new scratch retained. S8 remains pending.

## Retired adapter briefs

Superseded by S8. These original S2 through S7 briefs document historical
experiments only. They do not select hardware or govern current release gates.

### M1 T25 S7 native and optional display

| Field | Required record |
| --- | --- |
| Identifier Mode | New after S6 P8 4c14467c1. T25 open. |
| Admission And Approval | Owner approves S7, optional RunVid and one combined Windows verification after implementation. |
| Objective | Preserve stock ATI on one PCI function. Reuse its scanout for an optional lightweight NT5 miniport. Separate interrupt and display costs. |
| Non-goals | No identity switching, automatic driver replacement, original disk writes, security weakening or other App integration. |
| Reference Baseline | [S6 findings](../history/M1-T25-native.md#s6-stock-display-decision). XP 10.000, SP2 19.031 to Start. Challenge 6.453 and 10.593 s respectively. |
| Candidate Proposal | [Native devices](../history/M1-T26-devices-proposal.md) and [ATI](../etc/rage-pro-pci.md). |
| Files And ABI Surface | RunOS display, guest package, tests, tools and docs. No Machine ABI change. P1 admission, implementation and release by owner, evidence and review. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), source policy, architecture, execution, coding and performance. |
| Verification | One RunOS Large after code complete. Both installed systems in Overlay, stock cold boots, opt-in driver, restart, mode, input, shutdown and removal. |
| Expected Markers | Single display owner, stable hardware identity, real Start response and S5. Distinguish restart and cold boot. |
| Asset Needs | Five disks only, keep 275 GiB free. No backup. |
| Reporting Requirements | Per-path times, limitations, code size, tests, release hash and remote. |
| Stop Conditions | Lost isolation, original media write, missing evidence or stock regression. |
| Exit Criteria | Both stock and enhanced paths verified, disclose remaining gaps. Keep missed targets visible. |
| Original Owner Request | Preserve native ATI, restore optional RunVid, pursue historical best on both guests. |
| Similar-Issue Sweep | Both NT5 guests, VGA transitions, mapping lifetime, PCI ownership and HAL differences. |

Closed after P3 f4c144720. The owner authorized permanent RunVid installation on both installed samples without backups after stock timing, superseding the original disk restriction for this maintenance only. [S7 evidence](../history/M1-T25-native.md#s7-optional-runvid) records the remaining performance gaps. No new admission.

### M1 T25 S6 startup correction

Handed off through 4c14467c1. Outstanding performance and first-movie
evidence stay with T25. No claim that the historical minima were met.

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [S5](../history/M1-T25-native.md#s5-native-display-qualification) c96fdd91e. T25 open. |
| Admission And Approval | Owner requests first movie correction and historical best cold starts. |
| Objective | Isolate XP first-start graphics, loader policy, interrupt and native desktop costs. |
| Non-goals | No driver injection, OS detection, bypass switches, animation removal, historical reruns or disk copies. |
| Reference Baseline | S5 and T24 XP 6.453 s, SP2 10.593 s to Start. |
| Candidate Proposal | [Devices](../history/M1-T26-devices-proposal.md), [ATI](../etc/rage-pro-pci.md). |
| Files And ABI Surface | P1 packet, diagnostics, RunOS display or boot fixes and tests, Shared only by proven ownership. Preserve ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, media, performance, code and execution. |
| Verification | Real graphics playback, cold Overlay and first interactive Start, matching installed hashes, affected Windows gates and RunOS integration only. |
| Expected Markers | Moving movie frames, retained ATI modes and animation, responsive Start and clean shutdown. |
| Asset Needs | Five local disks, 275 GiB free, verified installed maintenance only. |
| Reporting Requirements | Root causes, evidence per phase, performance, size, failures, release and remote. |
| Stop Conditions | Unsafe disk change, false display match or missing required coverage. |
| Exit Criteria | Correctness and best times proven, otherwise continue T25. |
| Original Owner Request | Resolve XP movie and both cold start regressions. |
| Similar-Issue Sweep | Both systems, clock and interrupt behavior, display transitions and power. |

### M1 T25 S5 native display qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [S4](../history/M1-T25-native.md#s4-xp-installation-and-scanline) e7a9ebccd. Combined acceptance pending. |
| Admission And Approval | Owner continuous T25, retire the obsolete private package and use stock drivers. |
| Objective | Verify the fixed adapter, mode lifecycle and drawing performance with both installed systems. |
| Non-goals | No 3D claim, alternate hardware, injected driver, setup shortcut or disk backup. |
| Reference Baseline | [S4](../history/M1-T25-native.md#s4-xp-installation-and-scanline), T24 and prior desktop measurements. |
| Candidate Proposal | [Devices](../history/M1-T26-devices-proposal.md), [firmware](../etc/display-firmware.md), [ATI](../etc/rage-pro-pci.md). |
| Files And ABI Surface | RunOS P1 packet, P2 package retirement and docs, preview and evidence by owner. No public ABI change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, code, media, UI, performance, execution and preview gates. |
| Verification | One combined Windows Large with RunOS integrations only. Check DOS, Setup, mode changes, pause, reset, S5 and independent restarts. |
| Expected Markers | Both native desktops, responsive Start and no stale frames. |
| Asset Needs | Five local disks, Overlay diagnostics and 275 GiB free. |
| Reporting Requirements | Matched drawing, frame and input measurements, time, size, failures, receipts and hashes. |
| Stop Conditions | Missing evidence, corruption, hidden fallback, regression or asset risk. |
| Exit Criteria | Qualified stock profiles, display performance and lifecycle evidence, publication and reviewed handoff. |
| Original Owner Request | High resolution without guest driver installation, documented SP2 depth exception only. |
| Similar-Issue Sweep | VGA and native transitions, matching firmware, tests, release and packaging references. |

### M1 T25 S4 installation and device activity

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [S3](../history/M1-T25-native.md#s3-raster-evidence) e84b20b68. Combined acceptance pending. |
| Admission And Approval | Continuous T25 and standing non-frozen Shared authorization. |
| Objective | Resolve SP2 Setup VP failure, then verify display, disk, input, IRQ and power together. |
| Non-goals | No firmware replacement of system SeaBIOS, no driver injection, no media-specific hardware. |
| Reference Baseline | S3 and [Setup fault](../history/M1-T25-native.md#s4-setup-fault). |
| Candidate Proposal | [Devices](../history/M1-T26-devices-proposal.md), [firmware](../etc/display-firmware.md), [ATI](../etc/rage-pro-pci.md). |
| Files And ABI Surface | P1 record, Shared P2 WHP store and tests, runos P3 fault detail, device evidence, SP2 installed input and matching native desktop test. No ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, code, media, UI, performance, execution and preview gates. |
| Verification | Translated APIC read/write and staged register preservation. Both normal installations. [SP2 depth exception](../history/M1-T25-native.md#s4-stock-sp2-depth-selection) only. Combined Windows Large, RunOS integration only. |
| Expected Markers | Loader continues, original PCI binding and first desktop, keyboard, pointer, DMA, shutdown and restart. |
| Asset Needs | Five local disks, overlay diagnostics and 275 GiB free. Normal Setup with owner license approval. |
| Reporting Requirements | Failures, transfer and display observations, timing, size and hashes. |
| Stop Conditions | Failure to boot, wrong automatic mode, missing input, asset risk, or unexplained storage errors. |
| Exit Criteria | Each guest independently qualified on the same fixed display and board. |
| Original Owner Request | Both stock guests must automatically reach a high-resolution true-color desktop. |
| Similar-Issue Sweep | Port and MMIO continuation, read/write, real device IRQ and cold restart. |

### M1 T25 S3 native rendering

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [S2](../history/M1-T25-native.md#s2-binding-evidence) 5b6a94020. Joint qualification pending. |
| Admission And Approval | Owner authorized continuous work and one combined RunOS Large. |
| Objective | Render actual cursor and pixel formats, preserve direct VRAM, measure frame work. |
| Non-goals | No host scaling as guest mode, no forced settings or storage identity. |
| Reference Baseline | S2 observations and T24 performance records. |
| Candidate Proposal | [Devices](../history/M1-T26-devices-proposal.md), [firmware](../etc/display-firmware.md), [ATI](../etc/rage-pro-pci.md). |
| Files And ABI Surface | P1 plan, P2 adapter and scanout tests, P3 evidence. RunOS private board, firmware and machine. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, code, media, UI, performance, execution and preview. |
| Verification | Driver transactions, packed pixel and cursor tests, real overlays. Joint Windows Large after code completion. |
| Expected Markers | Correct colors, clipped cursor, unchanged VRAM, no duplicate static frames. |
| Asset Needs | Five local disks. Maintain 275 GiB free. |
| Reporting Requirements | Timing, mode, build, code size and hashes. |
| Stop Conditions | Unsafe ranges, unverified binding, incorrect pixels or asset risk. |
| Exit Criteria | Driver drawing and cursor behavior confirmed. First desktop still required at clean Setup. |
| Original Owner Request | Native automatic high-resolution 32-bit on both systems. |
| Similar-Issue Sweep | VGA handoff, clipping, strides, overlap and reset. |

### M1 T25 S2 PCI display and firmware

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [S1](../history/M1-T25-native.md#s1-display-first-inventory) b18762a5d. |
| Admission And Approval | Owner approved continuous execution and one combined RunOS Large after code completion. |
| Objective | Independent PCI display with and without storage. Trace native initialization and prove real stock takeover. |
| Non-goals | Owner approved original VGA firmware after P3. Keep system SeaBIOS. No guest driver injection, guest patch, VHD selection or peer integration. |
| Reference Baseline | S1 hashes and paired T24 evidence. |
| Candidate Proposal | [Devices](../history/M1-T26-devices-proposal.md), [firmware](../etc/display-firmware.md), [ATI](../etc/rage-pro-pci.md). |
| Files And ABI Surface | P1 admission, P2 PCI and power with tests, P3 [diagnostic evidence](../history/M1-T25-native.md#s2-firmware-probe), P4 firmware approval, extension, adapter and binding evidence. RunOS board, firmware, machine, guest and product tests. P6 records VGA DAC ownership. P7 Shared x86-nxvm video and board read-only palette snapshot, mode 12 test and manifests under standing non-frozen Shared approval. P8 RunOS native scanout and adapter. No Core ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, code, media, UI, performance, execution and preview gates. |
| Verification | Targeted Windows probes during development. Check masked DAC without touching the guest read index or acknowledging a frame. Joint Large after all code, only RunOS integration. |
| Expected Markers | Diskless and IDE slots, PM decode, BIOS calls, real BAR and mode programming, visible pixels. |
| Asset Needs | Five local disks. Overlay probes, normal Setup only for clean installs. Maintain 275 GiB free, clean owned scratch after exit. |
| Reporting Requirements | Per guest activation, failure and timing. Build cost, code size, delivery hashes. |
| Stop Conditions | Unresolved firmware dependencies, conflicting resources, media risk or lost boot VGA. |
| Exit Criteria | Correct device and native binding for both. Combined delivery retains first desktop, rendering and lifecycle criteria. |
| Original Owner Request | Prioritize ATI BIOS and initialization through automatic high resolution true color on both guests. |
| Similar-Issue Sweep | IDE, PM, reset, board teardown, legacy VGA, diskless, diagnostics and test fixtures. |

## S17 development observations

P2 58a438d73 added first failure detail. P3 705fd203f removed superseded
instructions. No retired adapter names, PCI tuple, driver names or chip
tokens found by tracked-file search in src, test, cmake, tools and scripts.
Retained archival studies and prior measurements only.

Before joint changes, private desktop on installed Overlay, work area
1280x672 at effective 96 DPI. Both started at outer (300,56)-(980,616)
and client 664x521. XP maximized to 1280x649 then restored. Both Start
menus, shutdown dialogs and S5 observed. The new shared initial outer
bounds and Adaptive presentation no longer force the saved desktop size
onto the host. SP2 window recreated at 3.859/4.093 s. These diagnostic
observations do not establish scaled-host behavior, exclude a stale
final frame or explain the earlier SP2 Machine error.

## S18 display ownership and entry audit

Reference [VESA VBE Core 3.0](https://pdos.csail.mit.edu/6.828/2012/readings/hardware/vbe3.pdf),
protected entry pp. 29-32 and Appendix 1. Status before S19.
Only RunOS composes runos_display_install with direct BAR0, BAR1 and
the VGA DAC. The other caller is the BAR test. Do not alias the EGA
aperture or C&T port handlers globally. Keep the IRQ, EDID preference
and OEM bridge with RunOS. One device must own pitch, bank and origin.
The WHP backing remains the same 16 MiB allocation across addressing modes.

| Function | Entry behavior and missing evidence |
| --- | --- |
| 00/01 | VESA 0300, 00DB linear only. linear.asm iterates 101/103/105/107 indexed, 111/114/117/11A RGB565 and 140-144 XRGB. Need bank attributes, max clock and real page counts. |
| 02/03 | Legacy chain or linear with bit 15 preservation. Bit 11 rejected. Get reconstructs by geometry. Need clearing, preserve, clock and bank tests. |
| 04 | CX=8 only, DL=0/1/2. Mode, pitch, origin restored sequentially. Invalid tail can partially mutate. Need validated combined state including BIOS, hardware and DAC. |
| 05 | Absent. Require a real writable window tied to the same pixels. |
| 06 | BL=0..3 set pixels, read, set bytes and max. Test covers wider pitch and query. Need max, rounding and failure cases. |
| 07 | BL=0/1 immediate and readback. Need sync, scheduled byte address, completion and stereo disposition. |
| 08/09 | Six-bit DAC only. VGA-compatible palette BL=0/1 BGR verified. Need retrace, bounds and unsupported feature handling. |
| 0A | Optional compatibility block absent. Separate from optional PMID. Both in owner scope. |
| 0B | No clock rounding or custom timing. Required by project. |
| 15/F0 | Supplemental DDC block 0 and NT5 bridge. Preserve checksum and preferred timing checks. |

The standards distinction between optional support and owner commitments
does not remove S19/S20 tests. No certification claimed.

## S19 to S21 joint Windows delivery

S19 P1 0ab7d5347, Shared P2 200491468, RunOS P3 b8fac076c.
S20 P1 b49c53db6 and P2 ab47a7a00. S21 P1 5fb2ea5e5, NXVM P2
542ed39f9 and RunOS P3 7b4c05318. Owner approved one combined run.
S17 P4 e65ed1f4b and S18 P1 746db138f record the baseline.

Run run-180aa180-34bc-483d-b331-b354372fd588 on baseline 58a438d73,
last push receipt run-f9745f79-637a-4148-95d0-510f805f3ea7.
40 batches, 556 unit executions, two checks and 21 RunOS integrations.
13 additional equivalent registrations. Other App integrations excluded.
Wall seconds 180.740 including build 110.828, discovery 0.639,
publication 0.308 and tests 58.693. Reused both default configurations.
Shared Board header touched the PC consumers. Verified 13 PC releases
and the 775183-byte RunOS preview (+6364 bytes), SHA-256
11b6ebf6a18501c73802433f85bc30fd504777a3a995c5eab226289784ea43d0.
Four other releases untouched. Verified eight pinned Git trees and
330 manifest entries. No change to system or VGA firmware inputs.

### Service evidence

* One bank selected in existing 64 KiB planar decode. The shared smoke
  checks the last byte, crossing rejection and unchanged planar snapshot.
  BAR0 stays direct. Separate 32-byte I/O BAR2 preserves the installed
  16-byte BAR1 contract. The BAR test sizes it, programs a period and
  checks that an invalid period leaves it unchanged.
* DOS guest-linear reads EDID, the NT5 register bridge and all 13 modes,
  sets and reads back their linear geometry. 4F05 spans banks 0 and 255,
  rejects 256 and preserves data through a linear transition. 4F04 tests
  CX=15 via VGA 1Ch plus extension, and rejects a corrupt extension before
  changing mode. This is not an exhaustive register comparison.
* 4F06 covers pixel, byte rounding, limit and oversize. 4F07 exercises
  immediate, retrace byte start and completion status. Mono only, no
  stereo hardware. Six-bit DAC, palette read/write. 4F0B and 4F02 exercise
  progressive 40 MHz, 1056 by 628 total timing. No interlace or double scan.
* DOS copies the option ROM into RAM, loads the GDT, invokes PMID init
  and current mode by far call, then invokes the compatibility display
  start in 32-bit mode. RGB bands and CF9 checked by native host. Other
  protected calls, selector combinations and timing boundaries remain
  incompletely exercised. No conformance or new Setup qualification.

### Installed observations

Same two [S15 images](#s15-event-driven-viewport), hashes rechecked.
ACPI PIC, RunVid and RunGuest, normal graphics, automatic logon, Overlay,
no guest changes. Private desktop 1280x672 work area, effective DPI 96,
664x521 client. QPC before CreateProcess to visible menu area change
after Ctrl+Esc. Captured open Start, then Escape. Dwell from visible
close to shutdown invocation. Enter on SP2, U on XP. Console S5 and
monitor exit timed independently. Sample cadence 5 ms before close and
14 ms afterward plus capture cost, scheduler and guest animation.
These are individual observations, no p95 claim. Seconds.

| System / dwell | Bar | Open | Close | Confirm | S5 from confirm | Exit wall | Process CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SP2 8 | 10.409 | 10.559 | 10.609 | 20.325 | 20.546 | 40.931 | 11.188 |
| SP2 30 | 10.434 | 10.577 | 10.623 | 42.350 | 10.607 | 53.012 | 12.172 |
| XP 8 first | 6.656 | 7.890 | 7.906 | 17.608 | 7.295 | 24.956 | 9.094 |
| XP 30 | 7.530 | 7.597 | 7.612 | 39.332 | 6.020 | 45.444 | 12.500 |
| XP 8 diagnostic | 6.931 | 6.999 | 7.014 | 16.749 | 8.300 | 25.107 | 9.156 |

First XP probe retried after 1.2 s. Require two taskbar regions after
this. First SP2 attempt saw Start at 10.671 s but welcome panel confused
close detection. Stop attempt did not release it. Its timeout exited at
130.086 s (rc 6), exceeding the planned 60 s no-progress limit. Restricted
SP2 menu observation left of welcome and bounded detection separately.
The XP diagnostic samples process counters and reduces dwell capture,
not a replacement release score. 0-6.878 s used 6.015 CPU s and read
142400935 bytes. 16.795-24.896 s used 1.734 CPU s and read 18227712
bytes, including 7134208 in the last 4.934 sampled seconds. This does
not isolate an individual service or device. Do not credit dwell as gain.

### Window and quality review

Last sampled change in upper left region (4-pixel grid, ms from request),
one event each. SP2 drag release 70.95, maximize 64.33, restore 56.53,
fullscreen 63.73, return 79.14, burst 96.99. XP 57.64, 64.09, 59.21,
then a posted key alone did not drive GetKeyState. Isolated input queue
with modifier state yielded 67.70, 79.43, 57.04, 80.98, 62.59. No
distinct XP burst update seen at the original final extent. Both reached
800x600, 1280x649 maximized, 1280x720 fullscreen and restored 800x600.
Window runs ended in S5. SP2 wall/CPU 50.335/11.750 s and corrected XP
32.050/11.391 s. No claim of full-frame latency or internal interrupt
timing. No matching boot logo in sampled shutdown regions. XP repeated
the desktop before blue shutdown. This cannot exclude a flash elsewhere.

Seven checks against 58a438d73. Keep real bounds and transaction checks,
one direction from App to Board, one VGA aperture and shared pixel store,
separate service routines, explicit timing units and calling conventions,
measured costs above and source-matched tests. RunOS source +630/-69,
tests +270/-15, tooling +3/-3, shared with manifests +60/-6. Firmware
growth and protected calling paths still warrant review.

S8 and S21 held. SP2 met 10.593/20.718 s in both valid samples.
XP missed 6.453/4.156 s. Need guest-side wait, service, tick and I/O
attribution before further timing claims. S17 machine error predates
first-fault detail and was not reproduced. Still need scanout-to-final
frame correlation, pointer/capture, physical DPI and complete resize
timing evidence. Do not infer coverage of untested modes, stereo, setup
or protected entry permutations. Do not advance to the next T.

All owned processes exited. Removed 30 owned probe files (3351508 bytes)
from build/current/runos/x64/slot-0 after identity checks. Repository
clear_build --verify-slot passed. Five disks remain, no backup. Last
free-space observation 277.18 GiB. Preserve Ninja, ccache and receipts.

## S21 follow-up on XP and the display boundary

Continue the same S21 hold. No change to historical thresholds, HAL,
guest services, drivers, disk contents or dwell. Diagnostic copies
are excluded from release results. Use separate serial installed
Overlay runs on the S21 release candidate after implementation.

### XP attribution

* A read-only extent walk of the installed NTFS partition associated
  requested LBAs with system files. In the first four complete half
  seconds near confirmation, reads included profile and shell modules,
  Windows Update and its datastore, IPsec and print services. The
  disk read helper accumulated 9.011 ms in those bins. Later complete
  bins included over 1.5 s without reads. Read time excludes writes,
  guest processing and interrupts. It does not identify a service wait.
* In a separate instrumented execution Start opened at 6.980 s and
  S5 took 5.298 s. The VP thread consumed about 0.5 CPU seconds over
  the last three full seconds. Long calls still end at FC51DD3E.
  This is consistent with S8, not an attribution to any specific DLL.
* The interrupt trace saw vector 48 delivered 100, 100, 100, 100,
  99 times over seconds 39 through 43 from first execution. Confirmation
  came at 39.479 s from launch, S5 at 44.828 s. The first VP service
  was 742 ms from process creation. No sustained missing PIC ticks seen.
  This does not measure guest acknowledgement or NtmsSvc.
* Startup breakdown in tenths of a millisecond from process creation
  used the Windows process creation timestamp and precise system time.
  First statement in main 637.5 ms, PC creation 640.5 to 641.2 ms,
  session 650.8 ms, interactive product entry 656.9 ms, first VP
  service 688.5 ms. Includes opening the diagnostic log between marks.
  Keep the entire launch interval including console startup. This
  sample cannot isolate loader, console or host scheduling costs.

### Display transition diagnostics

Before the final repair, release run-abda5c10-f981-45bb-b828-e895a15737a9
covered one check, eight unit and 21 integration cases in 38.909 s.
XP 30 s Start/S5 7.332/5.155 s, 8 s 7.119/7.174 s. SP2 30 s
stopped on plain Machine error before reaching Start. Observer rc 7
includes forced cleanup after the failure. Do not accept that build.
A second diagnostic showed the taskbar and welcome panel on SP2,
but its gray test missed the actual warm background. Correct only the
color test. Diagnostic readback every video write distorted execution
and timed out after 26 s. Keep only changes affecting scan geometry,
use copied video state and an inert backing reader for geometry
validation. No guest writes, performance conclusion or benchmark
from this observer.

At a sequencer data write with SR01=0, CRTC 01/07/08/09/12 =
4F/3E/00/00/DF, GC06=05 and AC13=08, capture returned unsupported.
At GC06=0E it succeeded again. A frame due between these two
writes previously failed planar capture and hence Machine publication.
An independent handoff trace saw linear release at 10431 ms, legacy
graphics then text, new linear 664x521 at 10479 ms. Handle the no-pan
value of the nine-dot clock on VGA before calculating the byte and
dot. Preserve other invalid values and EGA behavior. Check both
ends of VRAM scanout. The earlier generic error has no register dump,
so attribution to that precise failed run is inferential. Report
capture stage, status and scanout state if publication input fails again.

### Window request transport

In a development diagnostic, QPC joins request, IRQ acknowledgement,
set mode and a host DIB readback matching every RGB pixel by rolling
32-bit checksum at matching dimensions. Collisions are possible. One
drag, maximize, restore, fullscreen, return and burst per guest. No
tail statistics. Sample endpoint is first observed match, not a guarantee
every application has finished repainting. XP additionally requires
visible taskbar. Values below precede request coalescing.

| Operation | XP request/ack/mode/readback ms | SP2 request/ack/mode/readback ms |
| --- | --- | --- |
| Drag release | 1.05/1.23/26.02/62.59 | 1.21/1.41/31.20/57.32 |
| Maximize | 3.46/3.66/32.81/77.38 | 5.00/5.43/39.11/63.55 |
| Restore | 3.57/3.91/31.97/62.85 | 4.10/4.40/35.33/56.63 |
| Fullscreen | 3.80/3.97/31.59/79.15 | 3.41/3.66/31.72/64.99 |
| Return | 11.23/11.75/37.52/64.11 | 10.27/10.43/34.18/64.95 |
| Burst final | 12.54/12.75/2662.59/3417.37 | 12.47/12.61/59.58/94.38 |

Three committed client changes 716x563, 740x580 and 824x616
entered the driver in one frame. XP mode set overlapped shutdown
interaction after 1700 ms. SP2 reprogrammed an intermediate mode.
The final implementation takes only the latest value one frame
after the first request, cancelled on return to the original size.
Keep explicit resize completion, native clipping, event IRQ and
direct pixel mapping. No polling in either guest.

### Corrected release

Windows delivery run-c3f83d26-1347-40e5-ba28-1a7b104afca0 stopped after
90.905 s including 33.155 build, 0.302 publication and 49.241 failed
test phase. Native DOS console test timed out at the date prompt
(Win32 1460). The fixture taps Return after seeing a prompt prefix.
The log does not identify where input was lost. No timeout, assertion
or binary change. Test continuation run-80dbd213-c607-4420-a1b5-8b0fa1937de6
used publication run-8e16d5f6-14f1-4d2f-9c28-2389a86f4b88,
13.017 s including 3.681 for native and 7.686 test phase. Retain
that intermittent result. Coverage 556 unit, two checks and 21 RunOS
integration tests plus 13 equalities, 592 total. No peer integration.
All 14 affected output hashes and eight tree identities with 330
manifest entries checked. Preview SHA-256
fec12f527c759fc46c41439cd4931eadb1aa95ee0bbfc48926efbce2253a5aef.

Normal Overlay, published preview, observed 664x521, seconds from
process launch. Last two columns include actual dwell and teardown.
Confirm to observed S5 includes observer sampling. Exit follows Q.

| Guest / dwell | Taskbar | Start | Closed | Confirm | S5 delta | Wall | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 30 | 7.245 | 7.311 | 7.329 | 39.033 | 5.391 | 44.479 | 10.734 |
| XP 8 | 7.176 | 7.227 | 7.245 | 16.962 | 7.365 | 24.375 | 9.438 |
| SP2 30 | 10.546 | 10.695 | 10.757 | 42.493 | 10.534 | 53.079 | 11.984 |
| SP2 8 | 10.586 | 10.735 | 10.796 | 20.510 | 20.553 | 41.113 | 12.094 |

On the same release each system completed drag, maximize, restore,
fullscreen, return and rapid resize and reported mouse capture.
Initial physical rectangle (450,84)-(1470,924) within 1920x1008,
logical 664x521, window DPI 96. Measure the first sampled whole
client checksum equal to the last one in each observation interval.
This can include unrelated animation. One per operation, no tail
claim, no synchronized guest marker in this release.

| Guest | Drag | Max | Restore | Full | Return | Burst | Wall / CPU s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| XP ms | 110.74 | 131.03 | 144.56 | 145.24 | 103.91 | 2816.84 | 34.631 / 12.219 |
| SP2 ms | 83.11 | 100.69 | 64.41 | 86.55 | 96.62 | 80.71 | 52.911 / 13.297 |

In one XP order diagnostic 824x616 first reached the final checksum
in 819 ms (taskbar 92 ms), later 142 ms. A burst to 864x622 took
102 ms. A single request at 24.358 s for 1024x600 took 1179 ms.
Coalescing alone cannot explain or solve this stall. No sustained
DPI migration, pointer-edge or per-operation CPU/drop conclusion.
The XP upper-left shutdown repeat still contained the taskbar.

P5 c830b0f05 shared, P6 61cdeac74 bank and protected ROM,
P7 3ec4beba8 viewport and frame diagnostics, P8 f8b40bb24 PC and
P9 90a1ce909 preview. CLI review confused pending output paths with
a pending parent commit. Confirmed exact path in the tested outputs
and matching remote HEAD before separating those fields in memory
for the repository handoff function. Original receipt untouched.
Per-owner review logs, commit and push records kept under build/run-*,
last run-7de2fe27-6cfa-405b-898c-fccbd27a554c. Not a CLI baseline
advance. Keep the collision for shared delivery tooling follow-up.

Seven checks from 6ead06755. Real decoder changes only, no suppressed
capture errors. BAR ownership stays local, shared pixel address takes
the panned position once. Bounded event state and named failure stages.
RunOS source +71/-19, tests +94, shared video +14/-8 and test +11
excluding manifests. Matched tests exercise actual PCI suspension and
restore, DAC and palette bounds, protected data selector dereference,
unsupported stereo and unchanged pixel endpoints. Initial DOS probe
overwrote its own saved BAR. Separate palette scratch fixed the assertion,
linear RGB and reset passed in 2.562 s. Removed 42, 23 and 20 owned
files in three slot cleanups after exit, verified empty. Last free
space 276.94 GiB. Keep S8 and S21 open. No automatic successor.

### DMA deadline repair

S21 P11 3759909c4, P12 8c8e05869, P13 9c4a9262e. The Machine budget
for a pending IDE write was 100 us but a blocked VP could stay asleep
until the next unrelated device edge. Keep the actual S4 write slice,
use its budget for the high resolution wake, drain callbacks as before.
No change to idle policy, DMA ordering, guest time, HAL or services.
In the earlier XP diagnostic 532 write slices at 22-25 s consumed
1973378 us, maximum 10785 us. After repair 542 at 21-23 s used 303445
us, maximum 2792 us. Mean 3.71 to 0.56 ms. Different counts and times,
not a controlled speedup. The late single resize settled in 113 ms.

RunOS app run-b2088d7d-2720-41b4-8382-c79df7a464a3 failed guest-linear
(47.753 s, status 6, last PC C9ED7 in retrace). The new protected
probe read an overwritten scratch address as LFB. Use the retained
mode descriptor at offset 40. No claim the recorded PC identifies
that access. Resume run-f9001713-06ae-430a-842f-67d2b49825d8 rejected
the changed assembly input. Standalone fixture initially collided
with its own child name, distinct parent passed RGB/CF9 in 2.265 s.
16-bit PMID now saves extension state, sets a banked mode and restores.
32-bit table sets bank 2, writes A0000 and checks its linear alias,
sets DAC index 31 with red readback and selects display start.
1996-byte DOS program. Still no exhaustive protected legacy state test.

run-e3323e4f-334a-49c2-926a-63e286ea10e1,
baseline 90a1ce909, RunOS only. 32.630 s wall, prepare 3.799, build
4.301, discovery 0.049, publication 0.020, tests 19.592. One check,
eight units and 21 integrations passed. Eight pins and 330 entries
verified. Published SHA-256
8ee037ec4181cbc394b0074f78cae1b39f2bdd4494b449badca8326436623b51.
Same pending path collision and handoff as P9, final push receipt
run-dafeadea-7cc9-4b15-82ed-6d60720ef5cd.

Same Overlay protocol, 96 DPI and 664x521 client. Seconds.

| System / dwell | Taskbar | Start | Close | Confirm | S5 after confirm | Exit | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 30 | 6.385 | 6.399 | 6.415 | 38.138 | 3.353 | 41.545 | 10.391 |
| XP 8 | 7.141 | 7.219 | 7.233 | 16.970 | 4.200 | 21.223 | 9.266 |
| SP2 30 | 11.004 | 11.171 | 11.203 | 42.923 | 10.360 | 53.326 | 11.656 |
| SP2 8 | 10.608 | 10.765 | 10.796 | 20.492 | 20.397 | 40.933 | 11.938 |

XP settled exceeded both historical references. Early XP missed by
766 and 44 ms. SP2 missed Start by 578 and 172 ms. No subtraction.
No S8 waiver. Repeated XP region hash matched taskbar, not a logo.
SP2 settled logo detector did not trigger. Same UI sequence as P9,
first final checksum ms, capture held, S5 on both.

| Guest | Drag | Max | Restore | Full | Return | Burst | Wall / CPU s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| XP | 94.32 | 108.79 | 166.42 | 137.99 | 101.61 | 961.41 | 31.795 / 12.406 |
| SP2 | 94.77 | 84.79 | 97.45 | 86.38 | 101.93 | 85.23 | 53.160 / 13.125 |

Production +11/-7 and probe +57/-5. One owner, no API change or
duplicate timing path. Kept timer lifetime, tests, failed attempts
and real pixel checks. Removed 24 diagnostic and 16 release scratch
files, verified empty. O free 276.86 GiB. S21 remains open.

### Raster handoff and device deadlines

P15 1ebff5dd8, P16 f90b5162e. The first candidate passed RunOS
run-b2eb10ff-c7d5-4c44-9ea7-93a7fc974f6b in 36.185 s but XP then
reported VGA snapshot status 3 with zero mode, pitch and origin
before Start. Observer terminated this failed Overlay at 9.275 s.
No VP fault was reported. Register identity unknown. Do not publish
an unsupported raster. Allow only the interval until next retrace,
including any extra key samples. Still fail on persistent unsupported
state or immediately on other errors. Device and viewport waits use
microseconds, 100 us VP opportunity between overdue edges. Preserve
idle ceiling and millisecond fallback. No change to guest clock.

run-5da33b0c-7801-4ecf-baaa-f3dd2329a064, baseline 9c4a9262e,
one check, eight units, 21 RunOS integrations. 46.878 s, build 8.997,
discovery 0.057, publication 0.023, tests 26.347. Same pending path
handling, final push run-625b3f74-3fc4-4bf6-97bf-f5d9dc4b39ff.
Eight pinned trees and 330 manifest entries checked. Preview 775860
bytes (+57), SHA-256
52b5d16c44bac8f657050d886e872bf179384f864c695b86d59134f4e60a4c33.
Production +39/-21 and tests +32/-13. One heartbeat owner and clock,
no extra timer, no duplicated interface or new runtime dependency.
Matched tests cover viewport rounding, overdue events, transient and
persistent raster failure, recovery and immediate I/O failure.

Same observer and media. First series overlapped a new host build
(87% CPU spot reading). XP Start/S5 6.972/4.244 and 8.908/4.282,
SP2 11.684/10.468 and 13.204/20.638, settled then early. Keep these
functional results. Replacement timing includes mean system CPU from
host processor counters, not exclusive host qualification. Seconds.

| Guest / dwell | Host | Bar | Start | Close | Confirm | S5 after confirm | Exit | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 30 | 15.4% | 6.950 | 7.033 | 7.050 | 38.769 | 3.265 | 42.091 | 10.906 |
| XP 8 | 30.7% | 6.537 | 6.622 | 6.636 | 16.337 | 4.216 | 20.603 | 9.234 |
| SP2 30 | 42.3% | 13.878 | 14.081 | 14.113 | 45.826 | 9.830 | 55.704 | 13.391 |
| SP2 8 | 19.2% | 10.145 | 10.310 | 10.343 | 20.068 | 20.309 | 40.425 | 11.047 |

Same UI sequence. XP 95/1107/145/120/102/887 ms and SP2
80/68/80/86/68/82 ms. Capture held, S5 passed, wall/CPU seconds
31.606/11.047 and 54.169/14.047. XP maximize region settled at
105 ms, whole frame changed again at 1107 ms. Burst region settled
at 871 ms. No assumption that every pixel change is a mode switch.
Cleaned eight failed and twenty final files, slot verified empty,
276.83 GiB free. Keep S8 and S21 open. XP Start misses by at least
169 ms on this binary. SP2 early beats both, settled misses Start.

### Full image and descriptor checks

Development only on the P16 binary. The previous corner checksum
matched a taskbar during shutdown. New observer hashes all visible RGB
pixels and dimensions and excludes black and taskbar frames from the
boot reference. No matching shutdown hashes among 9 XP and 110 SP2
candidate frames sampled. Normal graphic boot, 8 s dwell, both S5.
This cannot exclude an unsampled flash or establish guest VRAM
identity. Observer work and host load preclude performance reuse.

| Guest | Host | Created | Attached | First window | Bar | Start | Confirm to S5 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 28.3% | 0.075 | 0.789 | 1.511 | 7.103 | 7.214 | 4.200 |
| SP2 | 60.6% | 0.011 | 0.646 | 4.923 | 11.867 | 12.024 | 20.681 |

Seconds from process launch except last column. Process CPU reported
zero at attach in both cases. Do not subtract console startup. Idle
gate expired before this functional probe. Removed eight local files,
verified empty. Do not keep sampling the same build for a best time.

P18 78bbebd32 test only (+63/-78). Share VBE success assertion, retain
explicit error checks. All 13 modes report window A read/write, A000h,
64 KiB granularity and size, page counts calculated from pitch, height
and 16 MiB, 150 MHz maximum. 4F0B low/high clamps and 40 MHz request,
4F09 retrace last entry with invalid overflow and intact BGR readback.
Focused guest-linear via windows.cjs passed RGB and CF9, 10.359 s
wall / 1.313 CPU, 1980 bytes. No changed product input. Final cumulative
coverage pending. Host contention reached 99.7% across 24 processors.

### S22 release path audit

Admission 9fa7add4d. Compared 165e1f8c4 to af080fc5b, including
headers, firmware, host and guest consumers. No executable change in
Core Base or WHP. Of 30 App paths, changes include BAR2, legacy bank
routing, mode services, viewport IRQ and ACPI routing, RunGuest and
RunVid, adaptive controls, capture, failure reporting and deadline
precision. Storage, ATA and media include changes do not alter transfer
logic. Shared VGA added bank and pan handling. The mapped linear path
still uses BAR0. Session, window and input behavior changed too. VBE
already existed in S10. The records do not isolate a new VBE penalty.

Diagnostic Overlay, outside release timing. XP first seven VP seconds
spent about 62 ms in callbacks and 33 ms arming and draining timers.
Port 608h accounted for 914 ms including 898 ms inside VP entry. Do
not charge that total to the device. SP2 spent about nine seconds of
the settled shutdown waiting in VP intervals. Across 187 samples the
guest advanced 46.597 s in 46.600 host seconds, ending at 48.920 s
guest uptime. No sustained clock loss. Consistent with the earlier
[service study](M1-T23-xp.md#s14-automatic-service-shutdown), not a
new service-state trace. No guest, clock, service or media change.

XP cursor 806d66b5 to 806d108d after eight transfers accounted for
2877 completions and 222 ms at 8.01 new pages per completion. Nine
was the learning threshold. P2 b3a786a12 includes eight in the existing
PAE cost rule. No guest address predicate, weaker translation check,
new state or public ABI. The first walk still executes. Matching later
tails return to the VP before speculation until the hint expires.
The focused store test executes a real eight-load sequence, verifies
both IPs and all 26 completions. This is a pre-existing cost, not
proof of the cause of every historical difference.

P3 790b6982d and P4 d708c52e4. Baseline f90b5162e, Windows full
affected WHP and four consumers. run-a9e80676-845a-4709-98ba-fba00a2b7e81
40.043 s including build 23.871 and publication 0.097. Test dispatch
stopped on an old Soft inventory root instead of the peer contract
root. Verified inactive slots and exact generated contents, removed
eight stale CTest pointers. Resumed run-a87432ea-c02a-4876-a160-e03fd09715fe
via run-e360b9cf-56a4-47e1-81bc-544b3b440dc0 in 25.109 s including
19.674 test seconds, no rebuild or republication. 35 covered including
21 RunOS integrations only. The two registration scopes still share
a persistent slot key. Eight frozen trees and 330 hashes verified.
Preview 775860 bytes unchanged size, SHA-256
e5c1df9745c2e0092eace7a08d29bbac3decddce306dee07254a93b91d231d1b.

Installed Overlay, serial normal animation, same observer as P16.
Seconds from launch except S5 measured from confirmation.

| Guest / dwell | Host | Bar | Start | Close | Confirm | S5 | Exit | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 30 | 20.3% | 6.622 | 6.708 | 6.742 | 38.461 | 3.207 | 41.731 | 11.484 |
| XP 8 | 22.1% | 6.459 | 6.542 | 6.560 | 16.293 | 4.183 | 20.535 | 9.375 |
| SP2 30 | 18.7% | 9.917 | 10.081 | 10.114 | 41.818 | 10.345 | 52.216 | 11.766 |
| SP2 8 | 13.0% | 9.981 | 10.131 | 10.181 | 19.906 | 20.323 | 40.281 | 11.453 |

96 DPI, 1920 by 1008 work area. Drag release, maximize, restore,
fullscreen, window and burst final visible hash in ms. XP
95/109/146/136/86/1002, SP2 83/92/96/87/104/87. Both held capture,
finished at 824 by 616 and exited normally. Wall/CPU 31.230/11.422
and 52.641/13.844. One sample each, no percentile claims or attribution
of whole desktop changes to a mode acknowledgement. Removed 28 probe
and 16 measurement files, empty slot, 276.89 GiB free.

Seven checks: one private decision, no defensive validation or reverse
edge, no duplicate path, unchanged branch count, explained threshold,
measured release and matching test. WHP C +3/-1, test +24, no RunOS
source growth. XP Start lower than P16 by 325/80 ms but CPU higher
and still 255/89 ms above S8. Early S5 misses by 27 ms. SP2 within
S8, settled S5 slower than P16. Host not exclusive. Keep holds for
Start, shutdown, remaining display evidence and causal attribution.

Owner accepted stopping S22 after f0d01fdac. Suspend T25 during NXVM
peer synchronization. This does not certify the missed performance
thresholds or close the remaining T25 display obligations.

### S23 VBE caller acceptance

P1 f6be95e1f, P2 cad6d7189, P3 31f5d6f6c. Windows RunOS delivery
run-6b80bbc0-069f-437e-ba77-f7b9a78257bb passed 30 including all 21
integrations, 34.235 s wall, 5.641 build, 0.027 publish, 20.013 tests.
Preview 772828 bytes unchanged in length, SHA-256
7e6a07dbc22a11d3cc77b9db432bd31662c00b88cd3546ad22730ebcea1336c8.
Eight pinned trees and 329 hashes matched.

DOS guest-linear passed in 2.86 s. Scope per VBE Core 3.0
[specification](https://pdos.csail.mit.edu/6.828/2012/readings/hardware/vbe3.pdf).

| Function | Observed in the guest |
| --- | --- |
| 00-03 | VESA reply, all 13 mode descriptions and banked/linear set/get, pitch, capacity, preserve, VGA return and reentry |
| 04 | Combined save/restore bank, corrupt extension rejected before mode change, pitch and origin restored |
| 05 | Real WinFuncPtr set/get added and called in every banked mode. First and last bank, PCI decode off, invalid bank, linear INT returns 034F |
| 06-07 | Pitch rounding, maximum, overflow, XY and retrace byte flip, status and origin. Stereo unsupported |
| 08-09 | Six-bit DAC, range and BGR round trip, last entry and compatibility palette read through PMID |
| 0A | Independent RAM copy of window, palette and retrace start routines. Bank alias and changed start verified |
| PMID | Checksum before relocation, selectors, init, mode list and info, pitch, extension state, banked set, linear restore and display origin |
| 0B | Clock bounds and custom CRTC mode request |
| DDC and NT5 | EDID header and checksum, register transport and matching framebuffer address |

Both installed disks booted serially in Overlay with the published
binary. Mouse capture, 824x616 final image and power off passed. First
sample matching the last full client image hash in each observation
window, ms at 96 DPI. Single observations include guest repaint and
incidental desktop changes. They do not isolate firmware latency.

| Guest | Drag | Maximize | Restore | Full | Window | Burst |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 71.20 | 129.00 | 153.75 | 113.72 | 82.40 | 989.35 |
| SP2 | 73.95 | 81.64 | 74.98 | 82.26 | 81.74 | 79.71 |

Whole scripted sessions including observation waits took 32.763 and
52.162 s. No boot or shutdown speed claim. Ten temporary files removed,
slot verified empty, 276.64 GiB free. Seven checks: no speculative
guards or new dependencies, bank entry reuses INT body, one shared
protected caller macro, explicit selector and FAT chain layout,
timings above and existing matching guest fixture extended. Firmware
+22/-3 lines and tests +126/-41. No driver or disk update.

Close S23 for tested callers. No fresh Setup, independent third-party
caller qualification, exhaustive timing/pixel proof or blanket VBE
certification. Retain S8, S17 and S20-S21 outstanding evidence and XP
burst latency for T25.

### S24 repeated transitions

P1 23007387c, P2 25e4c287a, P3 9837d64c2. RunOS Windows
run-4d58c5e4-8ea1-4cf4-8ea0-cb40921df5ea passed 30 including
21 integrations in 35.835 s. Build 5.834, publish 0.024, tests 20.671.
SHA-256 08b2d4515a47a2af13c2aecd3e385f46c3acc1e4c1050d03d09dd24676693e82.
All 329 hashes and eight trees matched. No production change. One DOS
caller (+49/-6), shared flip helper, bounded status check, no new
layer, duplicate test registration, dependency or persistent fixture.
guest-linear 3.00 s. Text, 12h and text each returned to 4141h.
Rejected unaligned byte start preserved page two. Asynchronous return
to page one reached complete status and origin zero.

Audited prior handoff failure against video.c and vga_mode12_smoke.c.
AC13h=8 during the nine-dot transition is covered. scanout.c defers
transient unsupported capture to the next frame. driver.c reports
persistent failure. No register dump exists for the original generic
SP2 fault. Do not infer its identity. The earlier repeated corner was
a taskbar. Preserve full-image and viewport checks for release. Mode
12h exercises a VGA interface, not full Setup. No new ATI implementation
found. Keep S17 residuals visible for the final decision.

### S25 installed viewport timing

P1 7e36e7c60. Serial installed Overlay, P3 9837d64c2 verified SHA,
96 logical DPI, 1920x1008 physical work area. Both initial outer
rectangles (450,84)-(1470,924) fit. Capture and S5 returned success.
For each action the external observer copied client pixels and tracked
the exact rectangle and count of changed RGB pixels. One sequence per
system. Values below are last change inside the interval (ms), including
unrelated painting. No p95 inference.

| Guest | Drag | Maximize | Restore | Full | Window | Burst |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 103.7 | 145.2 | 139.3 | 146.4 | 80.8 | 984.7 |
| SP2 | 71.7 | 97.0 | 74.2 | 66.5 | 110.9 | 3073.0 |

In order, 800x600, 1280x649, 800x600, 1280x720, 800x600 and
824x616. SP2 redrew 499487 pixels at 78.9 ms then changed 22 pixels
at x783..787 y600..607 at 3073 ms. XP reached client bounds at
31.1 ms but changed 477807 pixels at 922.1 and 494771 at 952.9,
then only 3645 in the taskbar band. Thus the XP tail is real.
Sessions including observation and guest shutdown took 32.201/52.704 s,
CPU 11.078/13.109 s. These are not Start or S5 samples.

Diagnostic only. A private link with display port traces saw request
to board 20.04 ms, IRQ ack 0.47 ms later, first mode reset 836.78 ms
after ack and programmed scanout after 25.68 ms. A read trace then
placed the DPC hint read 0.94 ms after assertion. Mode enumeration
followed 844.20 ms later, set completed another 27.68 ms later.

A temporary kit on XP Overlay measured RunGuest after launching it
from the kit. Six ChangeDisplaySettings calls took 40-71 ms, Explorer
notifications 0-10 ms. Earlier launch, burst at 22.715 s, took 50 ms
in ChangeDisplaySettings and 10 ms in notifications. The delay did
not reproduce on those paths. With installed RunGuest untouched, a
separate observer received registry notices at guest ms 10715 and
13339, display messages at 10755 and 13389. Host requests separated
by 1719.75 ms, registry notifications by 2624 ms. Last taskbar-region
change 1016.82 ms. Inspect queue dispatch and registry publication
before considering a protocol change. No proof that the two 500 ms
Explorer calls caused this. No change to the driver queue priority:
[IoQueueWorkItem](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-ioqueueworkitem)
requires DelayedWorkQueue. Changing priority or polling would violate
the driver or notification contract. No driver install or VHD writes.
An indentation warning blocked a temporary link and the launch failed
with code 2. A kit-generation syntax error blocked another probe.
Excluded both. Removed the diagnostic files after process exit.

Release lifecycle. Same SHA, animation and automatic login, no kit.
Use first painted menu, confirmation to ACPI S5 and total elapsed
including dwell. Nominal dwell after menu close, no subtraction.
External observer checks menu and console. Seconds.

| Guest dwell | Load | Taskbar | Start | Close | Confirm | S5 delta | Exit | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 30 | 18.0% | 6.826 | 6.969 | 7.098 | 38.833 | 4.15606 | 43.035 | 11.438 |
| XP 8 | 18.6% | 6.767 | 6.877 | 6.929 | 16.742 | 3.974 | 20.771 | 9.172 |
| SP2 30 | 19.2% | 9.929 | 10.158 | 10.207 | 41.956 | 10.393 | 52.394 | 12.141 |
| SP2 8 | 15.8% | 10.044 | 10.247 | 10.305 | 20.107 | 20.431 | 40.593 | 11.594 |

XP 30 and 8 Start exceeded 6.453 by 516 and 424 ms. 30 s S5
at threshold within sampling precision, 8 s below 4.156. First XP 8
attempt attached at 330 ms, no observable client within 26.012 s.
Forced cleanup, exit 28.045, CPU 27.250, rc 6, load 32.7%. Other
host tests were active. No causal claim or exclusion of a boot stall.
Retained XP 30. Added console dump at timeout and resumed missing
cells after checking host activity. First SP2 30 attached at 272 ms.
At 26.021 s the 664x521 desktop was visible with welcome panel but
pure gray test missed six D4D0C8 samples on y508. Exit 28.069,
CPU 9.484, rc 6. Restored the known warm Start color for SP2 only.
No change to menu interaction or timeout.

Both SP2 samples meet S8. No matching pre-taskbar hash among
59/57/154/320 eligible shutdown samples respectively. This is
sampled client evidence, not proof of guest memory identity or
absence of an unsampled flash. S5 to exit 46/55/45/54 ms.
No dedicated host or precise guest-service trace. Original XP
timeout and timing misses remain holds. Keep the XP notification
delay open. No waiver, no polling, no guest clock or disk change.
Evidence only, no build or release input or code size change.
Use S24 Windows receipt. Final 17 files removed, private slot
verified empty, five original disks present, 276.56 GiB free.

### S26 release decision

Admission 8bf48e518. HOLD. S24 deployment 9837d64c2 is still the
published 772828-byte binary with SHA-256
08b2d4515a47a2af13c2aecd3e385f46c3acc1e4c1050d03d09dd24676693e82.
Only RunOS history and state documents changed after publication.
Use S24 30/30 Windows results and S25 release observations. No new
qualification run or speedup claim. Checked eight pinned trees and
329 manifest entries. Five media, empty private slot, 276.56 GiB free.
Read-only installed SHA-256 at review:

- SP2 2ebd0ed4f2689ae056f7ce3c9825fbf3b69f0da3e67b5694abf05cd18dc7890b
  matches the integration pin.
- XP 572b793c805c537f02194fa83e367fc98ebb171152ea65fdda762c9a2137fe50
  is a current observation only.

Seven gates for S24-S26. No new production guard or cross-layer
dependency. Reused the VBE caller and flip helper. Bounded probe
loop and named mode table preserve linear flow. Measured work and
runtime in S24 and S25. One matching integration registration, no
duplicate suite. No retired GPU token matches in active RunOS source,
tests, tools and CMake sweep. Since 038513b7e only linear.asm +49/-6
changed executable inputs. Since the parent of e6819475f the tracked
RunOS source directory changed +2386/-358, tests +1179/-193 and
tools +75/-3. Directory deltas include build descriptions and add-ons.

SP2 meets historical Start and S5, including the earlier service
wait. XP Start misses both. XP 8 S5 meets the threshold and XP 30
is within capture uncertainty. The early XP no-window timeout lacks
a fault snapshot. Keep the notification gap between DPC and registry
delivery distinct from the timeout. No evidence warrants discarding
the samples or assigning a cause to the original untraced SP2 error.
Keep the S17 hardware transition regression. Physical DPI transitions,
end-to-end pointer edges, independent Setup and display timing tails
remain unqualified. No extrapolation from one sequence, no waiver
and no successor admission. Any driver notification replacement must
first prove lifetime, Windows 2000 compatibility, Overlay operation
and an authorized installed-kit transition.

## S27 notification delivery

P1 439e676eb, P2 944d74452 and P3 3e6ae3fe0. In an XP Overlay
trace the interrupt acknowledgement, DPC, worker queue, worker entry
and beginning of the registry write followed the last viewport at
0.81, 1.24, 1.33, 1.49 and 1.64 ms. ZwSetValueKey returned at
829.47 ms. Mode set followed at 858.20 ms. This explains the long
notification in that sample, not every possible desktop delay.

No traces shipped. A passive writer sends the packed size through
a system-write local mailslot. Startup and older listeners retain
the registry path. No new polling, guest OS detection or host ABI.
The single worker owns the startup hint. The helper drains pending
sizes and cancels outstanding IO before exit. The in-guest check is
opt-in, reuses the kit and verifies actual bytes and desktop state.

Both guests passed Overlay before owner-authorized direct replacement
without backups, restart and S5. Direct exit codes zero. XP uses
its actual system directory, not an assumed C drive. Fixed temporary
installer staging outside Startup. One diagnostic exceeded the 12 MiB
slot limit at 13.61 MiB and was cleared. Stayed above 275 GiB free.
First cold check mistyped a semicolon instead of a colon. Corrected
Shift and repeated only the cold probe. Both checked the installed
driver and helper byte for byte, retired hint zero and 824 by 616,
capture active, S5 and exit zero. Overlay hashes stable after update:

- SP2 6721b1aea1367ba0ff8be7b2775b5245a6a278f510e3d749c4b9234412aa4b40
- XP 221123a0ef130ca3c80795ea524b7e2c9301be4311e6641c4e990a0435f76898
- SYS c028ca96804b78ea7a3fef957f8670da10d68b7246a1f1acdf3253c69827c437
- EXE helper 8c4d01a8f352d880e274de1de69567fadee246d03a0ecb1ea3323b4c27fe2ab6

Cold probe on the S24 host with the final add-ons. Last large repaint
in ms (>40000 changed pixels, excluding small tray changes), drag,
maximize, restore, fullscreen, window, burst respectively. XP 87.3,
103.6, 83.7, 109.0, 85.6, 336.9. SP2 89.3, 80.2, 72.2, 80.1, 86.0,
84.0. XP burst first large repaint 41.3 vs S25 922.1. Earlier kit
Overlay burst last large change 400 ms and last visible change
460.6 vs 984.7. Variation remains. No tail percentile claim.

Windows run-4264ec86-e2ae-46bf-a7eb-4072ace71cf7 passed all 30 including
21 RunOS integrations, 44.056 s wall, build 12.781, tests 20.118.
Eight trees and 329 entries verified. Published 772828 bytes
5683b43b00126aa663d8f5fe6a94cfb8adaf7cc8e8b34d812e7f85ccd2ac53cb.
Production +101/-24, tests +60/-1, tools +11/-2. No duplicate
desktop policy or redundant validation, direct dependency on NT
facilities, separate bootstrap and transport, bounded per-message
work and matching integration probe. Removed the 19 cold slot files.
S26 performance and reliability holds continue.

## S28 installed release timing

P1 59b0dfb52. Used the published S27 SHA above and both installed
Overlay disks serially. Waited for competing NTVDM tests and sampled
load below 17 percent before launch. Load column covers the whole
session. Same S25 Start and shutdown observer with warm grey SP2
taskbar recognition, console dump and frame capture on timeout.
Start means visible menu after Ctrl+Esc. Wait starts after dismissal.
S5 excludes the specified wait and shutdown navigation. Seconds.

| OS wait | Load | Bar | Start | Closed | Confirm | S5 delay | Exit wall | CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 30 | 13.9% | 6.286 | 6.35096 | 6.414 | 38.168 | 4.05182 | 42.280 | 11.016 |
| XP 8 | 19.9% | 6.352 | 6.45397 | 6.570 | 16.276 | 3.98273 | 20.309 | 8.781 |
| SP2 30 | 13.9% | 9.880 | 10.09257 | 10.142 | 41.895 | 9.95805 | 51.902 | 12.234 |
| SP2 8 | 13.1% | 9.816 | 10.01803 | 10.066 | 19.833 | 20.44301 | 40.322 | 11.094 |

All four exited zero. No timeout, Machine error, menu retry or sampled
full-frame repeat. No changes to boot animation settings. Observer
logo heuristic positive only on XP 30. No exhaustive frame claim.
Both SP2 samples met S8. XP 30 met both, XP 8 Start exceeded 6.453
by 0.97 ms within the 5 ms sampling interval. Keep the actual value.
XP improved over S25 Start in both observations, without attribution
to a specific code change. SP2 early shutdown took 10.485 s longer
than settled. Treat as separate workloads.

S27 suite reused unchanged. Documentation only, no additional code,
test, tool or binary delta. Ten temporary files (1145197 bytes)
removed, slot verified empty, 276.23 GiB free. Close this timing
pass. Keep T25 open for the untraced S26 failures and outstanding
display evidence. A successful cold boot cannot diagnose an earlier
timeout or establish mixed-DPI, pointer-edge or Setup coverage.

## T25 closure

Owner accepted S28 as final technical delivery after 5adc921e8.
This documentation decision supersedes the S8 and S26 holds and
the [original exit conditions](M1-T25-native-proposal.md#s21-performance-and-s8-disposition)
only for T25. No S29, S30 or successor admission. Prior failures and
missing observations stand. [Follow-up triggers](../states/TODO.md#t25-display-follow-up)
replace further release trials.

S1-S7 investigated native adapters. S8-S16 replaced that path with
VGA, VBE, independent RunVid and adaptive display. S17-S24 retired
the old device, exercised firmware callers and repeated handoffs.
S25-S28 measured, traced and corrected notification delivery and
verified both installed kits. Accept tested modes and callers only.
No blanket VBE certification, NT6 or inbox high-color Setup claim.

Reuse [S27](#s27-notification-delivery) Windows 30/30 including all
21 RunOS integrations, 44.056 s. Preview 3e6ae3fe0 unchanged,
SHA-256 5683b43b00126aa663d8f5fe6a94cfb8adaf7cc8e8b34d812e7f85ccd2ac53cb.
No skipped selected cases, controls, rebuild or republication here.
[S28](#s28-installed-release-timing) records four successful cold
sessions. Accept S8 performance with XP early Start 0.97 ms over
reference within sampling resolution. Keep the two dwell times
separate. Accept the sampled shutdown results and existing pointer
checks. The prior SP2 failure and XP timeout remain unexplained.

### Final seven-gate review

Git diff --numstat from e6819475f^ through 5adc921e8 with rename
detection, scoped to RunOS directories including build descriptions.
Source +2463/-358 (net +2105), tests +1238/-193 (+1045), tools
+84/-3 (+81). Includes independent guest code, firmware services,
mode switching and matching coverage. Excludes documentation,
artifacts and unrelated work interleaved on master.

1. Pass. S23 service checks enforce supported modes and address
   bounds. S27 keeps one worker and no periodic defensive polling.
2. Pass. S18 ownership and S23 callers keep scanout on the Board,
   firmware services in the ROM and NT session policy in RunGuest.
3. Pass. S26 retirement sweep removed dedicated adapter logic.
   S27 keeps registry startup and legacy delivery distinct from live IPC.
4. Pass. S24 reuses the mode table and flip helper. S27 separates
   bootstrap from the message drain instead of adding timer states.
5. Pass. S23 service inventory and S27 kit instructions distinguish
   tested behavior, fallbacks and unsupported claims.
6. Accepted with limits. S25-S28 separate notification work, redraw,
   guest service waits and release timing. No percentile inference.
7. Pass. S24 repeated transitions reuse the existing caller. S27
   checks installed bytes separately from the host test suite.
   Retain the failed probe invocation and correction in S27.
