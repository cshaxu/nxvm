# T594 optimization disposition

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
| Opcode table profile binding and CPU reset-address cutoff | Close the measured versions. Isolated short runs looked useful, but strict-PGO neutral ROM added roughly 4% thread cycles to each arm and owner-only also hurt ordinary RAM. The selected Machine reset fallback above is a separate, narrower change. |
| CPU bus timing eligibility and transaction deferral | Close the tested variants. The mixed strict-PGO and PC110 receiving checks did not support adopting the extra call-path changes. Keep the selected scoped Machine reset fallback. |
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
