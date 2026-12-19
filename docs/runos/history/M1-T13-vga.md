# M1 T13 bounded MMIO and graphical boot

## Admission

S1 P1 39ec34624 after [T12](M1-T12-ide.md#s8-acceptance) and Td S5
77a5bc1fe. Owner authorized sequential M1 execution after T601. Use the
[VGA proposal](../history/M1-T16-display-proposal.md#candidate-sequence) and
[unchanged trial boundaries](../design/PERFORMANCE.md#vga-access-trials).
Windows x64, WHP, Standard PC SP2 OEM, one fixed disk in Overlay.
Preserve default SDK execution and the public Machine contract. No
timing override. No instructions or programs selected by site.

## Decision ledger

| Row | Owner and receiving step | Starting evidence and exit |
| --- | --- | --- |
| R1 | RunOS S1 | SDK observations below. Retain first-failure context, animation and independent kernel evidence. Recheck final transitions in S6. |
| R2 | RunOS and x86-nxvm S2 | [Independent vectors](../etc/m1-vga-access.md#independent-vga-workloads). Prove effects including latches, dirty state and pixels. |
| R3 | WHP S3 | Single and bounded replay. Historical 280507 to 38079 returns covers only matched subrange. Divergence unresolved. |
| R4 | WHP S4, Board T14 | Preserve first event, partial commit and restart. Store 19 displaced to 48 blocks adoption. T14 owns timing and wake costs. |
| R5 | WHP S5, short access T15 S1 | Prove translation, ordering and fallback. Verify identical Machine consumer. |
| R6 | T15 S2 WHP | Routed strings and exact restart. No REP acceleration in T13. |
| R7 | T16 display | Recheck scroll and capture. Do not infer linear speed from VGA. |
| R8 | T16 mapping | Plain direct mapping loses latch effects. Keep routed path. |
| R9 | T15 S3 WHP | Scalar ports and mixed barriers. No discarded device reads. |
| R10 | T15 S4 x86-nxvm | Device-side plane cost after execution changes. |
| R11 | RunOS S6 then each T exit | Paired boot, independent workload, serial delivery, seven checks, login and safe shutdown. |

## S1 SDK observations

Current 0.1.0018 Windows preview from T601 S17. SHA-256 before testing.

| Input | SHA-256 |
| --- | --- |
| runos.exe | 598fc75f02d1e8cbcf03dde1ca609889e78eed47f6f96749635fd6112c9221b2 |
| bios.bin | 4ee65f3d02c5e37c3c358618334de65c5b161fac6504aaacd39675eb4ecb80ca |
| vgabios-isavga.bin | 812a1ba3b1f5867089d90da22cff3253926cfe915f7c7cf58e267969cb512e47 |
| Graphical | aae11f11d3c4116235515349d13f7fd3970b04412c193cf0e985cfbff6f6dafe |
| Installed | dc76fd2f82efe94eb0aa2e1ff95e2f3f6ed25cb645eaa5ec5e861315b74f4231 |

Post-run digests match. Exact byte comparison differs only at offsets
295676–295677 (BOOT.INI directory size 218 vs 323) and 717734078–717734210
(menu content). Same WINNT path and timeout. Graphical defaults to
/fastdetect and has a second skip-logo entry. Installed defaults to
/fastdetect /NOGUIBOOT. Verified all five [prior packages](../etc/m1-vga-access.md)
against the recorded hashes. No experimental code in the preview.

### Separate observations

- Console, release. Boot selection at 4.5 s. VGA 12h at 10.735 s.
  Pauses at 12, 25 and 45 s sampled 0008:F7410B5B then twice F741118F.
  Stop at 55 s again F741118F. Active 53.893 s, guest 48.380 s, CPU
  96.8% of one core, no IDE DMA yet. Requested quit returned zero.
- Private desktop, release. Native harness in diagnostic capture mode.
  Text 720x400, then four 640x480 frames from about 20 to 65 s after
  mode-switch request. Consecutive pixel deltas 1264, 1530 and 1232,
  all confined to rows 416 through 425. No confirmed login. Pause and
  quit succeeded. 67.688 s wall, 68.656 s process CPU. No claim about
  guest shutdown from host quit.
- Independent observer. Linked the same current objects with wrappers
  around VP run, register submission and RunOS settlement. Both Overlay
  runs sent Enter at 4.5 s, paused and resumed at 35 s, requested quit
  at 38 s and exited zero. Counters start at first VP return. No SDK
  replacement. At 37 s graphical had 726811 VGA exits (668276 writes),
  2507 successful pending-interruption submissions and no linear mode.
  Between 18 and 22 s, 109156 VGA returns including 103948 writes and
  354 interrupt submissions. Sampled F741118D inside that span. The
  installed path first sampled linear at 17 s with 13581 VGA returns.
  It halted at 80069582 on request with 32804352 DMA bytes read and
  487424 written. Graphical stopped with both counts zero. No VP call
  failure observed. Submissions do not prove guest ISR completion.

### PIC and first failure

A separate diagnostic observed the primary PIC EOI port (20h commands
20h or 60h–67h), the next VGA return and writes to ATA command port
1F7h. From 18.016 to 37.016 s, vector 30h submissions rose 651 to
2324, EOI 795 to 2468 and VGA-after-EOI 670 to 2343. The sampled EOI
instruction was 80069A68. ATA command writes stayed at 2720. This is
evidence of guest interrupt service and recurring drawing, not proof
of loader progress, exact ISR pairing or IRET. Forced host halt is
not the explanation for that interval. No Machine error reproduced
during these bounded samples. Retain the report. If it recurs preserve
the first driver operation and status, VP reason, CS:EIP, GPA or port,
time and last frame before retry. Do not infer that shutdown is fixed.

## S1 acceptance

P2 89f41e6d3 recorded R1 observations. Accept the SDK diagnostic
boundary only. Long graphical boot is unresolved. Keep the missing
graphical login, reset, shutdown dialog and final paint on R11 in S6.
Use S2 to pin the identical workload denominator before any fast path.
No changes to production or test registrations. Original PE32+ WHP
preview and dependencies checked, existing verified release above
available for hand testing. Documentation checks only for Git delta.
Removed 25 scratch targets (16152113 bytes). Keep the five PNGs,
trace logs and diagnostic sources in build/t13s1 under RunOS ownership
through T13 for the final comparison. No private disk copies.

## S2 acceptance

After f846557da, R2 diagnostic reference on current RunOS archives.
Keep the existing DOS text, graphics.asm Chain-4 bands and VGA mode
12h checks qualified in S17. No production or registration changes.
Current PE32+ manual preview unchanged at the S1 hash.

- Prior video.c vector generator, 131072 cases. Both read modes, all
  four write modes, four logical ops, eight rotations, 16 plane masks,
  16 bit masks, two set/reset inputs. Independently checked compare,
  latches and destination planes at offsets 4095 and 4096. Added eight
  mode-1 copies after reads of each plane, planar or chained. Seed 3Bh
  plus 31 per plane. Check unchanged latches and changed dirty generation.
- From page19.c, SDK only. Four planes, unrolled, loop and read/write
  loop. Modes 0 and 2, interior lengths 0, 1, 38, with and without
  masked edges. Origins 3000 or 4080 plus 4096 per plane. Initialize
  byte i to (37i + floor(i/217)) modulo 256, CL to 29 + 13p.
  Read each final byte through all four maps in the guest. Compare
  each read and write to the model, all planes, latches and all
  640x480 pixel indices. Repeat with flat and paged execution.
- Initial model used callback GPA. Refined oracle checks order,
  direction and independent offsets, XOR 4096 in paged form. All 72
  passed. 3360 MMIO returns, 936 port returns and 3360 VGA operands
  per addressing regime. QPC totals 84.803 ms flat and 97.786 ms
  paged with diagnostics. Use only matched runs for gain. No whole
  guest extrapolation. Hold out seed 91h, lengths 7 and 33 and origin
  4093 before tuning. S3 must compare PTEs and registers with SDK.
- No eligibility for untested modes, aliasing, faults or events.
  Retain full drawing and independent throughput trials in S6. Removed
  extracted sources and three binaries. Retain local diagnostic sources
  and CSV in build/t13s2 through T13 under RunOS ownership.

## S3 acceptance

R3 after 1f99e15f0. Diagnostic only. Before considering any production
decoder, restrict the experiment to private code, one VP, flat protected
mode, known translations and initial state. Existing page19.c studies
unrolled MOV, INC/DEC and backward conditional control flow under these
assumptions. No general interpreter in Core. The historical instruction
window is not a guarantee of future stream bytes. No production eligibility
for branches, stack sources, debug, code changes, aliasing or unsupported
forms from this result. Defer their precise cuts to S4 and proofs to S5.

Expanded S2 paged checks using held-out seed 91h added to the data
and color, lengths 7 and 33, split origin 4093. Four methods per case.
240 invocations agreed on independent access order and direction,
planes, latches, pixels, seven registers including flags and 16 VGA
PTEs. Per method 6496 VGA operands and 1560 port exits.

| Method | MMIO exits | QPC ms |
| --- | ---: | ---: |
| SDK | 6496 | 191.256 |
| Single guarded access | 6496 | 228.096 |
| Up to 16 including loop | 1672 | 83.023 |
| Adjacent MOV only, cap 64 | 3816 | 159.694 |

Held-out subset 3136 operands. SDK 3136 returns in 89.126 ms, cap 16
728 in 35.775 ms. One-access replacement loses here. Loop diagnostic
2.30x across cases misses 5x. These include independent checks. No
boot claim. Keep SDK outside any separately qualified subset.

Reproduced both displaced events from the prior fault fixture in WHP.
IRQ and NMI due at 19 surfaced at 19 with SDK but 48 without the fence
(cap 32). The negative explicitly checks that mismatch. Block promotion.
S4 must match first exposed position and exception frames. Coordinator
removed both binaries. Retain CSV and local harness through T13 comparison.
No release input changes. Manual preview at the S1 digest. Windows and
RunOS document gates for the evidence-only change.

## S4 acceptance

R4 diagnostic boundary after 3fead71fc. Current WHP and video archive.
39 direct pairs and 35 synchronized worker pairs based on the verified
prior fault and signal cases. Added prefix comparisons of nine registers,
planes and latches before injection. Compare final registers, frame on
guest stack, planes and page accessed/dirty bits. Both IRQ and NMI
stop at 19 on both paths. Cuts 1, 7, 11, 16, 19, 31, 49, including
mask and source changes, code edits and trap flag. Retain page protection,
missing source, DR7 and crossing cases. No real-time claim from a
worker that rendezvoused at a known count.

The old probe returned failure before writing back a successful prefix.
Injected rejection before each of 51 individual writes in a diagnostic
variant. Commit the prefix to the rejected instruction, stop, compare
with SDK at that instruction, then explicitly resume on a new entry.
51 pairs matched RIP 104h, EDI C0FF5h plus committed count, prefix state,
final state and exactly 51 completed transfers. Only known zero-effect
rejection permits this experimental restart. Real device errors and
failed register commit are terminal, never replay an ambiguous effect.

Machine service_slice checks reset, refresh, HOLD and STOP GRANT.
service_once submits NMI and supplies the next deadline budget. Executor
refreshes mappings and interrupts before VP entry. Completion precedes
time publication. A continuation hidden inside the callback cannot
assume there is time left or that cancellation of a VP call stops host
code. S5 must preserve per-operand ownership and check real due time,
stop, interrupt, mapping and bus changes before advancing. Keep SDK
where proof is absent. Real completion and stop tests remain mandatory
for promotion. T14 owns timing policy. No time coalescing authorized
by this result. No changes to production inputs, manual preview at S1
digest. Removed three EXEs. Keep source and CSV in build/t13s4 through
T13 under RunOS ownership. Documentation gates cover evidence only.

## S5 acceptance

R5, Windows only. At 10 MHz QPC the first 800000 VGA exits were
offered 5685669 us total. VP return before SDK already took 110362730
ticks. Just 39 of 799999 retained budget after SDK. A same-service
batch cannot solve this without overrunning PIT deadlines. Of 737967
writes 735301 were byte MOV candidates. The next exit at the same site
occurred 650492 times among 656711 adjacent cases. Neither GvaValid nor
an exit length of two established the operand. The dry predictor saw
292360 candidates in 299999 observations, 290451 matching successors
and 1909 barriers. These are diagnostics, not eligibility rules.

### Bounded transfer

Keep one transfer per Machine call. After a real SDK store, accept a
protected flat indexed byte load, direct byte store, two increments,
decrement and taken short branch only with distinct register roles,
stable instruction bytes and no pending delivery, single step, active
breakpoints or management configuration. No ABI or Soft change.
Machine still owns each device access, time publication, stop and IRQ.
No module, address, palette or guest identity participates.

For non-PAE pages with established accessed and write dirty bits, ask
WHP separately for execute, write and read translation. Match the first
write GPA and page entries. Recheck paging entries and code each time.
Read fresh plain source memory. Stop on changed revision, interrupt,
page end, count exhaustion or after 15 extra transfers. All unsupported
forms return to hardware before effects. Failed device or register
completion invalidates execution without replay. No load shortcut.

### Evidence and exclusions

The exploratory translation cache reached SP2 at 40.375 s client wall.
An over-restricted candidate timed out at 122.344 s. A flat CS with
effective limit FFFFFFFF had attributes 409B. Validate the effective
limit independently of G. Earlier data-segment trials also showed valid
DS 23 and SS 10. After normalization a snapshot had 96448 continuations
and 150000 directory refusals. Added 4 MiB PSE proof while retaining
4 KiB cuts. Candidate GUI Overlay, 640x480 splash through the pinned
800x600 login, pause and exit, 27.203 s wall and 26.203125 CPU seconds.
Do not equate this single candidate with final release or desktop time.

Independent executor test with different registers and a nonidentity
mapping checked 32 ordered bytes, a data change, self-modified source
displacement and the final pointer. Diagnostic count 29 continuations,
VP at writes 1, 8 and 24. The scratch build initially defined NDEBUG
and failed strict compilation. Rebuilt with assertions enabled.
Replay of joint-research.zip, filtered complete runs with end in
(190000,740000), reproduced the reference hash for c1, c3 and s7.
The first c7 difference at index 10828 is address 688709, length 10,
checksum 7553647162128087443 versus 4263163191743461347. The aggregate
cannot name a first byte or prove causation. Keep the differing short
read path excluded and hand operation-level tracing to T15.

### Windows delivery

- Baseline 09a58d73c, the accepted S18 delivery. Shared WHP scope via
  x86-nxvm selected six historical PCs and RunOS, excluding MyNES and
  MyRaidenII. The owner graph also selects Soft-only receivers through
  that edge. It still overstates the technical dependency. Keep this
  release-set cost visible. No manual exclusions or unrelated changes.
- Build run-67497730-2c44-40e6-bcee-f5ac003092b6 in 161.058 s including
  147.806 s build. Publish run-281207d6-a577-437d-99ee-0dd4694715fb in
  11.041 s. Test run-6f2471cc-a3c8-46e1-a600-63a9b29fa641 in 320.319 s.
  135 batches, 1208 scheduled tests and 18 equivalent credits. All passed,
  including both WHP executor suites, the same Board and Machine object
  links, MyOB300 and MyPC110 desktops and all 20 RunOS integrations.
  SP2 CTest 25.24 s uses installed Overlay, not the GUI timed pair.
- Checked all 16 installed hashes and eight exact ac7526e3 trees.
  PE32+ WHP 0.1.0018 preview with WinHvPlatform and WinHvEmulation,
  SHA-256 ffde5279643547ddf2a1df031d0b11dc6c5978dd78474ac2c59da502e8cd816d.
  Coordinator removes S5 binary scratch after process exit. Retain small
  source, logs and PNG evidence through T13. S6 owns release pairs,
  independent benefit and remaining guest lifecycle checks.

P2 8c8d14429, P3 144687b3e and P4 c6301f86e pushed and checked against master.

## S6 acceptance

### Release observations and regression

S5 preview on a private desktop, GUI and installed Overlay with
identical menu handling. From launch in ms, measured outside RunOS.
The first capture is the first window after CAF. Poll every 200 ms
plus capture cost. The client span includes pause, quit and readback.

| Order | First | 800x600 | Login | First to login | Client | CPU us |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| GUI | 2719 | 25438 | 26907 | 24188 | 27016 | 25390625 |
| Installed | 2094 | 15219 | 16532 | 14438 | 16641 | 11687500 |
| Installed | 1906 | 14672 | 15734 | 13828 | 15859 | 11359375 |
| GUI | 1953 | 24531 | 25828 | 23875 | 25938 | 25812500 |

Paired medians 24.032 and 14.133 s. The extra 9.899 s misses 5 s.
Both GUI passes drew the logo, moved the band at rows 416 to 425 and
advanced progress down to row 444. In a separate lifecycle session
the guest authenticated, drew Getting Started, accepted Alt+F4 and
Ctrl+Esc, opened Shut Down, saved settings and restarted to NTLDR in
the same process. GUI boot returned to the exact login. Options and
Shut Down reached the complete safe power-off message. The window
changed from 800x600 to 640x480 at sample 23, complete paint at 30.
Delta 4.133 s with about 0.52 s resolution, missing 3 s. Host paused
and exited normally. DOS 6.22 Overlay started WINNT and displayed
the source path prompt before any confirmation. No guest media edits.

Replayed SDK and production store helper against four independent
drawing forms. 160 pairs matched in access sequence, planes, latches,
640x480 pixel indices, seven observed registers and VGA PTEs. Include
the S3 withheld seed, page edge, count and mask cases. The additional
indexed form copies (29i + seed + 13) modulo 256 from RAM. In paged
mode 1744 operations needed 616 MMIO exits. The indexed span including
port work fell from 54.458 to 29.735 ms. But ordinary paged stores and
read-modify-write rose from 147.189 to 177.318 ms. They requested VP
state even when the available bytes contradicted a continuation.

P2 a07abf0a1 expanded scope. A four-byte or longer exit window can
disprove the next two increments. It cannot grant a transfer. Short
windows take the original proof. No decode based on OS or address.
The remaining checks still re-read mapped instructions. Focused replay
of 60 paged pairs retained exact results. Times include diagnostic work.

| Form | Operations | Extra proof attempts | MMIO returns | SDK ms | Revised ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Scalar loop | 1744 | 0 | 1744 | 60.031 | 63.200 |
| Read-modify-write | 3008 | 0 | 3008 | 95.222 | 93.032 |
| Indexed | 1744 | 136 | 616 | 60.350 | 30.758 |

Miss cost combined 155.253 versus 156.232 ms. No speedup claimed.
The indexed gain is 1.96x in this fixture, below 5x and not an
identical S1 whole-system trace. No guest speed inferred from QPC.

### Final pin

S6 P3 through P5. Build run-89ad13eb-f2df-4cea-a6c9-03842080f4e0
87.839 s including 72.689 s build. Reused all 12 configurations.
Publish run-4ea9c059-4e32-4f46-8b9b-e0f5361f01d2 in 10.637 s.
Test run-2a7f8902-9916-497b-9330-78772604deb7 in 343.537 s. Same S5
scope from c6301f86e. 1208 executions, 18 equivalent, 135 batches
and all 20 RunOS integrations passed. All 16 installed hashes verified.
The other four formal receivers remain unchanged. Eight frozen tree
hashes match ac7526e3. Preview SHA-256
a5a42728181f6f9f71a9739e0ce2d1214d9c12ec175a9b5c6920f11cd58c5f98.

| Order | First | 800x600 | Login | First to login | Client | CPU us |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| GUI | 2781 | 22578 | 24063 | 21282 | 24156 | 22546875 |
| Installed | 1797 | 14078 | 15563 | 13766 | 15672 | 10890625 |
| Installed | 1765 | 14312 | 15594 | 13829 | 15687 | 10859375 |
| GUI | 1828 | 20828 | 22109 | 20281 | 22234 | 21281250 |

Both animations moved. First capture to login 20.782 versus
13.798 s. Launch to login 23.086 versus 15.579 s. The paired overhead
6.984 s remains above the 5 s challenge. Only two pairs, no sustained
throughput or scheduler claim.

Separate final-pin authentication, desktop, Start, shutdown and
pause/exit passed. First 640x480 sample 8 to final 15 took 4.100 s.
A transient green frame appears at handoff on both versions. The
complete BGRA frame matched S5 byte for byte. T16 should attribute
the transition at the device, capture and paint boundaries. Setup
and in-process OS restart evidence above belongs to S5. The final
pin also passed the registered native reset and DOS graphics gates.
Outer snapshots cannot establish exact VP residency, mapping costs
or clock debt. Use the isolated S1 to S5 traces for their own scopes
only. No paired SDK release throughput claim.

### Seven gates and ownership

1. Reject only unsupported architectural states before device effects.
   No retries after commit or extra verification in ordinary reads.
2. Machine retains arbitration and timing. WHP owns pending proof, the
   video component owns latches. No App or Board selects a backend.
3. One continuation record per VP. No shared mutable grants, copied
   VGA model, duplicated production dispatcher or public extension.
4. Bound the control path to one write and 15 successors. Separate
   instruction checks, paging, stale evidence and register commit.
5. Rechecked CF preservation, DEC parity, direction, low-byte widths,
   distinct operands, PSE boundaries, pending events and re-entry.
6. Keep the delivery and performance tables separate. Short reads,
   unbounded batching and averaged-out deadlines are not accepted.
7. Executor fixture in the matching test tree exercises live writes
   and invalidation. Independent and aggregate contracts use actual
   receipts. Do not repeat Windows delivery for documentation.

Board refresh, deadline debt and wait precision transfer to T14.
Short forms and the unresolved c7 checksum transfer to T15. Paint and
scroll workload remain T16. Preserve separate CPU, UI and release
measurements. The original Machine error was not reproduced. Collect
first-failure context as specified in S1 if it recurs.

Coordinator removed temporary executables, firmware copies, INIs
and raw frames after exit. Retain small local PNGs, logs, probes
and receipts under build/t13s1 through t13s6 for T14 through T16
comparisons. Revisit at the M1 review. Original media, caches and
side-session archives unchanged.

P3 d818dfe99, P4 017106cfb, P5 e89a6e984 pushed and verified against master.
