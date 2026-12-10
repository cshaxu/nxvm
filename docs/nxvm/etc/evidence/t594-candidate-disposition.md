# T594 optimization disposition

## S18 periodic device calculation

[Research](t594-s18-device-calculation-research.md) selects one RTC shift-based
rate representation: +15/-17 projected production lines, no new state/API,
both widths equivalent across the finite register/phase/advance matrix.
No-PGO periodic-query cycles improve; this is not a desktop speed claim.
S19 [implements and qualifies](t594-s19-rtc-periodic-release.md) this exact
candidate, with source +15/-17, no test-source growth, complete dual-width
unit/integration receiving and sixteen releases. No new desktop speed claim
is made. KBC cross-call snapshots and combining physical
geometry masks with route proofs are not selected; their distinct live-state
and invalidation meanings remain explicit.

## S17 integrated primary classifier

The S16 selected hybrid is implemented in the sole primary-shape classifier.
[Qualification](t594-s17-primary-timing-classification.md) retains early IMUL/MOV
and all rejection writes, with production +35/-33 and no test-source growth.
Both widths pass full unit/integration groups and all sixteen artifacts are
published. Native icon-phase CPU/cycles improve in one pair, while cumulative
wall time increases; no uniform Windows speed claim or latency closure follows.
The other S16 dispositions remain unchanged.

## S16 remaining desktop research

The [current desktop study](t594-s16-desktop-execution-research.md) selects
primary timing classification for S17: retain early IMUL/MOV tests and switch
the remaining disjoint opcode families. Both host widths pass 3,801,088
reference/candidate cases. The no-PGO mixed classifier decreases cycles,
but x86 MOV is 2.79% higher; all results are retained rather than claiming a
uniform improvement. No production or artifact is changed by S16.

The full-switch draft is superseded. Cross-call KBC snapshots, blanket
deadline caching, ordinary data-lane batching and checkpoint removal remain
unadmitted because their observable-state proofs are missing. Nonpaging
memory bypass already exists. Video throttling and App-specific shortcuts
are rejected as responses to the measured execution cost. These decisions
do not replace the earlier delivered work or close the latency objective.

The execution target remains the original T594 target. An accepted
simplification moves into one coherent batch when existing contracts and
relevant workloads support it. A dry run or staged patch does not count
as delivered source. P8 (`78ceeedc2`) is the baseline for the follow-up
comparison.

## Published before the cumulative batch

- S2 shipped timing-prefix boundary reuse, the guarded plain-page proof
  for writes, unused provider-conversion removal and refresh reuse.
- S3 shipped owner-local 8042 snapshot reuse and RTC arithmetic.
- S4 shipped raw-route lower bound, replacement ordering and the exact
  identity clock conversion.
- S5 shipped per-Machine decoded page geometry reuse.
- S6 shipped the chip-owned nearest PIT deadline aggregate.
- S7 P1–P4 shipped exact dynamic System Card range coverage at 8f0dfd357.

See the [task history](../../history/M5-T594-x86-execution-latency.md).

## Cumulative S7 delivery

The batch contains clipped address decode, idle DMA and absent storage
dispatch, smaller rational-clock state, the compact 8042/keyboard repeat
snapshot, on-demand CPU formula observations and removal of repeated
timing-result initialization. The 24-byte clock control and older
8042 layout-only trial are superseded. The source delta is recorded in
the [cumulative review](t594-s7-cumulative-reductions.md). The [verified receipt](t594-s7-cumulative-results.json) records the
full publication, test and performance evidence.

## Five changes screened after P8

| Change | Decision and evidence |
| --- | --- |
| 486SX prior stack dependency | Isolate from the rejected batch before publication. The mask proof covers 262,144 cases. The CPU-only mix improves on both widths and real PC110 firmware is within 1% on both. |
| Rational-clock narrow bound first | The bound-order patch stays out of this release. Two million arithmetic cases per width agree. The separate rational-clock state reduction was already published. |
| Machine CPU bus reset fallback | Preserve the narrow reset-read evidence separately from the rejected batch. Only the raw reset fetch needs the unsupported-to-backing retry. Immutable ROM, inspection and transaction tests pass on both widths. The unrelated transaction-deferral variant is closed. |
| EGA unchanged field phase | Exclude this guard from the PIT release. Equal field phases make the existing XOR zero, and the focused video and Compaq status tests passed. The distinct EGA narrow raster advance already shipped. |
| MyOB300 System Card query fragments | The matrix agreed, but the implementation is superseded by the exact-range query below. The bulk transfer and forced-inline forms are closed. |

The original five-change patch applied to P8 and touched six production
files (+42/-31) and two
manifests (+5/-5). The manifest delta covers only changed files. Strict compiler
syntax checks and 11 targeted tests passed per width. The two initial x86
PGO cold-DOS pairs showed a +22% and +5% elapsed change with approximately
+1% worker CPU per retirement in each pair. A subsequent instrumented pair
changed the direction of the elapsed result (4.478 to 3.819 seconds), while
worker cycles per retirement rose 2.24%. The 95th-percentile Core interval
decreased from 15.11 to 6.65 ms in that pair. Interval lengths alone do not
identify whether a worker was descheduled or waiting. The fixed firmware
trace agreed across the pair. These PGO runs are secondary release evidence.
The primary decision uses matched Release builds before PGO training.

### Primary comparison before PGO

Both sides used the current Release Ninja graph with the same GCC and LTO.
The two members normally compiled with PGO (`cpu_instructions.c` and
`memory.c`) were replaced in both arms with objects compiled without
profile flags. The baseline was P8, and the candidate applied all five
changes. The linked probes used the same host logical processor, DOS input
and existing observer. The pair order was reversed between host widths.

| Metric | x64 P8 to candidate | x86 P8 to candidate |
| --- | ---: | ---: |
| Fixed firmware, seconds | 2.754 to 2.748 | 3.817 to 3.814 |
| DOS prompt, seconds | 46.136 to 44.594 | 61.657 to 54.572 |
| First DIR to prompt, seconds | 3.400 to 3.662 (+7.7%) | 4.763 to 4.393 (-7.8%) |
| DIR worker CPU per retirement, ns | 860.3 to 918.0 (+6.7%) | 1189.1 to 1168.6 (-1.7%) |

All four arms completed DOS, input echo and pause. The fixed firmware run
matched exactly at 2,000,000 instructions, 12,429,020 guest ticks, PC E4FD5
and trace `4b81a34b5fd72b2a`. DOS retirement counts varied by less than 1%
within a pair. The x64 cost difference requires isolation before releasing
the entire batch. One pair per width cannot establish a repeatable regression
or attribute it to an individual change. The x64 no-PGO disassembly does
confirm that ordinary routed reads drop the redundant status comparison
and that the new clock routine drops its callee-saved register spill. The
original clock state reduction remains published as part of P8.

No-PGO receiving receipt SHA-256:
`da27d0b137965aebe6fe744d32c6c4487d5acb83d593643769952939a07903e7`.
PGO interval summary SHA-256:
`ae19398ff5f5a67f6951cd38a1b2ae3aae10be8ff92454b6041ea8e67357b9da`.

### Split receiver and exact System Card query

The next x64 no-PGO runs reused the CPU, Machine, video and board archives
from the primary comparison. Testing the CPU/Machine changes alone gave
3.836 s to first DIR and 920.5 ns worker CPU per retirement. Testing only
EGA and the card fragment scan gave 4.447 s and 990.6 ns. Both reached the
same fixed firmware checkpoint. The grouped runs do not assign the cost
difference to one file. LTO disassembly does show that the fragment scan
increased the card read callback's body from 656 to 688 bytes even though
its byte delivery remained unchanged.

Replace the fragment-scan draft with the exact registered-range query.
Core checks that each request fits the selected route before invoking its
query. Each legacy lease covers a maximal run of claimed pages, including
open-bus attribute bytes. Register writes and board reset synchronously
reindex that coverage before execution resumes. Reuse this proof in the
private card callback. The high common aperture still checks the image's
actual length. Reads retain their original transfer, and ignored writes
use the same query. The App delta is +6/-2 in one file.

The stock and new callbacks matched 4,186 actual Machine cases per width
for reads, writes and route results, including holes, overlap, odd attribute
bytes, reset and the high aperture. Digest `d0644d24913fdef0`. The pinned
no-PGO fixed-traffic probe ran identical 4- and 8-byte legacy requests:

| Case | x64 cycles/call | x86 cycles/call |
| --- | ---: | ---: |
| Query | 27.19 to 17.52 | 34.18 to 27.63 |
| Read | 74.43 to 66.72 | 92.00 to 87.80 |

This establishes a local reduction. In the release-library receiving run,
x64 reached DOS in 34.112 s and DIR in 2.789 s. x86 reached DOS in 45.347 s
and DIR in 3.914 s. Both reached the original fixed firmware checkpoint
and passed key echo and pause. These single-arm release measurements do not
isolate a whole-machine speedup. Both widths still exceed the 1 s DIR budget.
All 16 release identities were verified. Each architecture passed 717 unit
and 48 integration tests against its full registered set, with no skips.
The [release receipt](t594-s7-card-exact-release-results.json) records test
log and executable hashes. The page-fragment patch is superseded. CPU,
clock and EGA experiments remain separate from this source change.
Split receipt SHA-256:
`cf091e3a7ceada6074539ba9845fc8fa72e6e686f34cb953235115cc0e91e404`.

### CPU access observation owner experiment

The CPU currently initializes per-instruction access counters individually
and copies the same 19 fields into and out of a second layout for nested
entries. The isolated candidate gives those fields one private type and uses
the existing snapshot boundary to save, clear and restore the group. It
adds no per-instruction state, and the instruction object size and old-CPU
checkpoint offset are unchanged on both widths. The production draft is
+156/-247 across four files. Six existing fixtures have reference-only
changes (+149/-149), and all six pass on each width.

The no-PGO CPU-only probe reused the same guest loop on each pair. All arms
retired exactly one million instructions, reached the same register result
and preserved the same guest ticks within each profile. Four interleaved
samples per arm on one logical processor:

| Profile | x64 worker cycles/retirement | x86 worker cycles/retirement |
| --- | ---: | ---: |
| Am386SXLV | 521.06 to 483.83 (-7.15%) | 634.76 to 628.49 (-0.99%) |
| 80486SX | 458.91 to 443.22 (-3.42%) | 753.60 to 650.42 (-13.69%) |

These samples ran while release qualification was active elsewhere and
do not establish whole-machine gains. The emitted x86 block has a short
zeroing loop, so its smaller static instruction count is insufficient
evidence by itself. After the release tests exited, the real-firmware
comparison used the same current board and no-PGO Machine. Only the CPU
archive differed. Every arm matched 2,000,000 retirements, 12,429,020 guest
ticks, PC E4FD5 and trace `4b81a34b5fd72b2a`. Over two alternating pairs per
architecture, median host process CPU was 2.172 to 2.227 s (+2.52%) on x64
and 2.875 to 2.828 s (-1.63%) on x86. The x64 CPU increase came from one
sample. The private-type cleanup needs separate x64 cost attribution. It
remains outside the System Card and PIT releases.

CPU comparison receipt SHA-256:
`df13b83aecfd743625cf1a07124df44198fd54ba8860b84d715eb910158b6899`.
Firmware comparison receipt SHA-256:
`34944285a75ab326c1353e8172ac22db66c3c53c3310e46d2003165073fbdbd6`.

### EGA narrow raster advance

The chip computes the same field count and raster remainder with a single
narrow dividend when the elapsed ticks and current phase fit. Larger
advances retain quotient/remainder decomposition. IRQ checks and generation
publication retain their existing inputs and behavior. No new state or
interface is needed. The production delta is +17/-6 in `video.c`.

For a raster period `P`, split elapsed ticks as `qP + s` and normalize
the current phase to `r < P`. Advancing by eight dots per tick gives
`(r + 8s) % P` as the remainder and `8q + (r + 8s) / P` fields.
Only the low five field bits are retained, so the wide path may reduce
`q` modulo 32 before multiplying. The narrow bound proves the direct
sum `r + 8 * elapsed_ticks` fits before it is cast or formed.
Display mode changes can reduce `P`, so the phase normalization keeps
its existing fallback for a phase outside the current period.

On matching no-PGO Release probes, 12 million EGA advances consumed 8.48%
fewer worker cycles on x64 and 42.59% fewer on x86. Both hosts passed the
existing video and Compaq status contracts. The matched check also covered
229,376 advances at the narrow threshold and near the maximum 64-bit interval,
with identical phase, IRQ and generation digest `8739136304555124410`.
The CGA control did not show a regression.

With the default NXVM guest BIOS and the existing board wiring, equal fixed
work took 1.682 to 1.681 s on x64 and 2.328 to 2.253 s on x86. Both arms and
host widths reached the same 2,000,000 instructions, elapsed ticks and
display checkpoint. Only the video archive differed. This qualifies the
EGA change for full release verification. It does not imply any measured
speedup for the MyOB300 F65536 display or its DOS command response.

## Closed experiments

| Family | Disposition |
| --- | --- |
| Immutable ROM page shortcut and separated RAM entry | Close the existing patches. Real DOS improved in some arms, but the prototypes either regress ordinary RAM, depend on a compiler directive, or lack a proof for moved and overlapping aliases. Preserve geometric eligibility as a possible future design input, with dynamic provider decisions and ordinary RAM performance as required receivers. |
| Terminal route result, early cache-fill proof, partial-claim rank | Reject these tested bodies. In strict x86 PGO the isolated precheck added 8.47% cycles and the terminal consolidation 3.85% on cache fill. Combined figures were unstable. Removing the rank guard increased DIR worker CPU on both widths in its paired run. The clipped-decode fix is independent and stays in the active batch. |
| Opcode table profile binding and CPU reset-address cutoff | Close the measured versions. Isolated short runs looked useful, but strict-PGO neutral ROM added roughly 4% thread cycles to each arm and owner-only also hurt ordinary RAM. The separate Machine reset fallback also stayed out after the isolated comparison below. |
| CPU bus timing eligibility and transaction deferral | Close the tested variants. The mixed strict-PGO and PC110 receiving checks did not support adopting the extra call-path changes. |
| Prefetch range, first opcode, record copying and lexical preview | Keep current behavior. A queue-hit witness requires rewriting a byte previously recorded by backing fallback. The proposed first-byte shortcut and alternate prefetch and preview forms add control flow or fail to improve both hosts. On-demand formula preview in the active batch uses the existing observer boundary. |
| Completed-observation fill, string/ALU timing temporaries and write-snoop range | Close the measured forms. Ordinary RAM regressions occurred on the observation and string cases; ALU follow-ons did not improve the string arm, and narrowing the write-snoop arithmetic did not help. Keep the selected timing initialization cleanup, which is independent. |
| PIT/RTC zero-tick Board guards | Reject the current guards. On real PC110 x86 firmware each guard was slower in at least five of six aligned groups; RTC alone was 4.43% slower. Preserve the separately shipped PIT deadline aggregate. |
| PIC delay mask and PIC priority cutoff | Reject both current bodies. The delay mask raised paired DIR worker CPU on both widths and the priority shortcut repeatedly raised x64 cost. |
| Scheduler relative deadlines and output-pointer variants | Close the tested variants. The relative collector regressed x86 in its focused screen. The best output-pointer arm preserved 720 cases per width but the DOS pair moved wall time and worker CPU in opposite directions on each width, with x64 worker CPU higher. The current scheduler remains the owner. |
| Board deadline minimum and unconfigured HDC | Keep the existing deadline traversal. The candidate skipped positive clock conversions once one source tick was known and bypassed the unconfigured HDC. The matching no-PGO MyOB300 firmware run changed CPU time by +1.78% on x64 and -1.61% on x86 with an equal trace. The narrow EGA advance is independent. |
| Ordinary RAM read frame split | Close this draft. The synthetic receiver used fewer cycles, but the matched MyOB300 firmware x64 follow-up used 2.46% more host CPU, with five of six pairs slower. x86 used 3.39% less. The stock-only text placement control showed up to 4.78% variation on a separate x64 ModRM loop. |
| Timeline empty ablation and compiler-forced cold dispatch | Keep the existing single heap owner. The first is a diagnostic that omits event behavior; the second adds a compiler directive and helper for mixed, small results. |
| Wider clock product, cast-only clock edit and EGA phase arithmetic | Close these variants. The cast leaves the instructions identical, the wider path was unused by the measured workload, and the EGA phase draft did not improve upon the guard. |

Counter instrumentation, disassembly, receipt checks, benchmark arms and
superseded combinations are evidence for these rows. They are not open
implementation items. The initial S7 inventory contained 53 patch files
including older revisions and combined forms. P12 shipped the exact App
card query. P13–P16 shipped the EGA narrow advance and its product receivers.

### PIT count ownership and Core split

The primary comparison uses the same Release GCC and LTO settings with no
PGO, a pinned host processor, the same disposable DOS disk and the same
guest observer. The experiment changes only the selected archives. The
two-million-instruction firmware checkpoint matches in all arms at
12,429,020 guest ticks, PC E4FD5 and trace `4b81a34b5fd72b2a`.

| Host and arm | DOS prompt (s) | First DIR (s) | DIR worker CPU per retirement (ns) |
| --- | ---: | ---: | ---: |
| x64 baseline | 43.388 | 3.423 | 886.9 |
| x64 PIT only | 41.377 | 3.321 | 882.5 |
| x64 Core batch only | 47.463 | 3.509 | 915.7 |
| x64 Core batch and PIT | 42.069 | 3.345 | 939.4 |
| x86 baseline | 54.298 | 4.447 | 1178.1 |
| x86 PIT only | 57.695 | 4.200 | 1140.1 |

The first combined pair had longer `DIR` wall time on both widths, from
3.461 to 4.369 s on x64 and 4.179 to 4.939 s on x86. The x64 repeat reversed
the wall-time direction but again raised worker CPU per retirement, by
5.9% versus 6.5% in the first pair. The x64 Core-only arm also raised it by
3.3%. Exclude the Core batch and the joint patch from this release. The
batch comprises the CPU access owner, 486SX stack dependency, narrow clock
bound and reset-read fallback. The combined experiment
does not identify which change caused the additional cost. The clock
state reduction and EGA narrow advance already shipped independently.

Select PIT alone for qualification. The existing `remaining[]` owns the
running count. Encode it on read or latch instead of updating a redundant
encoded count during advancement. The private patch is +3/-23 across two
files. Four existing chip tests pass on each host width and the exact
probe agrees over 7,875,000 ticks, including binary and BCD counts, readback,
deadline and ordered OUT observations. The probe uses 17.14%/14.82% fewer
worker cycles for x64/x86 binary counting and 37.67%/42.49% fewer for BCD.
The paired DOS samples are receiving checks. The x86 boot was longer even
though boot worker CPU was slightly lower, so they do not establish a boot
speedup. Input and pause passed in all arms.

The no-PGO receipt hashes are `131b3c7c45850911033b5e904f68fa851b90c69df3c3ff79b6e80ce461e2e9ba`
(first combined), `72facb4f894783c4c142d7f5ce8e412489b16a181b8890804169ebd590403e5e`
(x64 split) and `38946244592a5e3d69b15172e6259125431cdaf0225be795f3980fff325cf8ef`
(x86 split). PGO qualification follows the source decision and is not used
to establish the underlying change's performance.

### PGO on the selected PIT source

For this second comparison, each pair uses identical probe and App objects,
and the same archives except the CPU instruction and Machine memory archives
that carry the existing GCC profile flags. The fixed guest checkpoints match
on both widths. On x64, PGO changes the DOS prompt from 44.565 to 35.535 s
and first DIR from 3.742 to 2.714 s. On x86, the corresponding results are
52.472 to 45.800 s and 4.352 to 3.735 s. The pair order is reversed on x86.
These are single paired runs. The published configuration still exceeds
the one-second DIR goal on both widths. The [PIT release receipt](t594-s7-pit-count-owner-release-results.json)
records the separate PGO comparison, test inventories and executable hashes.

### Core split against the released PIT baseline

The reference is `a8c8950c1` with PGO disabled. The scope changes at most
one archive per arm. Both host widths use the same Release GCC and LTO
flags, host logical processor and guest inputs. Each arm reaches two
million retirements, 12,429,020 guest ticks, PC E4FD5 and trace
`4b81a34b5fd72b2a`. The host process CPU medians below use two runs per arm
in forward and reverse order. Trace capture is a separate run.

| Isolated edit | x64 CPU s | x86 CPU s |
| --- | ---: | ---: |
| Baseline | 2.219 | 2.836 |
| Rational-clock bound order | 2.219 | 2.945 |
| Machine reset-read fallback | 2.258 | 2.867 |
| 486SX stack dependency | 2.180 | 2.828 |
| CPU instruction-access counter owner | 2.203 | 2.844 |

The clock comparator change raises the x86 CPU median by 3.86% here,
opposite to its earlier baseline. Both the comparator and fallback changes
stay out of this batch. The clock's published state reduction is independent.
The two CPU changes proceed to the DOS check because the short receiver
does not show a material change. The 486SX branch is exercised directly
by the existing nominal timing and PC110 firmware results, not by the
Am386SXLV OmniBook CPU.

The no-PGO DOS run changes only the CPU archive, combining the counter
owner and stack dependency edits. It holds the other 40 archive inputs
identical and preserves the fixed firmware checkpoint on each arm.

| Width | First DIR baseline to CPU batch (s) | DIR worker CPU baseline to batch (s) | Retirements baseline to batch |
| --- | ---: | ---: | ---: |
| x64 | 3.700 to 3.647 | 2.953125 to 3.078125 | 3,309,568 to 3,293,184 |
| x86 | 4.150 to 4.435 | 3.578125 to 3.843750 | 3,309,568 to 3,309,568 |

Worker CPU per retirement rises 4.75% on x64 and 7.42% on x86. The
x64 wall improvement coincides with higher CPU cost, consistent in direction
with the earlier x64 Core experiments. Exclude the joint CPU patch. Use the
isolated CPU-counter and 486SX results for any narrower admission. Boot,
key echo and pause completed on both widths. These were representative
checks and did not require rebuilding the full test inventory.

Receipt hashes are `f91ddddb19ba8b6394fc48387b7edc6a1dedef1c23e05666093aa53c7151f8eb`
(fixed screen) and `a869814bf44e6a71362d54dc28f6d07b5485aaabfe5191bf1a4202eaea25ca7b`
(CPU-only DOS).

The follow-up compares the CPU access-counter owner alone with the same
release. All other archives are byte-identical within each pair. First
DIR changes from 3.349 to 3.252 s on x64 and 4.414 to 4.274 s on x86.
Worker CPU per retirement changes by +2.27% and -5.15%, respectively.
The fixed firmware checkpoint is identical and both widths complete key
echo and pause. A single pair does not establish a general speedup.
Select this private ownership cleanup for release qualification. It
removes 91 production lines and leaves the externally visible timing
and diagnostic contracts intact. The 486SX optimization stays outside
this release pending an isolated adverse-receiver comparison.

No-PGO owner-only DOS receipt SHA-256:
`d1305f85d007bd61eb396ec1ef9e829557dd5dfb44b51c9ba0d84b245ec1c149`.

The first paired PGO receiving run was slower in both host widths. The
same x64 candidate hash took 3.624 s in that pair and 2.632 s on its next
run, with the same fixed trace. Separate the repeated comparison of the
two verified binaries from the profile-swap experiment. GCC's old and new
Memory profiles have identical function, CFG and arc counters in both
widths. Only the file stamp and three pointer-value OR counters changed.
Memory resolver/read code sizes are unchanged between the PGO release
builds, while the x64 CPU `ExecBoundary` grows from 688 to 944 bytes.
Its ordinary path still uses vector stores, and a separate branch uses
`rep stos`. On x86 `ExecBoundary` shrinks from 1,440 to 1,088 bytes.
These disassembly differences do not establish the cause of the elapsed
variation or by themselves warrant a compiler option change.

The balanced exact-binary x64 recheck gives 2.979 and 3.005 s for the
previous release, and 2.650 and 2.680 s for the candidate. The x86 recheck
gives 4.078 to 3.957 s, with DIR worker CPU time 3.468750 to 3.406250 s.
The adverse first pair is preserved in the release receipt. Its direction
did not repeat in the exact-binary comparison. Variants that used the old
Memory profile or an unprofiled CPU gave no consistent reason to change
the release profile policy. Publish the original fully qualified candidate
with the trained profiles. The paired PGO tests qualify delivery, while
the no-PGO runs above govern the source decision. Both widths still need
substantial work to reach one second.

### Current no-PGO guest sampling

Sample the existing no-PGO `a8c8950c1` probes on the same host logical
processor, once per width. Both boots reach DOS, VER, DIR, ten key echoes
and pause. The sampler reads the running worker's instruction pointer.
Symbol attribution counts the containing symbol for inlined work. The
DIR window is observed from the flushed guest-probe markers and omits
100 ms at each end to bound polling uncertainty.

| Width | Full-run samples | Inner DIR samples | Route resolve + routed read + Machine bus read in DIR |
| --- | ---: | ---: | ---: |
| x64 | 2,958 | 247 | 31 (12.6%) |
| x86 | 3,851 | 297 | 44 (14.8%) |

These are point samples rather than inclusive or exclusive cycle counts.
Sampling perturbs elapsed time. Neither sampled wall time is used to
accept a performance change. Scheduler, CPU dispatch and timing are also
visible on both widths, so the three memory functions alone cannot account
for the full latency gap.

Profile receipt SHA-256:
`e06b49d8226b9658fe8c15d717458f4523ed3b2b16b6229ed62df5e032b56d37`.

### Remove redundant internal resolver validation

The candidate moves validation of externally supplied values to the
existing query, read and write boundaries. All private resolver callers
already supply non-null output storage, a known access kind or a validated
one, and either a literal or a comparison for failure notification. The
ordinary page path retains its prior treatment of the CPU-access argument.
The source patch is +8/-11 in `memory.c`. It adds no state or path.

In four alternating no-PGO pairs per width, with the same fixed firmware
checkpoint in every arm, the host process CPU median changes from 2.2188
to 2.2891 s on x64 (+3.17%) and 2.8750 to 2.9688 s on x86 (+3.26%). The
changed code neither reduces the candidate-provider list nor skips a
dynamic provider query. The baseline compiler already peels the resolver
validation away from the shared body at the hot read call. Both emitted
resolver bodies have the same size and static branch count within each
width. In the x86 linked read caller the variant grows from 2,880 to 2,960
bytes including alignment, and its stack frame grows from 112 to 120
bytes. The x64 read body shrinks and its placement changes. These are
measured code generation changes, not an attribution of all host cycles.
Close this version. No further guest boot or all-product tests are needed
to reject a draft that already loses the matched fixed-work screen.

Comparison receipt SHA-256:
`6d376f57a22164b93ecce58d4e67ecc3e594a48018145048ddbef75d8df4dc35`.

### Store byte offsets for ranked memory providers

The current sampler also found concentrations on both widths at the ranked
provider lookup and the following flag test. The scratch design replaces the
existing eight-bit provider indices with sixteen-bit byte offsets. It
computes offsets in the same rebuild, keeps the same rank order and mask
bits, and leaves provider decisions live. Offsets remain relative to the
owning allocation, so relocating it does not leave pointers in the rank
array. With a limit of 64 providers, the array grows by 64 bytes. A
compile-time bound covers the maximum offset. Both scratch Machine
archives link successfully. The x86 resolver drops the two multiplies for
ranked lookups and retains the separate multiplication on the raw path.
Both widths match the two-million-instruction firmware trace and pass the
existing immutable-ROM/prefetch boundary, provider growth and priority,
memory inspection, and ROM route transaction tests. With the selected CPU
cleanup as the no-PGO baseline, four paired firmware samples per width give
CPU medians of 2.203 to 2.219 s on x64 (+0.71%) and 2.883 to 2.844 s on x86
(-1.36%). Wall medians decrease by 1.32% and 0.78%, respectively.

One no-PGO MyOB300 DOS pair per width tests the actual firmware, board,
System Card and `DIR` path. Within each pair, only the X86 Core Machine
archive differs among the 41 linked archives. Both variants complete boot,
`VER`, `DIR`, ten key echoes and pause. The fixed firmware checksum and
timing trace match on each width. The interactive `DIR` phase has identical
retirements on x64 and slightly different retirements on x86, so compare
worker cycles per retirement alongside the elapsed measurements.

| Host | DOS prompt, baseline → offset | First `DIR`, baseline → offset | Worker cycles per `DIR` retirement |
| --- | ---: | ---: | ---: |
| x64 | 53.456 → 44.149 s | 4.348 → 5.708 s | +6.62% |
| x86 | 59.234 → 69.272 s | 4.059 → 5.714 s | +11.68% |

Close this draft. The narrower fixed-work result shows the arithmetic
reduction, but the representative receiver gives no matching DIR benefit
on either width. These pairs do not isolate the cause of the cycle changes
or give a repeatable estimate of the boot effect. The draft also increases
the Machine footprint and adds thirteen net source lines. There is no
selected code or release change, so no PGO or whole-repository retest was
run for this draft.

The fixed throughput and existing route test receipts respectively hash to
`6b9a8b80e313c040defdc0b7590453f4237ae99fae2fe84c2db1886add31436b` and
`971bbcc61457d44a48010d2c9466e5d1be8a32feb0f42090b508409024c6d4ed`.
The paired DOS receiving summary hashes to
`d4f333278e39d58bf370fdf530cd929ecbbf742626012aadb178e7817d569ef8`.

Generated files used by running qualification stay available until it finishes.

The initial cleanup removed 45 inactive generated executables (34,148,926 bytes)
from the rejected PIC cutoff, snoop arithmetic, prefetch ownership, ROM
page bit encoding and empty-timeline experiments. Source probes and
result logs remain as evidence. Cleanup inventory SHA-256: 3f2615178ffb9072c8d5ee519098209f3d72121d24753258ebbf672e2e7623ff.

The follow-up removed four obsolete executables from the rejected joint
CPU and resolver-validation experiments (4,286,765 bytes). Their link
identities, run receipts and relevant disassembly remain available.

### Compute the instruction-fetch end once

The CPU decoder uses the same exclusive byte offset to check the guest
instruction-length limit and to record the fetched bytes. The scratch
change in `_s_read_cs` computes the 32-bit sum once and detects carry by
comparing the result with the starting offset. For unsigned operands,
the old widened end exceeds any 32-bit limit on carry and otherwise
equals the narrow end. The change retains the old 16-bit offset mask,
the per-profile length limits, fault type and ordering, and the byte-copy
and retirement record. It adds no member, callback, policy or fetch path.
The production edit is +7/-5 in one CPU source file.

In the linked Release comparison with PGO disabled, the x86 fetch function
no longer emits the six carry or borrow instructions used by the widened
arithmetic. Its disassembly has 166 instructions versus 184, and x64 has
151 versus 156. These are static counts, not instructions executed on each
call. Both widths match 2,000,000 retirements, 12,429,020 guest ticks, PC
`000e4fd5` and timing trace `4b81a34b5fd72b2a`. Four alternating pairs per
width produced the following medians.

| Host | Baseline CPU | Candidate CPU | Change | Baseline → candidate wall |
| --- | ---: | ---: | ---: | ---: |
| x64 | 2.406 s | 2.273 s | -5.52% | 2.388 → 2.287 s |
| x86 | 2.984 s | 2.945 s | -1.31% | 3.041 → 3.026 s |

Fixed-work receipt SHA-256:
`d9646b2ded0543386656574daf9b05642fcd251e867dc02e85c2fd9f18bd51166`.
The five existing decode admission, address span, signal/prefetch,
fault/event and 486 bus timing cases pass on each width with the candidate
CPU archive. The decode matrix includes the exact 286 and 386 length
limits and one byte beyond. A separate arithmetic check compares 215,040
offset, byte count and limit combinations around zero and 32-bit wrap;
it is not an execution test. Targeted test receipt SHA-256:
`c97b61221d88309925d0d325299096b9c7e9284608bbcedd107b94f858efdd67`.

In one representative DOS pair per host width, only the CPU archive differs
among the 41 linked archives. The order is reversed between widths. Both
arms complete the same DOS commands, ten key echoes and pause. Boot and
the first DIR have small differences in guest retirement counts, so the
table also reports DIR worker cycles per retirement.

| Host | DOS prompt, baseline → candidate | First `DIR`, baseline → candidate | Worker cycles per `DIR` retirement |
| --- | ---: | ---: | ---: |
| x64 | 53.340 → 46.898 s | 4.665 → 3.425 s | -23.14% |
| x86 | 56.215 → 54.116 s | 4.320 → 4.246 s | +1.71% |

Select this equivalent arithmetic reduction for release qualification.
The repeated fixed-work result and emitted code establish less work in
the fetch function. The guest pairs show no material receiver regression
and do not establish an end-to-end speedup of the size seen in the single
x64 pair. The one-second DIR goal is still open. Train PGO separately for
release. DOS receiving receipt SHA-256:
`16ede652879c98046c90e27dfb249e38fed007a3d2cfc31aad94b620b1fa3b13`.

### Decode a 32-bit effective address in one path

The isolated ModR/M draft removes the repeated register and segment
selection under the three memory Mod values. It first fetches the optional
SIB byte and samples its index, then fetches the original displacement
width. A single rule selects a register base or the base-five absolute form
and a single rule selects DS or SS through the existing override pointers.
Address addition still wraps at 32 bits. Fault exits still precede operand
publication and the 486 timing observations still use the captured encoding.
The 16-bit addressing, register-only operands and MOV CR quirk are unchanged.
The draft is +39/-292 in `cpu_instructions.c` with one immutable table of
eight register offsets, no API or new mutable state.

The existing CPU operand-address fixture with a scratch-only matrix passes
against both CPU archives on both host widths. Each arm exercises all 789
32-bit memory ModR/M and SIB forms, with and without an explicit DS override,
on both 80386 and 486SX. It executes MOV, checks the value read from the
selected segment and checks the resulting instruction pointer. The combined
output and archive identities hash to
`16f93d37fda824fc41f563aa761fa55e0cbab21a660c0c114d0054150198eecb`.

The linked no-PGO decoder symbol span including alignment falls from 4,208
to 2,256 bytes on x64 and from 4,448 to 2,224 on x86. This is a reduction
in generated code size. A separate extension of the existing decode admission
fixture injects fetch failures byte by byte in four forms: SIB with no base,
SIB with disp8, SIB with disp32 and absolute disp32 without SIB. Both variants
pass on both host widths. Fault receipt SHA-256:
`5f34920fa9ba1e3c7ae5de87788c21809eafc4e489d0b3c3a1663dc442d3aaa8`.
Keep this change outside the frozen fetch-bounds release. An unprofiled
million-instruction load/jump comparison preserves 5,000,000 guest ticks
on 386 and 4,600,000 on 486SX for both address sizes. The x64 32-bit address
case moves by +0.35% on 386 and -4.89% on 486SX in host cycles per retirement.
The unchanged 16-bit address checks range from -6.90% to +1.71% across the
two widths and profiles. The initial x86 32-bit address checks move by
+3.58% on 386 and +29.82% on 486SX.

