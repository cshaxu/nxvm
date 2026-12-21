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

## S3 bounded continuation and joint delivery

P1 b408dc617. Shared P2 c9e52c227 and P3 f0292c30d. NXVM P4
1aa3c3bcf, MyNES P5 f5a78ad28, MyRaidenII P6 9faa3ed72 and runos P7
020b7bb37 verified on master. Accepted baseline 020b7bb37. S2 and S3 combined the proposed four workstreams.
A WHP-only selection in run-a6d6eae6-c6c4-4a3d-ab97-5b7f3235b89a
removed the sole native RunOS candidate before compilation. Limit
the exclusion to dual products. Checked the native-only candidate
file. This shared build change expanded the required Windows outputs.

- Stage only RIP, accumulator and flags after eligible scalar I/O.
  Merge live state before general execution and commit before hardware
  re-entry or observation. Successful immediate pairs can request a
  short probe using six controls. Site collisions affect probing only.
  Revalidate paging, instruction bytes and register use on every attempt.
  A failed prediction returns control at the uncommitted instruction.
- Existing shared decode, ALU, address, data, control and string paths
  retain their owners. No second CPU, device read cache or guest edits.
  Allow restricted real-mode output continuation with IF clear and
  ordinary RAM reads. Maintain arbitration after each device operand.
- Paired I/O, changing code, polling termination and real OUT covered in
  x86-core-whp.store. Separately ran the rebuilt Windows executor VP
  diagnostic outside the App filter. Exit 0. An IRQ pending after write
  19 saw EBX 7012h before write 20, then returned and completed all 32.
  The WHP contract and RunOS service, PCI, graphics, control, memory,
  native, SP2 and cleanup cases passed. No Soft timing or ABI change.

RunOS Large run-d55e1a04-8a48-4382-a6fb-bf34a28e0a1e passed in 200.950 s,
45.443 build and 139.317 test. Selected 1355 unit, 38 checks and 21
RunOS integration results. Excluded 143 integrations. Publication
run-19378067-d592-4617-8002-e36e70105e57 produced 17 Windows products
and preview b243406e9ab5f29a3c1f2cbd99443a91ccbf652eebb7a8f3c692412fa4a2de97.
Eight frozen Git trees verified against the pin.

### S3 installed guests

Same S2 hash checks, guest settings, animations, menu detection and
serialized Overlay protocol. Release continues to automatic power off.
Diagnostic pauses and quits at menu as in S2. No original disk change.

| Preview | VGA s | Linear s | Button s | Menu s | CPU to menu s | Confirm to power s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 3.860 | 6.906 | 9.031 | 9.078 | 7.796 | 4.703 ACPI S5 |
| SP2 | 4.625 | 7.468 | 11.750 | 12.046 | 8.484 | 20.765 APM |

XP menu improved 391 ms (4.13%) and CPU 282 ms versus S2. SP2 improved
313 ms and 125 ms with its accepted wait. One observation each. XP
remains within historical scatter. No individual change gets wall-time
credit. Three-second early desktop CPU samples at 3.5/12 s after menu
were 15.63/6.27% of a core. These include startup work. No settled idle
claim. Ctrl+Esc to sampled menu took 47/296 ms. XP 640 width returned
at the S5 observation. SP2 powered off without a sampled return to 640.
Neither proves individual paint intervals.

### S3 attribution

Same diagnostic boundary as S2. Instrumented executor only, hash
9e0ae7bca3f72bb049c69c56ed7bcfbf6253b3502680fc404cdd36969f7fc4a0.
Times below are summed handler wall time, excluding later continuation
work. Source counts refer to chains starting at that class of exit.
Mixed chains can change bucket. Do not equate source with device.

| Diagnostic | XP | SP2 |
| --- | ---: | ---: |
| Menu s | 8.672 | 11.907 |
| Native exits | 268180 | 167370 |
| Scalar exits | 231391 | 151598 |
| IN byte / word / dword | 64653 / 191 / 45891 | 36048 / 186 / 32331 |
| OUT byte / word / dword | 100185 / 560 / 19911 | 55324 / 6343 / 21366 |
| Adjacent same site and port IN | 12898 | 12969 |
| String exits including specialized real input | 26428 | 11429 |
| Scalar handler ms | 218.195 | 148.634 |
| VGA exits / callbacks | 6896 / 88301 | 2618 / 88019 |
| VGA handler ms | 67.605 | 38.935 |
| Memory origin completed / attempted | 62007 / 68538 | 181772 / 183768 |
| Port origin completed / attempted | 182097 / 186158 | 497182 / 505241 |
| Staged scalar snapshots | 29660 | 4795 |
| Staged continuations completed / tried | 28990 / 29543 | 4399 / 4785 |
| Short hint completed / tried | 27635 / 27723 | 76 / 129 |
| Real output chain steps completed / tried | 7648 / 9503 | 14129 / 17311 |

XP native exits fell 43836 (14.05%) and scalar exits 43303 (15.76%).
PIC 21h/A1h native writes fell to 53828. IDE 1F7h and PM 608h reads
remain 39292 and 37385. PCI CF8h writes 17343. SP2 native exits fell
25923 (13.41%). No lookahead bytes on staged sites. Scalar callbacks
remain zero gets and one set per exit. A set may now stage registers,
so these counts do not establish physical WHP setter savings. XP VGA
handler total rose 1.264 ms despite fewer exits. Its handler still
includes dispatch, with no VGA code change in S3. No speedup credited
to that submetric.

### S3 review and disposition

The execution work closes on both real menu gains, lower CPU to menu,
fewer crossings and preserved functional gates. Keep one arbiter, live
translations and base CPU operations. The site hint changes work per
attempt without granting access. Tests own synthetic operand sequences,
VP restart and actual guest lifecycle separately. No release changes
outside the approved products. Reviewed layering, duplication, branch
scope, readability, workload and fixture ownership. No additive speed
claim across the S2 deadline, planar and S3 continuation changes.

- Scalar and continuation counts above are direct observations. No
  instruction bytes for an immediate/DX split at exit. No per-op CPU
  attribution from QPC or chain length distribution from totals. WHP
  profiling owns these when a matched operand trace is available.
- VGA and Machine retain S2 checks. T21 painting and T23 S9 input
  window p95 15.528/10.134 ms are historical only. Current samples
  establish boot and menu, with no new painting duration, shutdown
  frame-completion time or independent scheduler CPU delta. Native
  display work owns visible transition timing at its first driver run.
- Paired performance owns settled idle, frame rate, input and pause
  tails, per-transfer CPU, drift, disk, RAM, CPU and resource comparisons
  once matching guest workload windows are available. A single prompt
  response cannot estimate a percentile. XP diagnostics reported DMA
  read 84160512 bytes, write 1986048, zero faults and 7.772/7.773 s
  guest/active time. No disk throughput or long-duration credit.
- XP 7 s, 180000 native and 150000 scalar challenges missed. No
  100 ms paint claim. All ratios for both guests against QEMU remain
  unmeasured under owner deferral. Paired performance requires a
  matched WHPX reference for those ratios. No parity conclusion.

Removed 38 scratch files after process exit. RunOS retains small logs,
receipts and two menu PNGs in build/t24s3 until performance archival.
Five VHDs remain in assets/runos. No copies or guest changes.

## S4 direct scalar ports and Machine overhead

Corrective P1 eca02f388 after d1fca034c. Owner requested the same
functional and performance audit before closure. No successor admitted.

- whp_direct_port checks the hardware exit before any side effect.
  Scalar IN and OUT use the supplied port, accumulator, length and
  width. Keep strings, debug, interrupt shadow, pending delivery,
  long mode and uncertain instruction boundaries on existing paths.
  whp_scalar_port uses Base data extraction, the same scalar register
  writer as continuation, one transfer and the existing staged or
  immediate writeback. Complete an accepted operation once even on a
  writeback error. Never replay an accepted access via the SDK.
- Machine only accounts polling debt on profiles that enable it. At the
  minimum one-microsecond host timer budget a closer deadline cannot
  shorten the rounded timer. Still publish actual elapsed ticks and
  process device deadlines. Index the first parity bank when rebuilding
  mappings. An unmonitored guest no longer walks all regions at each exit.
  Preserve refresh, HOLD, DMA, interrupt, cancellation and reset boundaries.
- Real VP regression alternates immediate and DX ports for byte, word
  and dword reads and writes. Check all six completions and EAX after
  each read. The same fixture covers refusal, failed INS writeback,
  remaps and IRQ after write 19. The rebuilt low-level executor, machine,
  deadline, poll, management and mapping diagnostics all exited 0.
- Initial build run-f24b50b4-2e8e-44da-b375-4b67eea4d547 stopped before
  publication and tests on a private PENDING enum collision. Gave the
  scalar slot its own name. Cached continuation run-ceb0174f-96de-4a6d-af7f-f546d8167ba0
  passed in 51.161 s (build 11.001, tests 28.134). Selected 11 unit,
  one check and all 21 RunOS integrations. Excluded 20 integrations.
  Publication run-1b1b9fce-983b-439d-8f25-0e31bb3f8a06 refreshed only
  NXVM, MyOB300 and MyPC110 WHP plus RunOS. Preview SHA-256
  6974eb37ba97e2e291cb24d025c4e8b40e593f8e2f43fd3488c85bb7353ae076.

### S4 installed guests

Serial private desktop, same installed Overlay sources and S3 menu
protocol. No guest updates. Enabled graphical cold boot. One observation
per guest and binary. Compare existing records only.

| Release | VGA s | Linear s | Button s | Menu s | CPU to menu s | Confirm to power s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 3.906 | 6.625 | 8.218 | 8.359 | 7.234 | 4.156 ACPI S5 |
| SP2 | 4.265 | 7.000 | 11.500 | 11.718 | 7.968 | 20.796 APM |

XP menu and CPU decreased 719 and 562 ms. First sampled VGA was
46 ms later, linear 281 ms earlier. Ctrl+Esc to visible menu took
141 ms versus 47 ms. SP2 menu and CPU decreased 328 and 516 ms,
response took 218 ms versus 296 ms. SP2 welcome window still drawing
at the menu. Shutdown 31 ms longer with the retained early service wait.
Early three-second desktop CPU 14.07% and 9.37% versus 15.63% and
6.27% of one core. SP2 spent 93 ms more CPU in that window, with
startup still active. Do not infer input tails or steady idle. Both
guests remain on the paired performance plan. No universal speed claim.

### S4 exit and cost audit

Instrumented executor da12bdfe027a4073a2a6203c2b2b9adde30b68cd30ff4f3e40ee2d8d824714f9.
Use S3 diagnostic boundaries. Count direct transfers separately, one
port operation each. Timing includes QPC and callback accounting.
Counts include diagnostic pause and quit. No guest shutdown in counts.

| Diagnostic | XP | SP2 |
| --- | ---: | ---: |
| Menu s | 8.531 | 11.906 |
| VP exits | 268218 | 167425 |
| Scalar exits | 231433 | 151946 |
| Direct / SDK scalar exits | 229901 / 1532 | 150819 / 1127 |
| IN byte / word / dword | 64673 / 191 / 46007 | 36079 / 186 / 32797 |
| OUT byte / word / dword | 100099 / 554 / 19909 | 55063 / 6078 / 21743 |
| Scalar handler ms | 146.742 | 97.413 |
| S3 to S4 ns per scalar exit | 943 to 634 | 980 to 641 |
| Staged snapshot / short hint hits | 29608 / 27607 | 5089 / 103 |
| Port origin completed / attempted | 183512 / 187585 | 570008 / 578288 |
| Memory origin completed / attempted | 60437 / 67156 | 175493 / 176970 |
| VGA exits / callbacks | 6897 / 88302 | 2353 / 87754 |
| VGA handler ms | 64.073 | 38.635 |
| Skipped non-parity region checks | 1072050 | 668891 |

