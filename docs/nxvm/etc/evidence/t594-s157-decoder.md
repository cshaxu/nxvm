# T594 S157 - Isolating register selection during DeskPro startup

[Receipts](t594-s157-decoder.json). Select R for release qualification.
Keep the existing address path. The combined [S156](t594-s156-decoder.md)
regression did not reproduce in the register-only non-feedback pair.

## Control

Baseline 738d38ea0, x64 only. Reuse the [S155](t594-s155-modrm.json)
matrix with each implementation forced individually. Both layouts and
both standalone builds reproduced all eight profile summaries including
the bus failures, instruction timing, GPR destinations and effective
addresses. A is original, R replaces only the two register switches
with the S155 helpers, M replaces only addressing, C combines them.
For R insert the two helpers from selectedReplacement before the old
function. Replace its final register section starting at the mod==3
or ignore_mod test through function end with registerBody. The resulting
file hash is in probeFiles. Production diff +44/-221, net -177.

Use one DeskPro image per layout. Keep disjoint non-inlined decoder
functions in that image and choose one by xorshift every 4096 calls.
Time one call in 32 with fenced timestamp reads. Retain aggregate samples
every 131072 calls, using the closest checkpoint to the KB and Setup
markers. Counts are approximate at the frame boundaries. Private probe
only. A second image changes function order and symbol names. The actual
addresses in variants give A/C/M/R and C/M/R/A respectively. Both
executed the same selection schedule, 14,811,136 calls through the chosen
Setup checkpoint, 462,848 samples. Rows in each stage are register,
16-bit memory and 32-bit memory. Fields are count, timestamp sum,
count up to 2048 ticks and corresponding sum. The cutoff bounds
preemption outliers. Full and filtered results are both retained.

| Sample mean including measurement overhead | A | R | M | C |
| --- | ---: | ---: | ---: | ---: |
| First layout, all | 155.2 | 146.8 | 159.3 | 144.7 |
| First layout, bounded | 153.2 | 143.6 | 154.0 | 142.6 |
| Second layout, all | 182.1 | 157.8 | 169.3 | 151.7 |
| Second layout, bounded | 159.2 | 148.9 | 164.3 | 148.5 |

448,429 register samples, 14,419 memory samples, none using 32-bit
addressing. No inference about 32-bit address cost. Local cost favors R.
This cannot explain the S156 release loss by itself. Selection and
instrumentation change code layout. Timestamp ticks are not process cycles.

## Whole startup without instrumentation

Private x64 builds with the same non-feedback support archives and
unmodified compiler settings for both arms. No arm selection or sampling.
Same isolated overlay inputs, speed=standard before start, CPU mask 4,
stable Setup for at least one second, Enter through defaults, pause and exit.

| Order | Setup seconds | Process cycles, billions | After KB, billions |
| --- | ---: | ---: | ---: |
| A | 57.875 | 112.57 | 77.61 |
| R | 58.469 | 113.16 | 77.79 |
| R | 58.594 | 113.26 | 77.58 |
| A | 60.204 | 115.45 | 79.25 |

R mean elapsed -0.86%, total process cycles -0.70%, after KB -0.95%.
The pairs disagree in sign. Select on reduced duplication and absence
of a large measured loss. This does not establish a startup speedup,
nor isolate the S156 PGO or host effects. The x64 Ninja configuration
was restored to its original profile and feedback directory. No published
files or product source changes. Require a fresh six-PC release comparison
and both unit suites before shipping.