The 486SX increase does not repeat with the same binaries. Six interleaved
recheck pairs on the same logical processor give median paired changes of
-1.19% in host cycles, -6.06% in host CPU time and -5.16% in wall time. The
two stock-to-stock controls differ by +1.65% and -14.08% in host cycles.
Both binaries retain 4,600,000 guest ticks and the same register result in
every run. The initial result and its recheck were obtained while the
separate fetch-bounds release job was active. They cannot establish a
precise throughput gain or isolate the cause of the initial difference.
The x86 decoder loses static stack references (197 to 98) and its linked
fetch helper retains the same instruction count. Neither fact attributes
the initial time difference to a specific branch or load. Repeat the
representative 32-bit receiver after release load ends before adoption.

Throughput and exact-binary recheck receipts respectively hash to
`9ff3daa8362113cc95d4763dd1d439dc5478b6fcdcd02afdfaaf5fda205f2156` and
`12d2bcdfe944866871656f4741eb7968d27b887c36d30b7d57eea8f7e4dd41c2`.

The follow-up draft gives SIB and both ModR/M register operands the same
width-aware register lookup. The three immutable offset tables retain AH,
CH, DH and BH as distinct aliases. The register field still selects a
segment or opcode extension when its width is zero. Invalid widths retain
the existing error and operand-fetch order. The combined draft changes the
current CPU source by +77/-511 without a layout or public interface change.
The combined address, byte-by-byte fetch failure and existing GPR MOV tests
pass on both host widths against both CPU archives. The receipt hashes to
`098d37e7c7cd956c55bd205a3ef88132d3d80eacdd798214283163339831d276`.
Keep this follow-up out of the current release. Four unprofiled alternating
pairs per case preserve the fixed retirement, guest timing and register
checkpoints on both widths. Host-cycle medians vary by workload and width.

| Host | CPU | 32-bit addresses | 16-bit addresses | Register-only |
| --- | --- | ---: | ---: | ---: |
| x64 | 386 | -2.10% | +4.09% | -0.28% |
| x64 | 486SX | +4.22% | +2.22% | +0.89% |
| x86 | 386 | -1.44% | -3.39% | +4.23% |
| x86 | 486SX | -3.63% | +3.05% | +0.07% |

No case repeats the large x86 486SX loss from the first draft. Many
individual pairs move more than the median. These runs occurred during the
separate fetch-bounds release build, so retain them as a regression screen
and run the representative receiving comparison after the release load
ends before selecting this source. The address and register receipts hash
respectively to
`780cfa49be32b31cfbc2fc6b539fa1094a8ffff9bef5c7b3d90ebe712c67332e` and
`67f2998d73255bcf7dd0ca7f9b740f35aa5f9019b4cb9b3217372cfe2c11d99f`.

### Attribute the remaining DIR work

A scratch MyOB300 receiver uses the existing copied retirement observer
to count guest instruction locations, 32-bit addressing, memory operands,
port operations and repeat phases during DIR. It leaves the executable
under release qualification unchanged. Counts are diagnostic and observed
wall times are not release comparisons.

The first observer run exited after requesting resume and submitting Enter
without awaiting input admission. It produced no usable DIR counts. A retry
with a resume acknowledgement reached F1 after 98.816 seconds and exhausted
its 190-second wrapper budget during DOS boot while the separate x64 release
links were active. The updated scratch receiver requests the observer at
the existing Core run boundary on the execution thread, so it no longer
pauses and resumes the app to attach.

After the x64 links completed, the updated observer completed boot, `VER`,
`DIR CONFIG.SYS`, ten key echoes and pause. The x64 unit runner was active,
so only instruction distribution is used. It counted 3,291,136 retirements
and 14,190,276 source ticks from the DIR input boundary to the ready frame,
with no dropped table entries. There were 736,075 memory ModR/M forms
(22.37%), 59,730 repeat phases (1.81%), 6,173 port operations (0.19%) and
zero 32-bit addresses. The 32 hottest linear PCs account for 31.03% of
retirements, with none above 0.97%. All 32 are in `0xEDxxx`, within the
board's installed option ROM address range. The observer identifies linear
PCs rather than which live provider supplied each byte. These are retired
instruction shares rather than host time shares.

Prioritize 16-bit instruction fetch and shared routed access for DIR. Keep
32-bit effective-address cleanup under separate correctness and throughput
evaluation. The address-size count supplies no DIR acceleration mechanism
for that part of the draft. The histogram receipt hashes to
`1d939cb9ceb672e6d7c7fd38e20c4407cacba6f4c9e622ffce48ad902e3008cb`.

### Reuse decoded page geometry for partial-route checks

The earlier whole-guest memory counter recorded 792,954,626 candidate
checks for possible partial splits and zero actual split reads. That count
predates later routing changes. It identifies repetitive geometry work but
does not establish its share of current host time.

The scratch draft uses the existing decoded page candidate mask for the
partial-route check after a complete route has accepted a word. The mask
admits overlapping registrations on the same decoded page. The loop still
applies replacement precedence, CPU-only admission and the exact byte-span
overlap checks. A cross-page span or unfrozen registration still walks the
full ordered set. Mask misses use the existing rebuild and reindex path.
The draft keeps the rank guard and provider callbacks and shares the current
route cache. It is +22/-7 in the single private shared memory implementation.

Both host widths pass the existing memory-device registration, immutable ROM
and prefetch boundary, and ROM route transaction tests. The MyOB300 firmware
checkpoint matches 2,000,000 retirements, 12,429,020 guest ticks, PC `000e4fd5`
and trace `4b81a34b5fd72b2a` before and after on both widths. The respective
routing and checkpoint receipts hash to
`6746148254d50afaee104825568c5e94bb15291e6eb4cb935dd35a48e89cb207` and
`3af20f0b24a76c84e9e43d685f2cf5c65aa914a7fed8ebd1b3c95470c4760954`.

In a separate instrumented x64 run of the same checkpoint, both arms invoke
the partial-route check 12,165,053 times and admit a possible split 65,536
times. Registrations visited fall from 55,317,379 to 12,165,053, a 78.0%
reduction. The positive count measures admission to byte-level resolution.
It does not measure completed split reads. Guest retirement, ticks, PC and
timing trace remain identical. These instrumentation runs overlapped the
frozen release build and provide work counts rather than host timing.
Count receipt SHA-256:
`ffa8b5536ef31c4d7f69f6e272c8ef6372650afe7a2085d0456b31d03e0ba5df`.
The probe still needs an uninstrumented receiving comparison before release
selection.

The uninstrumented MyOB300 receivers are linked for both host widths. Within
each pair, 40 of the 41 linked archives are byte-identical and only the X86
Core Machine archive changes. The comparison input receipt records both
executable hashes and hashes to
`1188d1ca88891efd78b4d2db3e0c1495c2d3725f85c7b089772fc4dfc83f710c`.
Run these preserved binaries after release qualification load ends.

The refinement exits before iteration when the set has at most one member.
The caller already selected a non-raw route from the same registration
geometry, and the query contract is observational. The only candidate in
a singleton set is therefore the selected route itself. This fast exit
cannot hide an earlier partial replacement. It adds two lines to the page
mask draft and retains normal ordered checks for larger sets.

The instrumented x64 run matches the same guest checkpoint and keeps
12,165,053 calls and 65,536 possible splits. It visits 262,174 candidates,
97.8% fewer than the first page mask draft and 99.5% fewer than the original
ordered scan on this checkpoint. The count still measures work rather than
host timing. The singleton receipt hashes to
`d13e5ec9b493bbce7ad6730bfe1662ad03c9115a4c20c43d1c165e3f113c5da4`.

The uninstrumented refinement passes memory-device registration and ROM route
transactions on both widths. It matches the same MyOB300 firmware checkpoint
on both widths. The test and checkpoint receipts respectively hash to
`acf72057f49b07c5668eca631a19f2729e4ca91ca8a4b22c23492ab34882f708` and
`bf937c5a7178ed76fbc992aa5df74205c7de3994112cb1d4fc6e76a5c5f6f85c`.
Use the refined candidate in the receiving comparison. Reuse each prior
baseline binary when all its linked archive identities still match.

The refined DOS receiver pair is linked and hash-checked on both widths.
Only the X86 Core Machine archive differs within either 41-archive pair.
The x86 baseline was reused. The x64 baseline was relinked after the
Emulator Product archive was refreshed, so both x64 arms still use exactly
the same Emulator Product. The input receipt hashes to
`c164539e00867788eb830891b9a63cce55495e0e3dcf983854b35b802661c432`.

### Keep fetch provenance scoped to the bus read

The current `_s_read_cs` saves and restores the access provenance around
both the prefetch hit and bus read paths. The hit copies bytes into decoder
locals or instruction fields and does not call the bus. The candidate moves
the save and restore into the bus read branch, preserving the temporary
instruction-fetch tag and its restoration even when the read raises a guest
fault. The fetch callers and their forwarding helpers do not alias this tag.

Matched Release links with PGO disabled confirm that the x64 and x86
prefetch hit paths both lose one load and one store of the tag. The tag
accesses still surround the bus read. The comparison changes only the CPU
archive in each receiver. The source candidate is outside the frozen fetch
bounds release. MyOB300 matches the baseline on both widths at 2,000,000
instructions, 12,429,020 guest ticks, PC `000e4fd5` and timing trace
`4b81a34b5fd72b2a`. The checkpoint receipt hashes to
`762321b94952bf87a33d063068e9f6a6552116da0d96a797d84723fe154ce477`.
Decode admission, address span, execution signal and prefetch, execution
fault events, and bus timing pass on both widths. The focused test receipt
hashes to `c97b61221d88309925d0d325299096b9c7e9284608bbcedd107b94f858efdd67`.
Measure throughput after the release build load ends.

The DOS receiving comparison now has three Release builds per host width
with PGO disabled. The first is the frozen fetch-bounds baseline, the second
adds the page-mask singleton route, and the third adds bus-only fetch
provenance. Of 41 linked archives, only Machine changes at the first step
and only CPU changes at the second. The x64 baseline and route executables
were reused. The x86 set was relinked against one captured Emulator Product
archive after the active build refreshed its metadata. The verified archive
matrix hashes to
`50db33e33dbf0c141bd4b6c8188fff92cd04d3046fc2e3ba7ddc80d2c3fee157`.

The combined receiver matches the same MyOB300 instruction, tick, PC and
trace checkpoint on both widths. The actual DOS throughput comparison is
pending. The three-arm sequence measures the route contribution and the
added CPU contribution in one run per width, with the order reversed for
the second width.

### Scheduler ownership review

The in-tree callers that enqueue Core timeline events are test fixtures.
Production board work instead supplies deadlines through the existing
attachment and progresses through its two advance phases. Speeding up the
heap's event-slot search therefore has no current product workload. Deleting
the Core event path would remove the ordered delivery exercised by the SMI,
RSM and reset boundary fixtures. The earlier empty-heap ablation cannot
establish equivalence for those cases.

The scheduler also checks clock bounds after trace publication. Whole-path
deduplication cannot treat this as an immediately adjacent duplicate because
trace publication can invoke a synchronous observer. No scheduler source
change is included in the current batch.

The FPU idle checks are already inlined in both no-PGO MyOB300 receivers.
Replacing the absent FPU instance with a null pointer would also change
the public state capture, which currently delegates initialization of the
output to the allocated FPU. The two PIC phases likewise have distinct
effects: one supplies current cascade inputs and the other advances
delivery delays. Neither is evidence for a redundant scheduler call.

### Use one owner for retirement timing results outside V30

An instruction-level pass over the saved no-PGO profile locates the
stack-to-context timing result handoff in `_execution_refresh`. Two stores
in that handoff account for 49 of its 138 x64 samples across the run, and
one store accounts for 21 of its 157 x86 samples. The DIR window contains
only four and one samples respectively at those instructions. These counts
locate repeated work and are too small to predict a DIR latency gain.

The timing evaluators already set form, repeat, allocation and
formula fields in the execution context. The draft removes the second
result struct and carries only the scalar ticks locally until the existing
publish point. It keeps selection order, formulas, event-tick accumulation,
and the caller's existing cleanup on selection failure. The V30 code keeps
its existing result path. The draft changes one private source file by
53 insertions and 69 deletions. Matched Release links remove the full
result copy in the generated x86 path. The x64 compiler also changes
inlining, so the executed cost still needs a matched comparison. Both host
widths match the exact two-million-instruction MyOB300 firmware checkpoint.
This draft is separate from the frozen release.

The 486 dependency-boundary fixture fails on both host widths against both
the candidate and its saved no-PGO baseline. The qualification build of
the frozen release passed this same fixture on x64. The saved archive was
assembled by replacing three CPU members after the internal CPU layout
changed, retaining two older members. In particular, `cpu.c` clears the
relocated GPR-write field during debug and entry operations. Rebuild all
CPU archive members with the current private header before interpreting
these scratch tests or the dependent no-PGO MyOB300 timings. The frozen
release uses the normal Ninja build with header dependencies.

After rebuilding all five CPU archive members for each width, the same 486
nominal fixture passes against both the baseline and the single-owner
candidate on x64 and x86. Source selection will use fresh no-PGO receivers
linked against that consistent archive lineage.

All eight focused timing receivers now pass against the rebuilt candidate
on each width. They cover the 8086/80186/80286 base ledgers, 80386 secondary
integer timing, the cross-profile preview boundary, 486 nominal and repeat
timing, and fault/interrupt entry. The test receipt hashes to
`84763e8c606e9c0b67babe6bc67cb9691e3c533ba6dac4c2c9408ac1cac65bcc`.

The rebuilt receiving matrix contains the previous published fetch code,
the current bounds change, then the page-mask route, bus-only provenance,
and single-owner timing additions in sequence. Each comparison replaces
only the responsible archive among 41. The verified archive matrix hashes
to `13c676f3f768b279bd386c6834c129a6556ecb8710579bb125d1d4c76a6578e2`.

The corrected x64 pair reaches the DOS prompt in 38.604 s on the previous
fetch code and 37.674 s on the bounds change. First DIR changes from 3.177 s
to 3.100 s. Both builds match the two-million-instruction timing checkpoint.
This is one matched pair, with the x86 and later candidate results pending.

The route-only x64 build records 3.048 s for DIR and 1,748.89 worker
cycles per retired instruction. Adding fetch provenance removal records
3.583 s and 1,908.22 cycles per instruction in the first pair. The
byte-copy path still loses its provenance load and store. The generated
x64 stack frame has the same size and register saves. However, the link
moves 1,408 of 1,617 common text symbols, including `ExecInit` by 32 bytes
and `ExecIns` and `_execution_refresh` by 64 bytes. This establishes a
layout change alongside the removed work. A reverse-order repeat is
needed before attributing the slowdown, and the timing-result candidate
needs a route-only comparison that excludes the provenance change.

In the x86 baseline and provenance runs, only 22 ms and 69 ms of DIR wall
time lie outside recorded Core calls. The measured Core wall intervals
exceed worker CPU time by 1.706 s and 2.985 s respectively. The positive
wall gap therefore occurs inside the execution interval, where host
descheduling or a blocking provider can contribute. It is not measured
CPU execution cost. The route-only and full timing runs respectively
show smaller gaps of 0.357 s and 0.092 s.

The corrected first no-PGO comparison completed all ten receivers. Every
receiver reproduced the fixed firmware checkpoint. Input maxima were
34–61 ms on x64 and 34–82 ms on x86. Pause took 11–18 ms and 9–17 ms,
respectively. Wall-time DIR never met the one-second requirement. The
verified measurement receipt hashes to
`de5f03f0dd2b9273f908048c38d0be37819fd02c7b7f2473c212b1710bb3f74e`.

| Cumulative source | x64 boot / DIR, s | x86 boot / DIR, s | x64 / x86 DIR worker cycles per instruction |
| --- | ---: | ---: | ---: |
| Previous published fetch | 38.604 / 3.177 | 83.384 / 6.149 | 1814.28 / 2475.69 |
| Fetch bounds | 37.674 / 3.100 | 57.782 / 5.946 | 1800.70 / 2583.53 |
| Page-mask route | 37.396 / 3.048 | 56.403 / 3.889 | 1748.89 / 2184.32 |
| Bus-only provenance | 41.580 / 3.583 | 61.343 / 7.132 | 1908.22 / 2483.24 |
| One timing result owner | 38.873 / 3.205 | 50.720 / 3.632 | 1795.14 / 2113.30 |

The x86 bounds comparison changes DIR and boot wall time in the favorable
direction while increasing DIR cycles per instruction by 4.36%. Verify the
x86 pair in the opposite execution order before treating the normalized
change as repeatable. The route candidate has favorable wall and worker
results on each width in this first comparison. Provenance removal shows a
material adverse signal. The timing candidate needs a direct test with the
route change and the existing fetch provenance.

The x86 repeat uses the same binaries, fixture and host core in the reverse
order. Previous fetch to bounds changes boot from 53.879 s to 51.580 s,
first DIR from 4.065 s to 3.857 s, and DIR worker cycles per instruction
from 2252.67 to 2249.58. The earlier normalized regression does not repeat.
Retain the bounded fetch change in the qualified release.

The reverse x64 provenance pair changes route-only DIR from 3.220 s and
1881.72 cycles per instruction to 3.153 s and 1839.06 cycles with the
provenance change. Both measures reverse the first pair's direction, so
the first slowdown is not reproduced on x64. Keep the separate x86
question and the independent timing-result measurement open.

The timing-result change directly on the route-only source reproduces the
fixed firmware checkpoint on each width. The x64 pair changes DIR from
3.220 s to 3.159 s and worker cycles per instruction from 1881.72 to 1808.19.
The x86 pair changes DIR from 3.630 s to 3.834 s and cycles per instruction
from 1997.81 to 2229.41, with worker CPU time increasing from 3.328 s to
3.734 s. Preserve this x86 regression as a separate investigation. The
reverse-comparison results hash to
`d4e9270cec1e5b8b873fb5bf0299805107a7fdf2a0ba48e3ba48a4aadcf9cf16`.

In the exact x86 timing-route receiver pair, the optimizer shrinks the
aligned `_execution_refresh` span from 19,008 to 16,544 bytes and moves
969 of 1,499 common text symbols. The caller `x86_core_machine_run` retains
its address and span. This narrows the next check to execution layout or
remaining work in and below CPU refresh. Use the fixed firmware prefix to
compare identical retirement work without another series of DOS boots.

The no-trace x86 firmware prefix keeps retirement work and guest ticks
constant. In two opposite-order groups, whole-receiver CPU medians are
2.711 s for the route-only build, 2.773 s with provenance removal, and
2.688 s for route plus timing ownership. The short prefix does not reproduce
the timing-ownership slowdown from DIR. Keep the result workload-specific;
neither CPU draft is in the route batch. The short-run receipt hashes to
`d9c38181ff5d8d1a3a46b01710ade96fd7330696880c24e97d8fa0817e188c6b`.

The follow-up x86 DOS pair holds the Machine route archive constant and
switches only the CPU archive. Each arm runs 802 Core quanta and retires
3,284,992 guest instructions inside the measured DIR window. The timing
candidate changes DIR from 3.935 to 3.853 s and worker cycles per retirement
from 2280.89 to 2151.05. Removing the ten longest quanta leaves a similar
change, from 2271.10 to 2138.98 cycles per retirement. Those ten quanta
cover 40,960 instructions in each arm, but take 0.107 and 0.189 s. Tail
wall time and worker cost therefore move in opposite directions. Both runs
complete boot, input, and pause within budget. This resolves the direction
in the instrumented pair but does not reproduce the earlier pair's
increase. Compare the timing edit on top of the selected ordinary-span
optimization before adding it to the same batch. The summary hashes to
`dfa3252eea51823e2673d1086a13576ff28b46e56cc3778ba6d3033e2f12d8b1`.

Select the page-mask route alone. The existing memory-device registration,
ROM route transaction and memory inspection fixtures pass on both widths
against the rebuilt current-header CPU and candidate Machine. These cover
partial replacement precedence and failure, address-line wrapping, moved
ROM routes, and observational reads. The test receipt hashes to
`aac23ffb8cc67e417a0da1e37d58a504590b0989e81cc5c6ed57e793fbdf1277`.
The selected diff is 24 insertions and 7 deletions in Machine memory, plus
its manifest hash. No retained result or public interface changes.

The x64 release unit aggregate reached its 300-second process deadline after
408 passes. Continuing the 309 remaining names produced 717 distinct passes
covering the registered inventory exactly. All 48 registered x64 integration
tests also passed. GCC had to relink the dependent LTO test executables
before CTest started. This release observation supports using
affected-component tests and a representative receiver for candidate
screening before the selected batch goes through full qualification.

The fetch-bounds and page-mask release training runs left the CPU source
unchanged, but generated different CPU counter files. `gcov-dump -l` shows
no arc-count differences in those files on either width. The differing
counter records are `time_profiler` (106 on x64, 109 on x86) and `ior`
(five on each). Retraining can therefore invalidate CPU link artifacts even
in a Machine-only batch. These counter differences alone do not establish
whether reusing the older CPU profile would produce equivalent binaries.

### Reuse an empty page proof for ordinary RAM spans

On the selected page-mask source, a counting-only MyOB300 firmware run
preserves the same two-million-instruction checkpoint and records 455,403
ordinary-span checks. An existing matching cache entry proves the raw
physical page empty on 425,833 calls. Those calls perform 5,535,829 of the
5,828,498 registered-provider visits, so a negative-page check can remove
95.0% of that loop's work at this checkpoint. The count receipt hashes to
`582cda98d0cebbfdf6856059d4532cac0bc91c47379f8af3cbe629748bf9cb89`.

The draft checks the original physical page only after the existing address
and alias checks. It accepts an already established empty entry for a span
entirely within that frozen page. It never fills the cache from this path.
Cross-page, uncached and nonempty entries retain the ordinary scan. The
existing provider install and reindex paths invalidate the geometry. The
draft shares the existing two-entry lookup, adds no state and has a private
Machine diff of +19/-2. Keep it outside the frozen release until equivalent
tests and paired no-PGO measurements are available.

The no-PGO draft links and matches the exact MyOB300 checkpoint on x64 and
x86. The receipt hashes to
`bd5f653417f64b35d19f045204a428b92c7f073fe2a65c76976b076d432eb1ae`.
Memory-device registration, ROM route transactions and memory inspection
pass on both widths. The receipt binds each result to its test executable,
Machine archive and source hash at
`40da884e3e6d738b6ed2b340d81b04a9da3e4823cbb276a5a276ec2cb9fb5859`.

Both no-PGO receiver pairs differ only in the Machine archive among 41.
The verified inputs hash to
`b6b754a6d5d3b47bd19c331494cabfdc0700d5107bb0c6edcb94817828327626`.
The x64 baseline and candidate use the same captured Emulator Product
archive after build-metadata refresh. The code-layout receipt shows that
the plain-span function grows by 96 aligned bytes on each width and the
CPU refresh entry moves by 64 bytes on x64 and 128 bytes on x86. The
entry movement is a link observation, not a speed measurement. Compare
equal fixed work in opposite orders before spending another cold DOS run.

The two opposite-order no-PGO groups complete the same two-million-
retirement firmware prefix. Whole-process CPU medians improve from 2.383
to 2.242 s on x64 and 2.711 to 2.680 s on x86. The receipt hashes to
`1cae98e431389e1481761f1ed29cc1471fc2ab3d851b7690b1e0996041403ce1`.

The paired no-PGO DOS receiver changes only the Machine archive. The order
is baseline first on x64 and candidate first on x86.

| Width | Cold boot, baseline to candidate | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64 | 42.742 to 37.806 s | 3.362 to 3.205 s | 1878.35 to 1798.52 |
| x86 | 48.908 to 47.872 s | 4.374 to 3.596 s | 2420.62 to 2096.00 |

Input and pause are within budget in every arm. This is one DOS pair per
width with separate fixed-work correctness and throughput checks above.
The verified DOS receipt hashes to
`224f28a2bba060719cec8051e27736f39a0e3cfbe5308c6261921039f2d863f8`.
Select the tested source for the next batch. Its source SHA-256 is
`6093d2b7437d3cd5d551d015e66ea2174aa396c8dff2d275fc829cef353eac32`.

### Compact the 16-bit ModR/M base selection

The previous DIR trace identifies 16-bit addressing and a 22.37% memory
ModR/M share, making this more relevant to that workload than the separate
32-bit candidate. Replace the eight-case base dispatch with an immutable
eight-entry offset table. The decoder still reads the displacement first,
selects DS or SS under the existing override, and wraps the sum to 16 bits.
The direct-displacement form remains base-free. No guest state, timing
formula, additional decoder, or 32-bit address path changes are included.

The scratch change is +14/-30 in one CPU source file and adds 16 bytes of
constant register offsets. Both host archives compile without PGO against
the current private header. Evaluate the existing operand and fault tests
first, then compare a fixed 16-bit instruction mix on the 386 and Am386SXLV.
This is outside the frozen page-mask release.

The operand matrix, decode admission and fault/event fixtures pass on both
host widths. The no-PGO fixed-mix binaries link, with the decoder entry at
the same address within each pair. Its aligned span changes from 4,208 to
4,144 bytes on x64 and from 4,448 to 4,464 bytes on x86. The focused test
receipt hashes to
`2df6b13821355dc47c3b21d7f84eec83cf4a89c17e45fadba7d7e5b1479a94a1`.
Archive-member verification confirms that only `cpu_instructions.c.obj`
changes in the five-member CPU archive on each width. The archive and
executable identities hash to
`1a7f25d5fc3e53c3657b4ef2fc2e343d017961362284dd4d4a315b8d8c4d59bd`.

Disassembly of those exact binaries finds the new base-offset data table
and one fewer indirect jump in the decoder on each host width (14 to 13 on
x64 and 12 to 11 on x86). The stock switch already compiles to a jump table.
Both forms are constant time. The candidate replaces an indirect branch
with a data lookup and changes code layout, so the instruction count or
source line reduction alone cannot predict throughput.

The fixed no-PGO mix reaches one million retirements, five million guest
ticks, and AX=5678 on every run. Median host cycles per retirement change
by -1.97% (x64 Am386SXLV), +1.53% (x64 80386), +0.83% (x86 Am386SXLV),
and +10.30% (x86 80386). Both x86 80386 candidate runs exceed both baseline
runs. Keep this version out of the next release batch while isolating that
profile-specific cost. The throughput receipt hashes to
`3dfcfc1d29179ad917c18ffce09817d2e67c55d12f352085a9679404bc5bcc80`.

The x86 disassembly shows a dependent offset-table load followed by the
register load and stack spills in the candidate path. The stock 16-bit jump
table selects paths with fixed register offsets. This provides a concrete
mechanism to isolate, although the changed code layout can contribute too.
A scratch alternative combines the four base-plus-index cases using the
two ModR/M selector bits with direct field reads. It preserves the same
remaining forms and removes 15 source lines without adding a table.

The direct-register variant passes the same operand, decode and fault tests
on both widths. The fixed no-PGO mix preserves the guest checkpoint. Its
median cycles per retirement change by -3.03% (x64 Am386SXLV), -0.47%
(x64 80386), -1.38% (x86 Am386SXLV), and +0.95% (x86 80386). The earlier
10.30% x86 80386 increase does not appear in this variant. This comparison
changes the code layout as well as the addressing sequence, so it does not
attribute the full difference to the dependent load. Use the direct variant
in the combined no-PGO receiver check. The executable identities and
throughput receipt hash to
`e329a06d3ca4123f0499d31fa814a4107b92a60d472a633b18992f2754f985c7` and
`c8dd2efa28557a38e38a1e2dba484a8ccf958e175011eb4caac64b5495e0d6e0`.

Adding both the direct-register and timing-owner edits to the selected
ordinary-span source preserves the exact firmware trace on both widths.
Only the CPU archive differs in each DOS pair, and only two members in
that archive differ. The combined version raises DIR worker cycles per
retirement on x64 (2140.19 to 2436.77) and x86 (2515.63 to 2719.25).
DIR wall time changes from 5.744 to 4.776 s on x64 and 5.709 to 7.491 s
on x86. These are single paired observations with substantial host wall
variation. Keep both CPU edits out of the ordinary-span source until a
split comparison can distinguish a single cause from the combined link.
The receipt hashes to
`3aac8a078a19d14010a002872c39e8315f4fae6150bd76e21ac02bbf13229fe5`.

With the selected Machine archive held constant, the split short checks
compare the same two-million-retirement prefix twice in opposite order.
Timing-only worker CPU medians change from 2.258 to 2.172 s on x64 and
2.656 to 2.688 s on x86. Direct addressing alone changes 2.258 to 2.234 s
on x64 and 2.750 to 2.773 s on x86. Neither split reproduces the large
combined DOS worker-cycle increase on the short prefix. Follow up with
the direct addressing edit alone on DOS. The two fixed-work receipts hash
to `90dea2757718ddbc09c99637300f0641c3fedb17f78a03b59f415a1b9ca19c2a`
and `9877fafb8313fa006be322ae6158c0d40e60306b109c28495452b76c2891471f`.

The direct-addressing-only DOS pair preserves the two-million-retirement
firmware checkpoint and trace on both widths. With the ordinary-span
Machine archive held constant, x64 DIR changes from 3.068 to 3.048 s and
worker cycles per retirement from 1740.85 to 1741.21. x86 changes from
5.559 to 3.961 s and 2332.62 to 2307.59 cycles per retirement. Most of the
x86 wall difference does not correspond to additional worker CPU savings:
worker CPU changes from 3.844 to 3.828 s. Boot, input and pause pass on
both widths. Select the 15-line source reduction with the ordinary-span
edit. The paired DOS receipt hashes to
`f8113d98799f93362670e64a5093055a1abb7cb7dac64f83a50dfe7acacf9cba`.

In the timing-only DOS pair with the same ordinary-span baseline, x64 DIR
changes from 4.549 to 3.047 s and worker cycles per retirement from
1906.14 to 1746.11. The x86 result changes from 3.963 to 3.690 s and
2235.38 to 2106.73 cycles per retirement. x86 cold boot is slower in that
pair (45.602 to 50.744 s) and remains within its 90 s budget. The timing
edit alone does not explain the earlier combined increase. The receipt
hashes to `9eabd18988a239d77a72689aa233fd07bb9124e46b20093a26ad54ebadebf951`.

Running the identical combined binaries with the arm order reversed does
not reproduce the worker-cycle increase. x64 DIR changes from 4.426 to
3.889 s and worker cycles per retirement from 2261.25 to 2109.13. x86
changes from 3.816 to 3.569 s and from 2182.40 to 2082.38 cycles per
retirement. The x86 DIR windows contain 3,293,184 retirements in each
arm and differ by eight guest ticks at the observed prompt boundary.
Both rounds are retained. A simple mean over the two noisy pairs still
puts combined worker cycles about 3.3% higher on x64 and 2.2% higher on
x86. The evidence does not establish a repeatable gain for the combined
CPU edits. Select the source reduction for release qualification based on
the separate comparisons, the exact fixed-work trace, and failure to
reproduce the large regression on the reversed pair. Recheck the complete
release variants before delivery. The reversed receipt hashes to
`73de28f4912302a392caf1d96324125f15f0b151de4a58eb7181d96159302a81`.

The split and combined no-PGO links give a concrete code-generation
difference outside the edited functions. On x64 the baseline and the
direct-addressing-only arm retain an 8,576-byte Machine run body and an
outlined CPU refresh body. Both arms containing the timing-owner change
instead emit a 160-byte Machine run wrapper calling a separate 18,528-byte
budget body. On x86 both timing-owner arms retain the same reported Machine
run size while the aligned CPU refresh body shrinks from 19,008 to 16,544
bytes. The Machine archive is identical within these comparisons. These
link-time differences explain why source-local work reduction alone cannot
establish the sign of whole-receiver throughput. The existing CPU timing
getter also has no outlined body in the measured links. Do not add a new
getter solely to avoid an assumed out-of-line Machine copy.

In the published page-mask receiver, the DIR worker alone consumes 2.3125 s
on x64 and 3.21875 s on x86. Even eliminating every measured non-worker
interval would leave a required reduction of roughly 57% and 69% in worker
CPU time to reach one second at the same guest workload. The split and
combined source reductions are incremental. Investigating only scheduling
noise or the cost of one memory helper cannot establish target closure.

### Keep PIC countdown storage at its configured width

The only nonzero assignment to a PIC unmask countdown copies an existing
`lib_u32` configured delay. Subsequent advances only subtract or clear it.
The scratch variant keeps the eight countdowns as `lib_u32` and caps the
64-bit advance amount before subtraction. No input, priority, cascade,
deadline, or callback order changes. Capping a larger advance to
`UINT32_MAX` still clears every possible countdown. The private PIC size
changes from 128 to 88 bytes on both hosts, and the countdown array from
64 to 32 bytes. In standalone x64 code the compiler reads two 16-byte
chunks for the idle check instead of four. The x86 standalone function's
stack allocation drops from 80 to 40 bytes. These are code-generation
observations, with receiver throughput still unmeasured.

The existing command and contract tests pass for both versions on both
widths. The contract test also verifies a `UINT32_MAX` delay, a partial
advance leaving one tick, and an advance of `UINT32_MAX + 1` that makes the
IRQ eligible. Only the chip implementation and its private command test
include the private layout. The functional and size receipts hash to
`52fa82a0003e1243a2af4306560ca06176acd07359da32e9cc399db839011f3d` and
`4a30fecf8f38cf8a4eeaea8d7abc0c077dcf1e63b393c6fcddac25d71d846b25`.
The existing Board IRQ lifecycle and interrupt phase tests also pass on
both widths with only the PIC archive replaced in each test link. This
covers chip-to-board IRQ delivery and the CPU acknowledgement boundary.
The receipt hashes to
`7bdf2ed94f07add361e7e53b80536641ccf60aedf4fb67be4f907a0b119b7ce6`.
The variant is outside the frozen release.

### Compute the PIC in-service priority once per selection

The selector walks requests in rotating-priority order, but previously
recomputed the same effective ISR priority for every eligible line. The
scratch variant reuses the existing EOI selector to compute it once and
compares the loop offset directly with that rank. Special Mask mode only
removes ISR bits, so the raw highest rank is at least as urgent as the
effective rank. A blocked cascade can therefore qualify for Special Fully
Nested service only at the effective rank, with the raw ISR still checked.
This eliminates the repeated service scan and 21 source lines without
additional state or a second interrupt-selection path.

The rank predicate agrees over all 4,194,304 combinations of rotation,
raw ISR, special mask and request rank. An actual old/new C selector
comparison matches status, line, vector and cascade over 2,097,152 mixed
request states on each host width. The existing PIC contract and command
tests also pass on both widths. The receipt hashes to
`5870049113c890e6c71dda8953a8a83162433f2fd4868cf54bcd623aa424d097`.
The Board IRQ lifecycle and interrupt phase tests pass on both widths
with both PIC edits. Their receipt hashes to
`8484b60c544d13fb05958dca2fde425cb13dbd6489e6e13e63e5fe321d91f457`.
This experiment uses the narrowed countdown in both arms and remains
outside the frozen release.

### Classify the following instruction byte once

The earlier four DIR sample sets assign about 23–27% of worker points to
recognizable CPU decode/execution/timing symbols, 28–31% to routed memory
and bus symbols, and 25–36% to scheduler or device symbols. These are
140–236-point windows from earlier binaries, grouped by symbol spelling. Inlined work stays
with its containing symbol. The figures guide which owners to inspect;
they are not exclusive-time measurements of the current batch. The
aggregation receipt hashes to
`821646f797c691bdfdcb1ab1b08cca9f8b7ea137c2b581659559bd2e77636291`.