Review against the S3 gates. Both real releases reached interactive
menus and automatic power-off. Four original disk digest checks passed.
XP DMA 84144128 bytes read and 1978368 written with no faults. Guest
work matches by checkpoint, not identical dynamic instruction count.
Native exits changed by +38/+55. Scalar totals fell 32.75/34.46%.
Machine savings count skipped inspections, without a separate wall
time credit. Costs exclude scheduling and subsequent continuations.
Do not attribute the entire release delta to the measured handlers.

The direct and SDK paths share transaction and writeback obligations.
One eligibility check, private helpers, no parallel devices, duplicated
decoder, consumer branch, new ABI or Soft change. Regression owned by
the matching executor fixture. Eight pinned trees verified. Preserve
S3 parity and performance limits including missing QEMU measurements,
XP 7 s and exit challenges. No uncontrolled skipping of arbitration.
RunOS removed 38 scratch files after exit and retains the compact S4
logs and two menu images in build/t24s4 until performance archival.

Shared P2 7aecfbab4, NXVM P3 09578b3cc and runos P4 65ebdcb3a verified
on master. Accepted baseline 65ebdcb3a. S4 and T24 closed.

## S5 scalar retirement

Corrective P1 0a34404dc after fb59a2a22. No intervening task. Owner
requests complete VM86 and special-state handling and a fresh audit.
Pre-admission instrumentation of S4 reproduced all 1532 XP and 1127
SP2 SDK scalar cases, each solely VM86, all at C0000h. Only XP added
405 writes to 402h at IOPL 0. No disk or firmware edits.

- A granted scalar exit carries its decoded operand. Keep VM86 and
  special state to one operation, never extending permission to a
  subsequent instruction. Preserve string restart, partial registers,
  rejected transfer and exactly one completion. RF is consumed by
  successful retirement. Clear only the shadow in InterruptState.
- Match enabled DR7 I/O ranges under CR4.DE. Merge matching causes
  with TF single-step status in DR6. Queue vector 1 at the advanced
  RIP before another maskable interrupt. Read pending state on a
  cancellation racing that delivery. Keep SMI and IRQ requests until
  the queued trap has had its turn. Reset clears private delivery state.
- Real VP check_port_events uses guest IRETD, IDT and TSS. At IOPL
  0 and 3 the allowed VM86 IN completes once and faults on the following
  HLT. Denial faults at IN with no device access. RF passes the execution
  breakpoint. Verify TF before IRQ, port breakpoint, combined DR6 bits,
  and STI followed by IN with IRQ before the following instruction.
  Nine cases passed. The S4 width, side effect, restart and IRQ19
  checks remain. No special case in the App or public CPU contract.
- The deadline fixture uses a modeled exit and real WHP register state.
  Initial setup failed before execution. WHP rejected pending external
  IRQ with IF clear or a shadow (C0350015). A register probe checked
  all 16 IF, NMI mask, shadow and IRQ combinations. Split the legal
  cases with IF set. Verify shadow consumption with NMI mask intact,
  then coexisting IRQ and debug event without shadow. Each survives
  cancellation without a second write. The corrected fixture and the
  executor, Machine, poll, management and mapping checks passed.

### S5 initial qualification

RunOS Large run-b59bc66f-558a-46d9-87a3-7f3cd3199967 passed in one
58.150 s run, build 13.784 and tests 29.738. Selected 11 unit, one
check and all 21 RunOS integrations. Other App integrations excluded.
Publication run-945a9aa6-65b5-484c-aaba-8f0a254723c3 updated the three
WHP PC products and preview. Preview SHA-256
ed4db97ae7a3d0781d848e09d8961a752f9d8c861bf14369c7022dae923ecc32.

Serial installed Overlay guests, enabled graphical boot, same S4 menu
and shutdown method. One observation per binary and guest.

| Release | VGA sample s | Linear s | Button s | Menu s | CPU to menu s | Confirm to power s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 6.172 | 6.531 | 8.437 | 8.469 | 7.796 | 4.594 ACPI S5 |
| SP2 | 4.500 | 7.407 | 11.750 | 12.016 | 8.828 | 20.828 APM |

XP and SP2 menus 110 and 298 ms later than S4, CPU +562 and +860 ms.
Power +438 and +32 ms. Menu input 16 and 266 ms. Early CPU windows
9.32% and 9.90% of one core. VGA samples are threshold crossings,
not screen completion. No improvement claimed from single samples.

### S5 review correction

First diagnostic 3b33924b63ea86758d785c7a7ab48a5c19a714dfbb2cb5cd06720db768522293
counted 231717/231717 XP and 152421/152421 SP2 scalar operations direct.
VM86 1532/1127. Scalar handler sums 164.264 and 100.529 ms included
six additional counters inside QPC. Audit of the Release object showed
two REP STOS sequences initializing every slot even without events.
This failed the S4 inactive-cost criterion despite functional success.
Initialize only submitted slots, move diagnostic breakdown outside
the timed operation and replace the candidate. Do not pool samples.

Final affected RunOS Large run-5ace3ac7-a562-45ef-a2e3-6384a4068d08
passed in 53.868 s, build 12.518 and tests 26.622. Same 33 selections.
No historical build, independent warmup or other App integration.
Publication run-80ae5922-ea8c-4bae-8e52-3f6c8b82905c. Final preview
4caf6a4414a3f4634ba358c0f1df04709340d5bbeb0cebb71bcb33aea8e2d826.
Rechecked both affected executor and deadline fixtures. No block
initialization on the ordinary scalar register path in disassembly.
Drop the first XP VGA frame because host pixels contaminated the sample.
Keep final menu captures and no animation timing claim.

### S5 final observations

| Installed release | Linear s | Button s | Menu s | CPU to menu s | Input ms | Confirm to power s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP SP3 | 6.484 | 8.546 | 8.625 | 8.031 | 79 | 4.688 ACPI S5 |
| 2000 SP2 | 7.140 | 11.578 | 11.812 | 8.765 | 266 | 20.766 APM |

From S4, menu +266/+94 ms, CPU +797/+797 ms and power +532/-30 ms.
Early idle CPU 516/3016 and 281/3015 ms. No sustained or tail claims.
Graphical boots and shutdown passed with original disk identities intact.

Diagnostic ecbf5e572212b972b9fb8d9b91aca63b0eb9184600156a71b4b1f410d235bf85
through menu and pause/quit. Checked widths, directions and callbacks.

| Guest | VP exits | Direct / scalar | SDK scalar | VM86 (IOPL 0) | Excluded string | Scalar ms | ns per scalar S4 to S5 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 268805 | 232009 / 232009 | 0 | 1532 (405) | 26428 | 169.959 | 634 to 733 |
| SP2 | 167715 | 151556 / 151556 | 0 | 1127 (0) | 11429 | 105.109 | 641 to 694 |

Both achieve 100% of observed native scalar exits. Neither exercised
TF, RF, DebugActive or shadow in that population. Only the dedicated
fixtures support those claims. Preserve handling for unsupported shapes.
Direct handling still entails a VP exit. No claim of universal coverage.
XP real REP input also rose from 705 to 949 ns and VGA from 9290 to
9812 ns. Single observations cannot assign cause. Carry scalar cost and
S3 limits to paired performance without claiming speedup or QEMU parity.

