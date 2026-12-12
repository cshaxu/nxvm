# T594 S75 Joint CPU reduction

Baseline 8247e7d10. [Measurements and scripts](t594-s75-joint.json).
A is [S72](t594-s72-record.md) variant A, B is [S73](t594-s73-range.md)
skip and C is [S74](t594-s74-prefix.md) split. The integrated CPU
source is ABC. No new persistent data, ABI, dispatch path or timing model.

## Review

In _s_read_cs the caller still receives its copy. A prefetch hit
elides the record copy only when displacement agrees and the original
suffix still covers the entire record. A crossing read extending the
record disables this shortcut. In ExecIns take the original count
before any primary byte can extend oplen. Preserve V30 masking, 286
length faults, linear wrap fallback, diagnostics and actual prefix
execution. REP still checks for interrupts and changed code. For wide
cache invalidations only, skip the ways of a set with zero valid bits.
The mask is the sole validity state. No change to buffered writes,
DMA snoops, short invalidations, SMM visibility or prefetch flushes.
Production +22/-9 and manifest +1/-1. The existing decode_family_lengths
already covers cached and uncached prefix limits.

Per width the joint scratch checks matched 115,872 code reads (11,730
naive-control mismatches), 146,880 primary execution fixtures and 108
code changes, plus 32,768 cache contexts. REP used 250 following bytes
in 127 rounds including IRQ, replacement and read failure. The primary
comparison isolates dispatch with the common read helper. The code
read comparison separately checks A. An initial temporary harness
reused a fixture filename and failed compilation, followed by a quoting
error in its script. Restored separate inputs and kept the finished
read comparison. No production workaround.

## No-feedback comparison

The source generator checks individual hashes before combining hunks.
Recompile both feedback-bearing objects (CPU instructions and Machine
memory) without profile flags. Hold other inputs fixed using each
existing release graph. Each of 26 processes matched all nine S74
FAT12 outcomes including execution count, ticks and final value.
Mean process CPU seconds per pair and wall seconds at two native
checkpoints follow. Rows show one successful private boot per width.
The ABC x64 row uses the fresh paired run discussed below.

| Code | x64 mixed | x86 mixed | x64 DOS | x86 DOS | x64 pen | x86 pen |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Original | 6.602 | 8.984 | 24.009 | 29.672 | 44.091 | 53.040 |
| ABC | 6.617 | 9.930 | 22.794 | 29.641 | 40.396 | 53.309 |
| BC | 7.008 | 8.492 | 25.038 | 32.248 | 44.007 | 58.434 |
| AC | 5.914 | 9.164 | 22.537 | 28.536 | 39.986 | 51.170 |
| AB | 6.422 | 9.852 | 24.097 | 29.685 | 42.816 | 53.336 |

On x86 A trades a short copy for two comparisons. Linked ABC and BC
_s_read_cs both start at 40F810h with 24h stack reservation. ABC adds
loads, arithmetic and branches after the queue copy. The first mixed
ABC mean was 10.5% above baseline. Reversing with identical executable
hashes gave 7.641 s ABC, 7.680 original and 7.906 BC. No repeatable
loss or isolated cause for the spread. On real x86 startup ABC and
the original differed by less than 1% at each checkpoint. AC was faster
in that sample. In a fresh x64 AC then ABC comparison DOS took 22.828
then 22.794 s and pen took 40.130 then 40.396 s. Removing B changes
linked layout even for workloads without frequent wide invalidation.
Keep B for the verified reduction in empty-set work. Keep A and C for
eliminated copies and the paired results. No claim of a universal
throughput gain or a material x86 boot improvement.

## Native capture qualification

Two earlier ABC x64 runs reached the alternate pen CRC a1363b2c
at 42.021 and 39.990 s. Both failed the 180 s full-image criterion.
Pause, resume, exit and input hashes passed. Against the original
x64 reference, the saved PNGs for both DOS phases and pen differed
only at x=328..639 in row zero in both runs. This exactly matches
[S70](t594-s70-capture.md). An independent scratch link with the same
ABC CPU objects observed zero nonblack pixels there in both guest
and rendered data over 84 renders at 400 and 33 at 475. It recorded
68a22286. This supports the host decoration explanation without
establishing Windows internal scheduling for the earlier processes.
The uninstrumented ABC x64 fresh copy passed the original full-image
criterion. No masks, altered CRCs or changed release renderer.

## Release and review

Shared source 15a09ac7d. Deployments 95398bc0e for the PC family,
fb717392c for MyNES and 2a4a1bbe8 for MyRaidenII. Cached Ninja graphs
with new profile training on both widths. Verified the sixteen product
names, versions, PE machines, publication hashes and unchanged non-EXE
assets. All 497 direct compilation rows per width retained strict status.
The nine focused tests on each width overlap the full runs.

| Width | Unit | Integration | S69 DOS to S75 DOS | S69 pen to S75 pen |
| --- | ---: | ---: | --- | --- |
| x64 | 718 | 48 | 21.775 to 21.541 s | 39.227 to 38.959 s |
| x86 | 717 | 48 | 27.750 to 27.576 s | 50.019 to 49.842 s |

Zero failed or skipped tests. Both deployed EXEs passed full native
checks, pause, resume, exit and input hashes. One private desktop run
per release and width under default scheduling. The small differences
from [S69](t594-s69-cache.md) do not establish repeatable gains.
No interactive RDP test. Separate model time from scheduling and host
work in the next investigation of the firmware polling phase.

Reproduce from the baseline by using matrix.py, then trials.py all
on the isolated release trees as described in the scripts. The individual
receipt patches are pinned in S72 to S74. Run integrate.py abc and
guards.py after preparing the sources. The archived scripts describe
the experiment, including the interrupted order and the subset
continuations. The first draft looked for the S73 hash at the wrong
level and stopped before compiling. The corrected generator verified
all three. The source and artifact hashes in qualification refer to the
selected release only. The diagnostic and failed captures are separate.