The primary timing classifier previously checked and read the following
byte for memory classification, then walked the operand-required opcode
conditions and read that byte again. The scratch edit loads it once and
checks the operand-required list only when the byte is absent. It keeps
the truncation rule and the SETcc ModR/M offset. It removes five lines and
adds no table, state, interface, or timing formula. The isolated old/new
classifier outputs agree for 139,776 input classifications on each host,
including missing bytes, every following byte, and every SETcc operand
byte at the start and near the end of the capture buffer. The full timing
source also compiles with strict warnings on both widths. The receipt
hashes to `4bbe19b848bc24c232889630ae09845e347609115e70ec00d9c541c4e68eb376`.
Replacing only `cpu_timing_model.c.obj` in the frozen-source no-PGO CPU
archive passes the existing 8086, 80186 and 80286 timing ledgers and the
80386 secondary timing fixture on both widths. The timing-test receipt
hashes to `8ff0f849e33bbb25d43c1d73c574860544ea50d3b45fb5989f549ed802de2a56`.
The PIC and timing-classifier receiving binaries share an exact baseline
per width. Each substitutes only its intended archive and reproduces the
same two-million-retirement firmware trace. The checkpoint receipt hashes
to `f373c94582597f9c2e6a636d60646d464aacabace94f245e4e1f4164cd126eef`.
The shared baseline lets the next DOS comparison cover both candidates
with one baseline boot per width. Receiver performance remains unmeasured;
both edits are outside the frozen release.

### Select combined PIC and timing reductions after P37

Both timing edits share the existing CPU timing source. The primary
classifier uses one operand-byte read. The repeat ledger indexes its seven
string forms directly and preserves all 24 populated timing rows. The
existing string/port timing and CPU ledger tests pass on both widths. The
paired PIC edit combines the proven countdown bound with one in-service
priority scan. The existing PIC fixture now checks the largest supported
countdown and a larger advance. The exact joint receiver matches 2,000,000
retirements, 12,429,020 ticks and trace `4b81a34b5fd72b2a` on both widths.

All four no-PGO receiving arms were tested with the same baseline per
width and reversed orders across widths. PIC alone changes x86 DIR from
3.527 to 4.278 s. Timing alone changes x64 from 2.898 to 3.511 s and x86 to
4.620 s. The joint arm changes x64 to 2.959 s and x86 to 3.578 s. Joint DIR
worker cycles per retirement change by -0.15% and +0.32%. Joint boot wall
time changes by +6.63% and +4.04% while boot worker cycles per retirement
change by -0.11% and +3.25%. The separate results therefore do not predict
the combined throughput. On x64 the timing-only and joint runs contain
byte-identical Core execution and timing functions at the same addresses.
Do not assign the measured difference to a change in those function bodies.
The checkpoint, paired results and code identity receipts hash to
`fdda923f68db4b4d4751af4aeb5a620a0704ff053ca3e90de38549d91da740c2`,
`7d26b11e21878826e487718b6dc8d0c19de614cab2fb2fa8462061bee53fbe40` and
`8ab9a7294ca7e085e6d8441af42bde7b81095c171cc47c76ef4e6f6d3d56f386`.

The corresponding x86 486SX address-only ModR/M arm again loses around
20% in the fixed address fixtures. Combining it with the shared
width-aware register lookup removes 434 lines from the current decoder,
passes the 1,578-case address matrix per profile and width along with the
existing decode/fetch-fault and GPR fixtures. The no-PGO samples compare
one million retirements per arm and preserve guest ticks and register
results. The combined change stays between -3.54% and +1.03% in x86 host
cycles per retirement and between -6.82% and -0.01% on x64. The
qualification and throughput receipts hash to
`c8e810e89fe430d42f2a9c82c9783ad872f52394dc29409e2a3038291a1759f8` and
`5fe7daf22fb95527834b164866a848f4cc1188d6ede66f195dee159f0e403fd4`.

Adding the register decoder to the selected PIC/timing receiver shortens
that x86 decoder from 4,544 to 2,144 aligned bytes. The Core run and CPU
refresh retain their measured spans, and the firmware checkpoint agrees.
The x64 DIR sample improves from 2.939 to 2.835 s. In x86 the same exact
pair moves from 3.666 to 4.316 s, then from 3.989 to 4.370 s in the reverse
order. Worker cycles per retirement rise by 4.97% and 4.23%. The reverse
pair retires exactly 3,293,184 guest instructions in both arms. Replacing
only the register decoder's object in the baseline archive changes x86
boot from 44.901 to 48.511 s, DIR from 3.849 to 4.207 s, and DIR worker
cycles per retirement from 2,095.62 to 2,166.58. This reproduces most of
the normalized x86 slowdown without the PIC or timing classifier edits.
Keep the register decoder outside release qualification. Its isolated
receipt hashes to
`9213c5075304f410e6c6d2832bb3f1fade88fd7e82aae51413d36c64d87a6487`.
The joint paired receipts hash to
`590d494fecba0109808716ca4a6b63087e28d81c0f88e3c3dd6707a32e6adc9b` and
`40a8ae26b0d5c1bf21e546d454efccfa652f56fbdfa5e4b967d8bc0ad61b1609`.

The Machine clock output sample experiment remains outside this release.
It preserves the firmware trace and passes the executor, lifecycle,
trace and cold-reset-failure probes, but changes control flow in the run
loop and shows no throughput gain. The two-pair fixed-work receipt shows
+4.47% host cycles on x64 and +1.23% on x86. Do not add more run-loop
branches for the same output store. The sample receipt hashes to
`c1b2bb4798523771de82ce8fce786bbb02a928c941d9cea2a2acb38af84c78be`.

The combined PIC and timing batch passes 717 unit tests and 48 integration
tests on each width. P38 contains the shared source and test changes. P39,
P40 and P41 deliver the artifacts by product ownership. The matching PGO
receiving trace and the DOS boot, DIR, input and pause measurements are
recorded with the sixteen EXE identities in the [release receipt](t594-s7-pic-timing-release-results.json).
### Separate CPU timing ledgers from Machine ownership edits

The CPU batch consolidates the common timing-ledger priority chain while preserving
the profile-specific fallback boundaries. The primary model dispatches XLAT, WAIT,
BOUND and the real-mode LES/LDS forms under their shared 386 admission checks.
The existing opcode, mode and operand rules remain in effect. The two production
files change by +74/-123. The CPU timing ledger, string I/O, BOUND, LES/LDS and
preview tests pass on both widths. The symbolic selector comparison covers
20,480 cases per width.

The first combined build included three Machine changes for shutdown observation,
DMA wait service and ROM route ownership. The x64 normalized DIR cost increased
7.51% and 4.66% in opposite-order pairs. In the split, each candidate changes
exactly one of the baseline's 41 static archives. All six PGO-off runs match the
two-million-retirement firmware trace `4b81a34b5fd72b2a` with 12,429,020 guest ticks.

| Width and arm | Cold boot to DOS | First DIR | Host cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64 baseline | 37.643 s | 3.287 s | baseline |
| x64 CPU only | 35.227 s | 2.901 s | -8.56% |
| x64 Machine only | 36.432 s | 3.866 s | +1.95% |
| x86 baseline | 54.451 s | 4.368 s | baseline |
| x86 CPU only | 52.923 s | 3.820 s | -3.01% |
| x86 Machine only | 49.416 s | 3.960 s | -1.95% |

The CPU pair is selected for release. The x64 Machine-only DIR increase leaves
its three changes outside this batch. The linked x64 Machine-only binary adds
32 static instructions to the Machine execution loop and 18 to the scheduler.
The ROM read callback drops from 35 static instructions to 11. The CPU timing,
instruction execution and memory-route functions keep the same instruction
counts. A second linked comparison keeps the new CPU, shutdown and ROM code
fixed and removes only the DMA-wait object change. Its exact guest checkpoint
passes. Here the DMA edit accounts for the scheduler's 18 extra static
instructions, while the linked Machine run loop keeps the same count. The
runtime effect of that isolated difference still requires measurement.

### Screen reset fetch and Machine callback reductions on P45

The next no-PGO cohort shares one reference executable per host width. The
guest image, host processor and untouched archives match. Each candidate
preserves 2,000,000 retirements, 12,429,020 guest ticks and trace
`4b81a34b5fd72b2a`.

| x64 isolated arm | First DIR | Host cycles per DIR retirement vs reference |
| --- | ---: | ---: |
| Reference | 2.724 s | baseline |
| Reset-fetch address admission | 2.716 s | -0.47% |
| Shutdown and ROM without DMA wait change | 2.740 s | +0.08% |
| Full Machine, including DMA wait | 2.772 s | +1.25% |
| String and port form table | 2.876 s | +3.42% |
| Single timing-origin publication | 2.844 s | +4.02% |

The x86 isolated reset-fetch and reduced Machine arms cost +2.24% and +2.08%
per DIR retirement. Together, those two arms change x86 cold boot from 42.998
to 42.339 s, DIR from 3.401 to 3.374 s and cycles per retirement by -1.33%.
The x64 combined DIR changes from 2.738 to 2.808 s, then from 2.738 to 2.758 s
in reverse order. The corresponding cycle increases are 2.45% and 1.19%.
The reverse x64 boot takes 34.705 s versus 34.015 s for the reference.

Retain the combined reduction for its smaller reset predicate and single
route-admission owner, with the measured x64 cost recorded. The three
production files total +19/-39. The existing shutdown test adds a count
assertion for HALT and shutdown, +5/-3. The DMA wait change stays out of this
batch, as do the two slower timing candidates. The string/port table adds a
dependent indexed load, and the linked timing-origin candidate increases the
integer selector's static stack references from 184 to 228. These findings
show differences in generated code. They do not measure executed spill work.

### Select transaction ownership and CPU memory-boundary reductions after P49

The bus transaction now clears the DMA snoop latch at BEGIN and invalidates
external-cycle locality at DMA HOLD acknowledgement, before publishing each
event to an observer. Release no longer binds the transaction trace callback.
The hardware transitions retain the same placement with or without tracing.
The grouped fields occupy the same total Machine allocation on both widths.
The existing transaction observer test checks that BEGIN sees a cleared latch.

The other selected changes let the CPU's existing WAIT deadline supply the
only later TEST sample, reuse the physical span decision in read and write,
and call the 486SX read-completion ledger only from its admitted path.
The four changes total +160/-200 source lines, four existing test files
total +32/-23, and no new test target, public API, stored clock or executor
is introduced. The obsolete standalone WAIT poll declaration is removed.

In the single matched no-PGO comparison, 39 of 41 archives are identical.
The CPU and Machine archives are the only differences. Both widths match
the two-million-retirement firmware trace and all 12,429,020 guest ticks.

| Width | Boot | First DIR | Cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64 | 34.925 to 33.185 s | 2.778 to 2.645 s | -4.39% |
| x86 | 44.488 to 41.041 s | 3.513 to 3.321 s | -5.27% |

Candidate key echo stays within 35 ms and pause within 19 ms. The original
one-second DIR requirement remains open. The raw matched receipt hashes
to `ff06ef5555cfd91c94557f35d0268cefed773d51b1b34593d5bd0b415f120f7d`. This qualifies the combined sources for the
normal release gate. No per-edit full suite was repeated.

The [P50-P53 release receipt](t594-s7-joint-core-release-results.json) records both full host-width
inventories, all sixteen deployment identities, and the separate PGO
receiving comparison. The MyNES native-window test on x64 failed its first pixel read and passed in isolation with the unchanged test executable. The receipt retains both outcomes.

### Select shared Core reductions after P53

- Resolve the physical span in one traversal of the existing priority order.
  Higher-priority partial claims retain their precedence, including byte faults
  and already accepted prefixes.
- Use one owner for DMA HOLD, acknowledgement, advance and release. Keep the
  existing admission checks in the scheduler so an idle bus does not call the
  grant routine.
- Clear the cache and bus access ledger in the 486SX path that writes it.
  Other CPU profiles skip the per-instruction clear. CPU construction and bus
  rebind still initialize the state.
- Pack the six private segment descriptor flags. GCC reports a change from
  20 to 16 bytes per descriptor and from 308 to 268 bytes per CPU snapshot on
  both widths. Existing descriptor, exception and SMM tests cover its consumers.

The selected production changes total +82/-109 across five files. There is
no new public API or additional executor, clock, memory route or test target.
The paired no-PGO comparison changes only the CPU and Machine archives out
of 41 link inputs. Both widths match the two-million-retirement firmware
trace `4b81a34b5fd72b2a` and 12,429,020 guest ticks.

| Width | Boot | First DIR | Host cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64 | 33.299 to 32.155 s | 2.684 to 2.593 s | -2.30% |
| x86 | 41.428 to 40.669 s | 3.351 to 3.297 s | -1.82% |

Candidate key echo stays within 36 ms and pause within 16 ms. The original
one-second DIR requirement remains open. The matched receipt hashes to
`302f58d06b126d3893c5c43498261c4096bc0ff1f3739d9d87e84f5550dbe72a`.

The root GCC Release graph also retains native code alongside LTO IR in the
same three Core archives. Registered unit targets use native linking and
section collection. Product and integration targets keep their existing link
options. Both generated graphs assign native linking to 495 registered unit
executables, 448 of which link the affected Core archives. Separate corpus
builds retain their original configuration.

The [P54-P57 receipt](t594-s7-packed-core-release-results.json) records the full qualification, all sixteen
product identities and separate PGO receiving results.

### Keep exception delivery off the ordinary instruction completion path

The old completion routine reserves storage for a rollback CPU snapshot on
every call. Separate exception delivery into its own private function and
keep the existing bus-lock completion and repeated-instruction rewind in the
ordinary path. The exception handler receives the same pre-rewind EIP. The
V30 branch now owns resets of its six private decode fields. Intel profiles
skip those stores. The change is +31/-25 in one source file, with no new
public declaration, retained state or alternate instruction executor.

In the linked no-PGO probes, `ExecFinal` shrinks from 1,632 to 192 bytes on
x64 and from 1,904 to 256 bytes on x86. The main execution entry retains its
previous size and static stack reference count. Existing tests pass on both
widths for exception delivery, V30 BUSLOCK, control state and 486SX repeat
timing. The exception fixture covers 1,321 pair decisions and 176 divide
return contexts per width.

Both matched pairs have 40 identical archives out of 41. They preserve the
two-million-retirement trace `4b81a34b5fd72b2a` and 12,429,020 guest ticks.

| Width | Boot | First DIR | Host cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64 | 36.261 to 34.503 s | 2.675 to 2.640 s | -1.72% |
| x86 | 41.399 to 40.366 s | 3.325 to 3.209 s | -3.02% |

The one-second DIR requirement remains open. The matched comparison hashes
to `406482d2083938b9b50ce49c1c9ccfef4ac51346babed4b917475b31a3d0bfe8`.

Leave decoded prefix reuse out of this batch. In the x86 isolation, the
prefix change increases `_execution_refresh` static stack references from
777 to 823 with and without the NEC reset cleanup. The bounded-prefix
variant keeps all 823 references. The first full pair shows 4.50% more x86
boot cycles per retirement with prefix reuse. Two reference links have
byte-identical `.text` yet x86 wall-clock boot ranges from 41.512 to 49.406
seconds, so the observed wall-clock difference alone cannot be attributed
to the source edit.

Leave bus-lock inlining out of this batch. Inlining the inactive-lock check
with the full completion body grows the linked x86 execution entry from
17,280 to 21,792 bytes. The x64 pair shows 18.15% more DIR cycles per
retirement with that change combined with the exception split. Keeping the
existing bus-lock owner out of line retains the smaller completion routine
and improves the matched pair on both widths.

### Compact segment snapshots and narrow bus timing admission after P61

Pack the existing private descriptor metadata into two bytes. This changes
the descriptor from 16 to 12 bytes and the CPU snapshot from 268 to 228
bytes on both GCC host widths. The system type retains its existing alias
with the executable field. The debug export and SMM serialization retain
their existing representation. A layout witness checks 14,336 combinations
of segment kind, DPL, access, type and descriptor flags on each width.

The normal memory path now calls 486SX bus preparation and write completion
only for that profile and outside preview. The authoritative bus routines
still enforce their existing timing admission. The legacy segment check
tests geometric wrap before loading profile and privilege state. The
offset boundary check agrees at 1,787 cases covering every transfer width
and its wrap transition. The source edits total +47/-45 in three files.
Eight test files update only existing member accesses, +14/-14, with no
new fixture or test target.

Both widths pass existing descriptor-system, LES/LDS, SMM and exception
coverage for the snapshot change, and bus timing, execution bus, V30
memory and BUSLOCK coverage for the memory changes. The combined archive
passes descriptor-system, execution bus and 486SX bus timing cases on both
widths.

The no-PGO pairs share 40 of 41 archives. They match the same
two-million-retirement trace `4b81a34b5fd72b2a` and 12,429,020 guest ticks.

| Width | Boot | First DIR | Host cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64 | 32.524 to 33.883 s | 2.934 to 2.671 s | -9.29% |
| x86 | 40.871 to 41.298 s | 3.273 to 3.274 s | -0.22% |

Both boots remain within the acceptance limits. The modest increases in
boot time fall within the previously observed same-code spread. The x86
DIR wall result is essentially flat, and the one-second requirement stays
open on both widths. The measured space reduction and x64 DIR result
qualify the batch for the full release gate. The comparison hashes to
`dc739795b6bb0d8b25ec7dfd49e0a82ecf5c05cc7cbcd385f3cae5cf7730d84d`.

The [P58-P61 receipt](t594-s7-cpu-exception-release-results.json) records the full qualification, all sixteen
product identities and separate PGO receiving results.

The [P62-P65 receipt](t594-s7-memory-bus-segment-release-results.json) records the full qualification, all sixteen
product identities and separate PGO receiving results.

### P65 follow-up decisions

The trial combined a shared expanding-down bounds calculation, a smaller
private external-cycle layout and a scheduler bus-service gate. The gate
removed the existing generic CPU bus-service observation for 386. Its
untouched locality test failed in the first x64 qualification, which
passed 716 of 717 unit tests. Restoring the P65 scheduler call fixed
this on both widths. CPU remains the owner of 486SX write-buffer
eligibility. Focused recovery receipt:
`6283eb54f7548f923e635acde86c19385f37e557d5533cabc268a92999fed18e`.

The segment calculation preserves the boundary at the maximum 32-bit
limit. The isolated layout reduces the external-cycle state from 32 to
28 bytes and the whole Machine by eight bytes. Both preserve the firmware
probe's 2,000,000 retirements, 12,429,020 ticks and trace
`4b81a34b5fd72b2a`. The short probe does not predict the longer DOS result.

| No-PGO DOS comparison | Boot, baseline to trial | DIR, baseline to trial |
| --- | ---: | ---: |
| x86 combined, original order | 41.516 to 43.037 s | 3.313 to 3.665 s |
| x86 combined, reverse order | 41.554 to 40.725 s | 3.291 to 4.004 s |
| x86 segment only | 50.493 to 54.406 s | 3.712 to 4.299 s |
| x86 layout only | 50.493 to 41.859 s | 3.712 to 3.341 s |
| x64 layout only, original order | 35.281 to 41.362 s | 3.189 to 4.547 s |
| x64 layout only, reverse order | 40.211 to 46.306 s | 3.021 to 3.284 s |
| x64 layout only, inherited affinity | 40.797 to 43.980 s | 3.352 to 3.726 s |

In the x86 combined reverse pair, worker cycles per DIR retirement rose
2.62% and Core elapsed time minus worker CPU rose from 31 to 607 ms.
In the x64 layout reverse pair, normalized worker cycles fell 4.13% for
DIR, while boot elapsed time minus worker CPU increased from 3.103 to
9.620 s. With inherited affinity, DIR worker CPU rose from 3.203 to
3.578 s, while elapsed time minus worker CPU fell from 136 to 130 ms.
The observations identify where the elapsed time appears. They do not
establish one host scheduling or generated-code mechanism.

Exact binary and workload receipts, SHA-256:

- x86 combined reverse: `6de34ed86a2c46fb334c10b8bb933e4e67c465c0d6870706e2ab318e95d57582`
- x86 isolated: `50bfb0b50ad46e48ad0629477c3edd3763c8d473876063ec376028a1f97e7543`
- x64 layout reverse: `d42a065953010efbd498b3c511129a8df94007eddc848fa6bbbbc5fd589f8bb5`
- x64 inherited affinity: `8ad0ab81d1aae564e3e8efcc637e75eeb3dbc76e0b9074e5ccea91ab58d6cf85`

Withdraw both source candidates after the repeated wall regressions.
The full corrected trial passed 717 unit and 48 integration checks per
width. Those passes do not qualify the trial's throughput. All sixteen
working-tree EXEs were restored and rechecked against P65. The next
clock and CPU candidates use the P65 baseline.

### Group integration fixture builds with publication

The build-only integration target parallels the existing unit target.
A qualification build can request both fixture sets and publication in
one default-profile Ninja invocation per width. The bounded runner then
executes the same CTest inventories with zero build commands.

The full corrected trial qualified the grouped build in 621.42 s and
showed one startup metadata compile and one default NXVM link per width.
The former separate build stages totaled 843.01 s by the same accounting,
excluding PGO and CTest execution. Revisions and cache conditions differ.
After restoring P65 sources, both stable graphs were reconfigured. Each
exposed the build-only target and retained 717 unit and 48 integration
registrations. All P65 EXE hashes remained identical. Proof hashes are
`8b39bb41da31f82036948cff84e0f6b3e7d3380970db67e05ce7e644ed72ba08`
for the grouped trial and
`61a9c645cf591633bb009de07654e7f7e730525b757b574111fd9e5eca070fd6`
for the restored graph.

### Admit exact single-tick clock conversion

The existing code first rejects an accumulated value below the clock
denominator. In its 32-bit conversion path, subtract the denominator
once. If the difference is smaller than the denominator, the quotient
is one and the difference is the next phase. Larger deliveries keep
the existing quotient and remainder, and the 64-bit path stays intact.
The candidate adds five lines to the private Core clock implementation.

The arithmetic comparison matches 870,229 cases. The observed x86
MyOB300 firmware run encountered 761,508 one-tick conversions and 168
larger conversions among the nonzero, nonidentity cases. The current
P65-based clock and scheduler fixtures pass on both widths. The
forward/reverse, no-PGO firmware comparison preserves 2,000,000
retirements, 12,429,020 ticks and the full trace. The x64 clock-only DOS
pair takes 40.390 to 42.787 s to boot and 3.389 to 3.442 s for DIR.
Worker cycles per DIR retirement are 1,661 to 1,658. This pair shows
neither a clear speedup nor a material DIR regression. Clock-only
DOS receipt SHA-256:
`a40bc45ba14ee25400d6003caf19507a4cb9ea1b305fca2891fc472d5d80d8eb`.

The paired no-PGO CPU and clock bundle improves x86 boot and DIR but
repeats the x64 DIR regression. From the same baseline, the first x64
pair changes 2.684 to 2.980 s and the reverse pair changes 2.680 to
3.570 s. The x86 pair changes 4.457 to 3.768 s. Both retain the fixed
trace. Leave the CPU bundle outside the selected release. Its paired
receipt SHA-256 is
`97e7e3c289b51a7e071e88093f6161bc6386bff2db275e320c11dcc30c167dff`.

Comparing the clock-only and combined binaries isolates one substituted
CPU archive. On x64 GCC expands `_kma_write_physical` from 1,824 to
3,648 aligned bytes and duplicates external-cycle publication and bus
completion calls in its generated body. `_execution_refresh` grows
from 16,960 to 17,696 aligned bytes. The x86 write body grows from
1,648 to 1,744 aligned bytes. Static size and placement differences do
not establish which blocks account for the measured cycles. Keep
physical address normalization in its original location in the next
CPU experiment. Code layout receipt SHA-256:
`249818e3ef897ae54f0805216cc32777b375d7a0f8616819ef838e6c1fcf7d51`.

The [P67-P70 receipt](t594-s7-p65-clock-release-results.json) records the full qualification, all sixteen
product identities and separate PGO receiving results.
## P71 App unit links and next CPU screen

The repository's existing Release unit-link policy can use the native
members in GCC fat LTO archives. It now takes the product unit targets
from the aggregate unit build graph, after the final App tests register.
The firmware generator remains outside that policy. The prior graph
left seventeen App tests per width on the ordinary link path. Fifteen
of those link one or more X86 Core archives.

Comparing the generated Ninja graph before and after the change found
706 executable link commands per width. Exactly seventeen changed,
all registered CTest units. Each change adds only the existing
`-fno-lto` and `-Wl,--gc-sections` flags. The other 691 links per width,
including product and integration executables, match. The targeted
builds took 2.35 s on x64 and 2.12 s on x86. All seventeen affected CTest
units passed on each width, and the immediate Ninja dry run reported
no work. The sixteen P70 artifacts match their published SHA-256 hashes.
This records the targeted build time; it does not estimate a full
release speedup from unrelated earlier builds.

- Graph receipt SHA-256 `5f994c7fa1a3d417552e054bdc8639296a42957fe631865f01546e886de75e53`.
- Targeted build and test receipt SHA-256 `5045470f1f733c4a63c0a2b8e5bce2a6d69b1f60b04a72a06670193973293af4`.

On the separate CPU screen, the clock-only reference and each draft
matched the two-million-retirement firmware trace on both widths.
Each draft replaced only the CPU archive. The table uses the mean of
two opposite-order runs, in process CPU seconds, with PGO disabled.

| CPU archive | x64 | x86 |
| --- | ---: | ---: |
| Reference | 2.055 | 2.500 |
| Preserve lane normalization order | 2.063 | 2.570 |
| Initialize opcode traits and remove the write-only marker | 2.156 | 2.445 |

The traits draft shrank `ExecBoundary` on both widths. On x64 the
watched memory dispatch bodies retained their size and instruction
counts. On x86 `_execution_refresh` grew from 17,472 to 20,976 bytes even
though its static conditional branch count went down. The layout
changes show that the compiler recast more than the edited condition,
but do not establish the dynamic cause of the timing difference. The
two drafts remain separate from the shipped source pending this
distinction. Screen receipt SHA-256
`0e3b9f2fbb7ca9f78855ae1313159f44a4ef332c40124b2248b09d756d11c2d4`.

The matched x64 no-PGO DOS run tested the combined traits draft first.
Only the CPU archive differed. The reference reached DOS VER in 38.119 s
and the first DIR prompt in 2.821 s. The draft took 43.323 s and 3.192 s.
Worker cycles per retirement rose about 12% at boot and in the DIR phase,
with slightly different retirement counts at the sampled prompt endpoints.
Thus the combined traits draft stays out of production. The linked code
audit rules out the earlier duplicated bus-write body as the explanation
for this draft. It does not identify which of the two source changes caused
the increase. The x86 short-screen gain does not qualify the joint change.
DOS receipt SHA-256
`ac0b11249f565880ad805c329d2aafc66dd11ec80d43384007675dbc53015be8`.

An x64 split screen holds the remaining forty archives constant and
reuses the matched reference and combined binaries. Both isolated forms
also reproduce the exact fixed-work trace. Mean process CPU seconds
across the two opposite orders are 2.086 for the reference, 2.125 for
the combined draft, 2.117 for table initialization alone, and 2.133
for removing the write-only marker alone. The isolated table change
reduces the aligned `ExecIns` span from 11,312 to 10,512 bytes, with 41
fewer static conditional branches, and moves `_s_read_cs` from offset
48 to offset 0 within its cache line. The marker alone leaves this
read function unchanged and removes one static instruction from
`ExecBoundary`. No isolated short-screen arm establishes a speedup.
It also does not reproduce the full-DOS combined penalty closely enough
to assign that penalty to one change or to instruction alignment.
Split receipt SHA-256
`20a746e18e44abda2841a46b285241cf3a05198f5729be0a9b8a504e1526dc42`.

## Single post-execution timing decision

After `ExecIns` the CPU checked the same fault, wait and stop fields
twice with opposite predicates. The stopped path only invalidates GPR
write history and the 486 repeat bookkeeping. It does not change the
tested fields. One decision now selects that path or completes the
successful retirement timing and observation. Production is +10/-14
lines in `cpu_instructions.c`, with one manifest entry refreshed. No
timing model, public interface, layout or test source changed.

The existing fault/entry, 486 repeat timing and execution lifecycle
fixtures pass on each host width. The candidate archive replaces only
`cpu_instructions.c.obj`; both widths match the reference at two
million retirements, 12,429,020 ticks and trace `4b81a34b5fd72b2a`.
Two alternating short runs average 2.039 to 2.008 process CPU seconds
on x64 and 2.508 to 2.516 on x86. The longer matched x86 no-PGO pair
reaches DOS VER in 44.662 to 43.448 seconds and the first DIR prompt
in 3.800 to 3.275 seconds, with normalized worker cycles lower at both
points. This single pair qualifies the source simplification for a
release run; it does not establish a repeatable percentage gain.
The one-second DIR goal remains open. DOS receipt SHA-256
`9653a473a783a61759735da0fca96d398df50c3615277e0c235ca51c69ee0b55`.

## Independent raster and carry checks during release

The EGA narrow advance already has a bounded dot count. When it is
less than the field period, the quotient is zero and the remainder is
the count itself. The draft skips the division in this case. The wrap,
wide-advance, IRQ and blink paths retain their existing behavior. Both
widths agree on four million arithmetic cases, including field edges
and the largest narrow advances. The existing video contract and
Compaq status fixtures pass. The board probe completes the same BIOS
video modes and matches 2,000,000 retirements, 12,068,570 instruction
ticks, status, visible cursor and RAM value. Compiled x64 code has a
branch around the narrow-path divide; its separate IRQ-phase divide
is still present. The earlier phase-reuse draft addresses that distinct
operation. The board equivalence run overlapped release work, so its
elapsed times are unsuitable for selecting either change. Receipt
SHA-256 `d368dae794d2ba244272c60085390a2e49451eb1f90193b734f5eb3e19f56346`.

The carry draft folds the width-specific ADD, ADC and SBB carry checks
over the already-masked operands. For ADC, the unsigned result is below
the first operand on wrap, or equal with carry-in when the second
operand is all ones. SBB borrows if the first operand is below the
second, or equal with borrow-in. The existing SUB/CMP paths retain their
comparison. Both widths agree with the current functions and a wider
arithmetic reference in 10,655,360 comparisons each. The existing ALU
and execution fault suites also pass on both widths. No test source,
layout, API or instruction timing changes. Receipt SHA-256
`8831c105e5e501e19ad7e250d9f23e0618b70e5ab8a76b1c51c5b0d274cc2c10`.
Each new receiver pairs the same forty other archives with either the
retirement-gate CPU archive or that archive with the carry object replaced.
Both widths reproduce the same two-million-retirement firmware trace.
Both drafts stay outside the release already under verification.

## Single scalar I/O timing selection

The string and port timing owner first classified each scalar I/O opcode
as a real-mode form, then selected the protected and permission-map forms
in a second switch. The draft selects the three existing ledger entries
together and removes unused transfer-plan writes from 8088 scalar I/O.
It preserves every timing entry, segment/operand check and repeat-state
boundary. The isolated source is +22/-39, with no new persistent data or
interface. Only the timing model object changes in the native receivers.

The paired model checks match 737,280 cases per width, with every opcode
and CPU profile, all repeat encodings, truncated prefixes, real-mode and
protected-mode inputs, and initial/continuing repeat state. The existing
CPU port and port-string tests plus the 80386 protected-I/O and 8086/80186
timing ledgers pass on both widths. These checks establish equivalent
selection. The source stays outside P77. The comparisons below determine
whether to include it in a later release.

- Model matrix SHA-256 `65eb51dd45cc13f580dfd263021a5ac3e670ddc3b939f3f03a4b3fe177b2ea6c`.
- Native tests SHA-256 `be53a62d6380f08b85849d0dc54337143ba610c0b6e5028d824e1eb59a94b3ce`.

## Firmware deadline callbacks and paired candidate results

The board deadline collector already bypasses an absent profile callback.
The bind check nevertheless required the callback, so MyOB300 implemented
one that always returned false. Binding now accepts an absent deadline
callback and MyOB300 omits it. The real profile deadlines remain in use.
The board fixture checks that a missing required finalizer still rejects
the bind without losing the pending refresh. It then binds without a
profile deadline and verifies the board deadline and refresh handoff.
Production changes are +2/-10 and the existing fixture is +2/-12.

Direct native builds of the fixture pass on both widths. The paired
no-PGO MyOB300 links replace only `machine_board.c.obj` and
`ob300_board.c.obj`. Both widths reproduce the exact same 2,000,000
retirements, 12,429,020 ticks and trace `4b81a34b5fd72b2a`. Opposite-order
pairs average 2.063 to 2.055 process CPU seconds on x64 and 2.531 to
2.508 on x86. These differences are small. The removal of one unnecessary
indirect call at every profile deadline check is the basis for selection.
Focused-test receipt SHA-256
`669c549f6d84ec2a3d2ae52dbd5fe249369ebe3d75127ee00f33f10b3a46cad`.
Paired receipt SHA-256
`5a0521979609286ffa11765994d13df605deeed9f66294a5a5c4f20053b91440`.
The stable Ninja release trees build the selected board and MyOB300 test
targets. Both widths pass the controller authority and MyOB300 board tests,
the source and test manifests, and the X86-NXVM corpus check.

The combined EGA draft passes the standard board checkpoints on both
widths after reusing the normalized IRQ phase and eliding division on a
same-field advance. Mean process CPU seconds move from 2.344 to 2.273
on x86, but from 1.680 to 1.758 on x64. In that x64 comparison the
same-field-only arm already costs 1.750, so phase reuse does not account
for most of the measured increase. A previous x64 pair favored the
same-field-only arm, so this evidence cannot assign a stable causal
penalty. Keep the stock raster path pending isolation. Receipts SHA-256
`a63995feb7d3c7ec1ee6a8cb7acdeb84e7cb7672707140dbfbf1c180aea09b13`
(x86) and `1fb2570ad278ad797d2b3cc5330656404bd1b2ff29d2a1cb3a8687697f57f32e`
(x64).

An isolated EGA blink guard tests whether the phase changed before
reading the captured-mode and cursor fields. Disassembly of the original
same-field candidate still reads those fields after an unchanged phase.
The guard passes the existing video and Compaq status checks and exact
board checkpoints. It changes mean process CPU seconds from 2.398 to
2.305 on x86 and from 1.711 to 1.773 on x64. The isolated guard also
stays outside the selected batch given the x64 increase. Receipts SHA-256
`0bed980da02983389b2ac8d789ffc413d81edd1afd15672e8de2a61c249b836c`
(x86) and `8773a116f9c6bae03900c6e7e7d77a96861708c140d483a154079e446598155a`
(x64).

All four CPU arms (reference, carry, scalar I/O, combined) reproduce the
same fixed firmware trace on both widths. The paired x64 real DOS test
of the combined draft improves boot to VER from 37.341 to 35.871 s,
while first DIR grows from 2.708 to 3.131 s and worker cycles per DIR
retirement rise by about 15.9%. The exact short trace does not establish
whole-workload performance equivalence. Do not select the combined draft.
DOS receipt SHA-256
`39248d8e6d669dd5beb165101c9aecf52a48b36017662df9254fd3d7c538cefc`.

