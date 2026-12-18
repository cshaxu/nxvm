# M1 T11 Linear display

[Queue](../states/QUEUE.md) and [display gates](M1-T9-execution.md#hardware-and-remaining-bottlenecks).

S1 identify installed driver and source permissions, choose a testable
path or record a precise blocker. No firmware or media changes.
S2 qualify the device and actual driver takeover with VGA fallback.
S3 prove direct page mapping, revoke and reset. S4 compare dirty handoff
against full frames and accept integrated performance. Split on distinct
shared owners. No speed claim before guest and frame verification.

## S1 route selected

Read-only FAT16 inventory of the T8 S19 SP2 OEM x86 disk. BOOT.INI
selects /fastdetect /NOGUIBOOT, no forced /BASEVIDEO. VGA.SYS and
VGA.DLL are present. System32 FRAMEBUF.DLL SHA-256 starts 5da1fe7c3cda,
drivers/VIDEOPRT.SYS e976e26b0c41. Neither file proves a loaded
linear driver. DISPLAY.INF lists other vendors. Do not impersonate them.

Select one optional RunOS x86 video miniport with its own PCI ID,
BAR0 4 MiB prefetchable pixel memory and BAR1 4 KiB MMIO controls.
Preserve firmware VGA. Prove registration, actual mode selection and
System32 framebuf compatibility on a disposable copy before claiming
support. Boot and fallback still require no additions. No external
driver, Microsoft file or media in Git. Reference Microsoft
[VideoPortInitialize](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/video/nf-video-videoportinitialize).
Local MinGW GCC 16.1.0 compile-only probe used ntdef.h, ddk/miniport.h,
ntddvdeo.h and ddk/video.h in order. The initial ntddk header mix failed.
Using the W2K structure size and libvideoprt produced a freestanding native
i386 PE 5.00 importing VideoPortInitialize. Never loaded the probe.
Inventory found the named port entry points. No guest ABI claim yet.

Host candidate uses the Core CPU RAM overlay and existing window frame
storage. Recheck high-GPA direct access independently of provider reads.
A writable mapping does not notify each store. Compare the active image
against the last accepted frame before claiming dirty coverage.

S1 evidence only. Read-only review and governance, no new product inputs.
T10 full RunOS results stand. Reverified preview hash
b32e09591bc0b5a2b108092bc8419efd8442e3a09e499f3df56a155230b12437.

## S2 device admission

Split S2 before guest driver development. P1 admits the Board and
scanout contract. P2 implements the device, tests and receiver. P3
reviews deployment. S3 now owns the guest miniport and actual takeover,
S4 direct mapping proof, S5 dirty frame and acceptance. Keep all original
gates. Preserve routed VGA until an explicit mode request. No new Core
interfaces. The display is a distinct function on bus zero.

### S2 accepted

68b7005b5 after 69a2f3316. Private 5255:0004, class 0380, slot 3.
Initial native timeout revealed SeaBIOS actually chose FE400000 and
FEBFF000 beyond the previous limit. Extended PCI memory to FEBFFFFF
below IOAPIC. Unreal-mode diagnostic stopped with status 3, reason 7.
Use flat protected data for this 32-bit test. CAD did not wake CLI/HLT,
so the test waits for the physical space scancode after the host verifies
three bands, restores mode zero and issues CF9. Kept 30 s timeout.
No claim of unreal-mode support or NT driver takeover. VGA fallback,
first and last pixels, X-byte mask and reset checked. Control dwords at
0 and 4 return 31534F52 and mode. Mode 1 is 800x600 XRGB, stride 3200.
Still routed with full frame publication.

RunOS build run-c56d0d07-1a94-473a-b091-44d303f23d09, publish
run-0fc50ad5-dfe5-4f82-be43-c37cfe897b4e, full test run-bb48e9de-ec73-4c86-8076-54433060445a.
Governance 1/1, units including link checks 4/4, integration 20/20.
Frozen diff empty, reviewed tree and actual remote verified. WHP x64
0.1.0016 SHA-256 cd71e629d5e94afa325a8ec39d2bd5d7e9016893b88648a1a6b986778b1394a3.
Deployed RGB window and CF9 verified, SP2 preparation on Overlay in
44.180 s wall, 39.484 s CPU. Local captures in build/t11s2.

## S3 mapping admission

Advance mapping ahead of miniport installation. S2 exposed a failing
unreal-mode diagnostic on trapped accesses. Isolate native access with
a known 32-bit program first. S4 retains actual driver qualification,
S5 retains dirty handoff and acceptance. P1 admission, P2 overlay and
test proof, P3 receipt. Only pixel RAM is side-effect free. Keep MMIO
controls trapped. Verify ordinary write callback counts by test-only
observation, relocation, decode removal and reset. Compare matched DOS
linear launches, no Windows speed extrapolation.

### S3 P2 Shared revision

Private probe failed at display installation on run-b861f7ff-286f-4ef7-aac9-29bdd1a3072a.
CPU_RAM_OVERLAY sets raw_decode and the shared move operation rejects
all raw providers. No App workaround or hardware-specific API. Under
standing owner approval extend only the notifying range move for page
aligned mutable RAM overlays. Refresh raw priority metadata, old and
new page proofs. Retain reset and generic CPU overlay restrictions.
S3 now includes Shared Core Base implementation, corresponding tests
and manifests, all target receiver commits by owner and RunOS probe.
Windows delivery selects all for mixed changes at d3333cab7 including
MyNES via repository policy, not a claim of direct x86 execution.
Shared frozen pin unchanged. No Linux.

### S3 accepted

Delivery baseline d3333cab7. P3 Shared 3700b77d8, P4 NXVM 9ce99b4d4,
P5 MyNES d6dd347a4, P6 MyRaidenII 26d7f83e6, P7 RunOS 1dd19b1e4.
The common move primitive now supports page-aligned CPU RAM overlays
and removes disabled entries from the raw lookup floor. Public signatures
unchanged. RunOS uses the notifying move only. Raw ROM still fixed.
x86-core-base standalone movement covers the old and new backing and
revocation. WHP runos.bar observed zero pixel exits, at least three
control exits and two 4 MiB unmaps through move and disable.

Initial PGO mismatch run-f22eb878-4717-4062-9018-06450ae525bb.
Re-trained x64 and x86 with train_core_pgo.cmake, restored Release
profile use, retained old directories. Build run-6c95e041-6d0d-46ef-a30e-7ce6622d0f13
succeeded. Run run-2cd75931-8ee9-4e03-bd31-a254c5dc2938 stopped at
component headers because the T10 generated bar_code.h was unknown.
Replaced with tracked declaration and generated data translation unit.
No checker exclusions. Full rerun run-62bec366-d1b7-449c-9daf-d435de229c5e
2686.909 s passed 32 checks, 2514 unit and 186 integration occurrences,
including standalone, both links, all profiles and 20 RunOS integrations.
Verified 19 formal receivers and WHP preview by owner with remote readback.
Frozen diff empty. 0.1.0016 SHA-256
d245f756530ffafc440d448876b3db795e34b45a2805ca8926903a488f9e1f48.
Overlay SP2 preparation 44.312 wall and 39.235 CPU seconds.

Local build/t11s3 compare.cjs and confirm.cjs. Same guest RGB and
CF9 cycle, 60 s process bound, 30 s paint. S2 had a timeout on pair
2A and on confirmation warmup at the DOS prompt snapshot, cause
unproven. S3 passed all eight launches. Confirmation five alternating
measured pairs after attempted warmup, S2 vs S3 wall median [range]
2719 [2594–2875] vs 2703 [2563–2735] ms and process CPU 1203.125
[828.125–1312.5] vs 1171.875 [1109.375–1250] ms. Boot and reset dominate,
incomplete original block precludes a speedup claim. Repeat end-to-end
at T exit with driver and presentation. No Windows takeover yet.

## S4 guest admission

P1 permits an original optional guest-only miniport for the installed
SP2 target with its own INF, cross-compiled using local MinGW headers
and import library. P2 prove load and mode selection on a disposable
private copy. Separate guest packaging, host fixes and acceptance
when needed. Keep default VGA boot, do not install on host. No copying
of Microsoft components to the repository. No machine-local config,
media, credentials or guest state in Git.

### S4 P2 781720be5 and P3 acceptance

Build the optional guest package from a disposable output directory with
`cmake -P <repo>/app-runos/tools/runvid.cmake` using i686-w64-mingw32-gcc
and its DDK headers and videoprt library. Copy both files under runvid
to the guest. Only in a disposable Windows 2000 SP2 x86 guest, direct
Found New Hardware to that directory and review the unsigned driver
warning. No policy changes or host installation. Use Direct on the
copy to persist installation, shut down safely, then boot in Overlay.
The miniport uses the existing FRAMEBUF.DLL. Only 800x600 X8R8G8B8
at 60 Hz is advertised. No accelerated drawing or sleep qualification.

Local build/t11s4 evidence, untracked. S19 clone a reached the wizard
at frame 175. SetupAPI recorded successful PCI VEN_5255 DEV_0004 install.
The file in System32/Drivers matched the supplied image. Safe shutdown
at frame 324. Overlay b displayed GUI startup at 28, login 45, desktop
68, Display Properties 98 (RunOS Linear Display, True Color 32 bit,
800 by 600), Restart 108, VGA boot 120 and linear login 151. The
reproducible package has identical INF and differs from the tested SYS
only at PE timestamp and checksum. No signature or WHQL claim.

Private full run-da65baf3-1ba4-4b57-8999-b149b1504f4e from 6dc353514,
RunOS only. Governance 1, unit and links 5 including package ABI,
integration 20 including DOS, linear, SP2 and lease. Frozen eight
unchanged from a73dfd127. Release fd12ccfa505d6547d408e3a04a21509b8c1d66562866b535d608caeb5f47e6d7
in preview with local Overlay. Final-boot frame 14 matched the 800x600
login outside the input band and was inspected. 25.045 s from first
sample is a functional observation only. S5 retains dirty update and
paired measurements.

## S5 admission

P1 plan, P2 compare private scanout changes and exercise returning to
VGA. Preserve frame ownership, no retained host slot and no bypass of
the Emulator frame exchange. P3 audit and close only after private
delivery, real preview and paired repeatable timing. Distinguish local
copy work from backend exits and whole guest throughput. Retain
unfavorable samples and avoid introducing damage APIs without a consumer.

### S5 P2 c5c948f10, P3 acceptance and seven checks

1. Check only owned boundaries. PCI resources, guest IOCTL buffer sizes,
   control signature and enabled mode determine validity. Compare complete
   RGB values with the actual publication. Ignored X never affects RGB.
2. Session owns aligned memory. Board owns decode. Core owns overlays.
   Guest code calls VideoPort. Machine samples stopped storage, observes
   the protected latest publication and retains no pointer. A changed
   frame is prepared in the writer. Allocation failure leaves the previous
   publication unchanged. No publication or invalidation forces a full copy.
   A producer never edits held slots. VGA return bypasses stale text flags.
3. Reuse the existing Window damage comparison (lib/kvm-window/render.c)
   and dirty rectangle invalidation. No private frame cache, page fault
   hooks or second window. Discarded per-row repair of recycled writers.
   Numstat since 69a2f3316, RunOS src +405/-8 including 53 INF lines,
   Core source +12/-5, excluding manifests. New cost owns a PCI function,
   guest miniport, scanout and overlay movement.
4. Release C decision audit against 69a2f3316, local scores.cjs plus
   manual review. Peak touched production 21 to 21, tests 26 to 33.
   Additions use +. No removed C functions. Direct capture through
   observe and copy adds 14 decisions including the four at capture,
   two at same_row, five at compare_latest and three at runos_scanout.
   Costs cover format, RGB comparison, fallback and ownership. Guest
   dispatch decisions select IOCTL and validate buffer sizes.

| Area | Before/after or additions |
| --- | --- |
| Board | pixels_query +2, pixel_address +1, pixels_read +1, pixels_write +1, control_query +3, control_read +3, control_write +3, install_bar +2, runos_display_install +4, runos_display_active +3 |
| Guest | find_adapter +9, initialize +1, reset +1, map_pixels +4, dispatch +13, start_io +1, power +2, child +1, DriverEntry +1 |
| Machine and product | runos_capture 15/19, reset 3/3, run 14/14, runos_session 12/14, interactive 2/2, start 21/21, same_row +3, compare_latest +6, runos_scanout +4 |
| Core | x86_core_machine_memory_order_devices 9/10, x86_core_memory_map_move 15/19 |
| Tests | check_memory 4/4, runos_check_bar 3/4, graphics_test 15/23, interact 21/25, wmain 19/22, registration_cpu_pages 26/33, capture +3, main +2 |

5. Single stopped comparison, full writer and normal exchange transfer.
   Revoked decoding never publishes mapped content. Tests trace first,
   last and held pixels, invalidation, ignored high byte and full update.
   True color has no palette. Cursor pixels are ordinary data. DMA access
   to the aperture remains disallowed by the RAM-only transfer contract.
6. See measurements below. Accept suppression at idle, no general speed
   claim for animation, user input, shutdown or Windows startup.
7. Matched machine test, guest package check and existing integrations.
   Shared S3 already delivered independently. S5 full from def0b57f3
   run-ece653ce-669c-47c5-91a3-14915c15a2cc selected only RunOS.
   Governance 1, units and links 6, integration 20 all passed, 143.018 s.
   Frozen eight unchanged from a73dfd127. Preview 0.1.0016 SHA-256
   745b7a65b8c325b3fbf42dbb27f23b95a885471f0bef5c3f70ef832b313e6a8b.

### Measurement boundary

Local build/t11s5. Serial same host. bench.c with GCC -O3,
8 initial frames, 200 counted frames per workload, warm pair then
7 alternating pairs. Real exchange, no drawing, identical stores.
Microseconds per frame, median [min, max] from v3.csv.

| Producer work | Old | Candidate |
| --- | --- | --- |
| Static | 84 [75,103] | 103 [95,114] |
| One pixel | 85 [80,100] | 151 [131,162] |
| Whole frame | 168 [143,179] | 157 [141,195] |

Zero static publications vs 200. Changing frames still publish 200.
The discarded row repair raised full cost from 149 to 255 us.
The second variant retained two passes. The accepted static check
holds the exchange during comparison. It increases producer work by
up to 66 us at these medians. Do not extrapolate to other resolutions.

Exploration pair.log and resume.log. Old a1 missed the image deadline
after 61 frames (black upper right at login), a1repeat passed. Keep
the failure separate. Release confirmation predeclared in criteria.txt,
release.cjs and release.log. S4 and S5 uninstrumented binaries,
same local S4 installed disk in Overlay. Login match outside rows
250 to 339, then eight intervals. First number is ms to login from
first capture, then boot CPU ms, idle wall ms and idle CPU ms.

| Pair order | S4 | S5 |
| --- | --- | --- |
| Warm AB | 25091 20407 15498 2952 | 24995 19829 15478 2531 |
| BA | 23143 18672 15559 4219 | 25167 20610 15534 2781 |
| AB | 25132 20110 15505 2578 | 25004 19626 15553 2656 |
| BA | 25038 19641 15536 3750 | 25087 20187 15510 2641 |

All eight matched. Median idle CPU/wall 24.14% [16.63,27.12] to
17.08% [17.03,17.90] of one core. Two wins, one loss. Met 5% useful
reduction and two wins, producer penalty below 150 us, startup median
25038 to 25087 within 5%. Sampling interval about 1.94 s. No boot
speed claim. No change to routing or timings of the original VGA.
