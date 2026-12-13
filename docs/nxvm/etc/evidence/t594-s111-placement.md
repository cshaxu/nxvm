# T594 S111 PIT position and short-step control

[Rows](t594-s111-placement.json) are thread cycles for latch-heavy,
sparse, guarded sparse, in that order. Each row is one process. Rotate
the three phases, reverse arm order on alternate rounds. Use the two
release GCC compilers at -O3 without profile feedback, separate objects
for harness and chip, no LTO. A is b518a2c46, B the retained chip.
This is a chip trace without a Machine speed setting or a guest boot.

Program three 8254 mode 2 channels with divisors 65536, 18 and 65536.
Each of two million iterations latches and reads channel 0 (every 128th
iteration on sparse), uses the bound invalidation marker to reuse an
absolute device deadline until due, then advances at 1193182 / 16000000
for 47 source ticks (3 on sparse). Guarded sparse skips zero advances.
All runs matched elapsed device ticks, edge count, rolling output levels
and checksum of reads, projected deadlines and final counter data.
Sparse skips 1,552,557 empty calls out of two million.

Insert space before advance in disposable GCC assembly only. Check linked
offsets using nm. Within a width and run set, main, register write, counter
read and next deadline have fixed entry addresses. Position 0 and 1
match the low six bits of the old and current DeskPro advance addresses.
Other functions following advance may also move. No claim of matching
the entire linked product or proving any specific cache effect.

## Latch-heavy median thread cycles in millions

| Set | Width | A0 | B0 | A1 | B1 |
| --- | --- | ---: | ---: | ---: | ---: |
| data | x64 | 324.63 | 350.51 | 313.13 | 344.88 |
| data | x86 | 458.59 | 381.70 | 442.44 | 387.81 |
| data2 | x64 | 340.98 | 304.59 | 362.18 | 286.83 |
| data2 | x86 | 374.74 | 326.76 | 367.05 | 320.66 |

First set uses logical CPU 2 with six runs per arm. Its x86 shift is
-16 bytes, equivalent only modulo 64. Second set uses logical CPU 6
with twelve runs per arm and exact shifts of +48 x86 and +32 x64.
Harness and driver hashes describe the second set. The first used
affinity mask 4 instead of 64 and wrapped placement modulo 64.

On x86 the retained latch logic used fewer median cycles at both
positions in both sets. The exact x86 displacement alone moved the B
median down 1.9%. Neither observation reproduces the [S110](t594-s110-phases.md)
early boot penalty. The x64 logic comparison changes sign across sets.
Do not infer a full-machine percentage or attribute boot cost to the
PIT entry alignment from this result.

Guarded sparse used fewer cycles in 68 of 72 x86 and 59 of 72 x64
pairs. This tests a local upper opportunity with regular spacing.
[Board guard history](t594-candidate-disposition.md) has adverse
real firmware evidence, and [S88](t594-s88-scheduler.md) documents
the larger scheduler path. Keep the current production call site.
Next use the actual shared CPU and Machine loop with fixed guest
checkpoints, including a control with no PIT writes. No changes to
production, tests or published assets.