The x64 scalar I/O draft alone was run first in the next DOS pair.
Against the matched reference it increases boot to VER from 44.357 to
45.631 s and DIR from 3.412 to 3.824 s. The DIR interval retires
3.293 million instructions in the reference and 3.281 million in the
draft. Worker cycles per retirement rise approximately 12.1%. This
isolates a material regression to the scalar I/O arm in that comparison.
The workload does not establish that the scalar I/O selector itself is
the hotspot. Retain the production timing selector. Isolated receipt
SHA-256 `299b8f259afe15f95ea20fafe2e9a5d6fb27e52aaa196291ea0b7cca484b4636`.
In the x64 linked receiver, the hot `ExecIns`, `ExecBoundary`, CS read
and machine-run symbol locations, instruction counts and branch counts
match. The execution-refresh symbol moves from offset 32 to 48 in its
64-byte line with the same span and counts, and the cold `ExecIns`
symbol moves by 384 bytes. This measures a layout change to investigate.
It does not establish that alignment caused the runtime difference.
Linked layout receipt SHA-256
`19db528efc87ae211ab2c5bfb251ba598a542a2019875f635d3864c5138d0978`.

The carry-only x64 DOS pair reaches VER in 46.174 to 45.256 s and DIR
in 3.995 to 3.959 s. Worker cycles per DIR retirement fall about 4.0%.
The x86 pair reaches VER in 55.439 to 53.350 s and DIR in 4.240 to
4.210 s. Both arms retire 3,293,184 instructions in the DIR interval.
Worker cycles per DIR retirement fall 1.66%. The pairs do not establish
a repeatable percentage gain, but show no comparable regression to the
scalar I/O or combined CPU arms. This qualifies the carry predicates in
isolation. The draft is +14/-14 and
leaves opcode decoding and instruction timing rows in place.
Receipts SHA-256
`20f4f6564800aa7568f97d7f9c6b8bbc9dee79f08a66a7b7ec911e68d49f02fb`
(x64) and `ea422c30b8e95a47b20e9f84eaa3898174d5cab593bc111f39d8489d5ab6c98a`
(x86).

With the optional board deadline already applied, adding the carry change
still matches the firmware trace on both widths. The paired links share
40 of 41 archives. Short-screen process CPU means change from 2.094 to
2.102 s on x64 and from 2.508 to 2.602 s on x86. The x86 increase warrants
a real DOS check of these same linked binaries before the release batch.
Short-screen receipt SHA-256
`e2e64c3af30c4dd34f7146a2a3dab186e55c37cea2f3b213c18dbaeaaac66e11`.

In the first matched x86 DOS pair with the board deadline change common to
both arms, carry shortens boot to VER from 51.700 to 50.599 s but increases
DIR from 4.162 to 4.528 s. Worker cycles per DIR retirement rise about
9.5% with 3,289,088 versus 3,284,992 instructions retired. This differs
from carry against the original board link. The x86 linked hot symbols
audited for `ExecBoundary`, execution refresh, CS read and machine run
retain their spans and conditional branch counts. `ExecBoundary` and
execution refresh move without changing their 64-byte alignment offsets.
The reverse run of the same binaries also increases DIR time, from 3.311
to 3.822 s, and raises worker cycles per DIR retirement by about 14.0%.
The four audited x86 bodies have the same normalized disassembly, leaving
address placement and unexamined instructions as possible contributors.
The cause is still unassigned. Keep the carry draft and its equivalence
proof separate. Only the optional board deadline enters this release.
DOS receipt SHA-256
`f5e82b4e69acb69722bf785d175cff2a4b0535c9e78b0a8b524057cd40af217b`
and `4f1319e748ed67eede1c9b4df16346aca960475df81ffcb816111177d80afae0`
in reverse order.
Layout receipt SHA-256
`dc5b460dec7e2f9ccdbc2e511e90ccfeff2cc9c9d5948e52afad1167b6f0e5af`.
Normalized disassembly receipt SHA-256
`b90e8b4ab2f0a639f675687f5c10785c4959a20c74f04bfa86c4708b0b4fed1d`.

The same two binaries expose 43 standalone ADD/ADC/SBB/SUB/CMP/INC/DEC
handlers per width. The x86 carry link removes 351 static instructions,
1,920 aligned bytes and 15 conditional branches across those handlers.
All 43 change their start offset within a 64-byte line. The x64 link
removes 32 static instructions and 192 aligned bytes and moves 37 handler
offsets. This rules out a simple explanation based on larger handler
bodies or extra static branches in the x86 link. Execution frequency,
branch behavior and address placement still require a dynamic comparison.
The archived earlier DIR sample sets do not name any of these handlers
directly, so they cannot resolve this interaction. ALU layout receipt
SHA-256 `268bd72fa3432be39746e9b0d738033a87c8fc11aefa143b7c91cb381fce5f1f`.

### Publish result-derived flags once

Parity, auxiliary carry, zero and sign currently take separate flag
publication paths that each update EFLAGS and check the same exception
field. The isolated draft computes their mask together and writes EFLAGS
once. Carry and overflow stay in their existing order. With an invalid
sign width the draft still publishes the earlier result flags, preserves
sign and raises the same exception. With an exception already pending it
preserves the original single-flag update before returning. The draft is
+35/-54 in the CPU file, with no new state, API, timing rule or test target.

The extracted production bodies agree in 4,849,664 comparisons on each
host width across every result-bit mask, all low-byte values, sign-width
boundaries, existing flags and pending/failing exception cases. The proof
keeps carry and overflow unchanged and uses matching fixtures for their
publication and failure ordering. This establishes equivalence of the
grouped arithmetic path. Both widths also pass the existing legacy ALU
and decimal-adjust tests, execution-fault events and V30 packed BCD tests.
These links replace only `cpu_instructions.c.obj` in the frozen no-PGO
CPU archive. Whole-machine throughput is still unmeasured. Proof receipt SHA-256
`a33782d8d721393f0f8bf60def44b1f31b5c10e470f90ef71a10162d3a45c41f`.
Native-test receipt SHA-256
`75dad1a8cf4b1c30cc7b7478eebae9ea917a94b9d0f8a1ea3ac3f8f1e588b1e5`.

No-PGO whole-machine receivers also agree on both widths at 2,000,000
retirements, 12,429,020 guest ticks and timing trace `4b81a34b5fd72b2a`.
Each pair uses the published optional-deadline board, with 40 of 41
archives held constant and only the CPU archive changed. These exact-trace
runs overlap full release testing, so their elapsed values are unsuitable
for candidate selection. Candidate trace logs SHA-256
`3161b115c1cae5d35877c840b6291865ad04a5436e5fbe32428ce9464b459606`
(x64) and `6d46d1f62680d2b1fd3fd451774779f12939373b99acf9e86d9674ce81b7760f`
(x86).

### Count the actual DIR instruction mix

One x86 no-PGO MyOB300 run counts retirement identities from submitting DIR
through the returned prompt. The probe uses the existing copied retirement
observer and the sealed reference archives. Its elapsed time includes that
observer and is excluded from the throughput comparison. The count is
3,282,113 retirements and 14,136,649 reported source ticks. Only 55,774
retirements are REP starts, continuations or zero-count forms (1.70% of
retirements and 2.11% of source ticks). This places a low ceiling on the
number of retirements a REP-only optimization can eliminate in this run.
Short conditional jumps account for 556,001 retirements, led by `JNZ rel8`
at 276,132 and `JB rel8` at 132,153. Near conditional jumps contribute
another 4,503. The count ranks instruction forms and does not assign their
exclusive host cost. Spectrum receipt SHA-256
`8649b88d4950f136764410a73a3bc22b9103cca4048caf6051e0bc942cbab8d5`.

Execution already evaluates the Jcc predicate, then the timing ledgers
repeat it with the saved FLAGS. The next isolated draft uses the execution
decision for short and near Jcc. The same private byte has mutually exclusive
views for the far descriptor type and the near branch result. LOOP and
SETcc keep their current timing rules. Sizes and adjacent witness offsets
of the private instruction record are equal, and the two changed translation
units pass the existing compiler flags in syntax mode on both widths.
Syntax and layout receipt SHA-256
`ffa10a5a479b6d9e04e2d5d21742a9480199b6b42cc149837aae9b17d00ecab7`.

All five CPU archive members were rebuilt against the candidate header.
Both host widths pass the real conditional-transfer matrix, including
taken zero displacement, plus the existing exception, V30 conditional
repeat and 486SX nominal timing checks. Each matched no-PGO MyOB300 pair
changes only the CPU archive and reproduces the 2,000,000-retirement,
12,429,020-tick trace `4b81a34b5fd72b2a`. The two candidate experiments'
reference links match across all 41 input archives and all PE section
bytes on each width. One reference can therefore serve both timed arms
after the release tests. These are correctness checks, with throughput
still unmeasured. Native-test receipt SHA-256
`17607e0efaa70ac0e422d560b1a9f50ff7950a35528299a5860dddd403718c07`.
Candidate firmware logs SHA-256
`08b569b242658f46647b885a9c954e66c3f06f16825a7e96f2391f44c3a3f4ac`
(x64) and `c90211369de0a881ff26beba100fe6a431e0746fbec5744a8d7c9f0d7ff4b2a7`
(x86).

### Instruction-entry checkpoint ownership

The remaining unconditional CPU checkpoint is assigned by `ExecBoundary`.
An inventory of the C sources finds 183 mentions of `oldcpu`: 133 in the
timing model, 18 in timing selection, 31 in instruction execution and one
in the debugger's snapshot access. These count source occurrences, including
comments and aliases, and do not measure runtime cost.
Undefined-opcode recovery and ESC restart restore the full checkpoint.
Exception delivery can choose it or an intermediate task checkpoint, and
the V86 IRET monitor trap deliberately replaces it on older profiles.
The debugger separately exposes the instruction-entry snapshot. These
uses require preserving rollback and observation while reducing redundant
timing reads. The branch draft does that without deferring or truncating
the checkpoint. Reworking checkpoint creation would require coverage of
those mutation and restart boundaries; the inventory alone supplies no
throughput estimate.

### DOS comparison of the two CPU drafts

The matched no-PGO x86 DOS comparison ran combined result flags, reference,
then branch decision reuse. All arms used the same disposable input and
changed only the CPU archive. Boot is measured through DOS `VER` and first
`DIR` through the next ready prompt.

| x86 arm | Boot | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| Combined result flags | 50.520 s | 4.098 s | 2407 |
| Reference | 42.451 s | 3.450 s | 2044 |
| Branch decision reuse | 49.287 s | 3.272 s | 1955 |

The result flag draft is rejected. Its x86 release link expanded three
specialized flag functions from 324 to 449 static instructions, despite
the source reduction. This establishes code growth but does not isolate
its dynamic contribution to the slowdown.

The branch draft is also rejected in this form. Reversing the x86 run
order reproduced slower boot (53.316 s candidate, 43.832 s reference).
First DIR improved on x86 (4.263 s versus 4.462 s), but grew on x64
(3.655 s versus 3.381 s), where boot was approximately unchanged. The x86
boot worker cycles per guest retirement increased in both run orders.
Both drafts preserve the fixed-work guest trace. Neither is in production.

Receipt SHA-256 values are
`7c43017e47d642934dc817d749d1192da0dfa3c006aa04c3f93db760d89b6faf`
for the initial x86 comparison and
`51d7aeec972cc7e75c4771584ecd407d3a98b0c65170f75b6e56593962edee9d`
for the dual-width repeat. The result flag link analysis SHA-256 is
`f041b5ec229e908390c821189421bae43c53393b41fb897b2840a513d10ba01f`.

### Ordinary backing RAM read sizes

An isolated x86 memory object counted only reads reaching the ordinary
backing copy between first DOS `DIR` submission and the next prompt.
It counted 474,032 one-byte copies and 1,031,761 two-byte copies, with no
other widths. This excludes reads satisfied by a device provider and
does not establish the frequency in other workloads. The instrumented
run establishes width frequency only. Log SHA-256
`afb387f0cdd88a21851f3d26683d18621bb202d29338a3f3bf529aa0edec9079`.

An x86 trial substitutes only the Machine archive. GCC emits a direct
load and store for each of the two narrow widths and retains the existing
copy call for the general case. Both arms reach the exact two-million-
retirement checkpoint and its timing trace. With the same retirement
observer in both arms, boot takes 66.557 s with the reference and 64.790 s
with the trial, but first DIR takes 5.157 s and 6.341 s respectively.
Worker cycles per DIR retirement also rise from 3,018 to 3,685. The extra
width branches and changed instruction layout are visible in the linked
code; this run does not isolate their dynamic contribution. The clean
runner is used for the reversed comparison because observation adds work
to the very phase being measured. Observed receipt SHA-256
`4866ce8249b7dd4ed2db4ae6f79b11970b8716742f607453ca6bacc95715f91a`.

The reverse-order clean x86 pair confirms the DIR regression. First DIR
goes from 4.526 s to 4.800 s and worker cycles per retirement from 2,612
to 2,740. Boot goes from 55.841 s to 59.686 s. Both receivers again match
the exact fixed-work trace. The compiled routed-read function grows from
415 to 444 static instructions, with 52 to 54 conditional branches and
the same eight call sites. The narrow copies do eliminate the dynamic
copy call on those branches. The whole path still costs more in both DIR
pairs. Close this draft without widening it to other scalar sizes or
changing the production memory route. Clean receipt SHA-256
`32fa161aa52c69184d3c51196e534483b7afe7da270e1af51196506a0b09d49a`.

### Materialize retired instruction details only when requested

The deterministic Machine uses the existing fault-only diagnostic provider
when no retirement observer is attached. This draft makes that same
admission decision suppress the successful-retirement CPU observation copy.
Standalone CPU tests and verified-physical or observed Machine execution
retain the complete snapshot. Fault callbacks and guest timing are unchanged.
Only the CPU archive differs in the linked no-PGO receiving pairs.

CPU completion, fault/event, V30 emulation, Machine retirement observation,
and memory inspection pass on both widths. The observed firmware runs match
the two-million-retirement trace `4b81a34b5fd72b2a`. The unobserved fixed-work
runs match 12,429,020 guest ticks and PC `000e4fd5`. Paired process CPU times
in that fixed workload differ by less than 2% on either width.

| DOS pair | Boot reference / draft | DIR reference / draft | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64, inherited affinity | 44.375 / 42.513 s | 3.925 / 3.320 s | 2344 / 1944 |
| x86, inherited affinity | 44.110 / 48.186 s | 3.270 / 3.548 s | 1942 / 2115 |
| x86, all receiver threads pinned, opposite order | 46.743 / 50.629 s | 3.705 / 4.303 s | 2024 / 2029 |
| x86, worker isolated from other receiver threads | 77.612 / 77.333 s | 5.792 / 7.630 s | 2334 / 2351 |

In the pinned x86 pair, worker DIR CPU time falls from 3.375 s to 3.297 s
and the wall interval inside Core grows from 3.694 s to 4.290 s. The added
elapsed time is therefore outside charged worker CPU time, within the Core
call interval. This does not distinguish host scheduling from wait time in
an attached operation. Both guest runs exit successfully. The diagnostic
wrapper raised an error while restoring its own affinity after writing the
receipt. The exact disposable inputs were cleaned afterward and both
original media hashes were verified.

The x86 refresh body grows from 4,487 to 4,520 static instructions, with
its frame increasing by eight bytes. The x64 body grows by five static
instructions. Both retain the uncommon path's copy call. The listing shows
the added guard and layout changes; it does not explain the differing wall
results on its own.

With the worker alone on the chosen logical processor, DIR worker CPU time
is 3.922 s with the reference and 3.906 s with the draft. The 1.838 s
wall-time penalty again accumulates within the Core call interval outside
charged worker CPU time. Assigning the receiver's other threads to other
processors did not remove the penalty. Keep the observation-demand idea
out of the release in this measured form. The tests qualify its affected
contracts, with no resolved cross-width performance gain.

Evidence SHA-256 values are
`315c6f0cd6717706743cdd6538a930836f83333f4d3b6874ead5eb923e343f69` (CPU tests),
`1d7494deb133ad6dec4f84ce4c45661f3fd663a68c0ac0925b73a872f7487542` (Machine tests),
`bd5e575e2127c64056274bd8901f2cbd44c65f7e9ec9dc248287976fb9fae9ec` (fixed work),
`7181faeefe9e68135b75a971f7116b58f9dd3bef66c4b9713b2819a00970d7ff` (first DOS pair),
`0a7831322fbd7724391f34c6049cd26e917cc0ff503a27b6bcbb002f20a4bb8b` (pinned x86 pair), and
`55f3099dea6b6b7bcbfd946e9163a655efeac4d126d5c3dc0862cc0c3eae7f19` (isolated worker pair).

### Reuse frozen RAM page admission

The trial makes the two existing plain-page keys carry the admission fact
already required to populate them: initialized backing and frozen mappings.
Only cache fills check those facts. Byte-span containment is still checked
on every lookup. Backing replacement, address-decode changes and mapping
changes already invalidate the keys. Finalization clears the private RAM
data, including both cached page views, before it can be consulted again.
No route selection result, guest byte, API or new state is added.

The x86 no-PGO receivers differ only in the Machine archive and match the
two-million-retirement trace. In the first real DOS pair, boot and DIR
change from 43.966 / 3.412 s to 58.338 / 4.351 s. Reversing the order changes
55.700 / 4.895 s to 49.993 / 4.400 s. The same baseline itself varies by
over 11 seconds on boot. The first DIR worker cycles per retirement move
from 2,038 to 2,583, while the reversed pair moves from 2,881 to 2,540.
The four paired fixed-work samples on a single logical processor have
the same mean process CPU time, 2.391 s. The DOS comparison changes sign
across the two run orders, so the x86 throughput direction is unresolved.

The existing short Core workloads, with the same guest checkpoints and
four repetitions per arm, change median host cycles by +0.70% on ordinary
RAM, +1.33% on ROM, and -2.44% on a cold CPU cache fill. This isolates the
effects from host input and display publication. Timing and ROM route
semantics still require their normal receiving coverage.

The linked x86 read path removes the prefix checks for frozen geometry
and valid backing on hits. It still loads backing for the actual copy.
Static instructions grow from 415 to 422 in the whole routed-read body,
with the same 52 conditional branches. Evidence SHA-256 values are
`558e031c6ac416aee807c7b0dcde067b991f933106e5784a693ea4e90f85bb50` (first DOS pair),
`b7f1afd2c6673368c426af114b60d07625f2cac2ee41d36d0e3a91469a98f8db` (reversed pair), and
`d65cad9227dc95a2b5e712371eda30779b55c93c5fb8cce48ceb219d3e1dd4df` (fixed work), and
`42740052817499e754c84a23d5e66dfb3c15775d3bc67d561b28886af60aa394` (short Core workloads).

The x64 no-PGO guest comparison reaches the same fixed firmware trace.
Boot changes from 53.237 to 52.419 s and first DIR from 4.285 to 3.916 s.
Its DIR worker cycles per retirement fall from 2,448 to 2,236. On both
widths, memory-device registration, ROM route transactions, and memory
inspection pass. The existing RAM context test now warms the page before
finalization and requires the next read to reject the absent backing.
That test passes on both widths with the exact production memory source.

Select the change for eliminating repeated hit-path validation, with
the x86 variability retained above. Production is +3/-3 in one file
and the existing test is +2/-0. The two Core manifest rows are refreshed.
The x64 guest, Machine tests and finalization test receipts hash to
`ccfac60b37efd6d4a630b47ebf2796d4f65504d9058a78e825fdfc5316adce3b`,
`43a93b752b38d88c2ee4f0cab4da82bcf4c4345561e03b32e49c5314239e25e2`, and
`d9969545e89c3250429748c1d09dab868f07ed30b9a5e5cf1ce15da2e057e980`.

### Separate PIC cascade sampling from direct-input refresh

The draft keeps the existing Board phase for sampling the slave cascade.
The periodic callback updates only the master's cascade mask. The current
reset, programming and IRQ mutation paths still sample the direct levels.
The chip owns both input updates and still masks the cascade with ICW3.
This preserves the boundary between aging unmask delays and publishing the
resulting eligible cascade. One existing phase and its trace point remain.

The x86 and x64 IRQ lifecycle, PIC command priority, Board arbitration and
Board competition fixtures pass. The observable Board archive is rebuilt
for both tests that check scheduling phases. The paired no-PGO receiving
links change only the Board-Base and PIC chip archives out of 41 inputs.
Both widths match the two-million-retirement and 12,429,020-tick checkpoint
and trace `4b81a34b5fd72b2a`.

| Host | Fixed-work mean CPU time | DOS VER | First DIR |
| --- | ---: | ---: | ---: |
| x64 | 2.055 to 1.984 s | 36.124 to 40.926 s | 2.776 to 3.884 s |
| x86 | 2.398 to 2.383 s | 49.787 to 60.515 s | 3.671 to 4.745 s |

The first DOS comparisons disagree with the short fixed-work screen. The
linked CPU refresh and routed-read symbol entry addresses are unchanged on
both widths. Address stability on its own does not prove generated code
identity or isolate the slowdown. Evidence SHA-256 values are
`ab26bcb6368f78c2291f1b5e79ec22e26ceb495810c059738ffb60a6f6d2c0a3` (focused tests),
`7b8e6cf99e35a566bbb2f4dcdaf468d7cbc50e96ee5d706c1a7671a4d54a69bb` (fixed work), and
`ca80da6fac943356924906cfd7664e2e49052ec4a1dc9d3f60b61de6e81ac29e` (first DOS pairs).

The reversed x64 run starts the candidate first. Reference and candidate
reach DOS VER in 50.259 and 51.154 s and first DIR in 3.858 and 3.975 s.
Normalizing DIR worker cycles to retired guest instructions gives about
2,291 and 2,364 cycles per retirement. This pair shows a smaller decline
than the first ordering, and neither ordering reproduces the short screen's
improvement. The first x86 pair shows a larger decline. The measurements
do not isolate its cause. Drop this implementation from the release batch
and retain the existing Board phase and input handling. The reversed pair
receipt hashes to `7959025467848b7cec54e6ff78f774bd66a1ee86fc06c6ad40ca3cdde9ff20ca`.

### Admit external-cycle work at the bus call site

The draft moves the absent-provider check into an inline admission function.
Preview still performs neither publication nor accounting. A committed V30
cycle continues to count even without a provider, and the publication body
keeps the 486SX wait and overflow rules. Only `cpu_instructions.c` changes
(+17/-4), with no new interface or state. On each host width the existing
bus, fault-event, V30 elapsed and 486 nominal timing checks pass.

The no-PGO receiving pairs share 40 of 41 input archives and match
2,000,000 retirements, 12,429,020 guest ticks and trace `4b81a34b5fd72b2a`.
Disassembly confirms that the reference still calls the publication helper
at memory COMMIT and prepares arguments before the call. The draft checks
admission before that work. It also changes compiled port routine layout.
The whole PE text section falls by 1,600 bytes on x64 and 2,752 on x86.
Short-screen mean process CPU seconds are 2.023 to 2.117 on x64 and
2.453 to 2.445 on x86.

| No-PGO DOS comparison | DOS VER | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64, reference first | 36.526 to 36.884 s | 2.762 to 3.239 s | 1,652 to 1,924 |
| x64, draft first | 35.784 to 39.232 s | 2.900 to 2.684 s | 1,711 to 1,584 |
| x86, draft first | 45.029 to 42.308 s | 3.856 to 3.827 s | 2,242 to 2,263 |

Tables give reference to draft in both orders. The x64 DIR result changes
sign with order, and the x86 DIR difference is small. The removed call is
verified in the generated path. These runs cannot separate its savings
from the wider code-generation and host variation. Exclude this draft
from release: it adds an admission helper and repeated condition checks,
and the end-to-end measurements show no repeatable benefit.

Receipt SHA-256 values are
`70d1aa8a3b44466177dc1618d7ed139838905a5b7bbb66123e1c1b90dd307656` (focused tests),
`a143e2c181e346b7b740d9fe1d9efb2219ebde1db943cb7d3c341b60f81b3af8` (fixed work),
`b354be6d13270724a3f6046f7314ca55e659a4886de9f6f0fef9b79a1bd68280` (first DOS pairs), and
`9088f8bf9759b8a724249e702b1d1b467a586ea60f0379ea5a823ac7220a9ed2` (reversed x64 pair).

### Initialize page-walk state only while paging

The unpaged return supplies the physical address, zero attributes and the
existing paging flag. No consumer reads the remaining fields once that flag
is false. Move the full initialization below the paging check. The commit
path checks that flag first. The page-boundary validation, split-access
ordering, TLB handling and page-table side effects are retained. The draft
changes one function body and one condition in `cpu_instructions.c`, +5/-4.

The reference writes the full 36-byte translation record before checking
CR0 on both widths. In the matched draft disassembly the unpaged branch
writes 9 bytes in three stores. The x64 text section is 64 bytes smaller
and x86 text is the same size. Scheduler and translation entry addresses
stay fixed on both widths. The next fetch and instruction-boundary symbols
move by 64 bytes on x64 and 16 bytes on x86, so this comparison cannot
isolate the effect of those write reductions from code placement.

The existing paging, 486 TLB and execution fault-event checks pass on both
widths. The exact same reference binaries are reused after verifying the
41 archive hashes and executable hashes. Replacing only the CPU archive
retains the 2,000,000-retirement, 12,429,020-tick trace `4b81a34b5fd72b2a`.
Short-screen mean process CPU seconds are 2.031 to 2.039 on x64 and 2.453
to 2.406 on x86.

| No-PGO DOS comparison | DOS VER | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64, reference first | 35.397 to 38.235 s | 2.666 to 2.815 s | 1,579 to 1,673 |
| x64, draft first | 35.887 to 38.154 s | 2.725 to 2.866 s | 1,617 to 1,710 |
| x86, draft first | 42.712 to 42.898 s | 3.610 to 3.270 s | 2,126 to 1,952 |

The x64 regression repeats in the reversed order. The x86 DIR reduction
does not qualify this combined draft for publication. Keep the source
unchanged while isolating record initialization from reordering the commit
condition. The two changes have different generated branches and the paired
results do not assign the x64 penalty to either in isolation.

Receipt SHA-256 values are
`f224c5506ad846df2040d5d60d09eed74479c24c4b0036525862b4fbbd68d983` (focused tests),
`051415b104ca967eb5660ef226989c7b6aafa24dac3f54f6a8ae14f6982ed0ce` (fixed work),
`ebc2ccb7354a32b9af1d1662660a06414ae10126ca9182ada45e5e6e3a499aaf` (first DOS pairs), and
`9c431fa95f8a0e1071876d9561f80ce0d6d001e263676c9ead5884331f3dfd40` (reversed x64 pair).

Removing only the early full-record initialization (+4/-3) also passes the
same six focused checks and both fixed firmware traces. The baseline
executables are byte-identical to the first comparison. The compiled commit
function retains the original ordering of its two checks on both widths. The fixed
screen mean CPU time changes from 1.953 to 2.078 s on x64 and from 2.445
to 2.391 s on x86.

| No-PGO DOS, initialization alone | DOS VER | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64, reference first | 36.927 to 38.067 s | 2.960 to 3.576 s | 1,749 to 2,125 |
| x86, draft first | 42.456 to 41.038 s | 3.177 to 3.242 s | 1,910 to 1,925 |

The x64 penalty occurs with the original commit ordering intact. The
isolated draft also lacks the combined draft's x86 DIR improvement. Exclude
both drafts. The comparison isolates the source edit but does not establish
which instruction dependencies or code placement produced the host penalty.
The separate next draft uses the callers' existing one-page check to return
an identity translation before either page-walk function runs. Cross-page
operations still go through both preflight records and their existing commit
sequence. It has no new persistent state.

Receipt SHA-256 values are
`d007d56c7d1f62d53d353270624312c0f843f6a086bf2a08e76e2085e325388e` (focused tests),
`923c01b0f97a8619630cc8a11b11dc960075edb496d929836aca96b887902297` (fixed work), and
`72831e9a8b110c0cbe1d86d747a88f9cdd159b599aa152d17a7f7fa13e1a1681` (DOS pairs).

### Identify which ROM paths serve the DIR workload

The earlier retirement-address histogram cannot distinguish a selected
immutable ROM provider from a banked System Card route. In an x64 no-PGO
diagnostic receiver, count directly in both callbacks. Take deltas around
existing Core run slices so only worker activity enters the counts. The
same 41 sealed baseline archives were used, with only the two callback
translation units and the probe observer replaced for instrumentation.
The elapsed time of this instrumented run is excluded from qualification.

| Phase | Guest retirements | Immutable ROM queries | Immutable ROM reads | Banked card reads | High aperture reads |
| --- | ---: | ---: | ---: | ---: | ---: |
| Boot through VER | 47,253,590 | 71,945,366 | 71,945,006 | 45,136,236 | 0 |
| First DIR | 3,305,472 | 10,689,893 | 10,689,893 | 145,734 | 0 |

DIR performs about 3.23 immutable ROM queries and 3.23 immutable ROM reads
per retirement. Only 0.044 banked reads per retirement fall within this DIR
window, despite heavy banked reads at boot. This redirects DIR work toward
the shared immutable ROM path. It does not assign exclusive host cost, and
lower-layer RAM and other device traffic were not counted. Any reduction
must preserve registered precedence, reset aliases, span bounds and the
fallthrough rules of other device providers.

Probe log SHA-256 `6d4ceba922619fca54f46988b2d4e3b56ab3bc289390ac0f097d8b6873b31dc3`;
receipt SHA-256 `00532eaec93fed7b66da69207b83efb3dcea36a4ae2a09b76d74a3dd497acf61`.

### Return the identity translation before page-walk work

The three callers of `_kma_physical_linear` already check that the transfer
fits in one linear page. For that entry, if paging is inactive, return the
linear address and the existing zero attributes. This removes the enclosing
preflight and commit calls from that execution path. Cross-page operations
retain the two existing preflights and commits, and enabled paging follows
the unchanged path. The draft adds five lines to one file, with no interface,
state or guest-timing change.

The existing paging, address-span and execution fault-event tests pass on
both widths. The no-PGO receiving links replace only the CPU archive out of
41 inputs. Both widths match the 2,000,000-retirement, 12,429,020-tick trace
`4b81a34b5fd72b2a`. Mean fixed-work process CPU time falls from 2.023 to
1.914 s on x64 and remains 2.391 s on x86.

| No-PGO DOS | DOS VER | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64, reference first | 34.888 to 35.306 s | 2.964 to 2.589 s | 1,749 to 1,539 |
| x86, draft first | 44.304 to 42.343 s | 3.829 to 3.817 s | 2,279 to 2,255 |

The fixed-work and DOS comparisons agree on an x64 improvement. x86 stays
essentially flat in DIR and boots faster in this pair. Select this change for
cached dual-width release qualification. The wider RAM and ROM paths are
outside this release batch.

Receipt SHA-256 values are
`8a9cf92a22e5951d6e5444139400bac4f347706242510c5925d82316266ebd34` (focused tests),
`97b1df63f99b508b1064555d26fb697bf5df2c4eb3456b7ed71993cad2ac01d2` (fixed work), and
`3f94e07ba2061d501921c4c6a476f50e828d8353b6a2895dbd0ab95335e97940` (DOS pairs).

### Compare six instruction workloads across CPU and Core Machine

The independent programs cover `INC`/conditional jump, ModR/M memory
read and write, `CALL`/`RET` with stack traffic, `REP MOVSB`, port I/O, and
unsigned multiply/divide. Run each at a fixed 500,000 execution steps.
Repeat instructions can contribute several steps, so the denominator is
an execution step. The neutral Core Machine runs the same five non-I/O
programs with no Board attachment. Keep port I/O in the CPU fixture until
the two paths can run with equivalent registered device behavior.

Both execution paths match guest elapsed ticks, final PC, AX, SP and the
checksum of guest data and stack for the five common workloads. Checkpoints
also match across both host widths and the before/after CPU archives. Keep
the same Machine archive in both arms, run no-PGO builds on the same host
logical processor, and take two samples per arm in reversed order.

| Current guest profile and workload | x64 CPU / Core Machine cycles per step | x86 CPU / Core Machine cycles per step |
| --- | ---: | ---: |
| 386SX branch | 532 / 776 | 744 / 1,093 |
| 386SX ModR/M memory | 609 / 849 | 779 / 1,137 |
| 386SX call/stack | 723 / 1,043 | 1,008 / 1,407 |
| 386SX `REP MOVSB` | 561 / 903 | 661 / 1,112 |
| 386SX multiply/divide | 383 / 518 | 481 / 691 |
| 486SX `REP MOVSB` | 841 / 1,083 | 1,241 / 1,747 |

The 386SX Machine receiver takes 35–61% more cycles per step on x64 and
40–68% more on x86 over these five workloads. The measurements include the
different memory backends, CPU fixture callbacks and Core time publication.
They do not assign the difference exclusively to the scheduler. The 486SX
branch receiver can be cheaper through Machine than through the CPU fixture,
so these ratios are specific to a guest profile and workload.

The unpaged change has uneven throughput effects. For 386SX, the x64
Machine branch and repeat cases rise from 746 to 776 and 845 to 903 cycles
per step, while call/stack falls from 1,068 to 1,043. The x86 Machine
ModR/M case falls from 1,251 to 1,137. The x64 486SX branch case rises
from 369 to 430. Keep those slowdowns visible alongside the faster no-PGO
MyOB300 DOS pair. They need a generated-code or sampled attribution before
being assigned to a specific instruction handler or the new CR0 check.

Checkpoint SHA-256 `485151db3af5651eeb0b5e2f97642da74f53ad8c5ceecaa0afe708069732e1c5`;
timing SHA-256 `576a6e93965a913038a48c82ca5d2301c385f1a3c00c4e93a35aa9bf19222a1b`.

### Admit immutable ROM from its registered geometry

The draft uses a private exact-span installer for immutable ROM. Once the
existing resolver establishes complete containment, the ROM route needs no
indirect eligibility query. Other providers still need a query through the
public installer and may decline a span. Immutable aliases cannot be
reindexed. The draft centralizes overflow-safe containment checks for raw,
decoded and reset accesses. It adds no route cache or public API.

The 3,375 x64 and 3,459 x86 geometry checks cover unlike span widths,
endpoints, and large lengths. Immutable ROM and reset/prefetch, transaction
rollback, provider registration, and memory inspection pass on each width.
The matched firmware receivers replace only the Machine archive out of
41 inputs and reproduce `4b81a34b5fd72b2a` over 2,000,000 retirements and
12,429,020 guest ticks. Fixed-work mean process CPU seconds are 1.883 to
1.906 on x64 and 2.383 to 2.398 on x86.

| No-PGO DOS | DOS VER | First DIR | Worker cycles per DIR retirement |
| --- | ---: | ---: | ---: |
| x64, reference first | 33.379 to 34.047 s | 2.763 to 3.122 s | 1,648 to 1,834 |
| x86, draft first | 44.363 to 48.793 s | 3.431 to 3.321 s | 2,042 to 1,977 |

The exact-span draft is excluded from publication. The additional
containment comparisons are a distinct change from omitting the query.
The follow-up guards address-end arithmetic once at resolver entry, then
reuses that endpoint for existing comparisons. This can isolate the new
geometry cost with the ROM query and its defensive contract held constant.

Receipt SHA-256 values are
`3a8d7abc16054d79709e4ddef19afcb5d716e1de4a03ca25f7964636f5e11fa8` (bounds),
`3dfe6e35927b33e70dfc302eb8a2be6b4dd46c794f93f0c4e52a0bd46a89601f` (focused tests),
`473ebd69ad7d2c9877b71f215beff2fa74bf8d89a97ecad421483c84f96df27f` (firmware and image size),
`c41dcfd8fffb607f3b14f5c072d38a0b59c3ce008b486f1e0c11c0f845834164` (fixed work), and
`9baa159ba3ad1f07ecaf47484203f5004e51f888b3a206d84c34c12492ff5f4c` (DOS pairs).

