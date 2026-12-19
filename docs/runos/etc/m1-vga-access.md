# M1 VGA access pre-admission evidence

[Candidate and experiment ownership](../history/M1-T16-display-proposal.md).
Read-only analysis against NXVM 91f1faa84. These are historical diagnostics
from distinct runs and a local image inspection. They establish hypotheses
for S1 and S2. No current-build speedup, guest completion or IRQ diagnosis
is claimed. Keep private binaries, disk images and captures outside Git.

## Three independent observations

1. The [0.1.0017 pause series](../history/M1-T16-display-proposal.md#starting-evidence)
   sampled a post-store location 31 times in 41 pauses. The time at manual
   exit is a censored observation. Check the current loaded module and
   switch selection in each new run.
2. [T8](../history/M1-T8-sp2.md) S6 recorded VP returns. S7 independently
   captured pixels. Their clocks and launch conditions cannot be paired.
3. [T9](../history/M1-T9-execution.md) S2 on the older /NOGUIBOOT path
   counted 4,641,747 unprefixed STOSB writes among 4,990,041 VGA MMIO
   exits. The 160.118 s interval included 68.086 s VP, 57.198 s inclusive
   SDK and 17.217 s capture. Do not add nested callbacks again. S3 reduced
   capture from 1.870 to 0.758 ms/frame in its own trial. Neither result
   identifies the current logo instruction mix.

## Exit counts and sampler bias

Local T8 S6 probe.c lines 17–29 count returns, reason categories, ports
and memory GPA extrema. A return at least 500 ms after the previous mark
triggers append and counter reset. The first mark can be short. The final
CS:EIP is one observation per record. The probe lacks per-window elapsed
time and process IDs. Keep the two spans separate.

Read sample.txt as 275 nonempty records, numbered from one. Select the
exact suffix `gpa a8200..a851f`. Sum decimal fields by column, with
missing ports zero. Record 207 contains six memory returns, zero I/O and
a narrower range. Its cause is unknown. Neither continuous execution
across this gap nor a precise rate follows from these counts.

| Records | Windows | Memory | I/O | 20h | 3C4h | 3CEh | 3CFh | Other returns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 63–206 | 144 | 2,809,413 | 274,563 | 6,690 | 66,344 | 198,211 | 3,318 | 1,554 |
| 208–275 | 68 | 1,227,926 | 120,358 | 3,143 | 29,000 | 86,765 | 1,450 | 761 |
| Selected | 212 | 4,037,339 | 394,921 | 9,833 | 95,344 | 284,976 | 4,768 | 2,315 |

Other returns equal total calls minus memory and I/O. Both spans report
zero halts. The four port columns exhaust the recorded I/O. No IDE port
traffic appears in these windows. This does not establish disk inactivity
outside them, successful IRQ0 service or forward progress in another thread.
All 212 endpoints have IF set and each window contains 44–49 accesses
to 20h. Continuous interrupt masking across all observations is unlikely.
Compare records 63–206 with T8 S8 plain/sample.txt from /NOGUIBOOT.
In that separate run 142 of 144 records contain port 1F0h, 142 contain
A0h, nine have halts and none contain 3C4h. The corresponding S6 counts
are 0, 0, 0 and 144. These ordinal windows are neither phase-aligned nor
a timing pair. Capture last disk command, IRQ14, PIC masks and blocked
thread state before the next long drawing interval. Distinguish missing
work submission from missing completion or delayed handler execution.

The bounds identify extrema only. For base A0000h, zero display start and
80 bytes/row they fit rows 416–425 within one 4 KiB page at A8000h.

Of 199 final memory samples, 184 end at F741118D, five at F741116F,
five at F74111BC, two at F741115C and three at F74111B0. All 13 final
port samples end at F7410ABE. These are endpoint counts, biased by return
timing. Collect a full form histogram before assigning operand shares.

The local x86 BOOTVID.DLL (10,784 bytes) is consistent with an assumed
F7410000 base. RVA 118D is an interior byte MOV store through EDI from
CL, 118F advances the pointer. The pairs 115C/116F and 11B0/11BC
read and write the left and right edges. 0ABE issues a word port write.
The loop is consistent with four planes and an 80-byte stride. Verify
loaded identity, width, direction, active masks and effective addresses
at runtime. Never dispatch on these addresses.

## Pixel motion and a falsifiable workload model

Use T8 S7 shots w69-2.png through w69-37.png in numeric order. The capture
loop requests 4,500 ms sleeps. Compare decoded 640×480 RGB pixels on each
of the 35 consecutive pairs. All changed pixels fall in rows 416–425.
For each pair minimize RGB mismatch count over circular right shifts
0–639 of those ten rows together. Every minimum is unique. Best shifts
range from 136 to 188 pixels, all multiples of four. Only three pairs
match exactly (ending at 18, 23 and 27). Residuals reach 291 of 6,400
pixels. For example, relative to shot 2, shot 7 matches exactly after
shifting the upper five rows by 160 and lower five by 164. A capture
can straddle drawing. Never infer a completed guest frame from one hash
or allow the host to synthesize intermediate motion.

Test two complementary spans per update, each selecting four planes on
ten rows. This predicts 80 sequencer selections per update and 12,800
per 640-pixel wrap at steps of four. The recorded ratios are 42.345
memory returns per 3C4h and 20.00 selections per 3CFh, consistent with
shorter spans plus edge work. Port counts alone do not establish index
values. A second check uses cumulative counts from zero in each span.
Let A, B and C count 3C4h, 3CEh and 3CFh respectively. At strict local
maxima above 150 of B − 3A + C/4, the A values are as follows.

| Records | A at peaks | Successive spacings |
| --- | --- | --- |
| 63–206 | 11811, 24880, 37428, 50159, 63136 | 13069, 12548, 12731, 12977 |
| 208–275 | 9419, 22331 | 12912 |

This exploratory detrending was selected on these data. Validate on
fresh traces by grouping actual map-mask and GC writes with first/last
addresses, latches and row boundaries. Check both alignment phases,
zero-width and wrapped edges. Reject the model if groups fail to close.
Use independent kernel milestones and interrupt progress even if it fits.

## Independent VGA workloads

Reuse test/x86-nxvm/chips/video/vga_mode12_smoke.c for compare, stencil,
all 256 source patterns, aperture corners, palette and unchanged capture.
The DOS probe test/app-runos/integration/product/graphics.asm fills mode
13h with three REP STOSB bands after pointer input. Keep that distinct
string and chain-4 coverage. Add the missing independent planar MOV and
read-modify-write workload at the guest boundary, with guest-side plane
readback and host pixel comparison. Run multiple patterns in one session
to avoid redundant boots. Keep cold reset coverage separate.

Generate deterministic operations through public interfaces. Use a
reference device trace and a second, held-out seed. Run paged and
unpaged guest programs for execution changes. Keep original ROMs and
guest software unchanged. Time verified work per class and report
eligibility, fallbacks, exits, CPU and tail latency separately.

| Work | Variations and observable results |
| --- | --- |
| Text | Character and attribute writes, scroll, cursor, font upload and page flip. Check both console and window output. |
| Planar | Full clear, glyphs, horizontal and vertical lines, patterned fills, overlapping copies, XOR and masked sprites. Vary x modulo eight, plane masks, pitch, origin, height and wrap. Include 0, 1 and multiple complete interior bytes. |
| Indexed and chained | Mode 13h linear byte stores, unchained plane selection, palette-only animation, start-address flips and mixed port widths. Keep unsupported features explicitly outside claims. |
| State transitions | Change register state between adjacent accesses, exercise read latches, aliases, page crossings, reset and mode switches. Compare every affected plane, returned values and final pixels with the routed implementation. |
| Publication | Idle, isolated pixels, scattered tiles, scrolling, full-screen motion and linear takeover. Independently vary capture times. Compare complete snapshots at matching guest-operation boundaries, including intermediate states. |

Repeat the same logical operation at unrelated legal offsets, with
permuted independent regions and different timing. Preserve ordering
for dependent operations. Check shifted output relative to the reference,
never a memorized bitmap. Include real DOS graphics and Setup screens
alongside synthetic work and the installed OS. Keep the linear path as
a regression control. No test may require a production pattern detector.

## General device experiments before specialization

The current planar store computes source and logic even for lanes later
excluded by the write mask. Compare compiler output before claiming
runtime overhead. Test moving the enable check first, bypassing source
and merge for mode 1 (copy the selected latch), and hoisting common
rotation once per byte. Preserve address-dependent chain-4 and odd/even
selection. Reads must still populate every required latch even when
only one plane is returned. A zero bit mask can copy old latch contents
over a different destination. It cannot generally be discarded.

For modes 0, 2 and 3 let S be the derived source byte, L the current
plane latch and M the effective bit mask after any stencil. In a local
Node.js integer sweep, for each S, L and M from 0 through 255 compare
`(op(S,L) & M) | (L & ~M)` to these alternatives.

| op | Equivalent byte |
| --- | --- |
| Replace | `(L & ~M) \| (S & M)` |
| AND | `L & (S \| ~M)` |
| OR | `L \| (S & M)` |
| XOR | `L ^ (S & M)` |

All 67,108,864 comparisons agreed. This checks algebra only. Include
mode 1 separately and test actual C results, dirty flags, I/O and timing.
Prefer the existing implementation if the compiler already removes the
work. Inspect video.c:324–341 for the different VGA and legacy EGA
color-compare masks. Never normalize them to one interpretation.

For capture, first evaluate the existing board observation contract
in src/x86-nxvm/board-base/machine_display.c and its consumer in
src/x86-nxvm/machine/display.c:43–75. RunOS currently captures before
filtering. At a stopped or paused owner boundary skip work only for a
reliable unchanged generation with no forced refresh. Acknowledge only
after successful publication. Invalidate on reset, view switch, linear
handoff and lost output. Keep borrowed or unreliable sources on normal
capture. Measure unchanged polling separately from active animation.
The current planar converter already expands eight indices together
(video.c:2814–2825). Avoid duplicating this work in another renderer.

The next full-screen pass is src/x86-nxvm/machine/frame.c:81–89.
After indexed scanout it looks up every pixel in the palette. At 640×480
and 60 published frames/s the 32-bit destination alone receives 73.728
MB/s in decimal units. Mode 13h at 320×200 would require 15.36 MB/s
at that cadence. These are calculated byte counts, not measured traffic.
Reducing planar decode work alone leaves this pass intact. Compare full
conversion with retained indexed rows and with retained RGB output plus
the mandatory complete-frame copy. Check stale slots after skipped frames
and invalidate RGB on palette-only changes even if no plane changed.
Count snapshot clearing separately from conversion and publication.
Both planar and mode 13h captures zero the snapshot (video.c:2912 and
2957). Its pixel member alone spans 720 × 512 = 368,640 bytes, or 5.76
times the 64,000 active indices in mode 13h. Verify emitted stores and
the inactive-field contract before narrowing any clear. Compare avoiding
unchanged captures first, which can save both the clear and the decode.

## Where to measure and what to rule out

- S1 align monotonically timestamped trace slices with PIT edges, PIC
  requests, masked/pending state, IF and interrupt shadow, injection,
  first handler entry, EOI, kernel tick and independent I/O or thread
  progress. Count missed and coalesced edges separately. Check whether
  delay precedes heavy drawing, tracks it or persists after linear takeover.
  Separate a guest still drawing from a host re-presenting an old frame.
- S2 replay identical paged instructions first in a minimal VP fixture,
  then Executor, Machine and the routed VGA board. Record exits and
  correct operands separately. Use the product as a separate end-to-end
  check. Compare exclusive CPU and wall intervals with instrumentation
  disabled in release runs. Recheck register, memory, latch and pixel
  results before timing. Compare only layers with equivalent work.
- S3/S4 inspect src/x86-core-whp/executor.c around whp_complete and the
  two WHvEmulatorTry calls (295–424). Count translation, register reads
  and commits, device dispatch and time publication separately. A store
  exit address alone cannot establish source CL. Keep the paged path
  distinct from the real-mode shortcut. Test boundary faults, operand
  direction, I/O widths and failure after device completion. Never retry
  a committed effect through the SDK.
- S5 inspect src/x86-nxvm/chips/video/video.c (439–489, 1516, 1619–1621).
  Plane source calculation precedes plane selection. Verify one enabled
  plane, write mode 0, full bit mask, replace logic, no applicable set/reset
  or rotation, ordinary planar addressing and exact latch behavior before
  specializing. Compare also the cheaper change of skipping disabled
  planes. Audit geometry recomputation on sequencer map-mask writes and
  invalidation on GC writes independently of register readback.
- S6 inspect snapshot creation around video.c:2891 before the consumer
  filter in src/app-runos/machine/console.c:42–55. Count attempted,
  converted, exchanged and painted frames, bytes copied and rows decoded.
  Ten rows are 2.08% of the image. This limits spatial work only. Test
  cached output with full invalidation on visible state changes and no
  reuse after reset. Keep asynchronous consumers on complete snapshots.
- S7 [T596 S3](../../nxvm/etc/evidence/t596-s3.md) found plain mapping
  loses latches. A single hot page still contains both edges and interiors.
  Prove read trapping, identical byte placement and dirty observation
  across plane changes first. Compare total remap, synchronization and
  residual exit time against routed writes. Skip deployment on any gap.
- S8 inspect executor.c:645–675 and the existing service loop in
  src/x86-core-whp/machine.c around 406–444. [T595 S11](../../nxvm/etc/evidence/t595-s11.md)
  measured 60.829 / 57.421 / 55.847 ms for the same 4,096 MMIO workload
  at three budgets. Measure per-entry timer and lock costs separately
  from outer dispatch. Preserve HOLD, DMA, interrupt checks and bounded
  cancellation. Never equate a longer budget with eliminating VP exits.
- S9 alternate matched release pairs in ABBA blocks. Compare baseline,
  single changes, combined build and combined minus each retained change
  on the same inputs. Keep failures and noisy samples. Mapping and routed
  writes compete on the same operand. Count overlapping savings once.

Exploratory reductions in exclusive cost on matching work are 60% for
byte emulation, 50% for scalar ports, 70% for eligible device writes,
80% for sparse capture and 30% for scheduling. These are hypotheses.
Keep the [product targets](../design/PERFORMANCE.md#vga-access-trials)
and report uncertainty, accepted scope and negative results separately.

## Local fingerprints

SHA-256 of private inputs for repeat identification. Concatenate original
PNG files without separators in numeric order for the last digest.
Preserve these summaries when temporary files expire.

| Input | SHA-256 |
| --- | --- |
| BOOTVID.DLL | 01c2b2965418a98758f725c75145088ef94456a85cb91a5d0a3d11efa37efd20 |
| T8 S6 probe.c | 9bcf76407f2e2dc4298b4c9c1dfabecf4b5313c1576373426b77576592afc9dd |
| T8 S6 sample.txt | ff51e4158005a42b64f148e096f6328fb3cbbf8f83721bfdb2c8a2b40b3e02e6 |
| T8 S8 plain/sample.txt | 4400b6cb2452a6a6d5c4c36db2a7759bb89dedf62022b7fa8dd1e6fc3e4c22f1 |
| T8 S7 shots 2–37 | 898d132b4e246983689ee192a10a74be3d0184e8e40c50869b9075f8b29fe32a |

## WHP and VGA decision experiments

These are pre-admission diagnostics on Ryzen AI 9 HX 370, Windows x64,
GCC 16.1.0 and a 10 MHz QPC. The repository was at c3c8114d9 with a
concurrent receiver refresh. Isolated links reused copied RunOS objects.
The video and WHP archive SHA-256 values were respectively
`65ec88634663a80c7dbbbf60b4f7e102e827f63baebbd97075d22361eb3b6ac1`
and `1a9b5c2619b9b412176d13b89da81f6caf0076660b447c89fdb4ea8b0417f301`.
Results prioritize implementation. Other work on the host, counter
overhead, simplified timing and the small fixtures preclude release
speed claims. Each timed series below reports a median of seven measured
rounds after warmup unless stated otherwise. Alternate path order in
the paired loops. The guest traces are separate single observations.

### C1–C7 Workload evidence

Keep original firmware and Overlay for all product observations.
The installed graphical-menu copy selected /fastdetect. The installed
control has /fastdetect /NOGUIBOOT. Neither uses a guest code change.
On the routed device, count successful CPU reads and writes, not
inspection calls. Count memory and port returns independently at the VP.
Anchor differences to unpaused host seconds. Endpoint events can cross
a sampling boundary. No direct VGA mapping was enabled on real guests.

| Input and interval | Observation | Implication |
| --- | --- | --- |
| Installed logo, first observer 30–75 s | 1,707,636 memory returns, 1,607,255 candidate single-plane writes, 401,844 with matching read plane | Corroboration only. No completed login in the bounded graphical sample. |
| Installed logo, histogram observer 25–60 s | 1,164,941 memory returns, 1,110,233 byte MOV stores, 54,708 byte MOV loads, zero leading AA or F3. 114,261 port returns | Target ordinary MOV first. Do not transfer the old STOSB ratio to this path. |
| Installed control shutdown, 77–81 s | Login options, Shut Down, confirm, linear to VGA, verified complete safe power-off image. 104,199 memory returns and 11,169 read bytes. 65,536 mode 0 and 93,027 mode 2 write bytes. Zero eligible single-plane writes. | A memory exit can produce several bytes. Sample times bracket the change and are not a precise paint latency. |
| DOS 5 disposable COM | Program entered 12h, wrote a plane, read back and copied via mode 1, entered 13h, filled 64,000 bytes with REP, unchained the sequencer and selected four planes, returned to text and printed its completion marker. 129,536 chain candidates including BIOS work. | This covers unchained access, not a full alternate Mode X timing profile. |
| Setup comparison | A fresh DOS Overlay copy reached file transfer, reboot and text Setup. Counter cadence restarted at reset and missed the second phase. Existing T8 S8 plain/sample.txt records 143–151 contain 17,981 memory returns across four VGA windows, 768 accesses to 3C5h, 1,292 to 3CEh and 82 to 3CFh. | Historical GUI-installation trace only. No new license acceptance, installation or new wizard timing. Do not pair these ordinal samples with the installed image. |

For the histogram observer, admit a candidate byte only under sequential
addressing, ordinary A0000h 64 KiB decode, mode 0 read and write, no
applicable set/reset, rotate or logic, full mask and exactly one enabled
plane. Matching also requires GC4 to select that plane. Test Chain-4
separately with all four planes enabled. These are eligibility estimates.
The observer never substitutes data for a guest operation.

The 35 s logo sample contained 1,096,419 single-plane candidate writes
but only 274,097 with matching read plane (23.53% of memory returns).
A broad direct policy would return a different byte on 14,304 reads.
This counts value differences even if the guest discards the result.
A matching-plane policy would skip 10,223 latch loads. Simulate omitted
loads by retaining the last routed latch and comparing each selected
write with the real latch. There were 6,838 recoveries by subsequent
routed reads and zero differing writes in this interval. Recovery counts
are groups, not individual reads. Independently, the DOS sequence
produced a differing write. Always test read-to-mode-1 transitions.

Close a matching write run on a read, mask or plane change, or intervening
VGA port write. Count only runs closed during the interval. Endpoint
truncation can include the tail of an earlier run.

| Bytes per run | 1 | 2–3 | 4–7 | 8–15 | 16–31 | 32–63 | 64–127 | ≥128 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Matching runs | 10,303 | 160 | 320 | 800 | 1,370 | 2,704 | 1,284 | 0 |

Counting all but the first byte of runs at least eight bytes long gives
255,462 potential avoided returns in hindsight. This assumes advance
knowledge of run length. It is not an online decision rule. The sampled
guest did not justify read-plane mismatch, speculative read suppression
or any fixed-size or site-based shortcut.

### Exclusive and nested attribution

A third installed logo run, 25–55 s, made 1,023,880 VP calls, including
931,891 memory and 91,298 port returns. Of the latter, 65,552 were 3CEh,
21,987 were 3C4h, 1,100 were 3CFh and 2,659 were 20h. Leading opcode and
ModR/M pairs identified 844,583 stores of CL through EDI, 21,987 stores
and 21,987 loads through ESI, and 21,667 stores and 21,667 loads through
EDI using the other observed byte forms. Decode semantics in the current
address-size context before dispatch. Never key on guest IP.

| Boundary | Calls | Inclusive seconds |
| --- | ---: | ---: |
| RunVirtualProcessor | 1,023,880 | 13.754 |
| SDK MMIO emulation | 931,891 | 11.976 |
| SDK port emulation | 91,298 | 0.241 |
| TranslateGva | 931,891 | 8.814 |
| Register get / set | 960,241 / 1,025,848 | 0.477 / 0.444 |
| VGA reads / writes | 43,654 / 888,237 | 0.013 / 0.096 |
| Snapshot capture | 1,744 | 0.938 |

Translation, register and device intervals can be nested. Do not sum
them into SDK time. Eliminating even all 11.976 s of MMIO emulation
alone would yield about 1.66× for this fixed-work interval if everything
else stayed fixed. The 5× and 10× challenges require separate measurement
of work per exit. No inference about a 30 s boot follows.


A second Overlay shutdown independently reproduced 104,199 memory
returns between seconds 61 and 74, including the stationary final screen.
It took 2.285 s inside 160,922 VP calls, 1.441 s in SDK MMIO including
1.038 s in translation, 0.100 s in SDK I/O and 0.430 s in 669 captures.
There were 81,858 CL stores through EBX, 11,169 paired byte loads and
stores in other forms, two wider stores and one REP STOSW return.
All 93,027 mode 2 bytes had GC3 zero and four planes selected. Of these,
83,947 had full bit mask. Keep the 9,080 partial-mask bytes as controls.
Total routed write time was 0.017 s. Plane arithmetic alone cannot
resolve the latency.

### A1–A6 Mapping and instruction experiments

On this host WHP rejected write-only mappings with HRESULT 80070057,
also with execute, dirty tracking or both. Read-only trapped writes.
Read/write allowed both operations. Identical writes followed by reads
in opposite orders or no reads left the same hash and dirty bit. A read
alone left the bit clear. Dirty queries cannot reconstruct latch order.
A 4 × 38 interior plus two read/write edges per plane model reduced
168 memory returns to 16 with temporary mapping, but three of four
planes disagreed on fixed-plane reads and even matching reads could
break all four subsequent mode 1 destinations. No general planar grant.

Using the layers smoke fixture, join an 8 KiB hole at 4000h to RAM,
split it again and separately change only the revision. Drop the first
two of nine cycles. Verify adjacent access and the expected 42 result
or trap. Times in microseconds.

| MiB | Executor join / split / invalidate through halt | Two-page Base classification and map / unmap | Separate register setup and VP after join / split |
| --- | --- | --- | --- |
| 128 | 945.8 / 916.0 / 908.1 | 25.1 / 22.9 | 48.8 / 12.9 |
| 256 | 1892.0 / 1897.9 / 1848.4 | 25.4 / 22.3 | 47.5 / 10.7 |
| 1024 | 4925.5 / 4678.1 / 5571.4 | 26.4 / 24.2 | 50.3 / 12.9 |

The local fixture excludes global reconciliation. Require complete
affected ranges including aliases, A20, observers, parity, management,
DMA and rollback before attempting local updates. Keep full invalidation
for unknown changes. On a separate real-mode 38-store loop replacing
one page took 19.35 µs against 43.67 for unmap then map, and 25.19
against 51.29 for sixteen pages.

Rotate one GPA across four backings, read and store an adjacent byte,
check all four after every VP and trap after withdrawal. Passed 1,000
protected and 100,000 paged iterations. Every thousandth invalid
write-only replacement left the old view usable. Paged mean including
resume was 55.402 µs. Samples through 100,000 held 78 handles and
1,302,528 private bytes. This does not prove general recovery or exclude
hypervisor leaks.

| 32-bit 38 MOV stores, µs | SDK | Known operand | Map and withdraw | Add two dirty queries |
| --- | ---: | ---: | ---: | ---: |
| Protected | 785.39 | 490.28 | 80.29 | 102.67 |
| Paged | 810.44 | 402.31 | 77.25 | 97.22 |

Twelve loops per row. Routed paths had 38 exits, mapped paths zero
memory exits. REP STOSB 80 took one SDK exit at 53.76 / 43.08 µs
respectively, below the paged mapping costs of 73.51 / 100.11 µs.
Measure bytes as well as exits for large strings.

Across sixteen paged probes (alias on/off, four initial A/D pairs,
load/store), GPA was A0321h, GpaUnmapped set and GvaValid clear.
The PTE already showed accessed on read with dirty preserved and both
bits on store. Validation with SetPageTableBits left these unchanged.
This grants no identity translation assumption. Differential tests
must include segmentation, page crossing, permissions, exceptions,
restart, flags, instruction length and exact callback counts.

### B1–B8 Component and scanout experiments

The linked chip passed 131,072 combinations of four write modes,
two read modes, four logical operations, eight rotations, sixteen
plane masks, sixteen bit masks (17k) and two data and set/reset
patterns. Include latch read at 4095 and write at 4096, a four-byte
boundary transfer, font plane 2, palette FF0055 and CRTC scrolling.
Inspection and CPU read both returned decimal 20 yet subsequent mode 1
copies differed in all four planes on both planar and Chain-4 fixtures.

In a paged VP with the chip attached, start 38 byte stores 17 bytes
before a page boundary or REP 8192 from offset zero. Use mode 0,
plane 2 or Chain-4 with all planes. Verify VRAM, captured indices and
routed read after withdrawal. Temporary staging maps 64 KiB and merges
dirty pages into device storage with notification. These synthetic
streams contain no reads during the grant. There is no proven online
grant or full public revocation in these timings.

| µs | SDK | Known MOV | Dirty staging |
| --- | ---: | ---: | ---: |
| Planar 38 | 896.59 | 425.26 | 138.69 |
| Chain-4 38 | 873.35 | 466.38 | 113.86 |
| Planar REP 8192 | 753.57 | — | 104.17 |
| Chain-4 REP 8192 | 730.47 | — | 135.27 |

For 38,400 positions split / packed loops took 7.01 / 21.96 µs
on a single plane and 12.77 / 12.74 on four-plane sums. Chain-4
64,000 bytes took 60.83 / 11.85. Keep the current layout pending
whole-workload evidence. Mode 2 full-mask routed bytes took 1484.575 µs
for 38,400 positions versus 14.85 for isolated split expansion and
67.03 for a table. The loops omit routing and device obligations.

Capture took 553.86 µs against 0.055 for reliable generation observation.
Full RGB conversion at 640 × 480 took 204.78 µs against 4.29 for ten
changed rows. With capture and complete output copy retained, moving
ten rows took 809.53 / 592.37 µs for full / incremental conversion.
Replacing writes with raw stores yielded 809.00 / 614.30. Check every
published frame in production tests. The fixture compared final pixels
per block only.

### Combined paths

Paged VP and real chip with MOV [EDI],CL, MOV AL,[EDI] and indexed
OUT DX,AX. Test 1, 7, 38 and 73 interior bytes per plane, four planes,
eight alternating rounds including warmup. Check planes, latches and
indexed output. Fixed operands are known to the generator. No general
decoder or architectural fault validation is included.

| Mode and bytes per plane, µs | SDK | Fixed store | Indexed OUT | Both |
| --- | ---: | ---: | ---: | ---: |
| 0 × 38 | 4546.0 | 2708.7 | 4429.9 | 2593.3 |
| 2 × 38 | 4409.6 | 2447.5 | 4596.4 | 2504.2 |
| 0 × 73 | 7956.6 | 4656.2 | 8473.8 | 4791.1 |

All four 38-byte paths still returned 168 memory exits. The indexed
helper regressed some combined runs. Recheck after MOV work. Discard
the prototype compile collision and the incomplete write-only callback
run that stopped on a read. The table uses corrected reruns only.
Production still needs independent fault, interrupt, observer, ownership
and held-out workload coverage. No guest-visible optimization was shipped.

## Bounded completion on installed Windows 2000

These independent diagnostics used the same archived WHP and video
libraries as the decision experiments. Link wrappers around copied
objects only. One below-normal priority process at a time on a shared
host. No Setup or login credentials. Graphical boot and the separate
/NOGUIBOOT shutdown control used private copies with Overlay. Both
copies matched the original SHA-256 values after use. No product
implementation or release qualification.

### Decode, faults and event boundaries

Compare a paged VP and the real video chip against SDK completion.
Limit the operand count independently from the instruction count.
Start with unrolled byte stores, then add increment, decrement and
conditional branch, then alternating latch reads and masked stores.
End at ports, unknown encodings, page boundaries or the budget.
The nonidentity case permutes adjacent physical pages and relocates
the instruction page. Check planes, latches, indices, registers, flags
and VGA PTEs against the SDK reference. The identity, remapped and
bounded byte window series had 768, 768 and 896 executions. A further
44 checks shortened the available instruction stream and included a
code page split and an unsupported NOP. A stale single-page fixture
assertion was fixed before those checks.

| Paged synthetic span | Memory exits SDK → candidate | Median µs SDK → candidate |
| --- | --- | --- |
| Mode 0 loop, 38 interior stores, masked edges, cap 32 | 168 → 16 | 3295 → 444 |
| Mode 2 alternating loads and stores, 38 iterations, cap 64 | 320 → 16 | 6397 → 487 |
| Mode 2 alternating loads and stores, 73 iterations, cap 64 | 600 → 24 | 12079 → 665 |

These byte-window cases are optimistic. A real backward branch can
target bytes before the exit instruction. Actual graphics needed a
validated code page and stack source reads. Do not treat trailing WHP
bytes as an executable stream guarantee. Synthetic code does not
establish the legality of general execution in a device callback.

In 39 WHP pairs compare the resulting state and saved exception frames
for page crossings, write protection, source not present, IRQ, NMI,
controlled source and mask changes, code changes, TF and DR7. With
known cuts these agreed. A worker rendezvous added 35 paired checks.
Median request-to-owner observation was 32.7 µs for batches, maximum
42.4 µs. This is not an end-to-end stop bound. In the negative control
without cuts, IRQ and NMI due at write 19 surfaced after write 48.
A fixed batch length alone is unsafe. No proof for arbitrary DMA,
asynchronous cancellation, faults after partial progress or reentry.

### Overlay work comparison

Use the original GUI boot entry. Record each completed aperture access
by direction, address and value. Compare independent blocks of 1024
bytes. The first 205 blocks agreed in the r2/a2/a3 comparisons. Block
206 differed. Independently recognize contiguous writes of at least
four bytes for analysis only. Match by start, length and value digest
in order. Record first write through the next nonconsecutive access.
Intervening work and observation overhead are included. Retain all
failed, divergent or time-limited runs.

| Selected window | SDK | Single store | Cap 32 |
| --- | ---: | ---: | ---: |
| First 12145 matched runs in byte positions (190000,740000), seconds | 15.050 | 11.302 | 6.946 |
| Memory returns in that interval | 540957 | 540957 | 87978 |
| Exploratory subrange [4508,11148), seconds | 7.079 | 5.753 | 3.075 |
| Memory returns in that subrange | 280507 | 280507 | 38079 |
| Sum of 6640 measured write intervals, seconds | 6.380 | 4.949 | 0.990 |
| Remaining gaps, seconds | 0.699 | 0.804 | 2.085 |

The 2.30× ratio applies to this selected subrange with matching relative
offsets. It cannot be used as a full-boot ratio. Time between runs is
not a direct measurement of short access cost. The gaps include other
guest and host work. The original 82, 65 and 42 second SDK observations
and 45 second single-store observation ended in VGA. Three capped
runs switched to linear at second 24 and one at second 25. Login was
seen. No authenticated desktop check. The first diagnostic lacked
the adjacent INI and was excluded. Three short observations ended
before shutdown completed. An extended graphical run and the installed
/NOGUIBOOT SDK control ended with identical 640 × 480 final RGB
buffers by SHA-256. The control had 104199 memory exits during shutdown.
The batch had 25914 plus 78285 extra stores. Startup is not comparable
between those two images.

Local diagnostic archives under ignored build/t13-side-exp-19 include
batch-research.zip and guest-research.zip. The latter has SHA-256
`620921f74742ecfd96028fb6ee331b955929f22df88fdbf7dff5734d51fc6b9e`.
The aggregate record here stands independently of temporary archives.

## Short access and joint I/O trials

Same private installed graphical Overlay, x64 object snapshot and tracing
limits as above. These measurements predate the SoftPC receiver refresh.
All trials were standalone, serial and below normal priority with other
host work present. Do not promote timing deltas on the basis of single
samples. Diagnostic source, selectors and raw counters are retained in
the ignored follow-up archive. No production fast path is enabled.

### Attribution by removal

c0 uses SDK completion. c1 enables bounded stores. c3 routes byte stores
without an apparent continuation directly through a short path before
translation. c7 also completes selected byte loads directly. c15 adds
scalar VGA OUT through the original port callback and ordinary completion.
Only forms with the first exit operand established are candidates. The
experiment does not validate all segment, breakpoint or fault semantics.
s rows repeat with Machine and generation observation. s71 adds the
experimental four millisecond outer budget to s7. The initial b1 timed
out after global stream flushing. Reruns flush only the diagnostic file.
An intermediate scheduler probe had a declaration-order compile failure.

Use write runs as above. For zero-based positions 4508 through 11147
inclusive, check the ordered address, length and value hash against c1.
The first timestamp is the first write and the last timestamp is the
next access closing the last run. Meter readings bracket closure of
the first and last runs. Counts can differ slightly at those endpoints.
The actual count of intervening bytes varies. Exclude divergent traces
from speed conclusions and keep all observations.

| Path | Seconds | Memory returns | Explicit code + source translations | Time in those translations (s) | Linear second |
| --- | ---: | ---: | ---: | ---: | ---: |
| c0 | 7.934 | 280507 | 0 | 0 | Still VGA at 42 |
| c1 | 3.779 | 41069 | 37288 | 0.296 | 23 |
| c3 | 3.364 | 37903 | 22457 | 0.184 | 23 |
| c7 divergent | 4.037 | 43033 | 22539 | 0.202 | 23 |
| c15 | 3.731 | 40694 | 22596 | 0.199 | 23 |
| s1 | 2.671 | 38508 | 36221 | 0.343 | 24 |
| s3 | 2.872 | 38040 | 22728 | 0.218 | 24 |
| s7 | 2.790 | 39179 | 22766 | 0.223 | 24 |
| s15 | 3.128 | 39973 | 22560 | 0.205 | 24 |
| s71 | 3.175 | 40183 | 22857 | 0.230 | 24 |

The explicit counter excludes SDK translations. C3 avoided about 40%
of wrapper translations versus c1. S3 replicated that direction but
reversed the window timing benefit. In c7 the first mismatch is run
10828, ten bytes at physical address 688709. S7 matched this window
on repeat. Timing variation is a hypothesis, not a disposition of the
mismatch. Block short load promotion. Isolate from byte stores and
test first differing device operation against a deterministic reference.
In c15 the scalar helper handled 27412 writes. Port emulation occupied
0.026 s versus 0.034 s in c1. S15 used 0.031 s versus 0.053 s in s1.
No extra whole-start benefit was established.

### Joint port and memory opportunities

Paged WHP and linked video chip. Generate 16 spans with two indexed OUT
instructions per span and 1, 4, 16 or 38 byte stores. Vary plane select
and bit mask. Include a store sequence crossing a page. Alternate four
paths for eight rounds, drop warmup and take seven medians. Compare
registers and flags, all planes, latches, captured indices, port and
operand counts. A diagnostic decoder processes immediate register
loads, indexed word outputs and byte stores, at most 32 device operands.
Device writes are synchronous in this fixture. It does not exercise
the Machine completion contract or prove interruptibility.

| Mode / bytes per span | SDK µs | Separate batches µs | Joint µs | Joint translating each store µs | Separate → joint memory + port exits |
| --- | ---: | ---: | ---: | ---: | --- |
| 0 / 1 | 835.7 | 847.9 | 90.5 | 205.5 | 16+16 → 0+2 |
| 0 / 4 | 1925.3 | 867.5 | 122.0 | 649.1 | 16+16 → 2+1 |
| 0 / 38 | 15958.1 | 1355.8 | 696.0 | 5951.0 | 32+16 → 16+4 |
| 2 / 38 | 15493.4 | 1359.5 | 689.5 | 6021.8 | 32+16 → 16+4 |
| 0 / 38 with barriers | 15032.9 | 1433.0 | 1368.1 | 6511.0 | 32+16 → 32+16 |

The deliberately unsupported NOP between kinds removes the exit gain.
Retain the noisy mode 2 single-byte SDK median of 6693.4 µs in the
512-row series. Avoid whole-guest projections. Within-grant reuse
requires unchanged translation, rights, instruction context and effects.
Never cache across guest re-entry based on a virtual address alone.

For the installed guest the first port probe saw zero instruction bytes
in all 78774 eligible VGA I/O returns after the initial 180000 aperture
bytes. Sampling every thirteenth through separate code translation
found 4997 word outputs immediately followed by a near return. This
makes synthetic adjacency a poor proxy. Also, whp_port requires a
non-null call.io and whp_complete uses that descriptor's port, size
and direction. A memory exit does not establish it. Reusing a prior
port descriptor across a direction or port change can publish the wrong
completion. Never bypass the device route. A mixed production grant
would need per-operand completion and verified progress before re-entry.

A second live eligibility probe explicitly translated instruction
pages after VGA PIO exits from aperture byte 190000 to 685000.
Among 57512 probes there were 53256 immediate near returns after
skipping up to six immediate register loads, zero fetch failures,
zero immediately eligible byte memory transfers, zero next recognized
DX port transfers and 4256 other successors. The latter are unresolved,
not proven impossible. No legal fusion was performed on the guest.
Keep port and memory grants separate for this workload. Do not add
stack returns or arbitrary guest execution merely to chase coverage.

### Waits and display after batching

Repeat the selected window with non-mutating run and VP counters.
i0 (SDK) spent 7.544 s with 6507 Machine runs, 308524 VP entries and
zero no-entry calls. i1 (bounded stores) spent 3.453 s with 544349
Machine runs, 67551 VP entries, 542755 no-entry calls, 542755
zero-tick waits, 326 waits with progress and 1268 budget returns.
All long-write keys matched, with a small difference in intervening
operations. No-entry Machine time itself was 0.124 s. Total settlement
was 0.237 s including other calls. The 99.7% no-entry count is not
a CPU percentage and does not explain every gap.

The driver arms a wait on a zero-tick interrupt wait. The heartbeat
can clear it on one due deadline. Review driver.c, heartbeat.c and
x86-core-whp/machine.c together. Maintain the opportunity to acknowledge
an interrupt between edges. The 1 → 4 ms outer budget pair s7/s71 reduced
canceled VP exits from 47 to 31 but still took 522674 / 531421 Machine
calls. Neither run improved takeover. Retain the original budget.

Check generation before capture, still capture every frame, compare
saved indices and palette on reliable skip predictions. S1, s3, s7,
s15 and s71 predicted 7/154, 6/154, 10/151, 25/159 and 25/156 skips
in the selected windows, with zero mismatches. Dynamic hit rates are
low. Use idle, palette-only and forced-refresh tests separately. Keep
frame exchange intact. None of these windows made another GPA map
call. Do not charge dynamic VGA remapping as a steady-state cost.
Reuse the earlier real-chip REP, layout and mapping negatives. No
new consumer was established for speculative planar grants.

The deadline replay counted 517540 successful advances in 3.427 s.
Of 515817 zero-progress waits, 515657 were followed by an advance
in the same settlement. Of those, 475775 had target time at least
one millisecond beyond the serviced deadline. Successive deadlines
were at most 20 µs apart 515818 times. This supports a backlog of
small device deadlines. It does not identify the owner or prove a
particular device can skip edges. Measure per-owner deadlines next,
including refresh, host lag distribution and idle CPU. Prototype
bounded draining only with Core proof of no intervening runnable VP,
no IRQ or DMA visibility change, no input or control request and no
lifecycle transition. Preserve one-edge publication otherwise.

The guest follow-up archive is joint-research.zip in the same local
directory. Use the trial selectors and metric definitions in notes.md.
Repeat against current production inputs before any implementation.

## PIT deadlines, register costs and live scanout

Follow-up diagnostic snapshot at c39211727. The copied RunOS link
objects used the video and WHP library hashes above. One guest at a
time, below normal priority, same 10 MHz counter, shared host with
independent build and verification activity. Use process kernel plus
user time divided by elapsed wall time, in units of one logical CPU.
These are exploratory runs. Neither this nor earlier diagnostic binaries
are product acceptance. The media were installed graphical Windows 2000
SP2, private VHD copy, Overlay per process. No installer, firmware
changes or guest patches. A private desktop session used normal login.
No passwords, media, screenshots or guest instruction streams belong
in the evidence archive.

### Deadline owners

For each actual advance, before the owner changes state, convert the
individual device deadlines to the same clock through the board clock
domains. Match absolute due ticks, not frequency guesses. Include
the Core one-tick refresh request and occupied refresh cycle. Attribute
ties to each matched owner and count ties separately. During the last
10.004 seconds of raw at the linear login screen there were 1951513
successful advances.

| Matched source | Count |
| --- | ---: |
| PIT output 0 | 1990 |
| PIT output 1 | 1299803 |
| Board refresh pending, due next tick | 649886 |
| Other matched sources | 0 |
| Simultaneous matches | 166 |
| Unattributed advances | 0 |

The three positive counts minus ties equal the total. No match for
the other sources during this window does not mean inactivity.
PIT1 transitions and the separate refresh grant explain essentially
the entire high-frequency deadline stream. This is independent of
the earlier finding about register translation inside active MMIO.

RunOS selects AT Port B wiring and a 1193182 Hz PIT in
`src/app-runos/board/pc.c`. The parity facade is present without RAM
parity monitoring. In `src/x86-nxvm/board-base/board_deadline.c` the
primary PIT contributes the next output across channels. In
`machine_board.c`, OUT1 assertions latch a request when this board
owns refresh. Core selects one tick for an ungranted request in
`src/x86-core-base/machine/scheduler.c`. The sampled board had DMA
and the Port B facade enabled and the profile did not own OUT1.
Do not disable PIT1, remove Port B effects or drop refresh arbitration.

### Bounded settlement

Use the existing one-edge Core advance. Enter only after a zero-tick
interrupt wait followed by a successful advance. Keep the sampled
unpaused host target fixed. Limit additional iterations to 31 and
check the host counter against 50 µs before each iteration. Check
stop, pending interrupt and DMA, validity and due time. In the
attribution run also require one unambiguous PIT1 or refresh deadline.
Variant B repeats the Machine run check before each extra advance and
breaks unless still waiting without progress. C omits that recheck
for an optimistic ceiling. Neither is a production event proof.

| Instrumented last ~10 seconds | Outer iterations | Grouped advances | Process CPU |
| --- | ---: | ---: | ---: |
| A original | 1952413 | 0 | 26.4% |
| B recheck | 69076 | 1883756 | 27.7% |
| C no recheck | 66224 | 1817473 | 27.5% |

The initial reduction in iterations alone did not lower CPU. For a
separate lower-overhead crossover, remove per-advance owner matching
and Machine timing and admit all due deadlines subject to the remaining
checks. This changes eligibility too. Do not pool the two experiments.
After nine seconds of linear mode, use six consecutive six-second
windows A B C C B A. Clock start is sampled at one-second resolution.

| Window | A | B | C | C | B | A |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| CPU % | 24.98 | 17.98 | 16.91 | 12.77 | 15.10 | 22.40 |
| Outer iterations | 1171956 | 39981 | 39903 | 39924 | 39862 | 1174113 |

Mean CPU was 23.69%, 16.54% and 14.84% respectively. Each window
advanced 1.17–1.18 million deadlines. No inner recheck returned
unexpected progress in B. The difference between A and B is a
candidate saving of 7.15 percentage points on this host. This is
one crossover on a nonexclusive host. C cannot justify omitting
checks. The trial defers other outer services, including IDE and
host callbacks. Require an owner-controlled bound for those, stop,
NMI, reset, wakeups, debug, DMA, IRQ visibility and input latency.
Preserve individual ordering and time debt. Reproduce with identical
eligibility, paired release builds and lower sampling overhead.

### Translation and register ablation

Keep batching enabled. Match the ordered address, length and value
digest of runs [4508,11148) as before. All six trials matched those
6640 runs. Short traffic, device timing, batch sizes and interrupt
boundaries varied. Measure each span from the first write to the
following access closing the last run. Component counters are sampled
at run closures. QPC includes preemption. These interventions alter
how often the batch hits its time cap. Do not add their effects.

| Changed one rule relative to base | Span s | Memory returns | Measured calls and time | First linear second |
| --- | ---: | ---: | --- | --- |
| Reuse within one proved page and batch | 3.149 | 40283 | 11094 source resolves in 0.090 s and 25813 code resolves in 0.212 s | 24 |
| Resolve source on each load | 4.675 | 69830 | 215617 source resolves in 1.719 s | Still VGA at 40 |
| Revalidate code on each extra store | 4.865 | 73271 | 267229 code resolves in 2.165 s | Still VGA at 40 |
| Translate destination on each extra store | 4.612 | 72089 | 208418 destination checks in 1.598 s | Still VGA at 40 |
| Round-trip ten registers on each extra store | 3.087 | 38988 | 242463 additional set/get pairs in 0.089 s | 24 |
| Write back changed registers only | 3.349 | 39558 | 69944 registers written in 0.0052 s | 24 |

The base wrote 258130 register values in 0.0086 s. The combined
read and write cost fell from 15.6 to 12.0 ms with compact writeback.
There is no demonstrated span gain from that change. Repeated address
translation dominates the added work in the other three interventions.
This does not authorize persisting translations across VP execution,
assuming identity, eliding permission and A/D effects or reusing
instruction bytes after a possibly aliasing write. Keep data, code
and aperture bounds separate. The 40 s cutoffs are censored samples.

### Paired live linear capture

Use 800 × 600 × 32 linear output after takeover. Compare complete
visible RGB and publication decisions on the same frame. Alternate
measurement order. Timings in µs include capture and publication,
excluding the external comparison, presentation and the cost imposed
on guest writes by tracking. Do not transfer these results to planar
VGA. Input used the guest Run dialog, a command window, its keyboard
move command and a directory listing of System32. Phases include
settling and cursor activity.

First trial, approximately 100 ms spacing, private three-slot version
mirror. The welcome window partially overlapped the command window.
All 841 comparisons matched. The dense group includes the forced
initial refresh. Phase rows overlap the page groups.

| Frames | Count | Original | Page replay |
| --- | ---: | ---: | ---: |
| All | 841 | 191.6 | 197.7 |
| Clean | 576 | 178.4 | 109.7 |
| 1–234 pages | 115 | 242.0 | 163.7 |
| 235 or more | 150 | 203.8 | 561.7 |
| Move phase | 53 | 187.3 | 457.9 |
| Scroll phase | 126 | 183.9 | 418.6 |

Second trial, 50 ms minimum spacing, two real frame exchanges.
Query the 469-page WHP dirty bitmap. Skip capture on clean samples
after initialization. Otherwise keep the original complete scanout.
After two dirty queries bypass the query for up to twelve samples,
returning to queries on an unchanged frame. A bypass has no measured
page count. Compare paths within each trial only.

| Phase | Samples | Published | Bypass | Original | Adaptive |
| --- | ---: | ---: | ---: | ---: | ---: |
| All | 1631 | 424 | 268 | 189.1 | 146.1 |
| Login and settle | 434 | 12 | 5 | 199.4 | 107.0 |
| Move outline | 105 | 51 | 21 | 169.6 | 208.5 |
| Scroll and settle | 220 | 219 | 201 | 171.0 | 179.4 |
| Final idle and cursor | 316 | 36 | 4 | 180.0 | 139.2 |

All 1631 complete comparisons matched. The mean saving of 43 µs
per sample would account for only 0.86 ms per second at 20 samples/s
with this mix. Movement regressed by 23% and scrolling by 5%.
Do not adopt either experiment wholesale. Before admitting a change,
include mapping and dirty tracking overhead, host writes, slot reuse,
repaint, remap, failed publication and stale invalidation in the test.
Keep full copies available and require separate interactive and idle
results. There is no demonstrated frame rate or end-to-end win.

Local diagnostic bundle in ignored `build/t13-side-exp-19/deadline-research.zip`.
SHA-256 `f18c8c142a8c4bc8cbbeeba8d1b9b33a376d90ab42c10292047832645538606b`.
The 136 members were compared byte for byte with their inputs.
Extract separately and run `node metrics.cjs` to recompute the counters.
For deskB use panel column 4 to distinguish bypass from clean queries.
The private base matched the installed VHD by SHA-256 after testing.
The private guest directory was removed. The bundle is local evidence
and is not a build dependency.

## Refresh wiring and evidence inventory

Static audit before the queue split at 2cf55330f. RunOS selects Port B and DMA in
`src/app-runos/board/pc.c`. The zero refresh status selector in
`src/x86-nxvm/board-at/parity_interface.h` chooses PIT counter 1.
In `board-at/parity.c`, Port 61h bit 4 reads OUT1 and bit 5 reads
OUT2. The optional elapsed toggle is a different contract. Neither
reading requires the refresh row as its data source.

In `src/x86-nxvm/board-base/machine_board.c` check both OUT1 bindings.
With the parity facade present, an assertion latches a request unless
the profile owns it and pulses the CPU bus. Removing the facade risks
selecting the DMA branch. In `src/x86-core-base/machine/transaction.c`
the pulse invalidates external cycle state. Audit that effect even
when no occupied ticks are configured. In `machine/scheduler.c` a
pending request can impose a one-tick deadline and a zero-duration
grant still executes a transaction. Separately, `board_deadline.c`
projects the next PIT output. Dropping a grant alone cannot establish
that the PIT has stopped waking the scheduler.

The [deadline sample](#deadline-owners) measures advances during
linear login. Its counts are neither VM exits nor CPU cost shares.
The [crossover](#bounded-settlement) retained refresh and changed
settlement. The later [ABCD study](#abcd-priority-study) tests B and C. Preserve
the earlier guest failures and negative results alongside successes.

The following original local archives under `build/t13-side-exp-19`
are diagnostic inputs for the RunOS performance task owners. Verify SHA-256 before
reuse. Keep the separate owner copy through T16 review. Reconcile
the build copies after T13 S1 has verified the handoff. Do not make tests
depend on these bundles or ship their contents.

| Study | Archive | Members | Bytes | SHA-256 |
| --- | --- | ---: | ---: | --- |
| VGA and mapping | vga-research.zip | 44 | 121169 | `e91a5a2ee3a502fb4e7f8dfed72accc43e76ed1df4af9456772627ca7089e67e` |
| Bounded batches | batch-research.zip | 9 | 33702 | `70e7081c131fff1b5aa0bfcdc8bea3d25c2a1b913cf0e6a7e756f2261c8f51f2` |
| Installed SP2 | guest-research.zip | 53 | 1678707 | `620921f74742ecfd96028fb6ee331b955929f22df88fdbf7dff5734d51fc6b9e` |
| Short and joint I/O | joint-research.zip | 136 | 5497113 | `63efb5224edbdcbc7ccede8d8a747b3cf9ffa1101cff5ba1730684026609f076` |
| Scheduling and desktop | deadline-research.zip | 136 | 4822015 | `f18c8c142a8c4bc8cbbeeba8d1b9b33a376d90ab42c10292047832645538606b` |

## ABCD priority study

The [candidate sequence](../history/M1-T16-display-proposal.md#candidate-sequence)
uses the following diagnostic evidence. Keep the older labels above as
historical experiment identifiers. The new schedule supersedes earlier
planning notes. No candidate is admitted by this record.

### Method and scope

At the start of this study HEAD was 0ad534065. The build and published
RunOS executables matched SHA-256
`54e435770e06d4d19b0e1cb8d1d635afc02ba761aabb449566efb61c3137591f`.
The probes linked private copies of the objects with instrumented Board
and PIT code. One below-normal-priority Windows x64 WHP process at a time,
shared host with other work, private DOS and installed graphical Windows
2000 SP2 VHD copies, fresh Overlay per process. No installation or guest
patches. No production inputs changed. Process CPU is kernel plus user
time divided by wall time as a percentage of one logical CPU. QPC ran
at 10 MHz. One-second samples can slip. Debt is sampled unpaused target
minus Machine elapsed time. A deadline advance is not a VM exit.

| Arm | One additional change relative to preceding arm |
| --- | --- |
| A | Original board behavior with counters |
| B | Suppress OUT1 refresh latch and external-cycle pulse after counting assertions |
| C | Omit channel 1 from the PIT deadline minimum. Continue internal counting, transitions and readback |
| D | After a waiting advance try at most 31 more, checking elapsed time against 50 µs before each step, the fixed time target, Machine wait, stop, IRQ and DMA |

The probes do not establish eligibility on another machine. D is a
feasibility test. Its elapsed check is not a hard completion bound.
Keep the [earlier settlement crossover](#bounded-settlement) separate.
All fast rows also enabled the same experimental bounded MMIO path.
The original SDK path remained active for the other rows.

### All 22 runs

Order follows the rows below. The four DOS runs reached the date prompt
at the 12 s cutoff. Each Windows row reports the same 6640-run span
as the [translation study](#translation-and-register-ablation). Times
are seconds. First linear is a display checkpoint. It cannot stand in
for login or desktop. A dash denotes an unavailable or inapplicable
measurement. CPU is for the 15 s interval starting 8 s after first
linear, except for DOS where it covers seconds 5–12. Exclude shutdown
from idle because guest input starts inside the window.

| Run | End | First linear | Span | Memory exits in span | Peak debt ms | CPU % | Advances/s in CPU window |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ados | 12 | - | - | - | 918 | 93.87 | 63 |
| Bdos | 12 | - | - | - | 619 | 95.18 | 63 |
| Cdos | 12 | - | - | - | 48 | 95.21 | 7 |
| Ddos | 12 | - | - | - | 42 | 86.71 | 7 |
| A1 | 130 | - | 10.168 | 280507 | 17183 | - | - |
| B1 | 130 | - | 10.705 | 280507 | 17107 | - | - |
| C1 | 130 | - | 12.717 | 280507 | 162 | - | - |
| D1 | 130 | - | 8.980 | 280507 | 74 | - | - |
| Dfast1 | 50 | 27 | 4.188 | 39402 | 62 | 5.42 | 199 |
| Cfast1 | 49 | 26 | 4.121 | 39364 | 36 | 3.65 | 199 |
| Bfast1 | 50 | 27 | 2.413 | 38838 | 2753 | 15.42 | 131194 |
| Afast1 | 47 | 24 | 2.820 | 37968 | 1808 | 22.29 | 196187 |
| Afast2 | 48 | 25 | 2.601 | 38429 | 2245 | 22.40 | 195389 |
| Bfast2 | 49 | 26 | 2.694 | 39119 | 1977 | 16.56 | 130799 |
| Cfast2 | 51 | 28 | 4.263 | 39507 | 91 | 6.35 | 199 |
| Dfast2 | 51 | 28 | 4.280 | 39468 | 41 | 4.27 | 198 |
| Cfull | 360 | - | 9.295 | 280507 | 30 | - | - |
| Afull | 360 | - | 8.978 | 280507 | 45167 | - | - |
| Cfastoff | 75 | 27 | 4.137 | 39603 | 57 | - | - |
| Afastoff | 73 | 25 | 2.857 | 38669 | 1969 | - | - |
| Afastdesk | 128 | 25 | 2.882 | 37913 | 1808 | 21.03 | 196177 |
| Cfastdesk | 131 | 28 | 4.151 | 39328 | 37 | 6.04 | 199 |

The four 130 s and both 360 s SDK runs were still in VGA at cutoff.
Zero process status includes timed termination. Never score these as
completed boots. In the 130 s samples the final debt in A/B/C/D was
17.18 s, 17.11 s, 1.35 ms and 0.90 ms. In the 360 s samples A advanced
314.833 guest seconds and C advanced 360.000 guest seconds. Final debt
fell from 45.17 s to 0.59 ms. Active CPU was 93.05% and 93.28% across
seconds 5–360. The two runs issued 10094799 and 10603067 memory returns.
Neither stopped drawing. Progress of the OS beyond drawing is unresolved.
At the DOS prompt grants fell from about 62135/s to zero in B through D
without a consistent reduction in busy CPU.

For each of 18 Windows runs select complete seven-field runs with end
bytes in (190000,740000), then zero-based [4508,11148). Join the original
decimal address, length and rolling value checksum with commas per row
and LF between rows. All 18 yielded SHA-256
`685892a018a096ceff9b17e106b6e9418f559192697efb215f05a4e1b95af0b7`.
This checks one ordered subset. Other operands and scheduling varied.
The earlier [event counterexample](#bounded-completion-on-installed-windows-2000)
and complete-stream divergence still block shipping the prototype.

Across fast1 and fast2 in opposite orders, A/B/C/D averaged approximately
22.35/15.99/5.00/4.85% of one logical CPU in the post-linear window.
These samples do not establish the stable login or signed-in desktop
idle score. B removed refresh grants, while C kept
roughly 66300 OUT1 assertions/s but reduced external advances to about
199/s. Internal PIT work remains. D grouped no extra advances in these
idle windows. Two trials do not resolve a marginal D advantage.
The matched span fell from 280507 memory exits to roughly 38000–39600
with batching. All eight fast1/fast2 trials reached linear output in
24–28 s. No whole-boot ratio follows from censored SDK trials.

### Host waits and interactive checks

The second instrument also timed the RunOS wake event. Both instrument
builds used byte-identical experimental Board and PIT sources. Measure
from adjacent run closures, so elapsed values differ slightly from the
first-store span above. Each recorded wait below timed out.

| Trial | Interval s | Process CPU s | Waits | Requested ms | Actual wait ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Cfastoff | 4.136 | 2.156 | 135 | 795 | 1749.5 |
| Afastoff | 2.854 | 2.391 | 42 | 42 | 401.6 |
| Afastdesk | 2.867 | 2.344 | 45 | 45 | 490.1 |
| Cfastdesk | 4.140 | 1.766 | 159 | 826 | 2070.8 |

C spent less process CPU but more wall time on this interval. Separate
the increased requested wait from overshoot and preemption. This does
not establish a timer-resolution cause or a high-resolution timer win.
Compare actual wake sources and deadlines before changing the wait API.

Both off runs reached the safe power-off screen. The final raw buffers
matched SHA-256
`ec4e9d3a8f27d7ca498b9a0f81d603f17f57d605df3b32d1ee8914e2d68b9a88`.
Both desk runs logged in, opened a command window, moved its outline
and listed System32. Measure complete seconds within each input phase.
These include cursor and settling activity. One pair cannot establish
input latency, equal scroll throughput or general display performance.

| Signed-in trial phase | A CPU % | C CPU % | A/C sampled seconds |
| --- | ---: | ---: | --- |
| Login and settle | 23.15 | 7.29 | 21/21 |
| Move outline | 19.89 | 7.22 | 5/5 |
| Scroll and settle | 96.37 | 95.55 | 12/12 |
| Final idle | 23.87 | 4.10 | 22/21 |

Prioritize bounded MMIO first for graphical progress, then board
timing and host wake latency together. Preserve the C regression as
a blocker for unqualified adoption. Defer further settlement batching
unless measurable backlog remains. Attribute scrolling separately in
the access and display tasks. Repeat with matched release inputs,
exclusive host, warmups, alternating order and retained outliers under
the [performance protocol](../design/PERFORMANCE.md#vga-access-trials).

### Reproduction and retention

The local owner copy of RunOS-T13-S1-evidence.zip preserves the five
[earlier bundles](#refresh-wiring-and-evidence-inventory) and the
superseded drafts. Its SHA-256 is
`e73c0c2a6981a5f8dec231a7d12c36e13494df2da1ed3364071159a5a132438b`.
Use current planning documents for order. RunOS-T13-ABCD.zip contains
229 diagnostic files, 19213315 bytes compressed, SHA-256
`9d8982346b0b7bf9783cd63ff92337e30ef8a55604335c057c832f1f9bf233dc`.
Extract separately and run `node v19metrics26.cjs` from the archive
root. The regenerated 22-run report matched results.txt after line-ending
normalization. The archived results.txt SHA-256 is
`be0e61f48a39671e44f642d8f9b2364e3c4aa67350215e2633b1eb6744ae5609`.
Use notes.md for ordering, counter units and limitations. Drivers
record the original private layout and are not release tools. Both
base images matched their originals by SHA-256. The 498 temporary
files totaling 2339175333 bytes were removed. Retain the compact
owner archives through the last dependent review. No guest media,
credentials or release dependency is required to recompute these tables.
