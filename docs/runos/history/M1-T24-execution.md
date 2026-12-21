# M1 T24 WHP I/O and VGA execution

## S1 inventory

P1 fbf8f70bb. The [ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger)
inventory batch moved from pending to observed for both installed guests.
Other batches remain open. Baseline 39f316abe. Same preview as T23 S16,
SHA-256 2111e5be9be6ac448d48d75fb17396818b0d7621fac6bfaf786cd031ffd097b9.
No production or release input changed.

One private diagnostic per installed image, serialized on the Windows
host. Recompile only executor.c with the Release graph's GCC x64 settings
and counters, link ahead of its static library with the other RunOS objects.
Diagnostic SHA-256 b789421d3ba67935f6233d4a31017c55d9097292fc500f11203b300e1cb29327.
Use the shipped ROMs, default Board and Overlay. Start from process creation,
verify graphical boot, open Start by Ctrl+Esc, capture the menu, pause and
quit. Counts include teardown. Both exit 0 with unchanged S16 disk hashes.
SP2 button 13.469 s, menu 16.750 s after retry, exit 16.844 s and 9.938
process CPU seconds. XP button 9.234 s, menu 9.265 s, exit 9.390 s and
8.219 CPU seconds. Timing includes observation. Do not rank releases.

### Native exit census

Count native completions at whp_complete_exit. Bucket whp_transfer
by StringOp, direction and AccessSize. Read QPC immediately around
that function (10 MHz) and count SDK callbacks in whp_port, whp_memory,
whp_get and whp_set. Wall includes instrumentation and preemption,
excludes VP execution, outer Machine scheduling and continuation work.
Do not add callback cost to that inclusive value.

| Exit or action | SP2 | XP |
| --- | ---: | ---: |
| All native exits | 204924 | 312167 |
| Scalar IN byte / word / dword | 42744 / 187 / 34778 | 67859 / 193 / 48604 |
| Scalar OUT byte / word / dword | 75019 / 8975 / 24166 | 134063 / 1558 / 22828 |
| All scalar port exits | 185869 | 275105 |
| Scalar handler wall ms | 212.966 | 281.055 |
| Direct real-mode input string exits | 11313 | 26389 |
| Other string exits | 116 | 39 |
| VGA aperture memory exits | 5360 | 7238 |
| SDK memory callbacks on VGA exits | 90761 | 88643 |
| VGA exit handler wall ms | 72.841 | 68.533 |
| Other memory exits | 2 | 3 |
| Completed / attempted whp_store_next, memory origin | 400297 / 404642 | 146770 / 153560 |
| Completed / attempted whp_store_next, port origin | 217205 / 219497 | 53255 / 54858 |

Each scalar exit had one SDK port callback, zero SDK register get
callbacks and one register set callback. These are API calls, not
counts of distinct registers. Direct string exits bypass SDK callbacks.
Continuation buckets use the triggering store.port flag, not the eventual
operand type. They count attempts after admission, not all eligible
sites or saved exits. The existing protected-mode backoff can skip
127 candidates after a short chain. A high completion fraction does
not measure how often chains can start.

### Cost decisions

- XP PIC 21h/A1h writes 39638/39637. SP2 and XP 1F7h reads
  23951/39434, PM timer 608h reads 22238/37321, CF8h writes
  21856/20238. Port totals include strings. Do not cache reads or
  coalesce effects. Correlate per-site chain breaks and Machine costs
  before revisiting direct scalar dispatch. Removing an SDK register
  fetch cannot help the observed scalar callbacks. T23 S6 reported
  12.875 versus 11.849 s for the earlier rejected combination.
- Compare protected-mode PIC pairs, IDE polling and PCI sequences.
  Preserve the T20 IRQ boundary and T23 bulk input. Instrument
  rejection causes before modifying the budget. Attribute device and
  Machine costs separately from native re-entry and SDK transfers.