The endpoint-reuse draft passed all four focused tests on each width and
matched the exact firmware checkpoint on both widths. Before PGO, the mean
process CPU time for the two fixed-work runs was 1.922 to 1.867 s on x64 and
2.383 to 2.438 s on x86. The second draft therefore did not establish a
consistent improvement across widths, and no release or further DOS run
was performed for it. Focused and screen receipt SHA-256 values are
`c5e4c83dcb3b930061017ea2ae5234b42585013189aad2daa0cc4b3233a18d6f` and
`e222701395ee77cd356d520d5a5f75df045be91b29f94f99dec3065b9428a597`.

Retirement trace argument construction is outside the production Release
hot path. The production target defines
`X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED=0`; the trace macro uses only
unevaluated `sizeof` operands in this configuration. The apparent repeated
linear PC read is therefore limited to trace-enabled builds and cannot
explain Release throughput. No trace change is needed for this objective.

### Separate scheduler work from link-placement effects

One private scheduler draft moved pacing and physical-clock presentation
fields to the existing observation wrapper. Deadline selection and device
advance stayed in the same owner. Only the Machine scheduler object was
recompiled in the paired Release links with PGO disabled. The production
tree and public interface were untouched.

The existing scheduler, rational-clock and non-PC-board tests passed on
each width. Ten Machine workload checkpoints per width agreed on guest
ticks, retirement count, PC, registers and memory digest. In the first
500,000-step screen, 486SX branch throughput regressed on both widths and
386SX call/stack improved. The follow-up uses the original object, an
unchanged source recompile using the candidate compiler switches, and the
draft. The original and rebuilt controls have identical executable
`.text` sections on each width.

| Receiver | Workload | Original / unchanged rebuild / draft host cycles per step |
| --- | --- | ---: |
| x64 Machine | 486SX branch | 362 / 362 / 412 |
| x86 Machine | 486SX branch | 696 / 704 / 757 |
| x64 Machine | 486SX REP MOVSB | 1,072 / 1,068 / 1,155 |
| x64 CPU only, no scheduler calls | 486SX branch | 449 / 452 / 489 |
| x64 CPU only, no scheduler calls | 486SX REP MOVSB | 636 / 637 / 784 |
| x86 CPU only, no scheduler calls | 486SX branch | 763 / 752 / 744 |

The identical guest checkpoints and the x64 CPU-only slowdown demonstrate
a link-dependent regression that does not require executing the edited
scheduler. The draft relocates branch handlers, instruction entry and
bus-read code without changing their recorded mnemonic sequences. For
example, both x64 Jcc handler entries move by 80 bytes. It also changes the
emitted elapsed-tick publication function from 887 to 888 static
instructions on x64 and from 1,345 to 1,348 on x86. The x86 branch penalty
requires the Machine path in this control. The evidence does not isolate
one cache set, predictor index, or Machine instruction as the cause of
that penalty. The source draft is excluded from release. No product
executable was rebuilt or deployed for this investigation.

Use the original, rebuilt-control and CPU-only arms for future regressions
where a Machine-only source change disturbs unrelated guest instruction
throughput. Physical pacing output and the trace-enabled PC calculation
have no demonstrated Release throughput benefit. Further work should
target common fetch, effective-address access and deadline processing, and
verify unchanged guest behavior on multiple benchmarks before a DOS run.

Receipt SHA-256 values are
`bc99537eb92ec00e33bdcca07e961a3bb63fdadfe0a643b5c8b83e6cb9dd3a88` (focused tests),
`9b3f32b467584e18a0bd361e4106712170f5c32d23f4e2075ebb378049987982` (first screen),
`ea920bb1c5adb16a43f15d962cc7e4b74e1b788110a72e9da432b11301f82922` (Machine controls),
`6469b5f2add122b7792329d177cc27a5c4a35e9cc442134173b4aefcac031e9c` (CPU-only controls),
`64d9a362fcb6e4c921a1986bbed07ba0f0338916aa42c48c8e2a1f2497b2aa43` (code layout),
and `4c7ba9238c6bef0b70adca5749abd9fb10da6ce2cd54ccf42ffede9b5e8dc024` (PE sections).

### Admit simplification separately from host layout experiments

Two Core source experiments retain the existing translation and timing
owners. The segment test computes the inclusive last byte once and rejects
wraparound before comparing with the saved segment limit. The old test
checks the starting offset, then subtracts it from the segment limit.
381,600 boundary and deterministic random cases agreed, including zero
bytes, a last byte at the maximum address and empty expand-down ranges.
Address span, paging, V30 segment and execution fault tests passed on both
host widths.

The 486SX timing experiment uses the intersection of previous writes and
current address bases. The PUSH/POP exception affects that intersection
only when its SP bit is present. The instruction boundary can therefore
skip scanning the preceding prefixes when that instruction never wrote SP.
The algebra agreed for all 262,144 register-mask and PUSH/POP combinations.
The existing nominal timing, repeat timing and fault-event tests passed
on both widths. The checks include the existing stack dependency chain
and the fault paths. No new production state or API is required.

Each three-arm comparison uses the original, a same-source recompilation
and the draft, with PGO disabled. Original and rebuilt text is byte
identical on each width. All measured guest checkpoints, including ticks,
registers, PC and backing-memory digest, agree. Compared with the control,
the segment draft changes 486SX branch work from 357 to 386 cycles per step
on x64 and from 684 to 766 on x86. Its x64 386SX ModR/M memory work changes
from 809 to 859 cycles. The arithmetic simplification is worth retaining
as a source experiment, but reduces neither static conditional branch
count nor broad measured cost in the current linked form.

The stack draft improves several 486SX workloads in the default link.
The x64 REP slowdown also occurs in the standalone CPU, from 641 to 686
cycles per step. In a negative control the same draft runs a 386SX guest,
which never enters the changed 486SX timing condition. Its x64 REP rises
from 806 to 917 cycles per step, and its x86 branch workload rises from
1,017 to 1,070. Those penalties require neither 486SX guest behavior nor
the amended timing model. The owner directed keeping the correct source
reductions available while isolating global effects, including their
effect on unchanged profiles. Both changes stay available under this task
for paired experiments. No production or executable change was made for
these experiments.

The segment draft expands the linked x64 segment-check function from
261 to 303 static instructions and from 54 to 58 conditional branches.
The x86 function changes from 349 to 350 instructions with the same 58
conditional branches. The x64 core execution body keeps its mnemonic
sequence while its entry changes position. This distinguishes arithmetic
correctness from an actual reduction in host work.

An independent four-arm x64 check varies function alignment at link time
and source changes separately. It uses the same input archives apart from
the known CPU substitution and compares default and 64-byte alignment.
The table is host cycles per execution step.

| Guest workload | Default old / draft | Aligned old / draft |
| --- | ---: | ---: |
| 386SX branch | 763 / 826 | 779 / 824 |
| 386SX call/stack | 1,091 / 1,138 | 1,043 / 1,065 |
| 386SX REP MOVSB | 831 / 908 | 803 / 924 |
| 486SX branch | 357 / 350 | 403 / 361 |
| 486SX call/stack | 642 / 645 | 668 / 587 |
| 486SX REP MOVSB | 1,079 / 1,137 | 1,120 / 1,150 |

Uniform function alignment changes the trade-offs but leaves a substantial
386SX REP regression. It is a diagnosis only. Isolate the producer and
consumer in separate links next. That split can show whether one component
of the reduction retains its benefit, and which translation unit causes
the unrelated 386SX penalty. Broader validation should use those supported
source shapes and the cumulative board workload before selecting release
artifacts.

Receipt SHA-256 values are
`9aa0e7c9975a30440ef023ca3f1fdd32df72be402e90cb3919151137500678fd` (segment tests),
`2a4edfe75c0bc25af3828bc646049a3e518faaa5579d0c6cc94e33b8370ebe2b` (segment timing),
`c70bd66985ba82b75acd86e8b46d72e09cb44f3eaf54dd150de22721057f9ceb` (segment layout),
`0646bcab4fa40e158effc1d4f0ecfe43449b4eff9b66dfedc8810d9521e69b56` (stack tests),
`24bfa276003e7511a9db76370cff3be4cb1f15bd7eb367804ba5805cc9437064` (486SX Machine),
`b19d05237929271c1044b37a3fc109babb33d74df05ebffef147dc914d95047c` (486SX standalone CPU),
`bbab1a775c7047b9538bc5341e6732d2d1266803736eae9d71d9ece935352ed4` (386SX control),
and `ad5a5e9778e873339ab98d69ae72d2472b4ca67dddc83d6ed83435d810b72436` (alignment).

The x64 split links keep each correctness-preserving reduction independent.
The producer skips the previous-instruction prefix scan unless SP was
written and supplies an empty opcode otherwise. The consumer alone
intersects the write and address-base masks before classifying PUSH/POP.

| Guest workload | Baseline | Combined | Producer only | Consumer only |
| --- | ---: | ---: | ---: | ---: |
| 386SX branch | 781 | 796 | 759 | 762 |
| 386SX call/stack | 1,064 | 1,120 | 1,075 | 1,048 |
| 386SX REP MOVSB | 828 | 910 | 804 | 872 |
| 486SX branch | 360 | 350 | 371 | 354 |
| 486SX call/stack | 640 | 630 | 658 | 634 |
| 486SX REP MOVSB | 1,107 | 1,170 | 1,070 | 1,088 |

Splitting recovers the 386SX REP loss while retaining the work reduction
in the producer. It also exposes a genuine trade-off on 486SX branch and
stack work, so a broader comparison is needed. Prioritize the producer
for the paired dual-width receiving check. Keep the consumer available
as a separate change and evaluate it against representative work.
The x64 split receipt SHA-256 is
`a91566445c9e2767a154ade6109f277927ed90bcaacced9a9662dbd2e3495f9d`.

The producer-only nominal and repeat timing tests pass on both widths. In
the x86 split, it changes 386SX branch/stack/REP from 1,032/1,394/1,013 to
1,021/1,385/1,027 cycles per step. The 486SX figures change from
685/1,154/1,782 to 702/1,184/1,765. This is a mixed result by workload, with
the former x64 cross-profile REP regression removed in the split.

Both no-PGO MyOB300 links change only the CPU archive out of 41 archive
inputs. Their firmware checkpoint matches 2,000,000 retirements,
12,429,020 guest ticks and trace `4b81a34b5fd72b2a`. The paired mean process
CPU time is 1.891 s to 1.867 s on x64 and 2.398 s to 2.383 s on x86.
These short firmware results support testing the retained producer in a
real boot and input workload. They do not establish a product release gain.

The producer receipt SHA-256 values are
`4db543b24762a736e3c7bc139dc697513fec38f85e5394ef14c7c7e22bc0d613` (tests),
`dd1f4dbd32ed71a4588b2cbf3041fa699c3cc4ac4ac994d3573dce3fda5c420c` (x86 split),
and `72b5fa15467ea9a160aed5f5c3fc57d6d4a4d81f4a869cb371f6f744ecdcdb59` (firmware comparison).

The first paired no-PGO MyOB300 boot used the same disposable media and
inherited host affinity. Each arm reached DOS VER, completed DIR, echoed
ten keys (at most 32 ms) and paused (at most 16 ms).

| Host | DOS VER, old / producer | First DIR, old / producer | Worker cycles per DIR retirement, old / producer |
| --- | ---: | ---: | ---: |
| x64 | 33.139 / 35.152 s | 2.559 / 2.675 s | 1,514 / 1,596 |
| x86 | 54.551 / 51.275 s | 3.342 / 4.212 s | 2,010 / 2,478 |

This real receiving case uses a 386SX guest throughout and cannot enter
the prefix change. The fixed guest checkpoint still matches. The
interactive run retires slightly different numbers of guest instructions,
so the worker-cycle figure is normalized per retirement and no claim is
made that the full interactive traces match. Preserve the producer source
reduction as an active candidate. Isolate its 486SX benefit with the same
linked image and a diagnostic-only selector, then control the layout of
the shared CPU path when checking the real receiving regression. Uniform
alignment and a combined release are not supported by these results.
The DOS comparison receipt SHA-256 is
`7934586f27a6d4dab94b0488e7c0fbd8e6584e4d07d9f2ac68438304f3d7a01c`.

### Measure the scan with one linked image

The diagnostic executable gives the previous-prefix scan an environment
selector fixed before guest execution. The two runs on a host width use
the same executable hash, the same loaded module address and the same
guest checkpoints. The selector exists only in the scratch probe. The
386SX control never reaches the selector. A separate counter build avoids
including the counters in the cycle measurements.

| Guest program | Previous-prefix classifications per 10,000 486SX steps, forced / conditional |
| --- | ---: |
| Branch | 9,999 / 0 |
| Call/stack | 9,999 / 8,000 |
| REP MOVSB | 18,887 / 0 |
| Multiple segment prefixes | 24,999 / 0 |

Both host widths produce the same counts. The 386SX control reaches zero
486SX instruction boundaries, takes zero scans and classifies zero bytes
under either selector value. The 486SX Machine results below are mean host
thread cycles per execution step.

| 486SX Machine workload | x64 forced / conditional | x86 forced / conditional |
| --- | ---: | ---: |
| Branch | 360 / 369 | 722 / 708 |
| ModR/M memory | 737 / 744 | 1,249 / 1,222 |
| Call/stack | 654 / 658 | 1,204 / 1,212 |
| REP MOVSB | 1,084 / 1,095 | 1,824 / 1,802 |
| Multiple segment prefixes | 435 / 439 | 776 / 746 |

The x86 memory, REP and multiple-prefix differences agree across the
paired samples. On x64 the CPU-only REP pair improves from 683 to 650,
while the Machine pair shows no improvement. The algorithm removes a
measurable amount of work, but the direct effects are smaller and more
workload-dependent than the linked 386SX receiving changes. This is a
diagnostic comparison with an extra selector load and branch, not an
estimate of product throughput. Next separate the scan body from the
shared execution body and verify which 386SX instruction locations stay
identical across the resulting links.

Receipt SHA-256 values are
`b94b53d777f99e5927bad972673663d5622bb4bf0250cf4dd59713481b2d037f` (fixed-image timing)
and `436c179066fd33caa006d80bf6c8f115802cc9f08eff9d68da8fbb113b8bc2b1` (counts).

The outlined control moves only the previous-opcode scan into an identical
named text subsection for both arms. It uses a scratch no-inline helper
to constrain compiler placement. On both host widths the helper's address
and the total text size agree, and every byte before the helper agrees.
The common CPU execution, branch, bus-read and machine elapsed-time bodies
also have the same addresses and bytes. This gives a second layout control,
independent of the environment branch in the fixed-image test.

Isolation carries a cost relative to the original source. In the 486SX
x64 Machine branch test, the stock, outlined forced and outlined
conditional arms take 357, 421 and 420 cycles per step. The corresponding
x86 figures are 693, 676 and 640. The x64 486SX REP result is
1,080/1,210/1,245 and the x86 result is 1,821/1,682/1,665. The 386SX
x64 and x86 controls also show smaller run-to-run differences between the
two outlined arms even though that guest does not call the helper. Both
widths preserve all guest checkpoints. The layout control proves that a
386SX receiver need not receive modified hot code every time a 486SX
classifier changes. The helper placement and forced call are diagnostics,
with no product change in this batch. Retain the prefix work as a source
candidate and prioritize work exercised by both guest profiles.

Outlined layout and timing receipt SHA-256 values are
`6fe4326e4cddcc2ca6ea9647e2cc95d2773798c115f814f7b1962e81aa490934` and
`c0fa94179ed5ceb4e7cbce5b36bf7cb9309e23404793ab4766ed9052ef96470a`.

### Reject a later board deadline before dividing

The existing board deadline collector already keeps the nearest positive
source-clock deadline. For a current bound B, device deadline D, clock
numerator N, denominator Q and phase P, a positive candidate can improve
B only if D times Q is no greater than P plus (B - 1) times N. When B is
one no positive candidate can improve it. A device reporting zero
still reaches the existing immediate-result path. The draft compares
the products only when both tick operands fit in 32 bits, leaving the
existing exact inverse conversion for all remaining cases. It adds no
scheduler, clock state, interface or separate dispatch path.

The arithmetic comparison covered 212,096 boundary and deterministic
random cases, with 103,033 conversions safely skipped in that synthetic
set. This proves equality of the minimum and immediate result within the
tested cases. The population is designed for the arithmetic boundaries
and cannot predict a real board's skip rate.

Controller authority and DMA/RTC authority tests pass on both host widths.
In the MyOB300 firmware receiver only the Board Base archive changes.
Both widths retain 2,000,000 retirements, 12,429,020 guest ticks and trace
`4b81a34b5fd72b2a`. The paired mean process CPU seconds are
1.953 to 1.961 on x64 and 2.453 to 2.445 on x86. These short timing
estimates show no material speed change. Check actual conversion
elisions in a separate instrumented image before deciding whether to
integrate the bound comparison alongside its arithmetic owner.

Receipt SHA-256 values are
`ddc40e006b54370583e5d284ffeca59e1d99004b057b363fc4071d78f59ec98f` (board tests)
and `2b0ece7b05bb11b2a5572bb31a68e3af8b1fd016bac0b7eb65cccb783332e81d` (firmware).

The instrumented x64 firmware receiver preserves the exact guest trace.
At the beginning of its two-millionth positive conversion query it had
skipped zero conversions. The board's already-found minimum, considered
alone, therefore supplies no savings in this firmware window. The draft
remains a proof of the arithmetic and stays out of production. The
instrumented log SHA-256 is
`063b7199219859509a1aa670e996ee4157c69fba4a05014e115a6b2bd1e375c3`.

The scheduler already has an advance end before observing board
deadlines. A candidate outside this end cannot shorten the advance,
even when it is the first positive board candidate. Count cutoff
opportunities using that supplied end before proposing a shared contract
change. Preserve exact unbounded observation, immediate-due,
fast-advance-blocked and L1 outcomes. Keep the existing single deadline
selection and clock conversion owners.

### Use the scheduler's advance end as a cutoff

A counting-only receiver passes the existing per-step scheduler horizon
to the Board Base probe around the synchronous deadline callback. It
still performs all conversions and retains the original results. The
first 2,000,000 positive, bounded conversion queries in the x64 MyOB300
firmware window include 1,876,952 deadlines at or beyond the advance
end. Those calls take the clock division path in the unmodified code.
The 93.85% figure applies to that measured window. It is a count of
eligible conversions, not a share of overall execution time.

The isolated candidate uses the input deadline observation's source-tick
slot as the temporary probe horizon. Zero retains the exact public
observation. The board reads that value before clearing its outputs.
It can omit a positive deadline at or beyond the horizon, while the
device observations and immediate or conservative flags still execute.
The Machine consumes only a deadline strictly earlier than the horizon
when selecting the next advance. No timing owner, persistent state or
function pointer is added in the experiment.

The modified scheduler and display authority fixtures pass on both host
widths. They check a zero bound on exact public capture, a nonzero bound
on advancement, and the display deadline at and just inside the bound.
Both Board Base and Machine archives change in the paired no-PGO firmware
receivers. All other 39 archives are byte-identical within each pair.
Both widths match 2,000,000 retirements, 12,429,020 ticks and trace
`4b81a34b5fd72b2a`. The same firmware checkpoint also matches with the
counter image. The fixed-work timing screen overlapped the focused tests
and is excluded from the throughput decision. A separate real DOS
comparison uses the noninstrumented pair.

The production contract should document the query's exclusive optional
cutoff explicitly. A separate input field or an explicit parameter can
avoid reusing the output slot. Preserve the existing attachment's exact
unbounded observation and let attachments which ignore the hint continue
returning exact deadlines. The clock conversion must keep one arithmetic
owner and leave conditional source advances in the existing scheduler.

All four DOS arms reached VER, returned from DIR, echoed ten keys and
paused. This first comparison used inherited host affinity. The fixed
firmware trace matches exactly, while the interactive run's host-driven
input introduces small differences to retirement counts. Each DIR cycle
figure uses its measured retirement count.

| Host | Boot to VER, old / bounded | First DIR, old / bounded | Worker cycles per DIR retirement, old / bounded |
| --- | ---: | ---: | ---: |
| x64 | 40.247 / 44.794 s | 3.321 / 3.513 s | 1,958 / 2,069 |
| x86 | 44.378 / 57.404 s | 3.543 / 3.435 s | 2,111 / 2,042 |

Key echo remains within 44 ms and pause within 16 ms. The x86 DIR improves
while boot regresses in this pair. The measured reduction in underlying
clock divisions is real. This comparison alone does not isolate the cost
of the cutoff from host placement, link layout or which deadlines arise
in the longer workload. Keep the bounded query under investigation. The
next control switches only the cutoff in a single linked receiving image
on the same selected host logical processor.

Receipt SHA-256 values are
`b4167ae2d1e86f2f1ead29e0b7c9c89ddf15ec45ed2cf6f70d93bd039c57cce1` (count),
`b7f5b9d7f063c7c4a686bfb246233c0747a463d2f809f4611f0155cabf47e0ce` (focused tests),
`d56cc26a93037cff2356d36baecf1633fb62b66c8c2ec3a36f933cca36370c68` (firmware),
and `8c4c5eee146ee5113721c7a4c8510928b0db930c2f05410a5f22512543f45044` (DOS).

The next receiver switches the cutoff on and off in the same executable
and selects the same host logical processor for all arms. Each pair has
the same SHA-256 and loaded image base. Both states produce the same
fixed guest checkpoint. In two opposite-order samples the mean process
CPU time changes from 2.070 to 1.977 s on x64 and from 2.539 to 2.477 s on
x86. The direction holds in each pair. This measures the bounded-query
work in the fixed firmware window. It does not establish a DOS or product
improvement by itself. The receipt SHA-256 is
`2602b833f5778212020160df7b0f0eb5058f20f92f4030e099a3de19b46bd7d1`.

The follow-up uses an explicit 32-bit optional input bound on the
attachment observation. The board passes it to the existing clock
conversion, which checks the already computed phase-adjusted numerator
before division. There is no duplicate conversion or second resolver.
Zero denotes exact unbounded capture. The scheduler can use that form
for an advance too large for the bounded field. Boundary tests exercise
identity and rational clocks, equality versus the exclusive cutoff,
and preservation of the output when a deadline is excluded.

The explicit-field draft passes scheduler, display authority and rational
clock tests on each host width, including the new bounds cases. Both
strict-link firmware receivers preserve the exact fixed trace. Their
paired mean process CPU time is 1.938 to 1.984 s on x64 and 2.484 to
2.469 s on x86. Mean wall time is 1.881 to 1.867 s and 2.407 to 2.401 s
respectively. The separate linked images therefore show no material
wall-time movement in the short window. The fixed-image cutoff benefit
and the release form's linked result are distinct evidence. Preserve the
explicit draft for pinned full receiving before selecting a product
change. These experiments do not update any of the sixteen EXEs.

Explicit-draft receipts SHA-256 are
`ef80e75965d43b5cac1334679a91081bf1d68ac4054784f46a2e7435bb275b34` (tests)
and `513b843ff96843b9b7e3d951a21ba384aa3128f7946b6518f2ebbe5d661340fb` (firmware).
### Separate work reduction from the linked receiver

The no-PGO full MyOB300 DOS receivers completed on the same pinned host
logical processor with matching disk inputs. The separate linked release
draft and the same-image diagnostic are different comparisons. Values
below show cutoff disabled / enabled. Worker cycles are normalized by
the measured retirements in each interval.

| Comparison | Boot to VER, s | Boot worker cycles per retirement | First DIR, s | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| Explicit field, x64 | 34.986 / 37.010 | 1428.48 / 1503.09 | 2.605 / 3.847 | 1496.73 / 1747.90 |
| Explicit field, x86 | 74.949 / 47.826 | 1967.84 / 1888.67 | 3.686 / 3.713 | 2043.02 / 2108.30 |
| Same-image toggle, x64 | 56.872 / 38.401 | 1668.52 / 1578.39 | 3.271 / 3.371 | 1665.36 / 1697.36 |

The same-image x64 arms share the exact executable, load address and
processor affinity. The cutoff reduces boot worker cycles per retirement
by 5.4%, while DIR cycles per retirement rise by 1.9% in this pair.
The 16.8% DIR cycle increase in the explicitly linked comparison is
therefore not reproduced by switching the cutoff alone. This does not
identify which difference accounts for the remainder. The linked x64 DIR
arm also spends about 1.08 s outside measured worker CPU time. Likewise,
most of the large x86 boot wall-time difference is outside worker CPU.
Neither wall-time gap establishes a host scheduling cause. The retirement
counts differ slightly in interactive runs. The separate fixed-work
firmware comparison remains the evidence for exact guest trace equality.

Retain the cutoff and rework the consumer. The advance loop calls the
same function as public observation. It needs the selected deadline and
the conservative advance flags, yet builds an elapsed-time, pacing and
progress snapshot on each multi-tick advance. Separate deadline selection
from observation formatting while keeping one deadline calculation.
Measure that change separately before combining it with the cutoff. Then
compare the combined linked no-PGO receiver before release qualification.
This disposition does not update any shipped executable.

The full DOS result receipt digests are
`c697628a20409662dbf7da72c63d2e4f468231a8d86e00acf30b9b517e9bc925`
(explicit field) and
`2fe50147071ed2504a89fd8566acba32e7128094dcaa69301e1c4ec6413036b1`
(same image).

### Keep deadline selection in the advance hot loop

The isolation changes only the private Machine scheduler. The selector
merges the existing Board, timeline, FPU, CPU wait and refresh deadlines.
The advance loop compares the relative result with its remaining ticks.
Public observation still computes its absolute deadline, progress and
pacing fields. A predicate comparison of 480 combinations preserves the
advance decision for simultaneous flags, equal boundaries and tick
overflow. No callback, clock or timer state is added.

In the first form, GCC x64 LTO emitted a call to a struct-returning
selector in the advance loop. The old selection was inlined. In the
paired fixed trace the first form changes mean x64 worker CPU time from
1.969 to 2.047 s. This establishes the extra call in emitted code, while
layout changes prevent assigning the complete difference to the call.

The output-parameter form writes to caller storage and emits no selector
call in the x64 advance loop. It adds 44 and deletes 58 source lines.
The firmware trace matches at two million retirements on both widths,
including both original and reversed comparison order. Mean process
CPU time is 2.023 / 1.992 s on x64 and 2.594 / 2.484 s on x86.
Mean wall time is 1.952 / 1.957 s and 2.544 / 2.527 s respectively.
This is short-window evidence. Select the output-parameter shape for
the combined no-PGO comparison with the cutoff. Keep real boot and
input receiving distinct from this comparison.

Firmware receipt digests are
`35a4fa89651158db14c39832453d9e63a0f07abce251efbd27be14437a959599`
(struct return) and
`c176d102249696c34088dfed293f04535ddf6fa7c7b2b79125927b8f0921be68`
(caller storage).

Both scheduler and rational clock tests pass on x86 and x64 with the
caller-storage selector. The combined cutoff and selector passes those
tests plus Board display authority on both widths. Its fixed firmware
trace also matches on both widths, and its x64 selector remains inlined.
Combined mean process CPU time is 2.125 / 2.180 s on x64 and
2.680 / 2.711 s on x86. Wall time is 2.113 / 2.265 s and
2.796 / 2.749 s respectively. The short combined comparison does not
show an additive host cost reduction. Proceed with the selector as an
independent release candidate and keep the cutoff under investigation
for the additional cost of the narrow and wide conversion paths.
Compare full receiving on the selector before packaging. No EXEs were
published in this comparison.

The combined firmware receipt is
`d1d53e2c353088dd444a58ed3821531fa79bc535616d25e6ed71aa0b508bed2f`.
Focused test receipts are
`bf3013cf1eb9d3659d5bf21c8f74d0731c747be2c692446374291c0cafb06392`
(selector) and
`ef80e75965d43b5cac1334679a91081bf1d68ac4054784f46a2e7435bb275b34`
(combined).

### Independent selector receiving and release selection

The caller-storage selector changes only the Machine scheduler archive.
Pinned no-PGO MyOB300 trials use one logical processor and one disposable
disk identity. Both host widths reach DOS VER and a new prompt after DIR,
echo ten interactive keys, and complete pause.

| Host | Boot to VER, s | Boot worker cycles per retirement | First DIR, s | DIR worker cycles per retirement | Maximum key echo, ms | Pause, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 reference / selector | 61.525 / 62.066 | 1800.82 / 1663.18 | 7.186 / 3.418 | 2058.92 / 1529.19 | 97 / 32 | 23 / 16 |
| x86 reference / selector | 44.641 / 49.949 | 1822.28 / 1803.18 | 3.821 / 3.202 | 2115.81 / 1863.51 | 36 / 33 | 22 / 16 |

The x86 boot wall difference is 5.308 s while worker CPU time is
42.328 / 42.250 s. Both x64 arms exceed the 60 s boot budget in this
pair. Neither width meets the one-second DIR budget. These measurements
qualify the selector to enter release testing based on the equivalent
fixed traces, preserved contract, smaller source and no measured
increase in worker cycles per retirement. They do not qualify the
product latency targets. The release build can reuse the existing P95
profiles because the two instrumented translation units and their inputs
are unchanged. The cutoff is excluded from this delivery.

The no-PGO DOS result SHA-256 is
`6beda868753285752752a39bb8beecc774c7ec96502b43e8429062117e9f2ad7`.

### Separate ratio size from deadline cutoff

The x86 linked receiver emits a native 32-bit divide for the existing
narrow inverse conversion and calls `__udivdi3` for the wide conversion.
A cutoff count that combines both paths cannot establish the cost it
can remove. Classify the queries by measured dividend width and count
those outside the advance separately. Keep instrumentation out of timed
receivers.

The MyOB300 and MyPC110 Board plans also express PIT and RTC ratios using
unreduced physical frequency integers. A ratio with zero reset phase can
be reduced by a common divisor at declaration without changing elapsed
device ticks, source deadline, or the fractional phase. The internal
integer phase is divided by the same factor. For forward conversion,
the quotient is unchanged and the remainder scales. For inverse
conversion, both the phase-adjusted numerator and divisor scale, so the
integer ceiling is unchanged.

| Declaration | Common factor | Guaranteed narrow inverse range, device ticks before / after |
| --- | ---: | ---: |
| MyOB300 PIT | 2 | 214 / 429 |
| MyOB300 RTC | 256 | 214 / 54975 |
| MyPC110 PIT | 2 | 130 / 260 |
| MyPC110 RTC | 64 | 130 / 8329 |

These ranges use the worst case of phase zero. The arithmetic check
compares 4096 advancing phase samples and 36864 inverse results per
ratio. No production ratio or interface changes in this release.
Actual dividend frequencies, snapshot or trace consumers of integer
phase, and the existing invalid-input/overflow behavior still need to
be checked before selecting this independent candidate. The arithmetic
result SHA-256 is
`3f7e69b82ba8cf1aadc4a958a2174dec5bfaab60dc6b282c8cd09a8121ba1891`.

The declaration-only scope avoids changing the generic inverse clock
API's overflow policy. The PIT publishes its relative deadline from
a 32-bit aggregate. The RTC periodic and update deadlines are bounded
by one device second. Its alarm search is bounded by 25 civil hours,
including the DST repeat, or 2,949,120,000 device ticks at 32768 Hz.
Each fits the original product with either App's 20 or 33 MHz
denominator. The Board keeps the clock domain private and consumes
device ticks or source deadlines, and the inspected App persistence
saves CMOS contents through the RTC rather than the ratio phase. The
next count distinguishes reducible wide conversions still inside the
advance from those the cutoff would already avoid.

The count also covers a cheaper sufficient cutoff. When the declared
ratio satisfies N <= Q and the phase is in [0, Q), advancing S source
ticks can deliver at most S device ticks. Thus a positive device
deadline D >= the exclusive source horizon cannot shorten the advance.
This can avoid both products as well as the division. It says nothing
about positive D below the horizon, where the exact conversion still
applies. Keep immediate events and invalid argument handling separate.
100,000 deterministic arithmetic cases agree, including equal
device and horizon ticks. The result SHA-256 is
`b682c04252bfdb476bcecbdf6ec1c3e8e36f3e2b4aacfca0a527d56bfdcb8bb1`.
Count actual hits before replacing the existing full-product cutoff
draft with this simpler sufficient condition.

The fixed MyOB300 firmware probe records 2,000,000 bounded positive clock
queries. All use the narrow division, none use the wide division.
Of them, 1,876,952 would be excluded by the full cutoff and 808,769
by the cheaper sufficient condition. The latter handles 40.44% of
the observed queries without either product or a division. This does
not give an expected speedup, since the comparisons add work to the
other queries. The prior-linked and instrumented arms match the
2,000,000-retirement firmware trace. The instrumented log digest is
`f6ce62330fac7cd36cf79b9eb455c9a073801d3abfcf1976fb9e2cb0fd03cbb9`.

Wide-division avoidance from reducing the clock ratios contributes
zero in this measured interval. Keep its disposition contingent on
later workload counts. The simpler Board-only arithmetic guard leaves
the inverse-clock API and its existing overflow policy unchanged, and
uses the same exact conversion when the sufficient condition fails.

The same instrumented image completes the MyOB300 DOS command and pause
sequence. The last complete counter record covers 52,250,000 bounded
positive queries. It records 52,249,543 narrow divisions, 457 direct
results and zero wide divisions. The full cutoff would omit 49,293,085
divisions. The sufficient comparison can omit 23,931,459 queries
(45.80%). Between the first sample after the DIR start marker and the
last sample before the end marker, it can omit 1,786,928 of 3,250,000
queries (54.98%). These are count samples at 250,000-query intervals,
not exact per-command endpoints or timings.

Defer ratio reduction as a MyOB300 speed improvement. The observed boot
and command paths contain no wide division for it to remove. Keep the
arithmetic result available for other receivers. The simpler cutoff has
a substantial workload to test without widening the exact inverse-clock
interface. The complete instrumented log digest is
`5842b28233f7d29a3d908ffa5c3e8a34f55ba15ab6f6d4b5123cefcba191a7b0`.

### Check MyOB300 native Console on the unchanged release artifact

In separate hidden-Console runs of the shipped EXEs, the deadline-selector
x64 artifact reaches the DOS prompt at 34.125 s and returns from the first
`DIR CONFIG.SYS` at 2.922 s after Enter. The x86 artifact reaches the
prompt at 42.219 s. It echoes `dir onfig.sys` under the 20 ms synthetic
key cadence and displays File not found. The previous x86 P95 artifact
completes the same fixed-cadence test at 48.562 s to the prompt and 4.282 s
after Enter. All images are hash-checked copies and use the same
disposable disk. One paired attempt cannot establish a regression rate.

A second receiver waits for each character to appear before sending the
next. On current x86, the first five echoes are observed in 125–141 ms.
The sixth is absent from its last read within that attempt's wait
budget. On previous x86, all fourteen characters eventually echo, but
the observed delays range from 609 to 797 ms. The row-at-a-time Console
read itself can finish after the nominal 250 ms wait budget. A narrower
instrumented guest receiver and this packaged end-to-end Console test
therefore measure different paths. The next native test reads the whole
viewport in one call and records each actual elapsed time and whether
it meets 250 ms. It does not resend keys. These results warrant further
input and presentation diagnosis and do not identify the loss boundary.