Design references only, no imported code or assets.
[Microsoft pending events](https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/tlfs/datatypes/hv-x64-pending-event)
and [Intel debug exceptions](https://cdrdv2-public.intel.com/843857/253669-sdm-vol-3b-dec-24.pdf#page=153).

### S5 delivery

Shared P2 f25becc3a, NXVM P3 f2dfa31fe and RunOS P4 e92b6e4ce.
Review run-7e974381-8631-478d-b054-b3276c66207d stopped on the
pending field collision between four rebuilt output paths and an
unpushed commit ID. Preserved receipts. Checked the exact path set
and P1 parent, kept paths separately in memory and called repository
handoff with graph, input, receiver, index, tree, parent and actual
remote checks per owner. No automatic baseline credit claimed.
Shared tool follow-up should separate those fields permanently.

Review retained one direct handler, bounded register updates and
private event ownership. No new Machine API, device path, duplicate
CPU or guest changes. Focused VP fixtures complement product coverage.
Eight frozen trees match. RunOS retains compact counters, owner logs
and menus under build/t24s5f and earlier evidence under build/t24s5
for acceptance review. Removed scratch copies, raw frames and probes
after exit. P5 closes S5 and T24. No successor admitted.

## S6 continuation and memory exits

Corrective P1 fa24b81d9 after 736749db6. Continue WHPX work within
T24. Same S5 historical guests, firmware, board, animation and Overlay.
No other App integrations, separate warmup or historical build.

- Real-mode DX now accepts high-port byte inputs as well as outputs.
  Keep IF clear, conventional segments, checked code, bounded probes,
  one fresh device transaction per grant and the same Machine boundary.
  A changed loop test stops continuation without committing its tail.
- Base decoding through WHP scalar recognizes a single unambiguous MOV
  on an unmapped page with a valid linear address. Retire directly at
  the native GPA. Preserve partial registers and avoid fetching old
  dword data for a full register load. Never fall back after a callback.
  Leave split pages, complex instructions and debug cases to the SDK.
- Forward conventional REP INS and OUTS handle 16 and 32 bit indices,
  bounded counts and byte or word widths. Keep each source read before
  OUT, each accepted IN completion even on failed writeback and upper
  halves on narrow indices. Only the existing proven RAM route batches
  words. Preserve restart fallback outside this range.
- Machine boundary capture can use committed CS, IP and flags while a
  transfer is staged. No HLT, CS change or native entry before flush.
  Preserve scheduler deadlines, interrupt checks, parity, HAL and reset.
  No interface changes outside WHP, no Soft, guest or device changes.

### S6 recovery

First run-fbbb600d-d81f-4205-b752-b82f65637c5f took 69.827 s.
The intended explicit baseline did not reach the entry. The automatic
S4 baseline expanded publication to 18. Dependency DAG caught direct
Base CPU imports in executor.c, including the S4 data header. Kept
the failure, verified every candidate against publication
run-d29aaab5-f342-4755-bb7b-0460cd7cd0a8 and restored the clean
pre-run receivers. Moved both operations into scalar.c. Standalone
DAG required an absolute root. Passed there and reran affected store,
executor and deadline fixtures. No test rule change.

Checked e92b6e4ce against the tested S5 receipt and original four
receiver hashes. Passed that baseline explicitly in the process
environment and checked scope before execution. RunOS Large
run-3d453452-1453-466b-bdf7-e5c27d8ea5b4 took 53.056 s, build
18.229 s. Publication run-4ab818f3-1939-4a19-8973-2edfa2aa6100
selected only the WHP variants of NXVM, MyPC110, MyOB300 and RunOS.
Preview SHA-256 b8d187ff4b9804d77b847fe16235c3e93345e77c4cbbf897633203bb00e09a6d.

runos.rom returned 1 without stdout. The wrapper captured but omitted
stderr. The probe resets, writes a normal RAM marker, halts and repeats.
It has no port or MMIO operation. Failure cause unresolved. No changed
assertion or timeout. Resume run-f67e4d5a-ad77-4509-9455-662ce6244345
rejected an environment mismatch before tests. Under the original
environment run-82cc9d19-1c15-424f-a7f4-8fbcd4a259ab passed in
19.322 s with two integration batches executed and the other results
verified by recovery. 33 covered including all 21 RunOS integrations.
No rebuild or republication on resume.

### S6 self audit

First candidate XP/SP2 menus 9.125/11.875 s and automatic power
4.734/20.797 s. Scalar direct 232023/151491 with zero SDK fallback.
Ordinary MOV fast path had **zero** hits. Do not ship on this result.
A targeted XP exit histogram found GpaUnmapped without GvaValid and
zero instruction length. Two word store sites accounted for about
6000 exits. REP MOVSB accounted for another 512. High port IN at a
real-mode status site reaches a CALL. A dword timer IN reaches MOV ES.
Do not elide calls, descriptor state or device reads.

Reconstructed the operand through shared decoding, then matched the
GPA directly or by WHP translation. Extended flat unpaged REP bytes
and real ES-prefixed OUTS. A real protected copy fixture exposed stale
retirement after switching from staged MOV to specialized VGA. Commit
both through the same snapshot and flush before native reentry. Verified
the changed source, changed code, write 19 IRQ and all 32 writes. XP
now reached 6378 direct MOVs, SP2 2086. Added bounded conventional
real REP MOVSB after the remaining 512 exits. Each byte pair uses the
device path in order. New real VP test checks order and CX, SI, DI.
Store, executor, deadline and dependency graph passed.

### S6 final installed guests

Corrected candidate RunOS Large run-c67010e6-28b9-487c-af8a-796062ca1794
passed all 33 in 66.188 s including 20.662 s build and 28.107 s tests.
Same selection, no other App integrations. The two-reset ROM check
also passed here. Receiver set rechecked against publication
run-020c9467-d9db-429a-a789-1b896dc91c1f and preserved outputs.
Preview ff026d4f33f524b09547d58c01d0496391a5591e303ae28d825caf4298a284d3.
Separate instrumented executor, same installed Overlay images. Timing
from release process creation. Menus triggered with Ctrl+Esc, automatic
power timed from confirmation. No averaging across different binaries.

| Release | Linear s | Button s | Menu s | CPU to menu s | Input ms | Confirm to power s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 6.765 | 8.781 | 8.828 | 8.171 | 47 | 5.625 ACPI S5 |
| SP2 | 7.172 | 11.766 | 12.016 | 8.687 | 234 | 20.843 APM |

Against S5 menus +203/+204 ms and CPU +140/-78 ms. Power +937/+77 ms.
XP shows a larger wall interval after confirmation. No attribution from
single samples, no speedup claim. SP2 native waiting accepted in T23.
The left menu and button were visible but the SP2 upper right capture
included host pixels. Discard that frame. No whole-frame timing claim.

Instrumentation c263d1db4b3bd7a6e01847e4fb38163ee300e16cae0f11e80485f148bfdb3541.
Native exits to menu and pause/quit. Per-class elapsed sums inside the
transfer handler exclude VP transitions and continuation outside it.

| S5 to final S6 | XP | SP2 |
| --- | ---: | ---: |
| Native exits | 268805 to 269486 | 167715 to 167553 |
| Direct scalar / total S6 | 232528 / 232528 | 151711 / 151711 |
| SDK strings / total | 39 to 11 / 26428 | 116 to 90 / 11429 |
| Direct MOV and MOVSB S6 | 6374 and 512 | 2248 and 512 |
| Staged capture hits S6 | 1606 | 1321 |
| VGA exits | 6903 to 6886 | 3118 to 2765 |
| VGA SDK memory callbacks | 88308 to 65536 | 88519 to 69536 |
| VGA handler ms | 67.731 to 54.303 | 48.178 to 38.438 |
| String port ms | 32.392 to 31.304 | 22.642 to 20.899 |
| Scalar port ms | 169.959 to 230.977 | 105.109 to 145.518 |
| All four handler classes ms | 270.148 to 316.632 | 175.979 to 204.885 |

SDK callback counts exclude direct device calls. Early memory moves
still perform every operand. Most remaining XP VGA SDK work is
concentrated in three exits. Keep larger and complex repeated accesses
on the SDK until bounded restart and device ordering are proved.

### S6 disposition

S6 delivered scoped MMIO, port and state work. Total native exits
changed by +681/-162. Scalar service increased across both directions,
outweighing memory savings. The earlier corrected XP sample before
MOVSB had 171.371 ms of scalar work, final 230.977 ms. The new copy
branch is memory-only. No single-cause attribution or overall win.
Retain the gains in device handling and state queries. Paired performance
must isolate scalar transfer versus VP time, PM timer and IDE loops,
large REP fills and shutdown variability. Keep the existing board.
Changing a timer, polling result or guest controller would change
the comparison. No general-purpose control or segment emulation added.
The S3 limits and missing matched QEMU measurements still apply.

Shared P2 4023dd23b, NXVM P3 537421f32, RunOS P4 9369e7392.
Gate review kept decode and data operations under existing WHP owners,
one snapshot across special and ordinary grants, no public ABI extension,
and distinct store and VP tests. Eight frozen trees match. VHD hashes
unchanged. Removed local binaries, raw frames, temporary code, configs
and firmware after exit. RunOS retains small logs, selection evidence
and final XP menu under build/t24s6, t24s6b and t24s6c for the paired
review. P5 closes the corrective work without a parity claim.

## S7 scalar cost and remaining exits

Corrective admission 7ce1e3540 after dc27acf02. No successor. Preserve
the S6 regression. Do not use the guest boot clock as a scalar timer.

### S7 attribution

The S6 candidates had similar scalar counts. The last XP handler sum rose
from 171.371 to 230.977 ms after a memory-only change. Historical totals
cannot identify the exact trigger of the last sample. A segmented probe
on the existing path separated the dispatch and retirement intervals.
These intervals include instrumentation and exclude native VP time.

| Before repair | XP | SP2 |
| --- | ---: | ---: |
| Scalar exits | 231464 | 151111 |
| Bus callback ms | 113.809 | 91.624 |
| Register preparation and submission ms | 39.722 | 31.260 |
| Completion ms | 11.188 | 7.574 |
| Submissions over 5 us | 49 | 38 |

The PCI I/O aperture spans C000h through CFFFh. Registering both
directions puts 32 additional nodes in each of 256 buckets. A primary
lookup behind them repeatedly chased those links. Cache one resolved
primary per direction and bucket, checking the full address. Re-read
the live contributors, lane rules and device on every operation.
Removal and teardown invalidate the slots. Failed installs never prime
them. Exercise conflicting low bytes, hot rebind, wired contributions,
timestamps, word routes, allocation failure and rollback.

### S7 execution

An XP diagnostic reached the next IDE read from the timer routine when
ES already matched. Another caller arrived with ES 2240h instead of
DF80h and stopped at MOV ES. A single failed probe used to suppress
127 later probes at that site. Conventional real DX now supports dword
access, near calls across two pages, a 16-bit stack with 32-bit operands,
ordinary ES reload and CS data reads. Use shared decode, ALU and control
semantics. Publish staged changes only at the device boundary. Keep
one operand per continuation and let Machine arbitrate before the next.
Keep debug, pending interrupt, alias, wrapping and unsupported cases
on their existing hardware or SDK paths. A missed initial DX probe
after valid state now defers three probes. State admission failure
retains the long backoff.

Each direct real REP STOSW chunk ends at the page boundary, submits
every word, and leaves IP at REP until CX is empty. Test a crossing
from trapped to direct memory. Reuse a retired scalar exit for the
budget snapshot until reset or next dispatch. Live event processing,
clock publication and deadline rules remain unchanged.

### S7 qualification

First Windows Large run-d9bea318-15c9-447c-80a0-8e6c0385a7b9, 342.629 s, 1045 selected.
XP menu 8.438 s, S5 power 4.766 s. SP2 menu 11.859 s, APM 20.735 s.
Both retained 32768 common SDK writes. A focused XP trace identified
one VM86 A0000h clear with flags 23046h, ES F3h and CX 8000h. Permit
only that instruction class with a verified writable user translation
matching the exit GPA. Re-enter natively on each new page. Check VM86
cross-page restart and the following HLT fault through the guest IDT.

The first review run-1082979d-83a0-41df-b1a9-684126606067 stopped on
changed HEAD. Reviewed the three NXVM planning files at 7052f41d6
including [hardware dependency isolation](../../nxvm/proposals/m5-hardware-dependency-isolation.md).
Keep that work ahead of App budgets and x87 in NXVM. No implementation
or change to RunOS integration scope. Verified 16 old receiver hashes
against retained build candidates before withdrawing those outputs.
Requalified the revised VM86 code on the new parent.

Final Windows Large run-8e7e3c10-429f-4b5a-a1cf-ac9197a52871, publication
run-5398f1c3-136b-47a1-b700-df7b2eb14069. 95.863 s including
17.490 s build and 62.221 s tests. Same 1045 selected, 16 affected
outputs. Integration restricted to RunOS. Focused port map, store,
real executor and deadline passed. Keep original frozen trees.
Release 9d1e5a288ad404906e1eb115129b1ad6d95e2f376cba4cd21f74577ec2672494.
Diagnostic 045897320de216d2737e3afcbef055af18c11f41013a3de5cb0075e046c8984a.

### S7 installed guests

Serial installed Overlays, original hashes identical before and after.
Release wall from process creation to interactive Start, power from
confirmation. Diagnostic sums inside the native exit handler as in S6,
excluding continuation time, native VP execution and later flushes.

| S6 to final S7 | XP | SP2 |
| --- | ---: | ---: |
| Menu s | 8.828 to 8.281 | 12.016 to 12.078 |
| CPU to menu s | 8.171 to 7.703 | 8.687 to 8.953 |
| Linear s | 6.765 to 6.343 | 7.172 to 7.359 |
| Input ms | 47 to 31 | 234 to 234 |
| Power s | 5.625 to 4.797 S5 | 20.843 to 20.782 APM |
| Native exits | 269486 to 235396 | 167553 to 141029 |
| IDE status read exits | 39314 to 10169 | 23095 to 6493 |
| PM timer exits | 37685 to 34684 | 22231 to 16860 |
| Direct scalar / total S7 | 198535 / 198535 | 125267 / 125267 |
| Scalar ms | 230.977 to 71.230 | 145.518 to 51.821 |
| ns per scalar | 993 to 359 | 959 to 414 |
| String ms | 31.304 to 15.048 | 20.899 to 13.334 |
| VGA ms | 54.303 to 43.909 | 38.438 to 25.322 |
| VGA SDK callbacks | 65536 to 0 | 69536 to 4000 |
| All handler ms | 316.632 to 130.224 | 204.885 to 90.502 |
| Direct fill pages | 32 | 32 |
| Port continuation hits / attempts | 215421 / 249793 | 592350 / 619652 |
| Staged snapshot hits | 1780 | 1370 |
| Extra budget cursor hits | 3557 | 2934 |

### S7 disposition

S7 closes the scalar regression against both S5 and S6. Both guests
retained 100% observed scalar coverage. Fewer native transitions and
lower cost per native scalar both contributed. Deferred work is not
free. SP2 used 266 ms more CPU and reached the menu 62 ms later than
S6. The linear checkpoint was 187 ms later and the following interval
125 ms shorter. The earlier candidate used 8.718 CPU seconds to menu.
Keep the accepted native wait. No SP2 end-to-end win or single-cause
claim about host variations. XP reached the menu 547 ms earlier.
Treat these as single observations.

The original three common fills now need 32 native page grants in total.
That buys page restart and removes 65536 SDK callbacks while retaining
every device write. VGA native exits 6886 to 6931 on XP and 2765 to
2644 on SP2. Remaining SP2 SDK memory callbacks and 11/90 SDK string
exits stay separately counted. No blanket bypass of segmentation,
permissions or debug checks. No clock changes or dropped IRQ polls.
The paired study still needs matched QEMU, cost of failed probes,
remaining PM exits and host control tails. No universal parity claim.

Cumulative review through S7 retains S3 to S6 ownership, coverage
and prior failures. Route selection remains with Base and the bounded
decoder with WHP. No new public API, duplicate ALU, App-specific Core
branch or fallback CPU. No Soft model changes. Test additions exercise
distinct map and hardware contracts. Frozen eight unchanged. Removed
all private binaries, firmware copies and raw frames after exit using
reviewed paths. Retain compact logs and two menu captures under
build/t24s7* for RunOS evidence review, plus normal receipts and caches.

Shared P2 8b8cfb053, NXVM P3 e7e8c01c6, MyRaidenII P4 50319794a,
RunOS P5 7d7f07722. All four pushes verified. P6 closes T24.

## S8 symmetric strings and dispatch

Corrective after 8c0674c20. P1 8f5eaa7ce, Shared P2 1fc77b19f, NXVM P3
511948e64, runos P4 d0d1e85a2 and this P5. One joint Windows scope for all
three workstreams. No new App integration, guest settings, media, public
API, Soft changes or frozen edits.

S7 SP2 diagnostic at 00312F24 identified four F3 AB exits, not four
thousand exits. Each clears an 80 by 25 text screen at B8000 through
B8F9F with 1000 doublewords. The SDK called the device for each word
pair. The earlier direct fill recognized only a 16-bit shape.

One shared decode and page plan now handles MOVS, STOS, INS and OUTS.
Use Base prefix semantics, 1/2/4-byte elements, 16/32-bit addresses,
DF, low-half updates and the actual decoded length. Validate the first
physical address and permissions before dispatch. Keep restart IP on
a partial transfer. Limit a protected MOVS from MMIO to one element
when destination writes could affect translation. Preserve ordered
effects and existing input-word batching. Never retry a partially
executed device access through the SDK. Unsupported segments, special
state and split elements still require architectural emulation.
Use the same flat data descriptor rule as ordinary accesses. The
intermediate trace found eight OUTSB to PIC ports 20/21 on each OS
and 2 XP / 81 SP2 REP INSW at 1F0 with C0F3 data descriptors. Keeping
the narrower check would have missed those valid kernel operations.

DX continuation admits word operands. A failed successor shortens later
speculation at that site without skipping any I/O or caching reads.
Reuse known retired register state for budget capture and an armed
interrupt window with IF clear. Keep NMI, side effects, map and device
arbitration live. Machine policy and guest time remain unchanged.

### S8 acceptance

192 string matrix cases include real, VM86 and two protected data
descriptors. A real WHP protected-mode REP STOSD test checks every
address and both character/attribute pairs for all 1000 writes in
one transfer followed by HLT. Store, executor and deadline probes,
dependency DAG and component manifests checked.

Preserved failures. 8b5b9e97 and 074523a2 exposed a race in the ATA
test. IDENTIFY leaves a pending final sector. A command while BSY is
ignored. A failure-only trace saw 80 then 50 after NOP instead of 41
and error 04. Wait for ready using the existing bounded status loop,
assert BSY/DRQ/ERR clear before NOP and retain all geometry, error,
IRQ, reset and persistence checks. No controller timing change.
73846c32 refused reuse after the assembly changed. 8b5b9e97 graphics
and 10b91ab9 linear also reported VP status 5 reason 7 before display.
Isolated traces passed. 7bf32adb resumed linear successfully. The
signature previously occurred in T22 and T23. Its intermittent cause
is unconfirmed. Keep this distinct from the proven ATA race.

Final receipt run-e9c53e10-0ee4-41a8-8768-515805e9ab8a, publication
run-585de30c-c999-4af6-97fc-abc7702f3a05 from scope 7d7f07722.
All 33 passed together including all 21 RunOS integrations, other
App integrations excluded. 49.788 s including build phase 8.861 s
and tests 26.418 s. Three NXVM WHP products and RunOS published.
RunOS SHA-256 de6718de8f407337a83c4fdfb5ff05d2d4622c1dc851b57d4223f31f25276473.

### S8 installed guests

Serial Overlay on installed XP SP3 and Windows 2000 SP2, normal graphics,
unchanged SHA-256 before/after. Release process creation through verified
Ctrl+Esc menu, then normal power off from confirmation. Separate diagnostic
build through menu as in S7. Handler QPC excludes continuation, later flush
and VP time. Counts are exits or callbacks as labeled, not instructions.

| S7 to S8 | XP | SP2 |
| --- | ---: | ---: |
| Linear s | 6.343 to 5.984 | 7.359 to 6.516 |
| Menu s | 8.281 to 7.812 | 12.078 to 11.094 |
| CPU to menu s | 7.703 to 7.390 | 8.953 to 7.671 |
| Input ms | 31 to 46 | 234 to 203 |
| Power s | 4.797 to 4.766 S5 | 20.782 to 20.859 APM |
| Native exits | 235396 to 234246 | 141029 to 142131 |
| Direct scalar / total S8 | 197595 / 197595 | 126726 / 126726 |
| Direct string port / total S8 | 26441 / 26441 | 11445 / 11445 |
| Scalar ms | 71.230 to 53.309 | 51.821 to 38.373 |
| ns per scalar | 359 to 270 | 414 to 303 |
| String port ms | 15.048 to 17.544 | 13.334 to 9.946 |
| VGA exits | 6931 to 6865 | 2644 to 2475 |
| VGA ms | 43.909 to 43.470 | 25.322 to 23.642 |
| VGA SDK callbacks | 0 to 0 | 4000 to 0 |
| String port SDK exits | 11 to 0 | 90 to 0 |
| All handler ms | 130.224 to 114.357 | 90.502 to 71.982 |
| Port continuation hits / attempts S8 | 235479 / 242786 | 622220 / 631941 |
| MMIO hits / attempts S8 | 42077 / 48746 | 177775 / 179603 |
| Budget cursor hits S8 | 3497 | 2903 |

### S8 disposition

The four SP2 text fills went through the common doubleword path.
Both traces recorded zero VGA SDK callbacks and zero string port
SDK exits. This is coverage of the observed guests, not all x86
instructions. Native exits and device callbacks remain necessary.
Do not equate this with matched QEMU performance.

One observation per final guest. Handler totals fell 12.2% and 20.5%.
XP string time increased 2.496 ms, with word inputs dominant (15.433 ms
in S8). The diagnostic includes device service. It cannot attribute
the difference to one cause. XP input was 15 ms later. SP2 native
exits rose 1102 despite fewer VGA exits, with 1459 more scalar exits.
SP2 power was 77 ms later. Both menus and CPU times improved. Keep the
native SP2 wait and retain the actual measurements for paired work.

Review c53a9c39 met the S5 pending field collision again. Verified the
exact four output paths and pushed P1, separated them in memory from
pending Git parent and used repository handoff with graph, input,
publication, staged tree, parent and actual remote checks. No edited
receipt or automatic baseline credit. Eight frozen trees unchanged.
RunOS retains compact receipts, failure logs, counters and two menu
PNGs under build/t24s8, t24s8f and t24s8z for audit until evidence
rotation. Temporary binaries, guest directories and raw frames removed.

## S9 and S10 joint acceptance

Corrective S9 P1 6a82889a8 and S10 P1 48998394f. Owner requested
one joint qualification after implementation, no control runs. S9
delivers with S10. No public ABI, firmware, driver, disk, Soft,
historical timing or frozen changes.

### PCI and MMIO attribution

Compared existing site traces to the corrective probe before the final
DS restore extension. Counts include both native and continued accesses
to CF8 through CFF. A native exit is a return from WHP, not a new
logical device operation. A speculative tail that fails after a useful
pair no longer penalizes the next 127 probes of its opening port.

| Access | XP | SP2 |
| --- | ---: | ---: |
| Total before and after | 31962 | 34854 |
| Native | 26529 to 9743 | 29606 to 13098 |
| Software | 5433 to 22219 | 5248 to 21756 |
| First site | 806D66D0, 17189 to 8744 | 8006950C, 18856 to 9122 |
| Second site | 806D6660, 8531 to 202 | 8006949C, 9908 to 3174 |

The preceding traces also recorded 457 and 98 stops on the SP2
indirect dispatch jump at 800675E2 from the two sites. The new
near JMP consumes register or proven ordinary memory. No speculative
device read. This explains a coverage loss on the observed workload.
It does not reconstruct unrecorded addresses in earlier releases.

XP traced misses fell from 6547 to 601. The 3996 and 79 stops at
411442 and 41139E were MOVZX CX from memory. Another 1999 at 22C20
were real MOV ES from SS:[BP-8]. All three stops disappeared.
The remaining 512 at C0888 followed VGA BIOS REP MOVSB. Added
conventional DS restore and selector reads alongside ES for the
final candidate. Do not assume every tail reaches another access.
Protected segment loads, SS interrupt inhibition, invalid walks and
unproved operations remain VP boundaries. Register and RAM extensions
share sign and width handling. The first DS test exposed a fixture
leak into the next flat-mode test. Set its DS base explicitly, then
the original assertions passed.

### Machine service

Keep every IRQ poll and publication. A dirty continuation starts
without shadow or pending injection. While IF remains clear, arm the
same notification once without flushing and reading the VP merely to
discover that delivery is masked. NMI and management input still take
the live path. At 10 MHz one counter tick is one timer unit. Other
frequencies retain ceiling conversion.

Instrumented service slice less scheduled execution (including time
publication, device work and measurement) was 402.52 to 404.66 ms
for XP and 518.60 to 529.15 ms for SP2. Per turn that is about 785
to 786 ns and 550 to 530 ns respectively. This does not establish
a general Machine speedup. Do not cache a deadline over a device
mutation or defer interrupts across transfers.

### Qualification and correction

Windows RunOS Large run-a2dd31d1-a9e2-43a1-a744-cb6d851d9fbf took
72.796 s and passed all 33 cases. Its four candidates are superseded.
XP and SP2 menu times were 9.313 and 13.281 s. Power-off took 4.656
and 20.797 s. Diagnostic native exits fell to 175289 and 117900.
MMIO reached 48795/49155 and 157883/158955. But port misses grew
from 7307 and 9721 to 25775 and 24467. Handler totals were 87.175
and 79.205 ms. SP2 regressed by 7.223 ms. A successful prefix
could repeatedly decode the same terminal instruction.

Shared the bounded tail history between real DX and protected scalar
traffic. Check the committed successor address before suppressing
lookahead. Probe again after seven matching tails. Never reuse an
operand, mapping or device value. First misses retain their original
probe intervals. A repeated six-transfer test checks every value and
completion before the second HLT probe is avoided. Requalify changed
WHP objects and dependents only. No control or warm-up runs.

### S10 installed guests

Final Windows RunOS Large run-b58f3716-4a21-4771-a757-00a092317765
against d0d1e85a2, publication run-9172737e-7f00-456a-ba3a-d40bba14750c.
54.287 s including 9.071 s build and 29.792 s tests. All 33 passed
(4 WHP, 1 Soft, 6 RunOS units, 1 check, 21 RunOS integrations).
No other App integration. Preview SHA-256
127880b2a18833cdddc9d947150dda5e316f1f5599a25eeace56f39524243c49.
Serial Overlay, graphical process start through Ctrl-Esc menu,
confirmation through power-off. Both installed disk hashes unchanged
within every run. XP input b504bce0 differs from S8. No VHD copies.

| S8 to final | XP | SP2 |
| --- | ---: | ---: |
| Linear s | 5.984 to 7.078 | 6.516 to 7.500 |
| Menu s | 7.812 to 9.110 | 11.094 to 12.390 |
| CPU to menu s | 7.390 to 8.328 | 7.671 to 9.218 |
| Input ms | 46 to 32 | 203 to 203 |
| Power s | 4.766 to 4.766 S5 | 20.859 to 23.140 APM |
| Diagnostic native exits | 234246 to 189662 | 142131 to 121167 |
| Native PCI CF8-CFF | 26529 to 11232 | 29839 to 13836 |
| Direct scalar / total | 158067 / 158067 | 105790 / 105790 |
| Direct string / total | 26441 / 26441 | 11445 / 11445 |
| VGA exits | 6865 to 1282 | 2475 to 2172 |
| VGA SDK callbacks and string SDK exits | 0 and 0 | 0 and 0 |
| MMIO continued / attempted | 121511 / 122153 | 159005 / 160537 |
| Ports continued / attempted | 204300 / 213435 | 634176 / 642283 |
| Scalar ms | 53.309 to 73.076 | 38.373 to 42.909 |
| String ms | 17.544 to 22.268 | 9.946 to 11.169 |
| VGA ms | 43.470 to 17.959 | 23.642 to 24.132 |
| Total native handlers ms | 114.357 to 113.342 | 71.982 to 78.230 |

### S10 disposition

S9 and S10 close for site attribution, bounded execution and service
accounting. Tail misses fell from 25775 to 9135 and 24467 to 8107.
XP MMIO rose from 86.32% to 99.47%, SP2 from 98.98% to 99.05%.
The smaller miss count does not guarantee fewer native exits on every
workload. The final XP probe had 14373 more exits than the superseded
candidate, still 44584 below S8. No claim of universal coverage.

One preview observation per final system. Both menu times were about
1.30 s above S8. About 1.09 and 0.98 s accumulated before the linear
mode transition. SP2 power took 2.281 s longer. Even unchanged word
INS counts cost more. The handler differences alone cannot explain
the wall differences. Workload mix, VP execution and host costs remain
unseparated. Retain this limitation for paired performance work.
No demonstrated boot speedup, no QEMU parity claim.

Shared P2 5d2beefc0, NXVM P3 00a4fec74, RunOS P4 69410def5.
Review 3e8f9e0c encountered the S8 pending field collision. Verified
the remote P1 and exact rebuilt paths, separated pending outputs in
memory, verified inputs and graph hashes and used repository handoff
review and commit-push for each owner. Original receipts unchanged.
All eight frozen trees match 312e4595. Five disks only. Removed raw
frames, temporary tools, objects and staged binaries. RunOS retains
compact logs and final menu captures under build/t24s10r until
evidence rotation. No successor admitted.

## S11 continuation stops

Owner reopened T24 at 062a8be28. Corrective P1 fbdaef242. No successor,
control runs, new firmware, guest changes, Soft changes or public ABI.
The S10 aggregates do not identify individual historical failures.
The following attribution applies to new S11 traces only.

### Development findings

Instrumented the existing bounded store call, never the guest.
A miss is one attempted continuation that completed no transfer.
An ineligible exit, suppressed lookahead or exhausted grant before
the call is not a miss. Count the original grant type even on mixed
chains. Classify by the terminal branch and its failing subcondition,
not every instruction encountered. Keep site, successor, bytes, depth,
remaining grant, path and mode. Trace I/O is excluded from preview
timings. Two temporary generator errors (substitution and newline
escaping) occurred before guest execution and were corrected.

- The first site diagnostic observed 896 XP and 1566 SP2 MMIO stops.
  Each had 254 staged-write string boundaries at C0886. Forward the
  pending RAM bytes just like ordinary scalar loads. Validate the
  source walk against staged writes. Retain the destination and
  code alias checks. Use the same bounded instruction page set in
  both modes and allow a split real-mode instruction below 1 MiB.
- A follow-up located real data segment loads at C0888 and C1E0A
  (256 and 40 on each disk). A diskless native WHP probe executing
  MOV DS,DX and MOV ES,DX with DX=234h reached HLT at offset 5.
  Both returned selector 234h, base 2340h, limit FFFFFFFFh and
  attributes 8093h. Preserve those hidden fields, check overflow and
  keep the original physical bound. No arbitrary segment admission.
- Use Base AND, multiply, divide and decode for RAM operands. Preserve
  the native divide exception on failure. Add 16-bit stack operations,
  PUSHF and supervisor CLI. Leave STI shadow and interrupt restoration
  to the VP. Keep speculative changes private until retirement.
- The firmware reached address-size REP INSW at FB1DC. Use the same
  all-or-nothing bus as native input for forward real-mode words fitting
  the destination segment and one RAM page. A decline retires only the
  preceding validated prefix. Restart on REP with ECX and EDI intact.
  Tests cover this boundary, successful completion, split instruction
  fetch, staged reads, saved FLAGS, stack widths and divide restart.


### S11 correction

Windows run-8002d477-7e0f-44d3-8477-d64cec3c50bb passed 33 cases
in 63.960 s. Installed XP and SP2 reached menu in 10.656 and 12.578 s,
power-off in 5.718 and 20.860 s. Diagnostics completed 24973 and
8599 word batches and observed 91745 and 65823 native exits.
Every miss reconciled (388 and 1047 MMIO, 8370 and 4698 port).
But 4472 XP port misses exhausted six additional code page proofs.
2316 at 806D66B4 leading to 806D1070 and 2156 at 806D664A leading
to 806D1000. The hot paths needed a seventh page. Increased bounded
per-VP proof storage to eight instruction pages and sixteen operand
pages. Never evict a proof during speculative writes. Added real
16-bit near CALL through Base relative control and checked return
through the staged stack slot. This invalidated the four WHP binaries
and required corrective qualification. No historical binary reruns.

### S11 page and stack correction

Windows RunOS Large run-338322b3-f393-4f78-b7ce-2013e12b9ad0
against 69410def5. Publication run-dada8a3d-1801-43f9-ad83-7c9366841c74.
56.159 s (9.140 build, 0.221 discovery, 0.098 publication, 30.722
test wall). Four WHP products rebuilt. All 33 cases passed, including
21 RunOS integrations, 6 RunOS units, 4 WHP units, 1 Soft check and
1 RunOS check. The 20 unrelated integrations were excluded. No Linux.
The first acceptance plus correction used 120.119 s in total.
Preview SHA-256 f9252aaf145cdf4eada3070cf04bc03e74facf7039a8eb170c3830b7e2286077.
RunOS production unchanged at 3542 lines, tests unchanged at 4060.
Intermediate WHP source +137/-80 and tests +86.

Both guests used unmodified installed disk inputs on Overlay, serial
graphical launch through interactive menu and normal shutdown. Separate
diagnostics count through menu including the cost of trace collection.

| Preview S10 to S11 | XP | SP2 |
| --- | ---: | ---: |
| Disk s | 0.828 to 1.172 | 0.828 to 1.171 |
| Linear s | 7.078 to 8.000 | 7.500 to 8.625 |
| Menu s | 9.110 to 10.281 | 12.390 to 13.578 |
| CPU to menu s | 8.328 to 9.234 | 9.218 to 10.015 |
| Input ms | 32 to 62 | 203 to 235 |
| Power s | 4.766 to 5.750 S5 | 23.140 to 20.812 APM |

The XP PCI proof misses disappeared. Diagnostic MMIO misses were
391/1058 and port misses 4480/4652. Native exits 78318/66449.
The next boundary was overlapping staged writes, including 65 stops
per guest at the same firmware byte store. Reused staged reads to
forward updates in program order. Keep the first locked operand intact
and compare-exchange before any later write. Retain the 24-write cap.
The old stop-only overlap test failed when the operation succeeded.
Retained rollback by ending the chain at HLT, also verified successful
byte layout, and reset IP explicitly for the following split-page test
after it failed due to the now successful transfer. Added a protected
mode carry and partial forwarding check. This correction supersedes
the previous preview. No historical baseline execution.


### S11 overlapping write correction

Run run-5f73f702-086c-47f0-8244-a623a20a5b0e and publication
run-eb3a1b71-3401-4b3d-b2ad-9446959aba75, baseline 69410def5.
Intermediate preview SHA-256
913ce757c169a4828db782b3eb1fc9bbc5002feb4a4a848989b28255f82ced47.
All 33 cases passed on the same RunOS integration scope. Final wall
56.492 s including 7.082 prepare, 7.823 build, 0.229 discovery,
0.099 publication, 30.960 tests and 5.232 finish. The two corrections
exceeded the requested single acceptance. All three consumed 176.611 s.
Both corrections followed observed gaps on different technical inputs,
not control runs. No separate archival rerun.


This version completed both guests but used one slot per write.
Preview menus 12.594 and 14.203 s, power-off 5.750 and 20.844 s.
Diagnostic exits 90699 and 66704. MMIO misses 981/1038, port
misses 5620/4643. In XP the 24-update limit alone caused 898 MMIO
and 1847 port stops. Rejected for performance. Coalesce into the
newest overlapping write only when it covers the entire operand.
Retain write order otherwise. Keep the original atomic comparison.
Verified thirty INC operations on the same byte before a transfer,
without increasing the write limit. This invalidated the prior binaries.

### S11 performance correction

Run run-20894a49-abca-43c8-ad98-c2cb15294979, publication
run-f8cb1974-c916-4ba2-be3c-034fa3c1ff7a. All 33 passed in
68.924 s (build 11.337, discovery 0.323, tests 34.925, publication
0.123). Superseded preview SHA-256
e605738dbb37fda2e353cca10dfe798c76ad1bd17116ed8457d1a5ded950ded5.
XP and SP2 reached the menu at 12.297 and 14.500 s. S5 and APM
completed in 6.000 and 20.797 s. Both disks unchanged. Startup
regressed relative to S10. Four qualified inputs so far took 245.535 s.

Instrumented elapsed intervals from first service. At 9.274 s in XP,
3.848 s were inside WHvRunVirtualProcessor, 3.353 s in port-origin
continuations, 0.192 s in memory-origin continuations and 0.042 s
in native transfer handling. At 12.076 s in SP2 the corresponding
times were 7.907, 2.232, 0.216 and 0.054 s. The balance includes idle
and other host work. Time spent waiting before first service and
trace overhead preclude projecting this onto preview times.

An instruction-site trace attributed 3.196 s and 282618 translation
requests to XP 806D66B4, 806D664A and 806D66D0. The total across
continuations was 314917 requests and 4.043 s on XP, 212236 and
3.316 s on SP2. Removing multi-page tail backoff left 316879
requests in XP and repeated unsuccessful POPFD attempts. Rejected.
No guest or host power settings changed.


### S11 admission by cost

Within a single grant ask WHP for both permissions on already
dirty writable data pages. If the combined request fails, require
fresh proof for the individual access. No speculative A/D mutation or
proof across VP runs. Reuse only verified rights. The targeted store
test covers refused write after read, a single walk for the stack page
and a collision between ports 21h and A1h. Both targeted builds passed.

Preserve the original tail hint. Back off the origin of short failed
multi-page scalar chains if they required more page proofs than
completed transfers. Revisit after 15 matching observations. Separate
origin hints by instruction address and port. The original untagged
cost candidate took 2.209 and 1.584 s inside continuations, but
caused 121754 and 86215 native exits. Tagging reduced those to 98345
and 76552. A separate restricted POPFD probe (arithmetic-only changes,
shorter backoff eligibility) still encountered 2101 non-arithmetic
restores at XP 806D10A7 and 806D102D alone. XP continued work rose to
3.440 s. Did not ship the probe. Do not attribute the difference
to a single mechanism.

Windows run-5c51c047-a42c-4611-beb1-bd8beda80877 passed all 33 checks.
Publication run-90b2de44-e51b-4f7e-90f2-5317df58acb6. Prepare 7.147,
build 14.897, discovery 0.200, publication 0.094, tests 29.745,
finish 3.935, total 60.795 s. Five qualifications on changed inputs
cost 306.330 s. No unrelated App integrations.
SHA-256 ae5aca5d60a862cc779ef586e1137f676829a9545d06e54b70c656b9fba84512.


XP menu 9.609 s, CPU 8.265 s, power 5.750 s. SP2 menu 12.468 s,
CPU 8.921 s, power 20.765 s. Both CPU figures improved from S10,
but wall remained above S10 by 499 and 78 ms. The first disk prompt
accounted for +469 and +297 ms. No subtraction from the user metric.
Trace XP 385 MMIO and 5111 port misses, SP2 960 and 5134. All traced.
At SP2 80400791 the unlocked XADD [ECX],EAX alone ended 921 chains.

### S11 transaction budget

Use the existing Base ADD result and flags for unlocked XADD. Decode
the address before touching the source. Exchange only in the speculative
register image and staged plain RAM. Retain hardware for LOCK XADD,
device operands and exceptional cases. The targeted test passed
register aliasing, byte and word widths, carry, prior RAM value and
rollback before HLT. The predicted end of a chain also spends the
translation proofs. Account for it like an observed end. A prefix
that retires fewer transfers than secondary code and data walks
defers the next 31 matching probes. Native I/O still occurs as usual.

This eliminated the XADD stops but exposed 1739 SP2 stops at BFFB2462
on PUSH EBP after 59 steps. All had used the 24-entry RAM journal.

A temporary journal as large as the 96-step limit merely moved the
same path to the step limit at BFFB24F8 (1740 observations). Reject
the larger allocation. Keep 24 writes and the original step limit.
The journal now folds overlapping writes and the limit is independent
of how many increments target a single byte.

### S11 diagnostic accounting

Per-origin attempts at the menu, on installed disks with overlays.
Instrumentation uses the candidate branches and adds site counters.
No timing inference from comparing different guest workloads.

| Measurement | XP | SP2 |
| --- | ---: | ---: |
| MMIO hit / attempted | 163163 / 163655 | 107473 / 108626 |
| Port hit / attempted | 234995 / 238788 | 721713 / 726932 |
| Native transfer exits | 122036 | 89641 |
| Native CF8-CFF | 25317 | 33817 |
| Direct scalar / ms | 116200 / 35.904 | 83150 / 30.897 |
| String / ms | 1464 / 2.773 | 2842 / 5.343 |
| VGA / ms | 881 / 10.511 | 1873 / 21.354 |
| Other / ms | 3 / 0.045 | 2 / 0.025 |
| SDK string / VGA | 0 / 0 | 0 / 0 |
| Word batches / words | 24973 / 6393088 | 8599 / 2201344 |
| Candidate page requests | 141612 | 91162 |
| Continuation time ms | 1796.375 | 1472.833 |

| Stop | XP MMIO | XP port | SP2 MMIO | SP2 port |
| --- | ---: | ---: | ---: | ---: |
| segment | 4 | 587 | 4 | 405 |
| ram | 2 | 17 | 3 | 7 |
| port | 2 | 362 | 2 | 395 |
| budget | 478 | 622 | 331 | 1305 |
| opcode | 3 | 56 | 1 | 91 |
| walk | 1 | 7 | 1 | 0 |
| slots | 1 | 15 | 22 | 1761 |
| popf | 1 | 1454 | 244 | 458 |
| entry | 0 | 262 | 0 | 273 |
| sti | 0 | 411 | 5 | 520 |
| edge | 0 | 0 | 9 | 0 |
| end | 0 | 0 | 530 | 0 |
| pages | 0 | 0 | 1 | 0 |
| string | 0 | 0 | 0 | 4 |


Totals 492/3793 and 1153/5219, exactly attempted minus successful
for both origins and both guests (10657 records). Device grants remain
successful even when the next operation cannot be proven.

- Budget, slots and pages are the 48/96 instruction, 24 write and
  eight secondary instruction-page boundaries. A full journal at the
  measured BFFB2462 helper is not a guest fault.
- Entry covers unsupported lengths and immediate lookahead forms.
  Port covers real-mode direction, width, successor and memory limits.
  End is zero remaining count. Edge is a specialized loop boundary.
- Walk includes absent access bits and staged-write aliases. RAM includes
  forbidden code or paging writes and unsupported operand routes.
  String destination aliases are not admitted. Segment includes FS
  addressing and unproven segment loads. No cached authority survives
  VP entry. POPF and STI preserve native interrupt semantics.
- Opcode totals XP 59, SP2 92. XP CPUID 39, AAD 8, memory shift 6,
  PUSH CS 2, memory NOT 2, LEAVE 1, unrecognized locked form 1.
  SP2 CPUID 35, INT 39, AAD 8, memory shifts 5, LEAVE 1, system
  group 0F01 1, IRET 2, CMPXCHG 1. No claim of general software
  instruction support. Execution returns to WHP at the first
  unsupported instruction without retiring an unproven prefix.

### S11 Windows acceptance

Run run-891684a5-420b-42ca-8a33-b387820bc976, publication
run-c7e0dfbb-6c38-4eac-877e-657d0b2c2299. RunOS scope 33 passed.
Prepare 10.428, build 16.529, candidates 1.596, preflight 0.010,
discovery 0.256, verification 3.524, publication 0.097, checkpoint
0.244, tests 29.092 and finish 4.049 s. Total 65.832 s. Six changed
inputs took 372.162 s combined, exceeding the requested one pass.
Preview b3b4644fa65b25f15e755f3076d08840a9aac154c86bbdf4fe66afd5d74e70fc.

| Preview checkpoint, s | XP SP3 | Windows 2000 SP2 |
| --- | ---: | ---: |
| Disk prompt | 1.250 | 1.141 |
| VGA | 3.125 | 4.079 |
| Linear | 6.625 | 7.188 |
| Button | 8.594 | 11.813 |
| Ctrl+Esc to menu | 0.031 | 0.234 |
| Process creation to interactive menu | 8.625 | 12.047 |
| Process CPU to menu | 7.484 | 8.453 |
| Confirm to guest power | 4.766 S5 | 20.781 APM |

Same installed guest hashes as S10, serial overlays with the normal
boot screen. Exit 0, both original hashes unchanged. Relative to S10,
wall improved 485/343 ms, CPU improved 844/765 ms, power was equal
or improved 2359 ms. Single samples, no significance or tail claim.
SP2 still includes its accepted native waiting interval. Its sampled
menu response increased 31 ms. First disk, VGA and some intermediate
milestones remain slower. No universal improvement claim.

### S11 disposition

Retain all instruction and batch mechanisms and favor elapsed service
over maximizing speculative coverage. Total diagnostic transfer exits
fell from 189662/121167 and handler time from 113.342/78.230 ms to
49.232/57.618 ms. CF8-CFF **native** exits increased from 11232/13836
to 25317/33817. Expensive multipage helpers yield earlier to WHP while
firmware word batches and productive chains remain active. More PCI
exits are a cost of admission policy, not evidence of extra PCI probes.
This is a remaining counter tradeoff, not PCI exit parity. Do not
extend speculative authority over native entry to conceal the cost.


### S11 delivery and review

- P1 fbdaef242 admission. Shared P2 94624f9ad. NXVM P3 229b91470.
  RunOS P4 6ddea0899. P5 records the decision. Each technical commit
  reviewed and fast-forwarded on master. The rebuilt-output path
  array in receipt state.pending collides with handoff's commit field.
  Matched all four paths and verified the parent, branch and remote.
  Separated that array from the pending commit in memory before
  handoff. Kept the original receipt, graph and input protection.
- S11 P2 WHP production +215/-114, tests +165/-1. WHP now 4192
  production and 4324 test lines. App unchanged at 3542/4060 lines
  (48/39 files). T24 vs 39f316abe net production Base +15, WHP +734,
  NXVM shared -6, App zero. Net tests +25, +839, +8 and +6 respectively.
  Source extensions only, no generated assets in line totals.
- No extra execution backend, public type or device-specific dispatch.
  Base owns arithmetic, WHP owns admission and speculative state.
  Reuse operand processing, a single RAM journal and the existing
  all-or-nothing word service. No mirrored CPU, duplicate device
  read or changed arbitration. The bounded decoder remains complex.
  Keep unsupported paths explicit rather than widening all grants.
  Matching tests focus on state and rollback, installed guests on
  interaction and power. No duplicate baseline runs. Eight frozen
  trees match. Only the four WHP outputs changed.

The RunOS evidence owner removed 148 temporary files and directories
after all processes exited. Retain 1111158 bytes of logs, compressed
branch records and two menu captures under the S11 build directories
for follow-up until the next approved evidence purge. No extra disks.
T24 closes at S11 for the measured workloads. No QEMU parity or
universal no-regression claim. No successor admitted.

## S12 PCI execution, first candidate

P1 1dd889c52 reopened against individual historical bests. The minima
come from different runs. The XP disk identity differs from S8. Use the
numbers as targets, without inferring a single joint baseline.

An OUT helper starts configuration cycles and also clears the address.
The last committed EIP alone predicted the wrong end of a chain. Match
the accumulator for this hint and tolerate one first miss after a
productive prefix. Keep cold backoff and actual device reads. An armed
interrupt window with IF clear allows protected port continuations
under the existing admission checks. For supervisor scalar ports in
legacy paging recheck the full walk, linear page, access, CR0/3/4 and
map revision before reusing WHP permission. Clear on reset. No data or
host pointer reuse. Exclude PAE. A targeted XP dirty-page probe saw a
write indication in the interval entering PAE. That cannot certify
hidden PDPTE state. No tracking in the release.

| Diagnostic through menu | XP | SP2 |
| --- | ---: | ---: |
| Native PCI / previous best | 9280 / 9305 | 9679 / 10296 |
| Continued PCI | 22682 | 25175 |
| Logical PCI | 31962 | 34854 |
| Native transfers / previous best | 67720 / 72354 | 47244 / 64730 |
| Direct scalar | 61851 | 41374 |
| String and VGA SDK | 0 | 0 |
| Successful translations / measured seconds | 259733 / 2.180 | 14334 / 0.121 |

Windows run-a46c615f-962d-4097-93aa-d9369f9f5775 passed 33 checks
including 21 RunOS integrations. Publication run-99871628-2c80-44ef-a30f-4f3054304256.
Prepare 9.316, build 15.398, discovery 0.361, publication 0.114,
tests 33.642, total 73.128 seconds. No control run.
Local preview SHA-256 eab0db60ef3a9a15dd6c454bbcfaa00fc58b3d23bc82d809e352f70b789fe3c6.

| Release, one installed Overlay each | XP / record | SP2 / record |
| --- | ---: | ---: |
| Menu s | 9.875 / 7.812 | 11.437 / 11.094 |
| CPU s | 8.515 / 7.078 | 7.562 / 7.671 |
| Confirm to power s | 4.719 / 4.156 | 20.782 / 20.734 |

Both originals unchanged. XP disk marker to linear took 6.453 s
versus 5.375 s in S11. Diagnostic address translation cost is a lead,
not a release delta. Candidate remains unaccepted. Keep S12 open.
WHP implementation +63/-30 lines, tests +23/-1. No App source delta.

### S12 PAE work and port budgets

The site trace showed 76615 successful translation calls from CF8
and 138369 from origins 1F6, 1F1, C000 and C002. Some last operands
required ten fresh pages. A guarded POPFD probe could not prove that
APIC delivery was disabled. Single-register reads returned C0350006.
The controller state probe saw SVR 1FF in all 1793 observations.
Keep hardware interrupt boundaries. No APIC reads on this path shipped.

A tail hint alone saved calls but raised XP native exits to 70862.
The wider exploratory budget produced 65711 exits and 223838 calls
in XP. A firmware DX path reached word input in 62 steps. Retain
[bounded port changes](../design/CPU-SEMANTICS.md#t24-s12-port-budgets)
only in the candidate. The first targeted smoke failed because the
immediate-port fixture inherited a completion count. Initialize it
locally. Both exact-limit and one-over cases, committed cursor and
cooldown expiration then passed. Test count and fault checks unchanged.

| Diagnostic, menu | XP | SP2 |
| --- | ---: | ---: |
| PCI native + continued | 9280 + 22682 | 9679 + 25175 |
| Total native transfers | 66456 | 42135 |
| WHP successful translations | 224789 | 14501 |
| Measured translation seconds | 1.894 | 0.133 |
| Scalar direct | 62004 | 38950 |
| VGA and string SDK callbacks | 0 | 0 |

Windows run-aca01431-a19d-4a78-b91b-37c8ab329a4f took 64.646 s, build
17.413 s, publication 0.104 s. Publication run-e8c67c8d-2ee0-4e1b-ad42-5f292919ffe4.
runos.cleanup.create reported release and exit 1 without the injected
create marker. Registration carried RUNOS_FAULT=create. No precise
pre-injection failure code retained. Host event query denied.
Same outputs run-678bc597-a28d-40b5-b1bc-389d079ec7e3 resumed groups
0 and 7 in 20.240 s including 9.307 s tests. All 33 checks passed
including the 21 RunOS integrations. Group 0 repeated nine successful
tests. Keep first failure open. No other App integrations.

Local preview SHA-256 4066267ba0963fa900f68385434f656db588479d0a169c970855f5519dc47c15.
XP disk marker 1.344 s, linear 7.453 s, menu 9.859 s, CPU 8.453 s,
input 93 ms, ACPI S5 after 4.687 s. SP2 disk marker 1.453 s,
linear 7.156 s, menu 11.922 s, CPU 7.906 s, input 234 ms,
APM after 20.797 s. Both installed disks unchanged. Normal VGA and
menu evidence obtained once per OS. No historical rerun.
XP translations fell by 13.5 percent against the first candidate.
The 16 ms menu difference does not demonstrate a release speedup.
SP2 lost 485 ms against that candidate. Neither meets all individual
records. Do not promote. S12 remains open.

S12 WHP production +99/-36, tests +70/-1, App unchanged. No private
consumer branch or new API. Retain small metrics, compressed paths,
screens and receipts for RunOS review. Removed 66 probe and guest
scratch targets after exit.

### S12 executor efficiency checkpoint

After P1 1dd889c52, diagnostic l missed SP2's console boot marker and
was excluded. XP process-to-entry varied from 1394 ms in l to 345 ms in m.
The broader m tail cutoff left XP at 8.953 CPU seconds. Syntax reuse in n
alone left 137.4/98.6 ns per step. Retain validated syntax by reference
and reuse the current grant's resolved RAM region. No cached operands.

Diagnostic k to o, XP then SP2, overlay, serial. Store service minus
successful translation time divided by attempts includes other grant costs.

| Guest | Attempts o | Store s k/o | Translation s k/o | Residual ns k/o | Menu s k/o | CPU s k/o |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 6883769 | 2.8274/2.6844 | 1.8943/1.8544 | 135.6/122.0 | 10.407/8.937 | 8.390/8.312 |
| SP2 | 8448511 | 0.8839/0.8411 | 0.1326/0.1251 | 92.9/84.7 | 13.109/11.172 | 8.250/7.812 |

Native exits 66116/41900, PCI 9280/9676, translation calls 225123/14479.
These are diagnostic observations. Joint installed release pending S13.
Private WHP C and headers +158/-61, tests +98/-3. App unchanged.

## S13 adaptive admission checkpoint

P1 20297e96c. S12 and S13 share one Windows delivery. No historical
reruns. One operation still returns to Machine arbitration. First pricing
pass p reduced XP service to 1.742 s but reached 114617 native exits and
9.140 s to menu. Retain two walk units per avoided round trip and charge
one unit per 64 successful-path steps. This is a heuristic. Page counts
include attempted slots, not an exact WHP call ledger. Separate transfer
and proof instrumentation below. Outer RunOS service follows the wake
deadline up to 4 ms. VP, motion and polling caps remain 1 ms.

| Diagnostic o to q | XP | SP2 |
| --- | ---: | ---: |
| Native exits | 66116 to 108542 | 41900 to 42236 |
| Native PCI | 9280 to 25693 | 9676 to 9679 |
| Native plus continued PCI | 31962 to 31962 | 34854 to 34854 |
| Translation calls | 225123 to 104593 | 14479 to 14592 |
| Translation s | 1.8544 to 0.9446 | 0.1251 to 0.1351 |
| Store service s | 2.6844 to 1.6102 | 0.8411 to 0.9442 |
| Menu s | 8.937 to 8.500 | 11.172 to 11.156 |
| CPU s | 8.312 to 7.718 | 7.812 to 7.656 |

S12 k to o residual cost decreased about 10.0% and 8.8%. S13 q native
exits increased 64.2% and 0.8%. SP2 service rose 12.3% in q despite a
small end-to-end improvement. No isolated causal claim. Direct scalar
104219/104219 and 38940/38940. Zero string port and VGA SDK callbacks.
Diagnostic binary 639e6ad2. See local build/t24s12q metrics and phases.

### S12 and S13 joint functional delivery

Windows run-44acb42e-8686-432d-95d6-cbab6ddd3c17 from 6ddea0899.
Publication run-5bce402e-9d48-4d31-ba0e-91b2e051f404. 33 selected results,
12 RunOS integration batches, no other product integration. 94.721 s
including 46.033 build, 0.117 publication and 30.428 tests. No retries.
P2 Shared 2bb3e8482, P3 NXVM 6388ca7d2, P4 RunOS d0eca347a.
Preview f361431907a4880c9325a3a17be008bae0832b17622e812617b185868eca6b7c.
Serial Overlay with graphical boot and unchanged originals. XP b504bce0
differs from S8. Release timings include host process startup. Diagnostic
timings and release timings are separate populations.

| Release | XP q / former best | SP2 q / former best |
| --- | ---: | ---: |
| Menu s | 7.328 / 7.812 | 10.593 / 11.094 |
| CPU s | 6.781 / 7.078 | 6.984 / 7.562 (d) |
| Input ms | 63 / 16 | 250 / 203 |
| Confirm to power s | 4.781 / 4.156 S5 | 20.765 / 20.734 APM |

S12 k release to joint q menu improved 25.7% and 11.1%. XP VGA/linear
4.953/5.328 s, SP2 3.546/5.875 s. Earliest visible artwork varies with
sampling. No universal performance claim. T24 stays open for residuals.

Shutdown-only instrumentation of q captured XP S5 at 4.750 s and SP2
APM at 20.750 s after confirmation. Approximate 250 ms sample boundaries.
XP 4.506 s window includes 3.382 s inside VP calls, 0.400 s translation
and 0.153 s partition clock transitions. SP2 20.881 s includes 19.524 s
in VP calls with only 2.485 s executor thread CPU total, 0.006 s translation
and 0.388 s clock transitions. VP elapsed includes waits. These counters
cannot identify individual guest waits. No change to guest timing or
shutdown configuration. The 31 ms SP2 release gap equals one observer
poll. Retain it as measured. Menu polling waits 16 ms plus capture work.
Next isolate keyboard delivery, guest processing and frame publication,
and XP late DMA and interrupt service. Do not select the fastest trial.

Joint production App +5/-1 (3546 lines), App tests unchanged (4060).
WHP +184/-61, tests +122/-3. T24 from 39f316abe App +5/-1, tests +13/-7.
Frozen eight identities passed. Removed 70 temporary paths for l through q
after process exit. Retain compact logs, traces and two menu PNGs. RunOS
owns the shared menu harness until further diagnostic work ends.

## S14 response and shutdown investigation

P1 8a8b807a9. The S13 source and published f3614319 preview remain
authoritative. Both S14 candidates passed functionally but missed the
owner's performance gate. No control runs, disk changes, hidden animation,
firmware changes, retries of unchanged candidates or other App integrations.

| Serial release observation | S13 | Initial | App correction | Historical target |
| --- | ---: | ---: | ---: | ---: |
| XP process to menu s | 7.328 | 8.063 | 7.375 | 7.328 |
| XP CPU s | 6.781 | 6.828 | 7.062 | 6.781 |
| XP Ctrl+Esc ms | 63 | 63 | 32 | 16 |
| XP confirm to S5 s | 4.781 | 4.766 | 4.797 | 4.156 |
| SP2 process to menu s | 10.593 | 11.438 | 10.750 | 10.593 |
| SP2 CPU s | 6.984 | 7.984 | 7.515 | 6.984 |
| SP2 Ctrl+Esc ms | 250 | 235 | 328 | 203 |
| SP2 confirm to APM s | 20.765 | 20.797 | 20.766 | 20.734 |

First candidate c8fc9ecd cached decoded literals and skipped effective
addresses for register operands and step accounting outside PAE. It
followed frame and device deadlines, pulled input sampling forward and
yielded on the S5/APM write. Windows run-bd6d551e-e051-4520-b7f4-bf982cbaffd7,
33 results, 74.182 s (23.642 build, 32.621 tests), four publications.
The initial XP disk marker was 1219 ms versus 672 ms in S13. Later
host samples after guest exit showed 57 to 97 percent aggregate load and
under 1 GiB available RAM at peak with external builds. These are not
simultaneous load readings for those boots. Preserve the slow results.

Withdraw the unproven WHP edits, restore S13 service budgets. App-only
correction 63863b72 shortened three frame intervals after a key, keeping
the power yield. Windows run-395fa5ab-531d-4d0f-94b2-dd00d3ccd27d, 28
results, 86.652 s (40.949 build including restoring WHP objects, 29.161
tests). 21 RunOS integrations selected each time. No further full runs.
XP disk to menu 6.657 s versus 6.656 s. A 31 ms XP response improvement
coincided with 78 ms additional SP2 response. Reject the combined change.

### S14 attribution

Diagnostic 903e9a31 in build/t24s14. On XP the four host key deliveries
spanned 4.8 ms. Four native keyboard data reads ended at 8.5 ms. Scanout
remained unchanged at 4.9 and 21.3 ms and changed at 38.7 ms. External
menu marker 63 ms. SP2 changed frames from 4.7 through 238.2 ms, menu
250 ms. No native port 60 read was logged in that burst. The native hook
cannot time software-continued reads. Frame changes include unrelated
desktop work. Do not infer an exact guest animation duration. The external
observer waits 16 ms between captures plus capture and scheduling costs.

XP confirm to power across 23 existing releases. S4 minimum 4156 ms
on 9095f5b9, with VGA return at 4125 ms. Current b504bce0 minimum 4656 ms
in S10z. The correction took 4797 ms to both VGA return and S5. Only 93
of the 641 ms gap corresponds to additional process CPU time. Subtraction
alone does not identify guest sleep. In S13 stopxp phases, 18322 to
19324 ms saw 218 of 218 canceled entries report HaltSuspend and about
79 ms of executor CPU. Between 19574 and 20324 ms another 750 ms used
roughly 751 ms of thread CPU and 217 ms translating addresses. No basis
to advance the guest clock, bypass service waits or substitute the
same-disk minimum for the owner's absolute target.

### S14 software service accounting

SP2 o to q service 841.057 to 944.243 ms. Translation accounts for
10.004 ms extra. Attempts fell 8448511 to 8037944. Holding o cost per
attempt constant would save 34.80 ms. The observed residual per attempt
rose from 84.75 to 100.67 ns, adding about 127.98 ms at q volume.
These residuals include grant setup, device work and scheduling noise.
p already took 937.975 ms before the q outer budget change.

Across n/o/p/q and the initial S14 diagnostic, group PCI traces by all
fields except elapsed ticks and take the common count per key in recorded
order. 26173 calls in 273 groups cost 58.196/53.644/62.129/55.883/56.807
ms respectively. Matched PCI explains just 2.240 ms of the o to q gap.
Both earlier traces show zero successful PAE translations. Initial S14
SP2 service 971.442 ms comprised 207.278 real port, 661.851 legacy port,
7.170 real memory and 95.143 legacy memory ms. No PAE grant bucket. This
locates the dominant work, not a unique cause for the historic increase.
The old records lack per-group CPU time and host scheduling observations.
The next attribution must cover continued port 60 reads, late IDE/PIC
sites and CPU time by phase without adding timers to every instruction.

Initial code delta App +25/-9, tests +16/-3, WHP +30/-22 and tests
+11/-0 excluding manifests. Correction App +22/-8, tests +19/-2.
Verified withdrawal by candidate identity. Delivered source delta zero.
App remains 3546 production and 4060 test lines. Both guest originals
matched after exit. Frozen eight unchanged. Retain receipts, compact
counters, event and phase traces and PNGs under build/t24s14, t24s14r
and t24s14b. Reviewed cleanup removed 39,106,167 bytes of trial paths
plus temporary probes. Keep the small menu source in t24s12 for RunOS
until S14 finishes. Free space 277.88 GiB. No VHD copy. T24 remains open.

### S14 paging and decode attribution

P2 e845ad91c carried the earlier failures. No historical runs. In the
SP2 live observation d, the scalar legacy permission trace had 10682
eligible misses including 6774 conflicting frames and 2028 CR3 changes.
Two slots per mixed page index projected 3438 misses on that trace.
This projection counts successful eligible lookups, not all WHP calls.
It is not a retrospective explanation of every S13 host cycle.

Candidate e probes two recent shapes by full eight bytes and mode, and
two legacy proofs by frame, control state, access and live descriptors.
No host pointer, operand or device data cached. Only successful grants
replace proofs. No PAE reuse across entries. Existing layout identity
checks cover code changes and truncation. The added store check alternates
WP contexts after a refused execute request. Targeted store passed.

| Diagnostic through guest power | c XP | e XP | c SP2 | e SP2 |
| --- | ---: | ---: | ---: | ---: |
| Decode inquiries minus hits | 1816132 | 392225 | 1491207 | 333034 |
| Successful translations | 156007 | 153160 | 16057 | 8048 |
| Translation ms | 1349.815 | 1252.335 | 139.188 | 67.420 |
| Store ms including translations | 2174.855 | 2078.592 | 871.852 | 716.051 |
| Decode steps | 6411847 | 6389832 | 7876093 | 8049935 |

SP2 service fell 17.9% on 2.2% more steps. About 72 of 156 ms came
from fewer or cheaper WHP walks. The remainder includes decode, page
checks, arbitration inside the probe and host variation. Scope includes
shutdown. Do not compare to S13 menu-only counts. Diagnostic e used
the new WHP sources and unchanged input scheduling. No control run.

In c, four XP key reads finished by 18.4 ms. The first changed guest
frame met the menu threshold at 28.1 ms. In e the reads finished at
5.8 ms but the menu frame came at 34.8 ms. SP2 used software port reads
by 8.5 ms in c. Changed frames at 35 to 203 ms still failed the menu
threshold. It passed at 215.5 ms in c and 242.1 ms in e. On the same
boot the later post-idle menu reached it at 199 and 184 ms. These are
relative to first delivery, not external Ctrl+Esc. Guest drawing and
desktop readiness account for a delay before host presentation. A
specific animation timeout is not established. RunOS settles before
Emulator drains one input. After a key the former wait can exceed the
new serial edge. Cap only this next check at 1 ms, without advancing
guest time, shifting the video phase or sustaining fast polling.

XP e from 18624 to 19626 ms saw 205 of 205 canceled entries halted,
78 ms thread CPU. The next 500 ms consumed 500 ms thread CPU, 143 ms
translating, 155 ms inside VP and 114 ms between executor calls. The
last interval included 13320 VP entries. After the last key, origins
1F6, 1F1 and 21 accumulated 43723 translations in 359.5 ms, not every
transfer was to those ports. DMA completes via board service, without
the PIO inter-sector delay. Keep DMA arbitration, HLT and PAE checks.
The observed CPU and wait phases do not establish what service changed
between the earlier and current disk hashes.

### S14 low-load Windows observation

Run c78b1f18-1fa3-4a48-8b09-091e577110f5, publication
fcc3669d-c8f7-43db-8980-6412623fa433, SHA-256
40d859b99fca89b354e2a03deb983b880128f916789d84ab90a3a4e657b9c560.
One Windows delivery 86.710 s, build 40.600 s (14 C objects, 26 EXE
links), publication 0.095 s, tests 29.680 s, only RunOS integrations
(21). RunOS production +4 lines, tests unchanged. Private WHP +52/-21,
tests +7. No Soft, ABI or frozen edits. Frozen trees matched all eight
pins. Original VHD hashes unchanged, Overlay, graphical starts.
Paused the automatic launcher until neighboring tests completed.
Three five-second CPU samples before XP 7.2/14.0/15.6%, SP2
5.9/9.3/11.7%, minimum available RAM 2.27 and 2.71 GiB.
These are launch gates, not guarantees throughout execution.

| Preview metric | XP | SP2 |
| --- | ---: | ---: |
| Create return ms | 157 | 172 |
| Attach ms | 1063 | 938 |
| Disk marker ms | 1235 | 1094 |
| Menu ms | 7469 | 11016 |
| CPU to menu ms | 6046 | 7343 |
| Ctrl+Esc ms | 62 | 219 |
| Confirm to power ms | 4782 S5 | 20718 APM |

XP from disk to menu 6234 ms vs 6656 in S13. SP2 9922 vs 9781.
Keep absolute gates. The attach marker includes the observer retry loop,
not just product initialization. XP diagnostic e reached its constructor
1154 ms after OS process creation, and first VP 27 ms after partition
creation. The release has no constructor hook. Do not deduct this time.
SP2 power was 16 ms below its target, within a 31 ms sampling interval.
Other than XP menu CPU, the remaining absolute targets were missed.

XP shutdown-only probes after the final confirmation, no controls or
changes to device outcomes. f counted 616 READ DMA, 957 WRITE DMA and
202 FLUSH CACHE. 1006 commands fell in [3.50,4.25) s relative to the
last key. All 477 sampled halted cancellations had RIP 806D6746. This
does not identify a guest service or imply continuous sleep.

In g, 615 DMA reads (13966 sectors) consumed 33.516 ms and 956 writes
(12745 sectors) 76.954 ms including board and transfer service. This
includes the driver call, not device setup and IRQ. In the same 750 ms
window DMA used 54.244 ms and 18000 VP runs ending on I/O used 214.110
ms including native guest execution. Of 36126 such exits after confirm,
14393 were at 21h. 4461 overlapping four-exit windows had 21h throughout.
Do not deduplicate them. h reached its 32768-record bound. Captured
13366 continued A1h transfers from 21h origins. The next byte at the
most common short-pair suffix was 9Dh 4925 times. POPF can change IF,
requiring live stack, privilege and interrupt handling. Two other sites
had 88h 4199 and 2079 times. A byte alone cannot establish eligibility.
Do not extrapolate truncated counts. Earlier S12 APIC limits still hold.
No proof that a fixed guest wait accounts for the 626 ms shortfall.
S14 stays open. Keep S13 published until all required gates pass.

The four installed candidate hashes matched the publication receipt
before withdrawal. Retain candidate sources for continued work only.
Removed c through h diagnostic builds, raw frames and disposable boots
after exit. RunOS retains compact counters, logs, compressed timelines
and release menu images in build/t24s14[c-h] for S14 review. Remove
scratch after final evidence transfer. O volume 277.80 GiB free.

### S14 keyboard delivery and visibility

The prior 62 ms ended at a window capture. It included the observer
waiting 16 ms before each capture and timestamping with GetTickCount64.
Keep that endpoint separate from high-resolution diagnostics. The first
test fixture left the 1 ms wait set after the second key. Model the next
device settlement before asserting the 4 ms interval. The corrected
pacing check passed including retrigger, expiry and frame phase.

Candidate 85c0c3054b89843352db39449b77ca0036cc08e414c30228761d4a8607a1714f
keeps the first serial recheck and schedules extra linear samples every
4 ms for up to 32 ms after a key. Repeated keys extend the window without
postponing a sample. Keep the normal 60 Hz phase, existing unchanged-frame
suppression and idle policy. Against S13 RunOS production +27/-5 and
tests +23. WHP +52/-21 and tests +7 as above.

Windows run-7fba43dd-cb60-4bd9-9b26-28f66d1d1b70, publication
run-a85eb026-c97e-4042-a2ce-382b63613eeb. Total 61.946 s, build 10.738 s,
tests 33.765 s, publication 0.110 s. RunOS integrations only.
Installed disks, Overlay, serial, original menu observer and normal
power paths. XP menu 7641 ms, CPU 6625 ms, response 32 ms, S5 4766 ms.
SP2 menu 11250 ms, CPU 7406 ms, response 266 ms, APM 20765 ms.
XP improved from 62 ms but missed 16 ms. SP2 exceeded the previous
219 ms and S13 250 ms. One observation cannot isolate all causes.

High-resolution XP observations start before posting Ctrl+Esc and use
the original pixel criterion. In i the window missed at 27.576 and
passed at 30.277 ms. In j the four executor deliveries were at 0.30,
1.61, 3.20 and 4.39 ms, matching guest pixels at 15.67 and visible
window at 19.082 ms. This excludes a 62 ms keyboard queue delay in that
observation. It does not guarantee a 16 ms visible menu.

In l the first-open passed at 17.516 ms but the exploratory close
assertion timed out after 3 s. The initial button hash 3511606775 does
not model keyboard focus. In m after Escape the menu was gone with zero
matching menu pixels. Against the initial button 35 of 1508 pixels
differed along the dotted focus outline. Hash 4279246127 recurred on
all 20 closes. Pressed hash 2931863613 matched 19/20 first transitions.
Edge 33 yielded 3347220165 with 18021 matching pixels. Keep that mismatch.
Transition-only p95 was 13.675/16.828 ms (open/close). Close 22 took
455.494 ms. No timing breakdown for that outlier.

The n diagnostic required the original exact open hash and accepted
the observed keyboard-focus or initial closed hash with fewer than
100 menu-colored pixels. First open 25.208 ms. After first dismissal
and 6 s settle, 20 opens and closes at 180 ms spacing all passed.
Median 9.341/8.676 ms, nearest-rank p95 12.838/16.859 ms. Edge 22
was again slow at 405.174 ms, first changed sample at 401.302 ms.

The o trace added keyboard read and port counters around the same
window. First open 25.959 ms. All 40 settled transitions passed.
Open/close p95 13.616/16.161 ms. Close 22 took 522.890 ms.
Both Esc events arrived by 0.892 ms and native port 60h reads by
3.405 ms. Scanout continued without changes until 521.203 ms.
During that edge, 15004 native port exits and 17617 continued port
observations included 643 accesses at C004h, the PCI IDE PRDT address.
These are accesses, not a count of completed DMA requests. This
episode overlaps guest storage activity after delivery. It cannot be
charged to a delayed keyboard queue or a held host frame. Guest thread
ownership and the precise cause of the storage burst are unresolved.
Do not infer a guest service or silently discard the maximum.

Low load required before each diagnostic. One waiting process exited
before launch, and the first retry had a quoting error. No guest
started in either case. All booted disks remained unchanged. Preserve
logs, timelines and selected screenshots for RunOS S14 review in
build/t24s14i through o. Removed temporary binaries, probes and raw
frames after exit. Withdrew the four hash-matched release candidates.
Keep the source changes in progress and S13 published. T24 stays open.

## S14 delivery

The owner accepted this round and ended the historical-minimum pursuit.
This supersedes P4's withdrawal. Keep the misses above visible. No QEMU
parity, all-time record or guaranteed tail latency claim.

Last installed XP Overlay observation on the 85c0c305 candidate, one cold
graphical boot. Menu 6.453 s, CPU 5.796 s. First response 20.035 ms with
high-resolution polling, distinct from the old observer. Twenty settled
opens had median 9.544 ms and p95 13.475 ms, closes 7.991 and 13.739 ms.
Close 22 still took 321.990 ms. Idle 250 ms CPU in 3 s. S5 4.531 s
after extra menu activity. Exit zero, disk unchanged. Retain the SP2
11.250 s menu, 266 ms input and 20.765 s APM observation above. No
additional guest trials. RunOS owns the logs and selected images through
the queued paired performance review. Keep no guest disk copies.

The P4 parent invalidated handoff. Scope guard stopped an overbroad plan
before build. From the committed outputs, Windows Large
run-a14467e0-7ca7-4a90-ba79-8d4adcc19560, publication
run-8e37c168-6c21-4f7b-8e34-94d0b8497d49 passed in 57.747 s,
build 23.410, tests 23.445, publication 0.069. All 21 RunOS integrations,
no peer integrations. Eight pinned trees verified. Shared P5 c749a62a8,
NXVM P6 dd4958344 and runos P7 b0391c571 pushed and checked. Preview
7520fdf351b7902c8c6661c5b3993e4920ac55d8bb2eb6c0ac52b0ac688e2628
differs from the timed candidate at nine bytes confined to PE timestamp,
checksum and build time string. Both files 745475 bytes.

Review retained private proof reuse, guarded access and bounded rechecks.
No new public API, cross-backend dependency, duplicate decoder, device
policy in Core or polling thread. Tests match owners. The first sampling
deadline survives repeats. Size and cost above. No guest changes. T24 closed.
