# T594 S163 - Simplify rational clock carry

[Receipts](t594-s163-clock.json) and [selection](t594-s162-preview-clock.md).
Production 362777e64 matches S162 D. Clock +14/-16 and manifest +1/-1.
The zero and one tick cases share a carry check. A wide scaled interval
from a narrow input is reused rather than decomposing elapsed ticks again.
The product plus phase fits in 64 bits for two 32-bit factors and phase.
Reviewed identity, two-denominator threshold, narrow division, wide inputs
and phase. Reset, inverse conversion, scheduling and interfaces unchanged.

## Release observations

Serial x64 standard, S160 A then S163 B on isolated matching inputs per
machine. Seconds from start to the first matching display confirmed for
at least one second. Additional pairs list A and B in the same columns
even when B ran first.

| Machine | Endpoint | A | B | Extra B-first pair A / B |
| --- | --- | ---: | ---: | --- |
| NXVM | DOS A prompt | 1.422 | 1.437 | |
| My5160 | DOS Setup | 35.297 | 35.297 | |
| My5170 | DOS Setup | 17.203 | 17.297 | |
| MyDeskPro386 | DOS Setup | 49.984 | 54.953 | 60.844 / 60.734 |
| MyPC110 | Digitizer prompt | 43.197 | 41.681 | |
| MyOB300 | Windows Program Manager | 57.345 | 62.820 | 60.665 / 61.646 |

Setup accepted Enter. PC110 reached PC-DOS at 23.865 / 22.744.
DeskPro first-pair process cycles rose 8.5%, then 0.36% in reverse.
The same baseline changed by 10.86 seconds between pairs. OB300 process
cycles rose 8.6%, then 1.4%, then fell 1.7% in a third A-first comparison
(56.205 / 55.274 seconds, same Program Manager region CRC 302f07c5).
The private wrapper's combined 90-second limit interrupted the first
attempt at that last B run. Excluded the partial result and completed
B alone with the original per-arm budget. No qualification timeout change.
The large first-pair differences did not repeat. Whole-machine variance
remains unresolved and a smaller loss cannot be ruled out.

## Fixed work check

Sampled 8192 consecutive calls per 4194304 during a separate standard
OB300 boot. Excluded instrumented elapsed time. All 851968 inputs gave
identical ticks and phase. Identity 425984, zero 359450, one 65222,
other 1312. Replayed x64 O3 without feedback, eight trace passes per
sample, nine samples per arm. Median thread cycles per input including
fixture work, rotating link order. Receipt arrays use 0 for old A,
1 for selected D and 2 for the alternate accumulator B.

| Order | Old | Selected |
| --- | ---: | ---: |
| ADB | 12.053 | 10.158 |
| BDA | 12.004 | 10.163 |
| DAB | 12.067 | 9.439 |
| ABD | 12.014 | 10.344 |

Retain for simpler arithmetic and 13.9 to 21.8% fewer replay cycles.
No claim of general startup improvement. Monitor DeskPro and OB300
in subsequent six-machine batches.

## Qualification

Cached release with unchanged CPU feedback, 569.4 seconds. Verified all
16 changed EXEs against build outputs, PE widths and version identities.
41 non-EXE assets unchanged. Four manifests and 497 strict entries per
width checked. Three focused checks per width. Full x64 unit 718/718,
x86 unit 717/717, x64 integration 48/48 without skips. No x86 performance
or integration runs, no interactive RDP assessment.