- `selection-check/x64-selected` log SHA-256 `d25384f2f1be4d30e2c2ab59d403369ab305ea7c3bbf14efdae692b50ef5eeda`
- `selection-check/x86-selected` log SHA-256 `a7f501184757f69ca1088e3d874de2f519a2445a0fbdb34d914a82ac114a1919`
- `selection-check/x86-prior` log SHA-256 `8279f2ed8aacd08a463c612e9ad877e0afe714764d4e0d0263475e998297c3da`
- `key-echo/x86-selected` log SHA-256 `70c82047fca831c41690db5a583d558e827480c39a5f86ec80e66cee15d42b56`
- `key-echo/x86-prior` log SHA-256 `9ce075fe5f7e422aa2d9db3780aa2c445e7b32bfb50d1956114443cce4cd5c7c`

The bulk viewport receiver observes all fourteen x86 key echoes on both
release artifacts, with 46–141 ms on P95 and 15–140 ms on P108. It
reaches the DOS prompt in 39.375 / 37.657 s and finishes the first DIR
in 3.157 / 3.172 s, P95 / P108. Each key follows a visible echo in this
test. It verifies paced interaction and does not dismiss the missing
character observed in the earlier 20 ms fixed-cadence test. These are
packaged EXEs with native Console presentation and separate from the
instrumented receiver. No RDP or Window test is claimed. Log SHA-256
values are
`6ce905992c56da8ee6fbf0ce7f87b8fb2d4012916eeb3905fec496f99556562f`
(P95) and
`94bfdb9229936bf051c5da1580ea050fd96f3dd196429eb51a59fa93dbc664b6`
(P108).

### Screen the sufficient deadline condition independently

The simpler cutoff passes both the scheduler and Board display authority
receivers on x86 and x64. The exact-clock fallback uses the existing
interface. The two no-PGO fixed firmware arms match at two million
retirements, 12,429,020 guest ticks and trace `4b81a34b5fd72b2a`.
The paired mean process CPU times are 1.961 / 2.102 s on x64 and
2.453 / 2.430 s on x86. Thus the fewer conversions alone do not justify
publishing this linked shape. In x64 code generation the selector is
still inlined, the Board applies the condition before its exact call,
and Board and clock entry addresses have moved. Isolate the comparison
using one linked x64 image before assigning the measured increase to
the predicate or layout. No candidate EXE is released. Timing receipt
SHA-256 is
`65043864771223b3bc680972b6281e8b8b9253054acfc501a59734d27c416f9f`.

On x64 the diagnostic toggle keeps the executable digest, load address
and logical processor fixed. Both modes match the exact firmware trace.
The paired mean process CPU time in the fixed window is 2.047 / 2.039 s
with the sufficient guard off / on. The separately linked 7.2% increase
does not reproduce in this control. That does not isolate the remaining
linked-image difference to any single address or instruction.

Both modes also complete the DOS command, ten keys and pause. Boot to VER
takes 34.202 / 34.846 s and first DIR takes 2.711 / 2.726 s. Boot worker
cycles per retirement are 1475.82 / 1498.65 and DIR cycles per retirement
are 1562.70 / 1575.99. A single interactive pair with a diagnostic selector
cannot quantify a small throughput effect. There is no measured gain
to justify adding this shorter bound to the production interface. Leave
this implementation out of release and pursue simpler work removal in
deadline selection itself.

Receipt SHA-256 values are
`c79eca07a328df44280fd6e8da0c79003fbc152676467ccd6fa005c026452c04`
(fixed trace and CPU timing) and
`49ff6a32b0d1ba9626a8bdbefa5b8f1880679e1ebefb6b0f9871e6abfc320789`
(DOS interaction).

### Keep device deadlines relative inside Core

FPU completion and CPU WAIT already supply relative time. Select the
minimum without adding the current tick and subtracting it again.
Only the timeline root needs conversion from its absolute tick.
Retain the existing rule that a relative FPU or WAIT deadline beyond
the remaining 64-bit range is ignored, and preserve immediate zero
and the NEC POLL retirement guard. No public contract or state changes.

The isolated source is +18/-28 in the private scheduler. A comparison
of 16,807 boundary combinations preserves the nearest result and
immediate flag. The existing scheduler, rational clock, FPU interface
and V30 time receivers pass on both host widths. Both no-PGO firmware
arms preserve the same two-million-retirement trace. Mean process CPU
time is 2.039 / 2.031 s on x64 and 2.469 / 2.477 s on x86. Mean wall
time is 1.922 / 1.935 s and 2.412 / 2.386 s, respectively. Admit the
source reduction to real DOS receiving before selecting it for release.

Test receipt SHA-256 is
`fe5200a3b4905dea535011046317c70ab7da9816c976c3d207083a92cb5a8815`.
Firmware comparison SHA-256 is
`5da7eed8e00374f6f7a8b5211587a68e7db645f4acba6e168578ea089669bbf5`.

The separately linked no-PGO relative-deadline pair completes four DOS
runs on the same logical processor. Each reaches VER, DIR, key echo and
pause. Reference / relative results follow.

| Host | Boot to VER, s | Boot worker cycles per retirement | First DIR, s | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 35.992 / 48.668 | 1478.76 / 1595.23 | 3.171 / 7.072 | 1617.45 / 1849.30 |
| x86 | 127.487 / 65.087 | 2200.70 / 2079.05 | 5.284 / 4.767 | 1551.95 / 2208.99 |

The x86 reference boot spends 51.109 s of worker CPU, compared with
48.344 s for the draft. Much of the wall-time difference is outside the
measured worker. Both DIR pairs show more worker cycles per retirement
in the draft. The x64 scheduler and immutable-ROM read entry addresses
and scheduler stack size match. In the x64 draft, GCC calculates the
complement of the current tick before testing for an active FPU or WAIT
deadline. This demonstrates work moved into the frequent path, but does
not explain the full receiving differences. Hold the source-only
cleanup before release. Investigate a form that keeps overflow testing
inside the active deadline paths. The real DOS receipt SHA-256 is
`e4647893f782222af555be97eb8057d5739c650c9af3a8603ce541f05512b310`.

The concurrent investigation turns to immutable-ROM reads. The existing
receiver measures over three reads per retirement during DIR. The x64
no-PGO ROM callback calls `memcpy` with a run-time width even for small
reads. Measure the distribution of actual widths before proposing
constant-width loads and stores. Keep provider selection, protection,
reindexing and existing callback contracts unchanged in that probe.

The x64 diagnostic rebuilt only the immutable-ROM translation unit and
the observer against the sealed scheduler release comparison. It counted
read sizes during the worker slices and completed the command and pause.
This is an operation count run. It is excluded from the timing comparison.

| Phase | Retirements | 1-byte ROM reads | 2-byte ROM reads | Other ROM read widths |
| --- | ---: | ---: | ---: | ---: |
| Boot through VER | 46,553,226 | 10,467,344 | 59,724,859 | 0 |
| First DIR | 3,280,896 | 1,556,292 | 9,071,683 | 0 |

First DIR performs 3.24 ROM reads per retirement, all at constant sizes
eligible for inline copies. The most frequent width is two bytes. Screen
a draft that uses the existing Lib copy operation with constant sizes
one and two and leaves larger transfers on the current copy. This keeps
unaligned destinations valid and changes no route eligibility, alias,
callback, or lifetime. The count log SHA-256 is
`1a5b73b08491512447fbd12f55c32fa85529912cb05e08ce7cb6040df6a7fcb7`.

### Compare fixed-width ROM copies on the whole receiver

The draft inlines one- and two-byte copies and retains the variable-size
fallback. Both widths pass immutable-ROM mapping, reset/prefetch boundaries
and route transactions. The fixed firmware checkpoint and trace match.
The x64 emitted fast paths contain scalar loads and stores without a
`memcpy` call, though they still share the caller frame with the fallback.
Short-screen process CPU time is 2.031 / 2.086 s on x64 and
2.367 / 2.406 s on x86, reference / draft.

Four pinned no-PGO DOS runs complete every guest interaction. The
following values are reference / draft.

| Host | Boot to VER, s | Boot worker cycles per retirement | First DIR, s | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 52.014 / 81.340 | 1883.90 / 2223.00 | 5.426 / 6.768 | 2340.78 / 2436.07 |
| x86 | 99.844 / 110.345 | 2674.75 / 2613.20 | 7.168 / 8.499 | 2692.71 / 2838.03 |

In x64 boot the worker uses 43.281 / 50.875 s of CPU. The much larger
wall-time gap cannot be assigned entirely to emulator work. Both
DIR pairs also increase worker cycles per retirement. The arithmetic
copy specialization is real, but this version stays outside release.
Refresh the sampled worker profile for the current scheduler baseline
before spending another release cycle on copy placement.

Receipt SHA-256 values are
`c0fab54a906ea8ee428aa10926eee2df9b8fb97519c4e5ed9333ba328ae12670`
(focused tests),
`4bda715f2f678d41b224082b18863b6c3eab877fd2e01dd347445c895ced0ee0`
(firmware) and
`eb7a3c4aa252c85acd2e53c3e03177d06820ecdd41a5e20b80b43735a286dd0b`
(DOS comparison).

### Profile the current read chain and plan one page geometry history

Sample the two sealed P108 no-PGO reference executables without changing
their archives. Use the pinned guest worker, precise QPC markers and
a 50 ms margin at each end of DIR. The sampler records thread cycles
with each instruction-pointer sample. Both inner windows have a
positive cycle delta on every retained sample. This filters samples
with no intervening worker execution. It does not turn point samples
into inclusive costs or assign an interval to its final instruction.
Both receivers complete boot, command, keys and pause. Cumulative
suspension is 0.158 s x64 and 0.618 s x86 over the full runs. Their
wall times are excluded from source qualification.

| Host | Full-run samples | Inner DIR samples | Five address and read-routing symbols | ROM callback | Machine advance scheduler |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 | 2826 | 182 | 48 (26.4%) | 1 | 5 |
| x86 | 4058 | 306 | 58 (19.0%) | 2 | 17 |

The group is physical route resolution, routed read, span resolution,
Core bus read and CPU bus read. ROM callback code alone rarely appears
in these samples, and external code is not assigned to it. Keep the
attention on the full lookup chain rather than only the final copy.

The backing fast path retains two raw-page plain-RAM decisions. The
route resolver independently retains two decoded-page provider masks.
Unify their geometry metadata first in a scratch design. For a
numeric page key, plain eligibility and candidate mask have independent
validity. Plain eligibility depends on physical decode, RAM and raw
overlaps. The mask describes only decoded provider geometry. Neither
stores a provider's live acceptance or a host/guest data address.
Do not calculate a decoded mask merely to cache a plain RAM decision.
An access whose physical and decoded pages agree can reuse the result
of a page lookup. A converted address, cross-page span or missing
mask still goes through the existing resolver.

Keep the existing priority and reindex paths. Address-mask changes and
decode notification invalidate plain eligibility. Range updates,
registration, rollback and reset invalidate affected geometry in the
existing owners. A metadata-only reindex still must not invalidate
the guest prefetch view. Close the draft if raw/decoded key collisions
unduly harm either RAM or routed reads. Qualify ordinary RAM, overlapping
and declining providers, moved windows, selected aliases, A20, parity and
cross-page spans before DOS. Test lookup sharing separately from changing
the residency policy if the paired screen loses.

Both GCC builds report 16 bytes per slot with or without one byte of
validity and plain flags. Storing two unified slots with the existing
address-clear mask reduces private `t_ram_data` from 48 to 40 bytes
on both widths. This is an ABI layout probe only. No production code
or artifact changes. Profile JSON SHA-256 is
`9e1a8fbfb826a7f415c53133dc9b348e0a2a38c79fc0618031da9c94715e2938`.

### Separate page storage from eviction and lookup cost

Rebuild matched no-PGO Machine archives from the same P113 sources
and compile flags. The first scratch patch combines two plain-RAM
proof entries and two decoded-mask entries into two shared page
slots. It reduces private state by 8 bytes on each host width, and
changes three files (+47/-31). It passes the five existing RAM/port,
device registration, ROM transaction, inspection, and immutable ROM
tests on each host width. The fixed MyOB300 trace matches the original
at two million retirements and 12,429,020 guest ticks.

Isolate the extra logical work in a separate counter build. Both host
widths report these same counts for that fixed guest trace.

| Work | Original histories | Shared slots |
| --- | ---: | ---: |
| Plain-page lookups | 15,112,244 | 15,112,244 |
| Plain-page proof fills | 22,737 | 60,759 |
| Exact span proofs | 455,403 | 495,559 |
| Mask lookups | 15,134,226 | 15,136,357 |
| Mask fills | 70,605 | 79,641 |
| Provider ranges visited on mask fills | 917,865 | 1,035,333 |

The two histories now compete for residency. Storage is smaller,
but eviction causes 2.67 times the plain-proof fills and 12.8%
more provider-range checks. An independent second change passes the
plain lookup result onward and reuses it only if the key still
matches the decoded page. That version (+71/-48 against P113)
also passes the existing registration and immutable ROM tests on
both widths, including reindex and prefetch checks.

| Fixed-work elapsed, mean of two opposite-order pairs | x64 original → draft | x86 original → draft |
| --- | ---: | ---: |
| Shared slots alone | 2.135 → 2.262 s | 2.738 → 2.755 s |
| Shared slots and reuse | 2.141 → 2.112 s | 2.511 → 2.510 s |

Process CPU time for the reuse draft is 2.180 s vs 2.117 s on
x64 and 2.555 s vs 2.539 s on x86. These timings use one pinned
logical processor. Instrumented timings are excluded. The separate
paired screens are `ffd044c3b32f6ab2d3faf3501b3ded25984690790b2a2c8aa86010b75e10671b`
and `8ceb276eafbbcbc8fec27d39fb951770fe4f9f2592e81525788460cce0f12adb`
(SHA-256). The unaffected archives match within each pair.

All four no-PGO DOS sessions using the lookup-reuse binaries reached
the first command, echoed the key probe, and paused. Each original and
draft on the same host width used the same pinned processor and
disposable card and disk inputs. Boot and DIR were naturally delimited
guest work rather than the fixed instruction prefix. Report retirement
normalized worker cost alongside wall time.

| Host | Boot to DOS VER, original → draft | First DIR, original → draft | Boot worker cycles per retirement | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 39.930 → 41.813 s | 3.256 → 3.474 s | 1696 → 1738 | 1875 → 1933 |
| x86 | 51.902 → 64.815 s | 4.434 → 6.862 s | 2177 → 2390 | 2425 → 2811 |

The single-lookup variant recovers the fixed firmware interval, but
the DOS run still spends more worker cycles per retirement on both
widths. The shared replacement policy stays out of production. Separate
storage from replacement in the next split. The new scratch variant
stores each plain key in existing per-entry padding, keeps the two
independent eviction histories, and does not add a validity branch.
The DOS receiver JSON SHA-256 is
`c18453e31e3f5418c8d562e880213154a244a97561fef50bc1a5e024b5951fab`.

The independent-eviction packing builds on both widths (+17/-15)
and matches the fixed timing trace. Mean wall time changes from
1.890 to 1.908 s on x64 and 2.307 to 2.331 s on x86. It keeps the
same number of lookups and fills by construction. Its only proven
gain is the 8-byte private footprint, with the two keys now carried
in one record and updated independently. Keep the independent
eviction behavior and use this packing as an isolation result.
It is outside the release batch. Screen JSON SHA-256 is
`7f980f0be0f3f531683330d0381da6ef369ba337b3bbad1c157147ce0b1e6b6c`.

The next design should remove work from the complete CPU fetch and
physical route chain. Treat raw and decoded geometry as independent
unless a single proof covers both. Count geometry work and keep
the original live query and precedence as the fallback.

### Measure the complete routed read and remove repeated registration paths

The instrumented P114 receiver counts the same two-million-retirement,
12,429,020-guest-tick interval on both widths. The counts match exactly.
Of 15,134,226 route resolutions, 13,739,237 (90.8%) start with a
singleton decoded candidate. The raw phase visits no provider on
this interval. The resolver rechecks 73,732 spans byte by byte,
with 147,464 byte probes and zero actual splits. The clear-page
guard applied to 424,473 backing spans, mostly where the existing
plain-span test already wins. A broader mutable page cache is not
justified by these counts.

11,078,968 instruction reads reach a provider. Every one uses its
ordinary read callback. No instruction-specific reader is selected
and no instruction provider read declines in the interval. Both
production paths still exist in other configurations and have
dedicated assertions in the existing registration fixture.

Trace the construction path as well. The route descriptor is already
complete when the composition publishes it. Today a switch reopens
the descriptor for five private registration entries, each with the
same validation, allocation and insertion. The scratch change
registers the original descriptor in one operation (+47/-204 source,
+72/-49 existing tests). It retains the allocation and rollback
boundaries, the route flags and all seven public modes. No new public
API, state, test target or runtime resolver is introduced.

Test the hot dispatch independently. Bind the default instruction
target to the ordinary reader at registration and record an explicit
instruction override only when an owner asks for one. This preserves
the CPU cache-fill prohibition even when a caller explicitly
registers the ordinary callback as the override. The override bit
fits existing structure padding. Provider size remains 80 bytes on
x64 and 44 on x86. An overriding reader can still decline and fall
back; live device query is unchanged.

Both drafts pass existing provider registration, ROM transactions,
memory inspection, Machine transactions and immutable ROM tests on
each host width. Checkpoint count receipts (SHA-256) are
`d723cfce188ea2dbf3bb7667698931ddfdf0ed88e4016635907cc383a466b8f0`
and `76fdce3b950206f7dd1a34058d11fa8dd5efb2f0aa043c67fdfb899e93c02c03`.
Focused test receipts are
`0cdd161b2aaab8dd4a836d6d5e562782d7bee058c02184c455fda680bab6c698`
and `b2e4804cd0fad35b89670cca2cd3fe0c294356f2ab76a63263f09f44f495ddd1`.

Both matched no-PGO comparisons reproduce the exact firmware
checkpoint and timing trace. Each comparison substitutes only
the X86 Core Machine archive among 41 linked inputs.

| Arm and host | Mean elapsed, original → draft | Mean process CPU, original → draft |
| --- | ---: | ---: |
| Registration x64 | 1.924 → 1.938 s | 2.016 → 1.992 s |
| Registration x86 | 2.350 → 2.345 s | 2.438 → 2.406 s |
| Bound reader x64 | 1.853 → 1.843 s | 1.953 → 1.945 s |
| Bound reader x86 | 2.306 → 2.347 s | 2.383 → 2.430 s |

Registration removes repeated construction code while the paired
screen remains close to baseline on both host widths. Continue
with this arm in the full DOS receiver. The bound reader adds
private metadata and has no demonstrated throughput benefit. It
stays outside the selected arm. Screen receipts SHA-256 are
`37eac46da9ac4504a357dd1a1bc4bfa77af309e20afc4251fd452b7613945747`
and `44716bb254eca2cd8863c0ad258ef039bdf47691e6faccd0a4fe6d87184719c5`.

The first full DOS pair exceeds the ordinary runtime spread. x64
first DIR rises from 3.039 to 13.405 s, while worker CPU time rises
from 2.891 to 3.906 s. The x86 draft reaches DOS VER at 135.324 s
and the outer receiver stops it at 140 s during DIR. These are
observed failures of the receiving comparison. They do not isolate
the cause to the registration implementation or to host scheduling.

The linked x64 read, span resolution, route resolution, CPU bus
read and Machine run bodies have the same mnemonic sequence and
entry alignment. Their addresses move by 640 or 1088 bytes.
The x86 CPU read bus body gains three static instructions, while
the Machine read and routing bodies retain their mnemonic
sequences. Use a same-image diagnostic that selects registration
at construction, and a reverse-order separately linked DOS pair
to investigate the observed slowdown before release admission.

The same-image control uses one executable digest for both
registration selections on each width. Every fixed firmware trace
still matches. The x64 reference itself ranges from 3.365 to
4.845 s wall time with 2.359–2.406 s process CPU time. The direct
registration selection ranges from 2.114 to 3.695 s wall time with
2.219–2.609 s process CPU time. The x86 pairs stay within 2.293–2.406 s
wall time and 2.391–2.484 s process CPU time. This demonstrates
large wall-time variance on unchanged x64 code. It does not assign
all the full DOS CPU-time increase to the host.

Same-image screen SHA-256 is
`9bfef7b374e818a5b932722f8a2714cf676967345027084a796a9d3fdf92336c`.
Linked code-layout SHA-256 is
`1026272bc60b6aa80ef61cab2aa7cfe2657bc49108e267716c6a499d5098dff7`.

The reverse linked comparison completes boot, DIR, ten key echoes
and pause for both arms on both widths. It does not reproduce the
initial x86 timeout or the 13.405 s x64 DIR, but DIR worker cycles
per retirement still increase in the separately linked draft.

| Host | DOS VER, original → draft | First DIR, original → draft | Boot worker cycles per retirement | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 39.611 → 38.815 s | 2.926 → 3.296 s | 1677 → 1669 | 1728 → 1868 |
| x86 | 46.565 → 46.678 s | 3.666 → 3.825 s | 2029 → 2043 | 2157 → 2237 |

The reverse receiver JSON SHA-256 is
`d4e7cea2eb55eaab61e65e835c231d1f3ba1391773a63630dc56304743463675`.
Keep the registration consolidation under active qualification.
The next scratch form places allocation and insertion with the
existing Machine configuration entry and leaves the read resolver
in its data-plane translation unit.

The same-image x64 DOS pair completes boot, DIR, key echo and pause.
Select the registrar only during configuration, holding image bytes
and relative instruction placement constant. DOS VER changes from
37.926 to 37.444 s. First DIR changes from 3.066 to 3.152 s, with
worker cycles per retirement 1765 → 1761. The earlier normalized
x64 DIR penalty does not follow the registration logic with this
control. Retain the consolidation and qualify the independently
placed configuration form before publishing it.

The x86 same-image pair also completes the four receiver phases.
DOS VER changes from 46.922 to 50.441 s and DIR from 3.865 to
4.128 s. Worker cycles per instruction are 2044 → 2196 at boot
and 2218 → 2451 during DIR. Executable layout alone cannot account
for the x86 difference. The runs retain 3,289,088 and 3,293,184
instructions during DOS DIR and cross the same user-visible
checkpoints. Keep the x86 production admission open.
Same-image DOS receipt SHA-256 is
`61d776773cc36cfb36d020ccbb6f91a32a22b80587f6d88189afc3df2343d20e`.

### Put route registration in the configuration owner

Move the consolidated registrar and provider-capacity allocation
into the existing Machine memory configuration translation unit.
The runtime resolver, its provider iteration and its page
metadata stay in the memory data path. The three source files
change by +92/-249 and the four existing tests by +72/-49.
The test migration calls the same private registration entry
as the public composition path.

Both host widths pass registration, ROM transaction, memory
inspection, Machine transaction and immutable ROM tests.
The two-million-retirement trace, 12,429,020 guest ticks and
firmware PC match both no-PGO references.

| Host | Mean elapsed, original → draft | Mean process CPU, original → draft |
| --- | ---: | ---: |
| x64 | 1.938 → 1.850 s | 2.031 → 1.930 s |
| x86 | 2.358 → 2.356 s | 2.453 → 2.391 s |

The comparison changes one of 41 linked archives per width.
Focused tests and fixed-screen SHA-256 values are
`0fe00fb2dc466b1bce1d043ef613c81a5cde6fa8d1746bd12cf3424d96f4563c`
and `2455e8b2aa359ad6d9bd8b54a1c690da10d072c646bcd93c7e5038e9558271e5`.

Both no-PGO receivers complete boot, DIR, ten key events and pause
on each host width. The x64 reverse comparison improves guest
throughput. The x86 DIR interval also improves, but the x86
boot interval varies enough to miss the 90 s target.

| Host | DOS VER, original → draft | First DIR, original → draft | Boot worker cycles per retirement | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 42.217 → 37.956 s | 3.508 → 3.101 s | 1697 → 1657 | 1889 → 1793 |
| x86 | 51.399 → 94.794 s | 3.972 → 3.698 s | 2080 → 2339 | 2246 → 2164 |

The x86 draft worker accounts for 54.734 CPU seconds in its boot
interval. The 94.794 s wall time therefore has a large off-CPU
component. The higher normalized boot cycles still require a
control. Compare plain RAM, immutable ROM and cold CPU cache
with fixed guest check values and balance the order across the
three registrations. Reuse the x86 receivers on a separate physical
core in the same processor class before selecting a release.
The paired DOS JSON SHA-256 is
`8d1d246aee743063516b1cf4a6d0ff53fcb73d3e6a8fe983690debbfc8b6e13d`.

The neutral receiver rotates the original, initial registrar and
configuration-owner executables through all three positions on the
same logical processor. All guest ticks, retirement counts, PC
and register check values match. The following are median worker
cycle changes against the original, before PGO.

| Host and guest workload | Initial registrar | Configuration owner |
| --- | ---: | ---: |
| x64 ordinary RAM | +1.0% | -3.7% |
| x64 immutable ROM | +1.4% | +1.6% |
| x64 cold 486SX cache | -4.1% | -1.5% |
| x86 ordinary RAM | +2.9% | -2.0% |
| x86 immutable ROM | +2.9% | +2.6% |
| x86 cold 486SX cache | -0.7% | +0.6% |

The configuration-owner version removes the widespread penalty
suggested by the first linked DOS experiment. The immutable-ROM
workload still has a small cost on both widths in this screen.
Neutral receiver SHA-256 is
`fcdd4ecc26138f6341ef6a8e6c5f4067485e9ce163eaa53205226eaf72b00a08`.

On a second physical core in the same processor class, the same
x86 configuration-owner binary boots in 51.748 s, versus 49.504 s
for the original. The 94.794 s boot does not reproduce. Boot cycles
per retirement are 2075 → 2147. DIR is 3.782 → 4.368 s and normalized
DIR cycles 2162 → 2427. The DIR result reverses sign relative to the
first physical core. The alternate-core JSON SHA-256 is
`6b243f9bd9bf3eae5e47d07708287c4a3dfcda16b5fc372eec139b8362aa8ef9`.
Separate a one-time cold run from repeatable guest work by running
multiple verified DIR operations following one boot per binary.

The repeated-command x86 receiver completes the cold command and
four warm commands in each process on the second physical core.
Boot cycles per retirement change from 2153 to 2026 and first DIR
from 2229 to 2241. First DIR wall time is 5.334 to 5.586 s. Warm
commands show a larger spread. The original retires 155,648–163,840
instructions per command. The draft retires 155,648–299,008.
The warm intervals include different amounts of guest execution
between input and the frame publication that reports completion.
Keep these as responsiveness samples. Use fixed work and the
complete receiving matrix to qualify the registration cleanup.
Repeated-command JSON SHA-256 is
`4e26d32ba7981627a1e7a95fd105fe74cb63cb2368adc82962774be3f3ba0e45`.

### Count physical bus work inside prefetch

Count each CPU physical read request and its bus transfers on the
16-bit bus path. Both host widths reproduce the same 2,000,000 guest
retirements, 12,429,020 ticks and timing trace. Counts are identical.

| Request | CPU requests | Bus transfers | Same-page requests with CPU cycle observer absent | Transfers after the first in those requests |
| --- | ---: | ---: | ---: | ---: |
| Data | 470,288 | 571,550 | 470,288 | 101,262 |
| Demand instruction fetch | 44,114 | 44,180 | 44,107 | 66 |
| Instruction prefetch | 1,700,310 | 13,602,455 | 1,379,352 | 9,655,451 |

Prefetch dominates the physical read calls in this interval. The
9,655,451 later transfers bound the number of repeated lookups that a
verified common route could avoid. A same-page CPU request alone still
permits a device window boundary, a different live provider response,
an address-line remap or a fault on an individual lane. Measure route
identity and geometric span eligibility in the same requests before
designing reusable proofs. Keep CPU bus timing and accepted-prefix
fault behavior in their existing owners. The instrumented wall-clock
figures are excluded from performance comparisons.

The x64 and x86 count logs respectively hash to
`452dd977352c424aab62b0271d100eb525038aa4419d9661e7a4f10139a957a9`
and `7dad4baf5660c844991d5d5df43f0f15dfb57bf1c16d1508c54e14ddc78e542a`.

### Measure complete immutable ROM coverage within a prefetch request

Join the CPU request and Machine route counts for the same fixed
firmware interval. The two widths produce identical results.
The routed read records 1,379,351 first transfers and 9,655,444
later transfers in the same-page, unobserved prefetch groups.
The reset path uses a separate read entry and is outside these
counts.

Of those groups, 658,720 begin in an immutable ROM route. Every
one of those groups meets a conservative whole-span test. The
test requires frozen mappings, unchanged address decode, full
ROM containment, no distinct instruction callback, no selected
RAM alias and no overlapping higher-priority route. Subsequent
lane reads confirm the same ROM provider for all 4,611,028
later transfers in those groups, with zero contradictions.
That is 33.9% of the physical prefetch transfers in this interval.
The test counts eligible work and does not change access execution.

The measured checker scans registrations at group entry. A production
design should build its proof from the existing ranked page geometry
and preserve the accepted lane count, scheduler time and transaction
admission. Dynamic providers, parity, address wrapping, reset and
observable cycles retain their current operations when a common
proof is unavailable. A caller must see the same partial completion
on faults. Evaluate the cost of qualifying the first transfer against
the work it removes across the rest of the request.

Both instrumented runs reproduce `4b81a34b5fd72b2a` and all
12,429,020 guest ticks. The count log SHA-256 values are
`04b2efc315a5a5ef7f1ac426e80f3023808ef097aaace50e148d66f10bdfce67`
and `471d53eb02c8713801f69955a9d19b621bb19e76eeef4879bed082e6dfb43a68`.

A follow-up counts the cheaper sufficient geometry predicate on
the same requests. All 658,720 immutable-ROM groups are covered by
one already indexed provider on the page, have no RAM aliases
registered, and end below any raw provider. Combined with the
existing full-span address and ROM bounds, the cheaper predicate
covers the same 4,611,028 later transfers without a registration
scan. Both widths preserve the fixed trace. The proof can be tested
as request-local geometry before any change to the CPU bus interface.
Page-check log SHA-256 values are
`1aeddddd9d40d58289fe9a316811112331e4ec1f1f4539383bd49523b56b6882`
and `bddfdf4a3c8311e2c7744fefc416a82643115f5014f61017fd8869e1d37417fe`.

Run a request-local route reuse experiment on the same fixed firmware
interval. Each host width uses one diagnostic executable with reuse
enabled or disabled at launch. With reuse enabled, 4,611,028 later
transfers call the already resolved ROM reader. Both modes retire
2,000,000 instructions with 12,429,020 guest ticks, stop at
`000e4fd5`, and produce timing trace `4b81a34b5fd72b2a`. Each physical
transfer continues through the CPU's existing publication path.
The diagnostic uses process-local instrumentation. A production design
would bind any proof to the lifetime of one request and keep ownership
of the ROM route in Machine. Compare the cost of constructing the
proof and of the remaining per-transfer dispatch in a paired pre-PGO
run after release qualification. The trace run was concurrent with
the release checks and supplies no throughput estimate.

Diagnostic EXE SHA-256 values for x64 and x86 are respectively
`6ccc15d3e0b6e110a9040da2ac308dff543333a47707b72da47e1536ddb4fc33`
and `1559b42816bad40eed538e6690783962913429d9d4880e4cff02df4650278f6f`.

The timing receiver removes the per-transfer diagnostic counter. Its
three launch modes retain the normal path, establish the span proof
while keeping every original lookup, or establish and reuse the proof.
The second mode separates proof construction cost from the lookup work
saved by the third. All three reproduce the same guest trace and the
same stop point on each host width. Within each width they share the
same EXE SHA-256, `73b274b0e8f90be79dae5532238cb34b36a8a8ff7879ccabeefb524ec73177c5`
on x64 and `ae5b8206fbaafdfb6111811664bbaae75b19b024ab97485dba69317049a6b70e`
on x86. Compare forward and reverse execution order with PGO disabled.
The modes share the diagnostic request markers, so the comparison does
not measure the cost of carrying the proof through a future production
interface.

The three-mode pre-PGO run is pinned to performance core 2 after the
builds and test aggregates finish. Each mode runs twice, in forward and
reverse order, with 2,000,000 retirements per sample. Mean process CPU
seconds follow.

| Host | Existing lookup | Certify span, retain lookup | Certify span, reuse route | Net process CPU change |
| --- | ---: | ---: | ---: | ---: |
| x64 | 2.0703 | 2.0859 | 2.0313 | -1.9% |
| x86 | 2.5078 | 2.5234 | 2.4297 | -3.1% |

The proof by itself costs about 16 ms on each width. Removing later
lookups saves about 55 ms on x64 and 94 ms on x86 compared with the
proof-only control. The end-to-end gain is for the fixed firmware
interval. It does not establish a real DOS gain or cover the design
cost of carrying proof information in production. The positive split
justifies checking whether the existing decoded-page entries can prove
whole immutable-ROM pages and reuse that geometry across requests
without adding a CPU bus interface or a live provider-result cache.
The timing JSON SHA-256 is
`35bdda603a3e84ff328d89f87d791e43c8c3ef78e8f83c444a6db5ac07326c1e`.

### Reuse immutable ROM in the existing physical read-page proof

Requiring the provider to cover the entire physical page retains all
4,611,028 witnessed later accesses on both host widths. The witness
also checks identity decode and excludes higher-priority routes and
aliases for that page. It does not alter CPU transfer count, time or
the two-million-retirement trace. The x64 and x86 count logs hash to
`9ba91ac9b2a7e4317539668df56e6183e3d23edb6a2c2aed08ec6663beb01922`
and `a759f85580563b84aaffd76dab350d356f45c7baf0d8476be57fbb2aa6d95827`.

The native C draft replaces the single plain-RAM bit in an existing
physical-page key with a small route code. The key encodes no proof,
plain RAM or an immutable ROM provider index. It adds no storage,
CPU interface, result cache or separate provider dispatch. The ROM
owner certifies its own immutable image once per eligible page. Only
the existing built-in ROM reader can earn the proof. Dynamic queries,
overlays, selected RAM aliases and precise CPU bus admission retain
their existing handling. Writes continue to use direct backing only
when the proof denotes plain RAM. Registration, address decoding and
range changes retain the existing invalidation owner.

The draft is +73/-29 production and +6/-9 in one existing test. The
five focused Machine checks pass on each width. The extended geometry
test warms a complete ROM page, moves a higher-priority provider in
and out, and verifies that a second Machine is unaffected. This covers
the metadata-only reindex and the notifying reindex. Test receipt
SHA-256 values are `2929353324011ecdf9d1980a936fb4e23e13f89abc3f7f8b142d2c104945e77d`
and `831cdbc005e52823dd25da81acb9fcc280f34bc54a50276dc494a850f2b9d7d7`.

The no-PGO firmware pair changes only the Machine archive among the
41 linked archives. The original CPU carries no witness markers. In
both orders and on both widths, the guest runs 2,000,000 instructions
with 12,429,020 ticks and reaches `000e4fd5`. The trace is
`4b81a34b5fd72b2a` on all four trace runs.