- Retain the [T21 art boundary](M1-T21-display.md#actual-vga-painting)
  (313 ms main art, 532 ms from first VGA, 230 ms shutdown background
  to final). No VGA device-only or scheduling improvement inferred.
- Next batches: scalar and continuation attribution first, then
  device work, scheduling and joint review. Keep CPU per operation,
  mapping checks, frame times, tails and real release gains open.

### External reference

[QEMU v10.0.0 WHPX](https://raw.githubusercontent.com/qemu/qemu/v10.0.0/target/i386/whpx/whpx-all.c)
(GPL-2.0-or-later, inspection only, no copying or adaptation) calls
WHvEmulatorTryIoEmulation in whpx_handle_portio. This is a structural
reference only. PATH, checked Program Files and local Programs, and
the PC110-QEMU comparison tree yielded no qemu-system-i386 or
qemu-system-x86_64 executable. A matched Windows reference with
verified WHPX acceleration remains a prerequisite for measured parity.
All QEMU ratios unmeasured. No TCG substitution or parity claim.

RunOS retains compact build/t24s1-2k.log and build/t24s1-xp.log through
joint review. Removed 25 scratch files (9043557 bytes) after both exits.
Five local disks verified. No production, frozen or ABI changes.

## S2 implementation and joint checkpoint

P1 3e53b903f, Shared P2 a5d02888f, NXVM P3 37a731958, runos P4
57dfcbb82. Owner requested code first. Joint scope includes the five
NXVM PCs and RunOS affected by Shared WHP and x86-nxvm. No public ABI,
Soft execution, guest, firmware or frozen tree change.

- Protected scalar continuations route immediate E4..E7 and DX through
  the same bus. Adjacent port hints and blind probes defer independently.
  Re-fetch from guest RAM before execution. Keep real mode restricted.
  The store test covers six successive accesses, including word override,
  AL/AX preservation, dword replacement, unrelated FFFFh DX, order,
  completion and committed RIP. No batching across Machine arbitration.
- WHP Machine defers deadline selection while a continuation is pending.
  On a miss, obtain a current interval before native entry and subtract
  the query from service accounting. Keep polling policy, DMA, interrupt
  checks, per-transfer publication and the executor's explicit budget API.
- Planar reads select chain mode once per operation. Writes rotate once
  per byte in modes 0/3, skip disabled planes and copy mode 1 latches
  directly. The mode 12 fixture checks masked latch copy after mode 3.

RunOS Large run-7b33345a-b1d9-4d70-8650-906803621888 passed,
595 selected results including 21 RunOS integrations, 97 other
integrations excluded. 173.880 s total, 94.215 build and 60.644 tests.
Publication run-1faaf82e-58ac-49e3-b415-457fa1b0a26c delivered 13 PC
artifacts and RunOS, with unaffected products retained. Preview SHA-256
feb0a9bb6ac17d319c5da2a73136739abe919172db5e95f5b6cc8b8bc7cce0a7.
CMD split the P2 message, so handoff rejected it before commit. Reused
the same reviewed tree with the delivery entry receiving one message.
Remote checks passed. Accepted baseline 57dfcbb82. Eight Git trees
match 312e4595. No QEMU executable on PATH.

### S2 installed guests

Serial private Windows desktops, default board, original installed S16
hashes before and after Overlay. Process creation through visible Start
menu after Ctrl+Esc, pause and quit. Positive VGA pixels at 640x480,
800x600 transition and menu captures. VGA detection counts nonblack
samples, not drawing completion. One observation per binary and guest.

| Preview | VGA s | Linear s | Button s | Menu s | CPU to menu s | Exit s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 4.391 | 7.563 | 9.438 | 9.469 | 8.078 | 9.578 |
| SP2 | 4.922 | 7.844 | 12.078 | 12.359 | 8.609 | 12.469 |

XP is between earlier S16 observations of 10.016 and 8.578 s. The last
S16 SP2 menu was deliberately delayed. Do not claim a boot speedup.

Private S1-style counters SHA-256
c2294422b9f23e5b945df2b8aa0dcfce87f81630a5e3eb17b9c0cda861e004fe.
Same preview objects except executor instrumentation. Conditional counts
include shutdown of the test process, not guest power-off.

| Diagnostic | XP | SP2 |
| --- | ---: | ---: |
| Menu s | 8.906 | 12.219 |
| Native exits | 312016 | 193293 |
| Scalar exits | 274694 | 175300 |
| Scalar handler ms | 257.765 | 168.220 |
| VGA exits / callbacks | 7479 / 88884 | 5031 / 90432 |
| VGA handler ms | 66.341 | 70.167 |
| Memory origin completed / attempted | 149786 / 156683 | 368626 / 372413 |
| Port origin completed / attempted | 50334 / 51927 | 227872 / 229976 |

Scalar register gets remain zero and sets one per exit. Compared with
S1, XP scalar exits fell only 411 and VGA exits grew 241. SP2 scalar
exits fell 10569 but S1 included a menu retry. Fewer handler milliseconds
alone cannot prove a product gain. No attribution to one optimization.

Keep S2 and T24 open. Next isolate XP site eligibility, missed probes
and budget savings. Require the remaining [ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger)
evidence including actual IRQ19, shutdown graphics, control tails and
comparable guest benefit before closure. No parity credit. RunOS owns
the 656074 bytes of logs and selected images in build/t24 until evidence
archival. Cleared temporary programs, copied ROMs, scratch configs and
raw frames after exit. No extra guest disk.

### S2 transfer to S3

P5 eb89ce828. The owner approved one combined code-first delivery.
P2 through P4 are functional deliveries. Carry unresolved gain and
coverage into S3 without granting acceptance credit. S2 XP counts:
79137 PIC mask writes, 39430 IDE status reads, 37326 PM reads and
20238 PCI address writes. T23 site logs show zero instruction bytes
in the recorded scalar samples. A missing lookahead cannot establish
that a site is isolated. The 97000 sample already demonstrated that
fewer PIC exits need not improve latency. Do not replay that build.