| Host | Baseline mean process CPU | Page route mean process CPU | Change |
| --- | ---: | ---: | ---: |
| x64 | 1.9375 s | 1.8672 s | -3.6% |
| x86 | 2.5469 s | 2.3984 s | -5.8% |

The timing JSON SHA-256 is
`d07cf7b550df2477b66c5fd96209012113a502047ac624e17f4514af49bde279`.
This implementation changes emitted code placement and can affect
RAM or generic routed reads. Qualify those controls and the real
MyOB300 DOS workload before production admission.

The interface audit also checks the private `cpu_access` argument.
Generic provider resolution rejects values other than `LIB_FALSE`
and `LIB_TRUE`. The shortcut must leave invalid values on that path
to preserve the original provider-backed result. This is an admission
condition for the production version. The firmware and focused
receivers above use valid argument values.

The paired neutral controls identify an x86 receiver regression. All
guest checkpoints agree across links. Median host-cycle changes are:

| Host | Plain RAM | Immutable-ROM workload | Cold 486SX cache |
| --- | ---: | ---: | ---: |
| x64 | +0.5% | -2.7% | -4.6% |
| x86 | +8.7% | +1.5% | +8.4% |

The x86 routed-read entry stays at the same address, but its stack
frame grows from 84 to 132 bytes. Disassembly shows that GCC inlined
the new 64-bit page classification into the read entry, with more
stack spills on the cache-hit side. The CPU bus-read entry moves by
1,072 bytes, so the comparison does not isolate frame cost from code
placement. Keep the verified page proof and move the miss work out of
the read receiver in the next comparison. Include the original private
argument contract and warm-route coverage. The neutral timing JSON
SHA-256 is `5f2362bc08dc5fc0a5be381b5e4507842dc29f1fb829152b96c607fbe87fc958`.

The paired no-PGO MyOB300 receivers all complete DOS VER, first DIR,
ten guest key echoes and pause on the same pinned performance core.
The table reports wall seconds and worker cycles per retirement.

| Host and route | DOS VER | First DIR | Boot cycles per retirement | DIR cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 baseline | 48.596 | 5.299 | 1521.01 | 1857.78 |
| x64 page route | 35.047 | 2.612 | 1443.23 | 1451.87 |
| x86 baseline | 55.808 | 4.277 | 1892.60 | 1977.37 |
| x86 page route | 41.583 | 3.034 | 1751.59 | 1737.03 |

The normalized DIR worker cost falls 21.8% on x64 and 12.2% on x86.
This is one receiving pair per width. The x86 neutral regression still
needs resolution before release and both DIR wall times exceed the
original one-second goal. DOS receipt SHA-256 is
`3b5d9e64f457c8a09c6419f8e73e9681b6e6dda8e7118fb6e2a3d8ff07ae2a41`.

The outlined comparison retains the same cache encoding and moves
classification to the miss path. It reuses the provider dispatch for
both proved and normally resolved routes. The first spelling let GCC
follow a theoretical null-provider edge from direct lookup to backing
copy, where the offset was not initialized. The revised control flow
sends the proved ROM directly to the shared provider block, and leaves
backing admission in the existing owner. No warning suppression or
default offset is added. Recheck the hot frame and the neutral suite
with the successful build before selecting a production spelling.

The outlined version builds with strict warnings and passes the five
focused Machine receivers and the warm ROM fixture on both widths.
The fixture now also verifies that the private reader rejects an
invalid `cpu_access` value while the ROM page is resident. Its two
test receipts hash to `101b724783d800600ced6f053fc75adad796aed7a335986599a412846d3afeb9`
and `15c7d2f13ed4832f9ad10f2ef829360c3c45f849e9c9e9f7b7c9ff013a1581be`.

The x86 emitted read frame drops to 68 bytes, versus 84 in the
reference and 132 with the classifier inlined. The same three neutral
workloads preserve their guest checkpoints and show median changes of
-3.5% for ordinary RAM, -4.9% for ROM and +0.9% for cold 486SX cache
fills. This resolves the large x86 neutral regression in this screen.
The comparison changes placement and dispatch control flow as well as
classification placement, so it does not assign every recovered cycle
to stack size. The neutral JSON SHA-256 is
`ca6ef94eebb500867e555dfe546c0110d599fedecc9b939747fb5e8f4004a55e`.

The outlined firmware binaries also match the complete fixed trace on
both widths. In opposite-order pre-PGO runs, mean process CPU time is
1.9766 / 1.8828 s on x64 and 2.5313 / 2.3281 s on x86, reference /
outlined. The reductions are 4.7% and 8.0%. This qualifies the design
for the remaining x64 neutral and real DOS receiving checks. Firmware
timing SHA-256 is
`4c61b10fc1fa5406be40486852643d5ae06eaeddb31b3678fad3a1845cbef0ad`.

The x64 neutral comparison preserves its three checkpoints. Median
host cycles change by -2.4% for ordinary RAM, +1.6% for ROM and -3.6%
for cold-cache fills. The x64 neutral receipt hashes to
`6922b2759ba64d651b3d1e0fddb79af776827864b6dd82cf8d3171a6148aa0d7`.

Both widths complete opposite-order MyOB300 DOS pairs under pre-PGO
links. Every receiver observes boot, ten key echoes and pause. The
only different linked archive is the X86 Core Machine archive.

| Host | DOS VER, reference / outlined | First DIR, reference / outlined | Boot worker cycles per retirement | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 49.175 / 36.920 s | 4.185 / 2.705 s | 1642.66 / 1431.72 | 1869.06 / 1451.13 |
| x86 | 46.450 / 46.644 s | 3.596 / 3.407 s | 1897.93 / 1810.53 | 1995.64 / 1831.53 |

The normalized DIR worker cost falls 22.4% on x64 and 8.2% on x86.
The x86 boot wall time changes by 0.194 s in this pair despite lower
worker cost. Both DIR times remain above one second. DOS receipt
SHA-256 is `95bd382c7c5d9668cd61fc5ed9f56353b22e93bc1a5d34ec3dc4c954fc625a7f`.

Select the outlined source for full release qualification. It changes
three private production files (+76/-18) and one existing test (+8/-9),
plus source and test manifests. It consumes the same existing page
storage and keeps the general resolver and provider dispatch. The test
retains ordinary RAM coverage and adds a resident full-page ROM to the
moving-route and invalid-argument checks. Review release sizes, boundary
checks and exact artifacts before qualification is accepted.

### Count sole live-provider routes without caching their responses

The selected read-page implementation can also identify when a single
live device covers an entire physical page. The counting draft records
that geometry and lets the normal resolver handle every corresponding
access. It leaves device queries, route precedence, faults and lane
execution in their existing owners. Both widths preserve the fixed
firmware trace of 2,000,000 retirements and 12,429,020 ticks.

| Counted read category | Count on each width |
| --- | ---: |
| Plain RAM proof | 114,442 |
| Immutable ROM proof | 5,593,796 |
| Sole live-provider page | 8,145,359 |
| Sole live-provider page accepted by that provider | 8,145,359 |
| Sole live-provider page returning failure, split, backing or other provider | 0 |

The last row is an interval observation. A live query can reject a
multi-byte span and still accept a byte lane. An optimization must
retain that split behavior, report the same failures, and avoid calling
the initial live query twice. Test a private candidate hint into the
existing resolver and preserve the general byte fallback. Do not
promote the observed acceptance to a cached device response. The count
receipt hashes to
`094c856f1a1c5cd7d32945db4d5e5dc42a39098ac75fe0cf122127061c32f178`.

### Narrow the private transaction kind

The transaction owner and public event enum stay unchanged. The private
kind already passes a range check before assignment, so the draft
stores it in a byte alongside the existing invalidation latch. It
preserves BEGIN, HOLD, commit and cancel ordering. The transaction
state is 104 to 96 bytes on x64 and 96 to 88 bytes on x86, with eight
bytes removed from the enclosing Machine on both widths. A second
layout makes the same saving while retaining the offsets of the
address, counts and hold owner.

Both layouts match 65,536 differential operations and 5,850 trace
callbacks per width, digest `1f1dd5e0782f6571`. The first layout passes
the six Machine checks on both widths for transaction state and
lifecycle, external-time trace, memory inspection and LOCK, FPU and
ROM routing. Focused receipt SHA-256 is
`79d8d9e200bea657fd65edfb4cafd29857ac1c2080562b3e2114b01bd14458c0`.
The x86 isolated BEGIN emits one store for kind and latch together.
The x64 store sequence changes too, so code generation alone supplies
no cross-width throughput claim. Keep this experiment outside the
physical-page release until the matched receiving comparison.

### Remove the data-dependent RAM parity loop

The DeskPro 386 memory owner enables byte parity for its first MiB.
Core checks the parity of each byte read from that region and computes it
again on writes. The current helper shifts one bit per iteration until
the byte becomes zero. Three successive XOR folds reduce eight bits to
one, with fixed work and no lookup storage. Both read and write use that
same helper. The draft changes one private function (+3/-3) and adds no
interface, branch, state or test target.

All 256 byte values agree with independent bit counts. The no-PGO
replacement archives pass the existing memory-device registration and
memory inspection tests on x64 and x86, including injected parity
faults and the side-effect-free inspection path. Test receipt SHA-256
is `183df9c1148d32d7ecfff3b5b1761cc657661f87fa52a9c894a00ea1fb268c6b`.
This draft is separate from the sealed registration release. The
exhaustive equivalence is independent of timing, and no MyOB300 boot
benefit is inferred from a path its default board does not enable.

A separate 80386 fixed-work receiver runs with parity off and on. Both
host widths and both builds retire 1,600,000 instructions and 7,600,000
guest ticks, finish at the same PC and register checkpoint, and report
zero parity faults. The run overlapped product links and is a behavior
check only. The baseline and fold builds move the x64 bus-read and
write entry offsets by 128 bytes even though the routed-read entry
address stays unchanged. Separate a host placement effect from parity
arithmetic if the isolated timings disagree with the expected work
reduction. Receiver checkpoint SHA-256 is
`bacaf9d3083ab74e2dca76dd8aa5066b24a458965454928810f38ffd31e4017f`.

The pinned follow-up compares three pairs of fixed-work runs. The fold
reduces median cycles per retirement with parity enabled from 662.66 to
634.72 on x64 and from 882.33 to 861.35 on x86. With parity disabled,
the same links move from 620.43 to 653.03 and 810.96 to 821.40.
The parity-disabled run never enters the modified helper and therefore
cannot attribute its regression to the arithmetic. A matched-image
control is needed before selecting this portable body. An isolated GCC
code-generation probe also shows that `__builtin_parity` lowers to a
byte test and `setnp` on both widths. The portable fold remains relevant
because the repository admits other toolchains. No compiler-specific
production code is selected here. Timing JSON SHA-256 is
`1d0583bcdf562d82e48b8b30849a93dd5bb0632e41450906ef8a2e4e85fec1f6`.

### Isolate the live-provider page hint before PGO

Use one executable on each host width with the hint enabled or disabled.
Both modes classify the page and call the provider's live query. The hint
skips redundant route discovery and leaves lane fallback and terminal failure
reporting with the existing resolver. The expanded device-registration fixture
passes on both widths, covering live decline, terminal failure and a fetch
across two pages before and after an address-line change.
Fixture and binary receipt SHA-256 is
`d5a608dee94052e0a5ac87413fe00592e588c716930e2904b24037f67547f801`.

The fixed two-million-retirement firmware trace agrees. Four paired runs on
each width give median paired process-cycle changes of -1.65% x64 and +0.96%
x86, with substantial pair spread. A smaller fixed-work receiver keeps the
page live for 1,600,000 retirements. All 7,500,000 queries, 7,600,000 guest
ticks and the final register values agree. Live-page host-cycle medians move
by +1.3% x64 and -4.4% x86. The plain-RAM control moves by +1.0% x64 and
-1.0% x86. Firmware and live-loop receipts hash to
`aa19f153aad5ae81ec5733815b4f9c553cc67d61f8f408520111bb774441ed34` and
`f9f498f773b288d32253abd974f979b342192fde2cbad4b946712547a1748ff6`.

Both modes complete the DOS receiver. The x64 boot wall time and normalized
worker cost are higher for the second run in both orders. The first pair
shows +34.3% boot cycles per retirement for the hint, and the reverse pair
shows -9.7%. The x64 first DIR wall time is lower in both hint runs, while
its normalized worker cost changes from a 20.8% increase to a 24.1% decrease.
x86 shows -1.2% normalized boot cost and -21.9% normalized DIR cost in one
pair. The x64 forward result alone does not establish a regression. The
actual host cause of the second-run cost remains undetermined. DOS receipts
hash to `7c5039fcddd61164347dde994766aec497f2b7fbf3dd18a0308e4217737dab53`
and `a9fcbbc3ce389b33a69869c90d6e63434c673846b7d46ecf2f1e43e84019615e`.

Qualify a simpler draft that stores the actual provider index, as the ROM
route already does. This removes the second lookup through the decoded
ordering table. The live callback, invalidation and shared resolver retain
their responsibilities. The existing released ROM route remains the baseline.

### Use a proved narrow segment distance during instruction prefetch

The existing `EIP <= CS.limit` admission proves the subtraction fits in
32 bits. Compare that remaining distance with the byte-sized capacity and
add one only after the comparison admits it. Equality with the final allowed
byte keeps the existing capacity. This removes the wide subtraction and its
duplicate in one private CPU function (+4/-5), with no state or interface
change. Dual-width probes agree in 2,381,632 cases including zero capacity,
wrapped probe inputs and the maximum segment limit. The existing CPU address,
prefetch and fault fixtures pass on both widths. Their receipt hashes to
`57aebac38e4057e3583cde14a414f75ae08343089b1af62232f6781a985edd72`.

Combine the narrow prefetch check and the compact transaction state in the
ordinary RAM, ROM and cold 486SX cache receivers. All checkpoint values agree.
x86 median cycles move by -2.31%, -4.95% and -1.49%. On x64 the same cases
move by -1.54%, +3.74% and +7.63%. Isolating the x64 cache case with the same
fixture and archives gives changes of -0.93% for CPU alone, -0.77% for Machine
alone and +3.66% for the combination. The isolated changes do not explain the
joint result independently. Keep prefetch narrowing available as a separate
change while checking link placement and hot function size in the combined
receivers. The combined and split receipts hash to
`0c4ae946b94ce411f1f18c3d6d28ddd4bdf70bdff15aaf7e4dbafd589f950db` and
`9b436b2824ac76b080807ad1042cfdaba1fdc2af84d2059f8bcda17f834afa79`.

In the x64 cache receiver, the Machine-only and combined links have the
same entry addresses and aligned symbol spans for `ExecBoundary`, `ExecInit`,
CPU refresh, CPU bus read, Machine run and the routed read and resolver.
The reference and CPU-only links also match each other for those symbols.
The Machine layout moves the CPU and Machine run entries by 32 bytes in
both of its links. Entry placement or symbol span alone therefore cannot
explain the difference between the Machine-only and combined measurements.
Code-shape receipt SHA-256 is
`abb181051ecda5479dc5a0965a3349120ae211d5c9293575aecaf192ff44079e`.

### Retain the cached provider index and simplify the plain-page test

The direct-index and narrow-prefetch combination preserves both fixed
firmware traces. Four pre-PGO pairs give median paired process-cycle changes
of +0.44% on x64 and -1.74% on x86. The warmed device test registers the
replacement second, with decode rank zero. It checks the resulting index,
cross-page instruction reads, an address-mask change, a warm reindex and
the restored RAM at the old location. The strengthened test passes on both
widths. Its fixture and binary receipt hashes to
`6f6f367538b0abfdb31d4f360adedbb60028b69ef938110502966e4821db8c02`.
Fixed firmware timing receipt SHA-256 is
`85a37fdf4cf23c8950cf7d30aa6320027d887f75560196a5eec5886c398eed7d`.

The ordinary RAM and cold-cache controls rise 8.83% and 7.04% on x86 in
the first linked comparison. The x86 baseline cold-cache executable has
the same SHA-256 in the earlier transaction combination and the new route
combination (`47040184818b0caf512f84c0331b336683288c6c314a24adb2dc89f20115c4e8`).
Its own reported cycles rise 86.77% between those screens. This proves a
between-screen effect on an unchanged binary and leaves the within-screen
candidate difference open. It supplies no evidence of a specific host
scheduler or code-placement mechanism. Neutral receipt SHA-256 is
`0fa188b0a0aca698a631cda9f2567a5eafe05b341c5db5746c94d20eb0b5deb9`.

The initial direct-index links reach DOS and pass input and pause at both
widths. The x64 boot wall time changes from 49.616 to 61.078 s while boot
cycles per retirement change from 1903.16 to 1831.00. The x86 comparison
is 55.126 to 61.574 s and 2150.98 to 2401.17 cycles per retirement.
First DIR worker cycles rise in both pairs. These samples establish a
receiving concern for this exact combination. The DOS receipt hashes to
`d95a43e2a44c1ff3e02c208e38b94700c26834b838cb3bcdf111aac9419f9261`.

Compute the in-page byte offset directly with the page-size mask. The page
start is still available on the classification miss. An exhaustive check
over 16,384 offsets at four page bases agrees through the final 32-bit
physical address. In the x86 linked ordinary-read prologue, the bounds
check drops the high-address mask and page-base reconstruction. The stack
reservation stays at 72 bytes. Dual-width memory route, inspection, ROM
fetch, transaction and physical-boundary checks pass. In the x86 controls
of the revised links, the plain RAM, ROM and cold-cache medians move by
-2.44%, +1.76% and +3.11%. The separate offset-only effect has not been
timed in the DOS receiver. Focused and neutral receipts hash to
`4a2dae0b6917f13170e7cab35139426a421aa54ff4f11f24fd1fbb56f9dc5604` and
`4fdb6b4f55eb760f3ffb04189246758756640f6b9eab3acc437907c7672fd84b`.

### Check alias geometry once for an ordinary cache line

The existing cache query excludes every physical alias overlap before
checking ordinary backing. The ordinary-span check and subsequent backing
offset lookup each scan aliases again. Share the alias predicate and call
the ordinary-span check with that fact established. Once the line is plain
and the decode is identity, validate backing and the installed-memory
endpoint directly. The ordinary case scans aliases once. Unproved device
lines retain bytewise and whole-line admission. The local change adds four
production lines and no state, interface or cache format.

Dual-width memory tests pass, including the last installed RAM line and
the first out-of-range line in the existing inspection fixture. The first
isolated x86 cache comparison shows +2.08% host cycles on equal work.
Retain this failure-free structural simplification in the combined screen
with the page offset, live provider and narrow prefetch changes. The
focused and isolated cache receipts hash to
`ed41beb7e845a4c5639c9285eb61e4975a0b47bc09508aabba6bed17ee24ce5f` and
`94d269e0a8ec6afc80850fe0b6232c81b5d4665f39d0604f4d237744e8e5343b`.

### Preserve the ordinary read frame when passing a page hint

Combine live direct-index routing, the low page offset, the single alias
check and the narrow prefetch range. The first combined variant agrees in
the firmware trace and both existing dual-width Machine fixtures. Its
x86 fixed RAM, ROM and cache controls improve by 1.37%, 2.92% and 3.91%,
while x64 RAM and ROM cost rises by 5.89% and 6.18%. In DOS the same links
lower x64 DIR cycles per retirement by 6.47% and raise x86 boot and DIR
cost by 6.63% and 4.80%. DOS receipt SHA-256 is
`119089a626ad3d964ae81f6246666c642f7a55703748a2044ec7e17052a1dc21`.

The next draft consumes the optional provider in the existing private
route parameter and clears it before resolution. A failure therefore has
the original ownership and reporting behavior. This removes the explicit
extra argument from the routed-read caller. Its linked stack reservation
returns from 128 to 112 bytes on x64 and from 72 to 68 on x86, the baseline
sizes. The entry address still moves and the aligned body is slightly
larger, so stack size is evidence about code generation only.
Linked entry shape receipt SHA-256 is
`1ece802c9df40b7185d6972e5c9e561cc11ae1dd1c3a2a224acdee0652d9d575`.

The revised pre-PGO link passes both existing Machine fixtures and the
two-million-instruction trace on each width. Median paired firmware cycles
change by -0.04% x64 and +0.94% x86. Its fixed-work plain, ROM and cold-cache
medians vary by +0.19%, -1.22% and -2.15% x64 and -1.03%, -3.02% and -0.80%
x86. One x64 ROM pair has an 80.99% adverse outlier, while the other two
show lower cost. Report the dispersion alongside the medians. The timing
receipts hash to `90aef09a1cb7bdbf5efab445a8edbfe189966dda6687da74abaafb48880f1380`
and `3bb3166043ce7e976b65dee96b7135ec64dc8110ebc55717ce082513e8ace543`.

In the DOS receiver the same exact code leaves the x64 boot cost near the
reference (+1.39% cycles per retirement) while first DIR increases 7.27%.
On x86 normalized boot and DIR rise 3.81% and 4.97%. Both widths complete
boot, key echo and pause. Keep the variant outside release while measuring
whether carrying the full page proof through the resolver reduces the
remaining work. That follow-up passes both Machine fixtures and shows
unfavorable cold-cache control medians (+3.36% x64, +4.12% x86). It has
additional proof reuse on live pages, so compare its end-to-end evidence
before deciding. DOS and follow-up control receipts hash to
`89e0c782562c190808d07b93048cd88e733e029f3af90c81ca368f0d212c2da9`
and `ce0aa3578ba48399ff1fe56bfd59711cfa715752c2404673dc0c92f7046d9aa5`.

### Select the full page proof for release qualification

For a proved identity-decoded page, the resolver enters the existing live
query directly. The provider range and CPU-only admission have already been
checked for the complete page. Reuse the same identity proof when deciding
whether address-line decoding can split the transfer. A declined query still
reaches the existing per-byte path when applicable. Failure notification,
registration precedence and invalidation stay with the existing owners.
The ordinary-read entry keeps the baseline stack reservation on both widths.
The x86 resolver reservation drops from 104 to 84 bytes relative to the
previous draft. The linked shape alone does not assign the measured savings.
Shape receipt SHA-256 is
`2073b3674ea4d862f75113d58d1b8222611955c339dee7fa51262ac0cffa49ce`.

The combined draft retains the low page offset, single alias check and
narrow prefetch arithmetic. It changes two production files (+76/-48),
two fixtures (+86/-13) and their two manifests. It adds no public API or
cache storage. Both Machine fixtures, the CPU boundary checks and the
two-million-retirement firmware trace pass on both widths. Median paired
firmware cycles fall 3.05% on x64 and 2.51% on x86. Neutral plain and ROM
controls stay within 1.8% on x64 and within +0.4%/-3.7% on x86. Cold-cache
cycles rise 3.36% and 4.12%. Keep the cache cost visible in qualification.
Fixed firmware and neutral receipts hash to
`ecaf800632e20f31269d31a2d8ed53411e6f4fd75b8cf1fe38c0335b1097fcd6` and
`ce0aa3578ba48399ff1fe56bfd59711cfa715752c2404673dc0c92f7046d9aa5`.

| Host | DOS VER before / after | First DIR before / after | Boot cycles per retirement | DIR cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 35.349 / 36.380 s | 2.913 / 2.656 s | +0.68% | -4.73% |
| x86 | 51.696 / 44.044 s | 4.384 / 3.678 s | -1.58% | -1.70% |

Both variants and widths complete boot, command, keys and pause. These
are matched Release comparisons before PGO. Select the full page proof
for the required cached dual-width qualification and sixteen deployments.
The first DIR remains above one second on both widths. DOS receipt SHA-256 is
`0e25988a13a7d6a0d6bd42f4788eb46576fe20c9bc7402470d8ae96861bf0256`.

### Isolate the 486SX cold-cache cost in the combined build

The cold-cache workload registers one reset alias and no device providers.
It runs a 486SX memory-load loop with a sixteen-byte stride. It cannot
take the new live-provider route. The x64 linked cache admission body
reserves 152 stack bytes in the selected executable versus 136 in the
reference, even though the common ordinary-read entry retains its stack
reservation. This identifies a code generation difference without
assigning the observed runtime cost to it.

Compare the two linked controls with a third build that restores only the
prior cache-line admission block. A fourth build checks the complete plain
span first, avoiding repeated alias checks on that path and removing the
private flag that suppresses the alias check. Keep the selected page
geometry and resolver, CPU archive, fixture, guest endpoint and tick count
fixed. Rotate the four arms before PGO and outside release measurements.
This comparison can distinguish the local admission edit from the effects
of the combined build, and test a simpler way to keep the work reduction.
It leaves the selected release source unchanged.

### Qualify the MyOB300 boot-menu Alt tap in the same delivery

The side-session Console probe reached the original ROM prompt but a
plain Alt tap failed to enter Select Boot Option in the prior x64
release. An added Shift transition let the existing hotkey matcher send
the Alt make early enough for the menu. With only Alt, the matcher can
deliver the pending make next to the break. The MyOB300 profile left
the existing 8042 serial delay disabled, allowing the guest-facing
scan codes to arrive without the expected serial spacing.

Enable the existing 8042 serial delay in MyOB300's board configuration.
The L2 model uses 11 serial bits per byte at a nominal 12.5 kHz, or
17,600 board ticks per byte. No shared hotkey policy, protocol, queue,
additional scheduler or guest asset changes. Extend the existing board
input fixture with adjacent Alt make/break bytes and require translated
guest make and break plus the measured guest-clock separation. The App
delta is +2/-0 production and +14/-0 test.

The rebuilt App passes the board unit on both widths. A single Alt tap
reaches Select Boot Option on the final x64 and x86 binaries. The
Console checks use disposable copies of the original inputs. The
native DOS check uses the same final binaries with a separate fixture.
The side-session window behavior remains separate from this Console
verification.

### Cold-cache isolation and plain write opportunity

The four no-PGO arms retire 1,500,000 instructions in 4,499,517 guest
ticks and finish at the same registers on both widths. The table shows
median host thread cycle deltas against the reference, with four rotated
samples per arm.

| Arm | x64 | x86 |
| --- | ---: | ---: |
| Selected source | +6.83% | +7.00% |
| Prior cache-line alias block with selected resolver | +4.40% | +7.29% |
| One plain-span check, then the exceptional alias guard | -0.71% | +13.48% |

Restoring the prior alias block reduces part of the x64 penalty and
does not recover x86. The plain-span-first form recovers x64 while
costing more on x86. Neither result establishes a common cause or
justifies replacing the selected source. Separate the generated
cache-admission body from changes in the shared resolver before using
either draft. Comparison receipt SHA-256 is
`9db512c151474fc9511b911feba20a9ba60d943ece3713d88b5f2ef0c5c72ded`.

At the same two-million-retirement firmware checkpoint, both widths
record 894,067 writes, including 11,040 hits on a cached plain page and
426,069 misses whose entire page could be proved ordinary RAM. This
establishes the size of the opportunity without changing cache state.
A follow-up can admit those pages through the existing geometry owner.
It must measure read-proof displacement as well as saved write routing
work and keep the same byte-transfer and failure semantics. No second
cache is required. Count receipt SHA-256 is
`d90260a96bea9c48fd31d6900dae642914962ca96c4ca4ca406d8636a547925c`.

### Recompare the exact two published versions

Use the archived P128 executable and the P135 executable identified by
their respective release receipts, the same disposable DOS fixture, the
same host logical processor and the 30 ms tap interval. Run one pair per
width in opposite order. Collect wall time and process cycles separately.
The second cycle interval starts with DIR Enter and ends at the pause
acknowledgement, so it includes the pause.

| Host | P128 → P135 DOS prompt | Boot process cycles | P128 → P135 first DIR | DIR and pause process cycles |
| --- | ---: | ---: | ---: | ---: |
| x64 | 45.969 → 37.235 s | +0.13% | 3.469 → 3.375 s | +10.98% |
| x86 | 41.906 → 46.032 s | +4.18% | 3.406 → 3.359 s | -2.30% |

The historical wall-time gap overstates the controlled comparison.
x86 boot and x64 DIR-plus-pause still cost more host cycles in these
pairs. This comparison includes PGO and the MyOB300 board timing change,
so it cannot assign either increase to the Shared resolver or claim a
repeatable wall-time gain. Use the fixed-work no-PGO results to isolate
source changes. Keep the shorter routing proof and examine the common
cache path, x86 boot and changed input cadence as separate variables.
Paired published receipt SHA-256 is
`d35bf9482f3429b45ac4eb76bc55ccdfca944089b2140071310b8043166ea892`.

### Reuse the existing RAM page proof for writes

Compare two ways of using the existing two page entries. The unrestricted
variant fills them on a write miss with the same classification as a
read. The RAM-only variant admits only whole ordinary-RAM pages and
preserves an existing device entry when a write replaces the other
entry. A write cannot evict either of two device entries. Both use the
current range classifier and the same backing store, parity update,
snoop and write observer. Device routing and alias fallbacks remain
active. The change needs no storage or API expansion.

The instrumented x86 run matches the 2,000,000-retirement trace
`4b81a34b5fd72b2a` and 12,429,020 guest ticks for all three links. Use the
counter links to establish traffic, and separate uninstrumented Release
links with PGO disabled for elapsed and cycle comparisons.

| Policy | Read proof hits, of 14,218,177 | Device read proof hits | Direct writes, of 894,067 |
| --- | ---: | ---: | ---: |
| Existing read admission | 14,195,440 | 13,724,304 | 11,040 |
| Unrestricted write admission | 14,158,707 | 13,686,536 | 437,109 |
| RAM-only write admission | 14,195,285 | 13,724,292 | 399,058 |

RAM-only retains the device proof and removes routing work for 388,018
additional writes while losing 155 read proof hits. Unrestricted
admission adds 38,051 more direct writes and displaces 37,768 device-read
hits relative to the existing policy.

| Workload, median host cycles | Unrestricted x64 | Unrestricted x86 | RAM-only x64 | RAM-only x86 |
| --- | ---: | ---: | ---: | ---: |
| Fixed firmware | +1.39% | -4.25% | +1.10% | -2.74% |
| Ordinary RAM | -3.06% | +0.92% | -6.12% | -1.97% |
| Immutable ROM | -0.60% | +1.24% | +1.50% | -0.15% |
| Cold CPU cache | +1.01% | +1.70% | -4.85% | -0.80% |

The RAM-only exact DOS pair reaches version output in 31.390 → 31.976 s
on x64 and 40.148 → 40.240 s on x86. DIR changes from 2.457 → 2.417 s
and 3.068 → 3.181 s. Worker boot cycles per retirement change +1.64%
and -1.11%. DIR cycles per retirement change -1.88% and +0.33%. Both
widths complete boot, DIR, input and pause. These are pre-PGO results.
The one-second DIR goal remains open.

Advance the RAM-only policy to qualification. Keep the same page
storage and single classification owner. Retain the no-PGO firmware,
neutral and DOS receipts as
`f0a285b3d24e473b2b21d6e0f5c53044d7c6080e6d71c2a31647e4524dd4967a`,
`6016d879691ba212c113c70355908915f71c58d33ded2bc99591d5ec5e497eed` and
`dee1969e523b8cee630047b16ca558b8cdc1d1b56da6115f7aa2a64e18f805ec`.

### Separate transaction diagnostic work from host layout

Production writes the two private transaction outcome counters. The only
readers are five Machine fixtures. A scratch version deletes both counters
and their increments. The existing trace supplies commit and cancel to
tests and proves preview nonpublication through the sequence. No runtime
consumer, transaction owner or phase changes. The production draft deletes
four lines. On the existing Release widths, transaction state changes
104 → 80 bytes on x64 and 96 → 72 bytes on x86. Machine storage falls 24
bytes on both. All five affected fixtures pass on both widths. Fixture
receipt SHA-256 is
`b9b599f69cdee4ab829f183a94f355294b1c8a57fd36ba382a4c67f6cb3fbfbc`.

Every fixed-firmware comparison matches 2,000,000 retirements, 12,429,020
guest ticks and trace `4b81a34b5fd72b2a`. Remove only the COMMIT increment
in the CPU-bus object while preserving layout and all other archives.
Mean host cycles change -1.25% on x64 and +0.06% on x86. The independent
read-payload guard changes +0.34% and +2.16%. The x86 code removes the
three unobserved detail stores but sends the ordinary path to a more
distant basic block. Source and disassembly show changed control flow.
The sample alone cannot assign the observed cost to that jump.

| Counter-free Machine comparison | x64 | x86 |
| --- | ---: | ---: |
| Same-recipe initial compact comparison | +2.61% | +2.28% |
| Recheck compact in rotated layout control | -1.86% | +2.09% |
| Retain former counter slots in layout control | -1.12% | +3.85% |
| Recheck compact in rotated timeline control | -0.85% | +2.24% |
| Compact, place transaction before timeline | +4.01% | +2.10% |

The slot-preserving comparator verifies equal offsets for the transaction,
its external-cycle and observer fields, elapsed time, CPU, memory and
attachment. It does not recover the x86 cost. The separate timeline
relocation keeps the compact size and the original trace. Moving hot
transaction fields nearer the start does not recover x86 and costs more
on x64 in that comparison. Both alternate layouts stay in scratch.
Do not retain unused fields or add mandatory padding as a production fix.

Comparison SHA-256 values in order are
`8b2e4ba817f8910acdafb20bcd9615827b17cd195e9fe45d6a0ef3a258894a9c`
(COMMIT increment),
`2b78cbc4146a98e677b7aba4e481f3496af25904f7107afc728c5d4debbb7f44`
(read payload),
`b9657b9f761eb39a824b28ff624dac5e4b6ce9069e3bd07eb561f31f0a255eed`
(initial compact),
`f946e16d3849a4cdf29695e7223183c2b75130562f5f529690e4da84a0b146d8`
(layout control) and
`19aa4670225a12cf90ce2c12de432ecd415de40dbf735c3e60e7a30a42ee46c7`
(timeline control).

Complete one no-PGO real DOS pair per host width with the exact compact
archive, keeping the other link inputs identical. Both paths boot,
complete DIR, echo keys and pause.

| Host | DOS VER before → compact | First DIR before → compact | Boot cycles per retirement | DIR cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | 35.124 → 35.171 s | 2.666 → 2.745 s | +1.59% | +3.39% |
| x86 | 43.223 → 43.533 s | 3.293 → 3.320 s | +0.02% | +1.45% |

The compact draft has less state and verified behavior. The repeated
x86 firmware cost and adverse full-guest comparisons prevent release
selection now. Preserve the test migration in scratch for the next
isolated transaction change. The slot and timeline controls rule out
those particular layout remedies. They do not assign a single cause.
The released RAM write-page optimization remains the comparison baseline.
DOS receipt SHA-256 is
`248931c6b53374773f7548c65691bff22d7203174224a29e40752e558991fa17`.

### Clear the DMA write latch only for its consumers

The CPU bus clears the DMA invalidation latch at every transaction begin.
Only the DMA write snoop reads it in production. The synchronous trace also
requires it to be clear at BEGIN. The scratch variant preserves both
conditions and checks the bus owner and transaction kind before reading the
latch in the snoop. The experiment keeps Machine layout fixed and replaces
only the CPU bus object in each width's pre-PGO link, so it does not qualify
the change in other translation units that include the transaction header.

Both links match 2,000,000 retirements, 12,429,020 guest ticks and trace
`4b81a34b5fd72b2a`. Two samples per link in reversed order give the
following mean process cycles. Both candidate samples exceed both reference
samples on each width.

| Host | Reference | Conditional clear and snoop guard | Change |
| --- | ---: | ---: | ---: |
| x64 | 3,557,324,708 | 3,677,408,850 | +3.38% |
| x86 | 4,336,073,678 | 4,412,453,607 | +1.76% |

Keep the published transaction path. This measures the two source edits
together. It does not isolate branch placement or the snoop guard. No DOS
or release qualification was run for this variant. Screen receipt SHA-256
is `04b5afd52a23fb0ae20f6d9278719aeb6827863062122e66234db030eae3fba0`.

### Resample the published source before PGO

Use the P143 reference links with the P141 production source, the same
read-only DOS fixture and a pinned performance core. Resolve sampled worker
PCs against the actual executable symbols. The startup interval ends at the
first DOS VER marker and includes firmware and DOS initialization after
sampler attachment. Exclude 100 ms at each end of the observed DIR interval.
Both receivers boot, execute DIR, echo keys and pause.

| Sampled symbol group | x64 startup (2046) | x86 startup (2540) | x64 DIR (149) | x86 DIR (194) |
| --- | ---: | ---: | ---: | ---: |
| Instruction entry, dispatch and run loop | 280 | 394 | 25 | 35 |
| Physical read and bus routing | 268 | 320 | 17 | 29 |
| Scheduler, clock advance and Board deadline | 187 | 301 | 14 | 16 |
| DMA signal, pending-request and service | 110 | 112 | 6 | 15 |

The totals describe selected, disjoint symbols. They do not include callees
outside each group or measure the isolated cost of a call. Overall suspension
was 0.137 s on x64 and 0.342 s on x86. Samples are periodic with no worker
cycle-delta filter. Use them to choose where to count work, not as wall-time
qualification. Receipt SHA-256 is
`03a6173a273427a9d78a41a1be66628d3ef512475409a3fbff787539df1b9506`.

The clock and CPU entry remain broad targets. DMA gives a concrete audit
within the scheduler: the ordinary Core condition can query the attachment's
pending request and fall through to `dma_advance`, which reads the chips
again. Do not fuse the callbacks using the current request result alone.
The Board pending predicate can reject an idle secondary with no cascade
request before reading the primary. The service function can still advance
an already-granted primary when the secondary is enabled. Verify that
transition through independent controller programming before treating the
predicates as equivalent. An independent, smaller reduction is to defer
the pure primary snapshot until the secondary has been shown enabled and
is not already servicing a local channel. This leaves XT and cascade order
intact. No production source or EXE changes in this profile batch.

### Preserve granted DMA service after an independent controller clear

Drive the existing Board DMA fixture through guest ports. Grant primary
channel 2 via secondary channel 0, then write the secondary master clear
port `DAh` before the first transfer. On both widths, the secondary ends
its grant and masks cascade while the primary retains its grant. The
pending-request predicate returns false. The existing fallback advances
the primary and writes byte `37h` to RAM at `1A00h`. This proves the
request result cannot gate all service. Keep this check in the existing
Board DMA channel test.

Defer the primary snapshot until after the secondary's enable and local
grant checks. XT still reads its sole controller once. Cascaded service
still observes the primary before deciding its grant or release. This
skips one full primary snapshot for a disabled secondary or a secondary
local transfer. No cache, interface, or hardware state changes. The
Board DMA channel suite, including the new port sequence, passes with
both the reference and draft Board library on both host widths.

Matching pre-PGO receivers differ only in the Board Base archive. They
reach 2,000,000 retirements, 12,429,020 guest ticks and trace
`4b81a34b5fd72b2a` on both widths. The paired firmware screen changes mean
host cycles by -0.69% on x64 and +0.37% on x86. Individual pairs vary, so
these results establish no material slowdown in the screen and no general
speedup claim. Select the narrower observation for release verification.
The source is +2/-1 before manifest updates.

The reference, candidate fixture and firmware screen receipt SHA-256 values
are `b97e13b7e953abbf43f8fb0f0aa21f6a42833dfb484e016a41d32d561e0190f8`,
`319a45f97332424b0a0cdeaa958e8fb93f0e317dd5a13c4de5c9545d21ffb0f3` and
`3b5593d3424f9bd3094e92ae99d7c24304352cefc69c1eb23805d236a64850a1`.

### Use one architecture decision for instruction fetch bounds

The CPU fetch path asks whether to use the legacy 16-bit offset and
separately determines whether to enforce a protected-family instruction
length. They are complementary for every supported profile. A C probe
using the real capability helpers agrees across all 513 values tried on
each width. Keep the architecture helper as the single decision. Preserve
the 286's ten-byte limit and #UD, the 386-family fifteen-byte limit and #GP,
and legacy offset wrap without a new branch path, table, or stored trait.

Merely testing the computed limit increases GCC's unlinked x86 function
from 159 to 173 static instructions and adds a conditional branch. The
selected capability decision emits 159 instructions with 22 conditional
branches, down from 23. The x64 function changes from 150 to 148
instructions and 23 to 22 branches. These are unlinked counts only.
Decode admission, address spans, signal/prefetch and fault/event pass on
both widths with the replacement CPU object. Both pre-PGO firmware links
match 2,000,000 retirements, 12,429,020 guest ticks and trace
`4b81a34b5fd72b2a`.

Mean host cycles fall 2.23% on x64 in two pairs. The initial x86 mean is
effectively unchanged with one slow reference wall observation. Six
alternating x86 pairs on the same sealed binaries reduce mean host cycles
0.67% and median cycles 0.62%. Keep the smaller source decision for
qualification. These fixed-work comparisons do not measure DOS latency.

Code generation, focused tests, initial screen, and repeat SHA-256 values
are `e7216540062509a771bd093dc595b44185c1a43ce7654ec500b5a5e0a5bcbf57`,
`11b81c0299130c3a8165b39363261bbe163d6fbe98a819397a1af8a70b950773`,
`00127f36ca7df658563dff4d07e072004942362a2f5e252cf700e4a666b7cf44` and
`ed90e4d25201716ae5bc7e4cb815ed03fe1cbf07154e07936ead4f2d6505732a`.

### Reuse a positive route mask for the complete page

An existing same-page check forces a 4 KiB access to start on the page
boundary. Its cached mask indexes overlapping ranges for every registered
provider, including raw routes. Empty already proves no overlap. A positive
mask also proves overlap when the requested span covers that entire page.
For a shorter span, the current decision still inspects exact ranges. The
draft reuses the cached answer after existing decode and alias checks. It
adds no cache entry, eviction rule, callback shortcut or public state.

One x86 fixed firmware run records 451,603 plain-span checks. Among them,
384,371 complete-page checks already have a positive cached mask and visit
1,545,343 registered ranges in the scan that follows. Both comparison
links match the firmware checkpoint and timing trace on both widths. The
replacement archive passes the existing device registration, memory
inspection, RAM and port context, immutable ROM/prefetch and ROM route
transaction tests on both widths.

At equal guest work before PGO, two reverse-order pairs per width change
mean host cycles by -0.73% on x64 and -0.32% on x86. The individual pairs
vary. The draft eliminates the repeated range visits on proved full pages
and qualifies for a subsequent DOS receiving check. Keep it separate from
the instruction-fetch release while that validation is in progress.

The count, focused regression and screen receipts hash to
`3f9df71908d0b7a1171b0283af693fc932d453882a16978e33c6be700ed01ce3`,
`65c0ea63269d5cb0d3a5ace510e9f324763c6718f3466895de4f593d0f68f726` and
`112c3890f5356561c5b923164fafdd0e4f00cbc9e24c364803c4ddcfb0f26304`.

The first pre-PGO DOS pair per width reached VER, DIR, key echo and pause.
From reference to draft, VER elapsed time changed from 39.947 to 37.194 s
on x64 and from 44.491 to 43.511 s on x86. First DIR changed from 2.684 to
3.006 s on x64 and from 3.242 to 3.301 s on x86. The reverse-order x64
pair changed VER from 38.657 to 38.875 s and DIR from 2.622 to 3.850 s.
The slower x64 DIR phase also used more worker cycles per observed guest
instruction in both pairs (+5.8% and +29.6%). These counts are normalized,
not identical-work traces, and the final host-time sample includes
receiver polling. The fixed-work firmware evidence remains valid for the
visited ranges. Do not merge this draft into the fetch release. Retain
the range-scan reduction and investigate the reproducible x64 DOS cost
before considering it for production.

The first DOS and reverse-order receipts hash to
`b9f14e005dad0bd3bbec8a3d244633bd0fdcad8b212a61d56ec32d0681df6d68` and
`cad8b905302256e094dd274037f346f943f2b178827ea9a416b4970f426e8016`.

### Separate full-page scan work from the compiled branch

The first x64 GCC link tests the span length even after an empty mask
would have returned success. A diagnostic pair uses the same linked
image and lets empty masks return before the length test. The pair
differs in one branch displacement byte. Only cached positive full
pages reach that branch. One destination runs the original exact scan
and the other returns the known overlap. Neither executable is a
production artifact.

Both diagnostic arms reach the same two-million-retirement stop,
12,429,020 guest ticks and timing trace. In opposite-order DOS pairs,
DIR changes from 3.131 to 2.441 s and from 2.329 to 2.382 s.
Normalized DIR worker cycles change from 1,770 to 1,427 and from
1,386 to 1,387 per guest retirement. Four fixed-work pairs change
process cycles by +1.57%, +14.80%, +7.68% and -5.28%. The DOS and
fixed-work results do not establish a repeatable effect of the scan
on elapsed time. The original scan-count reduction still holds.

The standard C follow-up keeps the empty-mask return first and checks
the page length only when the mask is positive. All ten existing
dual-width memory checks pass, and both widths match the fixed
firmware result. Linked x64 code preserves the empty-mask return.
All 1,612 matched text symbol entry addresses stay unchanged, but
546 code bytes differ within the span check and its page classifier.
On x86, 1,446 of 1,497 matched text entries move. The x64 comparison
therefore rules out shifted function entries as a necessary source of
the remaining variation. It does not isolate individual instruction
or branch predictor costs inside those functions.

The follow-up changes x64 first DIR from 2.259 to 2.397 s in one
order and from 2.340 to 2.187 s in the reverse order. Normalized
worker cost changes +4.4% and -5.7%. The first x64 fixed-work screen
costs +7.91% in host cycles. Four more x64 pairs average +0.47% with
individual differences from -4.45% to +3.16%. The two x86 firmware
pairs average -0.38%. The second set used the same sealed binaries
and no PGO. Keep the production baseline while looking for avoidable
work in the higher-frequency CPU and Machine paths. This draft has
no demonstrated consistent speed or space advantage on the shipping
paths.

The one-byte control, its DOS and fixed-work receipts respectively hash
to `1383ef546364278f631e4e34f2f5aed2e524b6cead5eef917d2f4a4381904fae`,
`e3706550948e8aff64a699fae1a8d858cab23b43b3ee6c8f854644913f68d464`,
and `e5ac600a8d041b52ab3e29d23408558add573e9898cb3a7f5687626434dcc576`.
The C follow-up test, firmware, DOS and fixed-work repeat receipts
respectively hash to
`872271e2dbe103c6249b31cee9b06696c1bea864b192676a83ab8c7341dd1986`,
`ec8947ff584ad995a95aab5a100a0517b51df4e9c09fc0a9a53d0e85524debbe`,
`d552845349e4c97bd7c0291046b6061f58fc87f88c053ca705abff7f8bb90605`,
and `55a5ce1d0ce4320cf0d4d152fa9ec778326b68759d8d6d7a3473443b32bfe546`.

### Carry the retained prefetch offset into the decoder copy

The CPU checks a retained prefetch range and separately computes the
same offset for its available-byte calculation and copy. Screen two
private rewrites against the published P149 CPU member. The first
computes the offset when the prefetch-valid bit is set. The second
keeps the original short-circuit order and computes the offset only
when the current PC has passed both the expected-PC and lower-bound
checks. A refill uses offset zero. Fault, empty refill, branch
invalidation, 8088 reservation and linear wrap keep their original
range semantics. Do not read an uninitialized prefetch base while
the valid bit is clear.

A model check agrees in 188,190 cases around zero, segment and page
boundaries and the top of the linear address space. Each rewrite
passes the existing decode, address-span, signal/prefetch and CPU
fault tests on both host widths. Both replace only the CPU instruction
archive member and match the two-million-retirement stop, 12,429,020
guest ticks and trace `4b81a34b5fd72b2a` on both widths.

| Draft | x64 linked ExecInit bytes and conditional jumps | x86 linked ExecInit bytes and conditional jumps | Mean host cycles x64 / x86 |
| --- | --- | --- | --- |
| Reference | 960 / 29 | 768 / 26 | Baseline |
| Valid-first offset | 1,040 / 30 | 864 / 27 | +2.75% / +0.22% |
| Offset in the existing short circuit | 944 / 29 | 800 / 26 | +1.62% / +3.13% |

The aligned symbol span includes padding and is not a dynamic
instruction count. The first form adds a conditional jump on both
widths. The ordered form removes that new jump, and removes one
static subtraction on x86, but the two x86 timed pairs still cost
+0.76% and +5.49%. Neither form qualifies for real DOS receiving.
Keep the existing arithmetic and prefetch behavior. This batch
does not claim the static differences caused all of the time change.

Boundary proof SHA-256:
`34dffcb0b2b54aeb135a2fb9cb95fdde86430fa81c75222a3e9699c5ac1f999f`.
The two sets of targeted test, code shape and fixed-work receipts
respectively hash to
`d5f2c0665b90a4bf9d3b5eb96466cb711f3b65a325716cb849fad63e81781734`,
`3b171c82bd7d0cc350dc092be3093685e1893eedf45b405dfed025053832a8bf`,
`62c9e3e18c02a62d8f01bd360da1191761caa54e4b354f85b2ebba9eef346f83`,
`cfdbc6c812e2b3629c6e6dffe246fb7018a5fe325d693ea314a73f060b490bee`,
`a30e585f5a17cdebd0c3b22877d74623f80c9457ef8efe13348a9c8be44bb047`,
and `43cb018559db402af29d018110d53dcb6f3ca9f4d074890d642e615a978333d2`.

### Test the inactive data-breakpoint guard

Instruction-breakpoint admission already checks the low byte of DR7
before CPU architecture. Move the same low-byte test ahead of the
architecture predicate for completed-instruction data breakpoints.
The draft does not share a cached DR7 result across execution because a
guest instruction can change the register. Both host widths pass the
existing debug-state, CPU lifecycle and fault/event fixtures. The firmware
trace, 2,000,000 retirements and 12,429,020 guest ticks match.

On x86 the linked path now branches on the low DR7 byte before loading
the CPU profile. It adds one static conditional jump to the inlined
refresh body and reduces its aligned span from 18,624 to 18,576 bytes.
On x64 the instruction body grows from 11,264 to 11,280 bytes and adds
one static conditional jump. Equal-work cycles average -3.45% x64 and
+14.89% x86 in the first two pairs per width. Four more alternating x86
pairs of the same binaries average -4.69%, with changes from -8.00% to
-0.36%. The fixed-work x86 increase does not replicate.

| Host | DOS VER reference / draft | First DIR reference / draft | DIR worker cycles per retirement |
| --- | ---: | ---: | ---: |
| x64 | 37.457 / 37.111 s | 2.520 / 3.098 s | 1,479 / 1,641 |
| x86 | 41.836 / 51.799 s | 4.373 / 4.480 s | 2,450 / 2,487 |

The PGO-disabled x86 DOS boot pair has 46.00 and 46.16 million observed
retirements, with worker cycles per retirement rising from 1,822 to
2,124. Timing variance on the short screen prevents assignment of the
boot or DIR effect solely to the moved predicate. Keep this source draft
outside the release because the real DOS receiving regressions remain
unresolved. No production source or release artifact changed.

Targeted, code shape, fixed-work, x86 repeat and DOS receipt SHA-256
values respectively are
`be60d1573094cfb8805a97a453ed16b6e6cb49b63ddda1f7b5873efa9c60710c`,
`b14426c8593f51ec5c8bf9a9c2b23b7e0d656f75cc13e9e7ee51b2739fe99c54`,
`391aca513fa14855fcc297e255c72016fb142639e9e555799bd3d6b7b7a6d955`,
`f3b43f93f2cdf23ceea05820c65be22bf10a51d26522330c145dfe6620b7a7f7`,
and `c6502d8a84a945976c00e1889ffe3bb928ec32fbccc8b0f8fd83cc800f7246aa`.

The same linked reference disassembly exposes a separate candidate in the
Machine execution loop. Each width reads the CPU reset request, writes NONE,
and only then branches on the value read, including rounds where there was
no request. The stop and Debug pause writes are already on the taken paths.
Test the reset consume operation independently on an unchanged source baseline
before changing any request behavior or adding runtime state.

### Consume only present CPU control requests

The linked Machine loop writes NONE to the CPU reset field before
testing the old value on both host widths. GCC has already moved the
stop and Debug pause clears to their taken branches. Compare the
initial three-request cleanup and the narrower reset-only draft.
All existing debug-state, execution lifecycle and fault/event cases
pass on both widths for both drafts. The reset-only draft also
passes the Machine executor fixture, including hard reset, soft
reset and priority. Each changes just the CPU control object and
matches the two-million-retirement firmware trace and 12,429,020
guest ticks on both widths.

Before PGO the grouped cleanup averages -1.17% x64 and -1.67% x86
in host cycles over two pairs. Individual pairs disagree in sign.
The reset-only draft averages +15.01% x64 and +2.51% x86 in the first
screen. Four x64 repetitions of the same sealed binaries then
average -1.28%. The x64 Machine run symbol span shrinks from 8,832 to
8,784 bytes without changing the static conditional jump count. On
x86 it shrinks from 8,928 to 8,848 bytes, with three fewer static
conditional jumps. These code shape measures do not account for
either x64 timing result.

Use two x64 controls with unchanged linked function positions.
The first moves the write behind the nonzero test, preserving the
reset target. Four same-layout fixed-work pairs average +4.75%.
The second keeps the original branches and replaces only the reset
store with a same-length NOP. Both arms trap if that fixture ever
takes the nonzero-reset edge. Both complete with the exact firmware
trace, demonstrating that no such edge was taken. The latter four
pairs average +2.53%, with pair changes of +0.36%, -1.27%, +1.06%
and +10.75%. Neither control demonstrates a repeatable saving from
eliminating the known zero store.

| Host | DOS VER reference / draft | First DIR reference / draft | DIR worker cycles per guest retirement |
| --- | ---: | ---: | ---: |
| x64 | 40.159 / 38.440 s | 2.823 / 2.554 s | 1,610 / 1,485 |
| x86 | 47.826 / 52.980 s | 3.747 / 3.908 s | 2,075 / 2,254 |

Both widths complete DOS startup, DIR, key echo and pause. The x86
worker cost per boot retirement rises from 2,037 to 2,251 cycles
with nearly the same guest retirement count. The controlled tests
qualify behavior, while the source candidate still shows a material
x86 receiving loss. Keep the existing request consumer in
production. The grouped variant's short screen supplies no basis to
attribute a production improvement to stop or pause.

The grouped fixed-work, reset-only fixed-work and x64 repeat receipts
hash to `3e2cf349c272b08b9830785fd8463b59b1333d71989ebc8cd11b168061911aa0`,
`826f2c20675d73f073344c738af0a7ac008bd11dcbfff4d389b5cb6bc9929ca7`,
and `d2e5af9a64d7e0f51a3d9c01f6cd05d3142608c8bd48026f1fca924bbc6936d4`.
The same-layout traces, Machine fixture and DOS receipts hash to
`48d4bca2b5970c98856fd4456011ddfa7bd0f41cd2354c88c706ced802e89c88`,
`bdddf1c5c0358e93b2600e6c40a29b4f6b53ff5dfefb91802a7fa7f6693c425c`,
`3d2293340eb3fffdde397127df7aa77375308e945db1f2eeab3e284110350e06`,
and `17dabb602a244e5186c0ad85556042b4c696d95f60877a3d0a05a7dfe4f89d65`.

### Call the existing reader for a proved immutable ROM page

The ranked page cache proves that a complete page is covered by
one immutable ROM reader. This also proves that there is no
separate instruction-read callback and that the ordinary immutable
reader accepts the span. Call that same reader directly from the
private Machine memory implementation. Other routes retain the
existing ranked resolver, instruction-read fallback and terminal
failure reporting. Registration, invalidation, trace, cache contents,
guest waits and CPU transactions retain their owners. Production is
+7/-6 lines over three files, plus three manifest entries. The only
new declaration is private to the Machine memory implementation.

Both widths pass the five existing Machine memory checks, including
ordinary RAM, mapped spans, ROM transactions, inspection and
prefetch boundary behavior. They match the fixed firmware result of
2,000,000 retirements, 12,429,020 ticks and trace `4b81a34b5fd72b2a`.
Before PGO the two paired firmware results reduce mean host cycles
2.55% on x64 and 1.59% on x86. The linked warm ROM path inlines the
known reader up to the existing copy, bypassing the indirect callback
and generic fallbacks. The x64 routed-read symbol grows from 1,296 to
1,472 aligned bytes. The x86 symbol shrinks from 1,440 to 1,408 bytes.

| Host and order | DOS VER reference / draft | First DIR reference / draft | DIR cycles per guest retirement |
| --- | ---: | ---: | ---: |
| x86 reference first | 42.603 / 41.237 s | 2.980 / 2.833 s | 1,757 / 1,680 |
| x64 draft first | 32.420 / 30.430 s | 2.419 / 2.581 s | 1,419 / 1,464 |
| x64 reference first | 36.906 / 36.053 s | 3.011 / 2.485 s | 1,687 / 1,441 |

The short neutral receivers retain the same RAM, ROM and 486SX cache
checkpoints. x64 ROM cycle median falls 20.18% and x86 ROM changes
+0.97%. The other initial medians change +2.41% and -3.67% on x64
and -1.75% and +3.29% on x86 for RAM and cache respectively. Six
alternating x86 cache pairs with the same binaries reduce median
cycles 6.28%. The initial cache cost and x64 DIR increase do not
repeat. Select this candidate for full cached Release qualification.
The one-second DIR goal remains unmet in all these pre-PGO runs.

Focused, shape, fixed-work, neutral, cache repeat and DOS receipts
respectively hash to
`8c823dc0bb2ab87836b96e9eec9a562ae2d262917fc48d0024df1253074a0c7e`,
`887dfe69a62dbcef69db06085b480ac23cb2c9a0caf31515a695eae153e09fde`,
`bf01eb537637d1fb0030d92298618961ec9d0a087e05235560975bd5f0ff59ee`,
`d4c1b6100b83a90864a57065831c0ef9d5a75b3e6b9b27cd55c3ce9f8a99612a`,
`75f6d6d290d107b64d25e4901612ccbf84aac4e3e43765bdfe75c865b7916b60`,
`b43dd7ffce858ad9220fc199b0cfa54e0412af8ad5d3dd4d44430a8c8646f31b`,
and `f4c319f997961614c34c3daa611fa9d6d14a6273e1bbf69e15393ff51a74cace`.

### Group warm immutable ROM prefetch

Try one contiguous copy only on the existing warm immutable-ROM page proof.
The CPU admits only unobserved 16-bit instruction prefetch. It declines reset,
preview, address wrap, SMM, locked accesses and lanes with independent timing.
Machine shares ordinary transaction availability and access recording. The
successful span applies the last lane's address and width and advances the
commit count by the exact lane count. A declined span leaves the destination
and transaction untouched and the CPU performs its original lane sequence.
Provider ranking, ROM data ownership and invalidation remain unchanged.

The diagnostic used one executable per width and six alternate-order pairs.
Both widths reproduced 2,000,000 guest retirements, 12,429,020 ticks and
trace `4b81a34b5fd72b2a`. The warm ROM route accepted 658,315 requests and
saved 4,608,193 per-lane calls. Extending the probe to plain RAM did not
accept any further requests in that interval. The three-part and single-loop
lane rewrites regressed this workload on x64, and fixed-width ROM copy
branches did not deliver repeatable cross-width gains.

The actual linked objects match the same guest result and trace. Six
paired no-PGO samples change median host cycles -10.55% on x64
and -5.04% on x86. The existing targeted CPU and Machine
qualification passes eight tests on each width and expands the ROM test with
cold-page and cross-page declines, observable transaction decline, and
successful odd and even lane counts and final records. The assembly does not
need a second cache, reset path, or emulator-provider dependency.

Diagnostic selection, focused verification and exact-host comparison receipts
respectively hash to
`a95f382e3eafac04fd0e5ca825ffa9108cb3e9dc02db21351b40ebfaabe62177`,
`2d13b3e21e4af199196077e1a257b257180cf98a02ee1774486b927bcf92dc0e` and
`7c0d293e200096d3a25c83e628de5fc7fa929d8a21e48f8b87e471e71f3b37b4`.

The actual no-PGO linked DOS comparison completes boot, DIR, input and pause
on both widths with the common read-only DOS fixture. x64 boot changes
34.027 to 33.995 seconds and first DIR changes 2.703 to 2.114 seconds.
x86 boot changes 44.644 to 41.320 seconds and first DIR changes 3.156 to
2.715 seconds. Host cycles per guest retirement fall 2.09% and 7.84% for
boot on x64 and x86, and 21.64% and 13.12% for DIR. The real-time product
samples run different guest retirement counts. Exact timing equivalence is
established independently by the fixed-retirement trace above. The paired
DOS receipt hashes to `d195ecbcb2917784e7fd54a85baff0bb60c66482857e605f0d58d6ea9645bae5`.
Select the admitted mechanism for full dual-width cached release
qualification. The original one-second DIR target remains open.

### Skip unconsumed completed retirement snapshots

Sample the previous P164 production objects before PGO, with the same
read-only DOS input and host CPU affinity. x86 has 202 DIR samples after
boundary trimming. Fifteen land in CPU refresh and seven in the observation
copy. The sampled boot intervals have 2,052 x64 and 2,981 x86 samples.
Scheduling and routed memory remain significant on both widths. The
recorded sampling only ranks locations; it is not elapsed-time evidence.

Ordinary Machine execution already binds the fault-only diagnostic provider.
Its CPU nevertheless copied the completed register and decode snapshot before
asynchronous entry. Only explicit observation and verified physical timing
consume it. The existing diagnostic descriptor now opts out independently
of formula details. The Machine's full provider and the standalone default
still save the exact completed facts. No extra CPU state is introduced.
Existing retirement tests cover subscriber reattachment, NMI, and the
physical timing qualification. The added CPU case checks that formula-only
suppression still retains the snapshot and explicit snapshot suppression
leaves the same execution and timing.

The prototype retains the same 2,000,000 retirements, 12,429,020 ticks and
trace `4b81a34b5fd72b2a`. Its six no-PGO pair medians are -4.85% on x64 and
-5.60% on x86. The linked production objects, changing only CPU and Machine
archives, match that trace with -2.36% and -2.42% median host cycles. The
production check also passes the two manifest gates and four targeted tests
on each width.

The prototype x64 boot changes 36.471 to 32.657 seconds and first DIR
2.234 to 2.112 seconds. Its x86 boot changes 38.161 to 37.273 seconds and
DIR 2.820 to 2.926 seconds. Reverse the x86 order with the production
configuration. Boot changes 40.830 to 39.982 seconds and DIR 2.925 to
2.979 seconds. The last pair's boot cycles per retirement fall 2.18% and
DIR cycles per retirement rise 1.02%. The x86 DIR samples move slightly
in the unfavorable direction, while fixed equivalent work and boot improve.
Take the avoided unused work into cached release qualification. The one
second DIR budget remains open.

Profile, production fixed-work and reverse DOS receipts hash to
`eb29b6879d04b377186ff1ad260dca3cceddb0a44d99e250bdbc27f1ee7012e3`,
`fb2489a4fa41063555d599ae4547eb0645e8a92c402b77ac4b9c7dbce6b9655c`,
`373b7180ffa7e26a11d5c2d8868a002a4251c8f09fda1efa977145f39f75cd43`.

### Skip buckets without wired-OR read contributors

The read dispatcher previously walked the bucket once for the main
provider and again for contributors even when the bucket held no
wired-OR routes. The current bucket head now publishes one derived
bit in the existing provider record padding. Prepend keeps the bit
consistent with each saved head, so the existing rollback restores
both together. Owner removal recomputes it while walking survivors.
Reads load the current head after the main callback, including when
that callback removes a contributor. A contributing route continues
to execute in its existing order and retains its original error
propagation and access timestamp. No second route index is added.

The existing port fixture checks collisions, allocation rollback,
callback removal, surviving wired-OR routes after primary removal,
and independent machine ownership. All four focused Machine tests
pass on both host widths. The pinned native port probe measures three
ordinary collision depths and a wired-OR case. It preserves all value
digests and provider node sizes of 40 bytes on x64 and 24 on x86.
The ordinary cases use fewer host cycles on both widths.

An x64 counting run of the existing dispatcher visits 5,827,431 nodes
on the second pass before the first DIR starts and 68,528 during DIR.
No wired-OR callback runs in either interval. This quantifies the
unnecessary traversal and explains why the direct port scope and DOS
scope report different gains. The instrumented run is excluded from
timed comparisons.

All performance comparisons use the same Release fixture and pinned
host class before PGO. Fixed firmware work matches 2,000,000
retirements, 12,429,020 guest ticks and trace `4b81a34b5fd72b2a`.
The early-exit version uses the reference from the same work phase
per host width. A separate unified-latch formulation passed the
functional checks, but increased x64 DOS DIR host cost and was excluded.

| Host | Fixed-work median cycles | DOS boot | First DIR | DIR cycles per retirement |
| --- | ---: | ---: | ---: | ---: |
| x64 | -0.46% | 33.035 to 32.859 s | 2.394 to 2.453 s | 1.12% |
| x86 | -1.84% | 40.306 to 40.232 s | 2.921 to 3.041 s | 1.95% |

The linked comparison, focused tests and native dispatch measurements
are indexed by the release receipt. Raw DOS comparison SHA-256
`4a52056ba1788be07ccaab0038e83776d9ed234b1d131617979176cc16c0ff3a`.

### Share native string definitions without a second dispatch

The original six MOVS, STOS and LODS forms repeat the same REP admission,
exception return and count update. The width expressions and direct memory
operations are the only differences. The selected local definition expands
each form at its original declaration point, keeping the operation and
operand width at every call site. CMPS, SCAS, port strings and NEC emulation
retain their independent semantics. No new API, persistent state, indirect
call, callback registration or execution path is involved.

A dynamic selector gave the same 2,000,000-retirement trace and 12,429,020
guest ticks, with host cycle medians +1.66% x64 and +5.86% x86 without PGO.
The x64 REP-only receiver showed a 2,544-byte merged handler versus a
432-byte MOVSB entry in the reference. An inline function accepting an
operation pointer still generated indirect calls. The three-direct-entry
variant inlined more of the underlying transfer into a 1,792-byte move
entry. Its x64 486SX fixed REP workload rose from 841 to 1,005 host cycles
per step in the standalone CPU and 1,135 to 1,310 through Core Machine.
Retaining six entries with a different runtime count flow also regressed
that workload. These correspondences show changes to the generated hot
path and do not assign the entire measured delta to one instruction.

The selected expansion changes +64/-408 production lines and passes the
existing MOVS, STOS, LODS, 486 repeat timing, fault delivery, prefix
attributes, V30 conditional repeat and alignment tests on both widths.
In matched no-PGO firmware links, every PE section has the same RVA, size
and SHA-256 as its reference on both widths. The helpers are selected at
preprocessing time, so this removes six-way source duplication while
preserving runtime code generation. No throughput gain is claimed for
PE-equivalent code. The aggregate and packaged release qualification
remains a separate gate.


## S14 page-proof working-set disposition

[Research](t594-s14-protected-memory-research.md) replaces a growing list of
cache experiments with one selected algorithm: sixteen direct-index proof
slots, one full-key check, no hit promotion or FIFO shifting, original proof
and invalidation owners. S15 must qualify it before publication. Four/eight-slot
sequential and sixteen-slot hashed experiments are superseded, not retained
behind switches. Actual-read no-PGO cycle gains are distinct from variable
Windows receiving; the desktop icon delay remains a target for further work.

S15 delivered that direct index in Shared 677f7dc32 and release e81bc4a18.
It is integrated, not still a candidate. All sixteen artifacts and complete
qualification are recorded by the S15 receipt. The larger sequential/hashed
experiments stay rejected; no alternate production path remains. Desktop
latency is still open despite the measured incremental improvement.


## S20 segment range representations

[Research](t594-s20-segment-range-research.md) rejects three concrete scratch
replacements after dual-width exact equivalence and no-PGO cost screening.
Their source reductions do not compensate for measured ordinary-path x64
regressions. The original production checker remains; no candidate, feature
switch or second implementation is retained. This does not close protected
operand or desktop-icon performance work. All sixteen published hashes are
unchanged; the next investigation follows real memory transaction ownership.

## S21 desktop memory and CT-VGA

[Research](t594-s21-ct-vga-research.md) selects V2 packed-plane arithmetic for
S22. V1 is superseded, not another production path. External callbacks are
already conditional; CPU and Core transaction owners remain distinct. No live
RAM bulk-read/parity bypass is selected. Local no-PGO gains, retained small
x86 single-plane costs and partial reference native failure are explicit.

S22 integrates that V2 replacement in Shared d6ffffbdb and release 5a4eb74cf.
Both widths pass full unit/integration qualification and all sixteen artifacts
are published. No CT-VGA variant remains pending or behind a switch; source
and reference research scratch is archived by evidence and cleaned. Desktop
latency remains open, with the S21 local and native limitations retained.

## S23 RAM prefetch and parity

[Research](t594-s23-ram-prefetch-research.md) selects the combined +6/-4 memory
patch for S24. Span-only and fold-only are comparison arms, not pending alternate
production paths. Original faultable scalar reads remain necessary; certified
ordinary RAM uses the existing span operation. Generated-code and unfavorable
timing evidence remain explicit. No desktop latency claim until receiving.

S24 integrates the combined change in Shared c55e150b3 and release 5664dfa91.
No span/fold comparison arm remains awaiting implementation. Full dual-width
qualification and sixteen artifacts pass; native x64 icon-phase improvement
and remaining limitations are recorded in the release evidence. S23/S24
scratch is cleaned. The generic desktop-performance objective remains open.

## S25 CPU entry and timing preparation

[Research](t594-s25-timing-work-research.md) retains full fault/Debug entry
snapshots, task-switch checkpoints and string-evaluator side effects. It
selects one combined primary-timing simplification for S26: skip unconsumed
legacy prefix scans for the existing 386 family and remove an always-complete
primary transfer-plan wrapper. The prefix-only draft is superseded. Both
widths pass 4,194,304 differential cases and exact actual CPU/Core work.
Final no-PGO RAM work improves while small ROM increases remain explicit;
early mismatched section-layout probes are retained, not used as publication
claims. No current production or artifact change occurs in S25.

S26 integrates this one combined candidate and removes its obsolete primary
wrapper. Full dual-width qualification and sixteen artifacts pass. Two native
pairs confirm functionality but not a Windows icon-phase gain; the first large
CPU increase is not repeated at that magnitude in the reversed pair. The
candidate is retained for reduced work and complexity under owner policy, not
left in a parallel candidate queue or advertised as a desktop speedup. Fresh
desktop attribution remains with T594; the adverse evidence is retained in
the [release review](t594-s26-timing-preparation-release.md).
