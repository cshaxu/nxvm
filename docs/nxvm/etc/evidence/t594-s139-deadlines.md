# T594 S139 - Deadline selection costs

Research only at 66c9e1231. [Receipts and proposed delta](t594-s139-deadlines.json).
Use the same [S134](t594-s134-service.md) fixed-work DeskPro preboot
and [S106](t594-s106-setup.json) private overlay inputs. Serial hidden
Machine runs, standard speed read back before start. GCC Release objects
with the two feedback-sensitive units rebuilt without profiles, no LTO.
Affinity masks 4 on x64 and 64 on x86. No change to guest clocks or ROM.
The target is CPU work between device events, not shortening guest delay.

## Census

45,987,724 Board visits in 41,855,658 CPU refreshes on both hosts.
Only 1,699,201 visits repeat the previous source tick (including the
initial zero comparison). Reusing a whole result by tick would miss
most work and is unsafe across I/O, DMA, reset and input. Of 45,987,720
positive aggregate observations, 42,603,540 have the same absolute due
tick as the preceding positive result. This does not prove equal flags,
a stable cause, or permission to skip callbacks.

| ID and provider | Calls x64 | Successful x64 | x64 cost | x86 cost |
| --- | ---: | ---: | ---: | ---: |
| 1 DMA pending | 45987724 | 12639 | 18.35 | 28.06 |
| 2 Video | 45987724 | 42150993 | 18.69 | 22.38 |
| 3 PIT chip, both | 48413142 | 2425414 | 3.87 | 10.51 |
| 4 RTC | 45987724 | 0 | 10.72 | 12.02 |
| 5 FDC | 45987724 | 1621344 | 7.33 | 13.79 |
| 6 HDC | 45987724 | 4 | 14.32 | 20.73 |
| 7 Profile | 45987724 | 953630 | 4.63 | 10.21 |
| 8 Keyboard controller | 45987724 | 14 | 31.19 | 44.38 |
| 9 PIC pair | 45987724 | 0 | 13.89 | 19.06 |
| 10 XT | 0 | 0 | n/a | n/a |
| 11 Profile HOLD | 45987724 | 0 | 5.45 | 6.16 |
| 12 Source clock conversion | 44589060 | 44589060 | 10.79 | 18.40 |

Rows record calls, success or true, zero distances, repeated absolute
deadlines among positive or immediate observations, changes to the
relative minimum, PIT projection hits, sample count, p99 cap, capped mean
and net mean. ID 13 is an empty pair, 14 DMA reduction, 15 PIT visits,
16 aggregate. PIT distance includes projection hits. The PIT chip already
caches no-output and Board reused 43,562,306 positive projections.
x86 video returned 42,155,321 positives. Both widths had 1,030 video
results differing from the prior positive deadline, counting the first.
Video accounted for over 94% of clock conversions on both hosts.

One bracket selection per sampled visit (ID 1 through 14, xorshift32
seed 49373, initial skip 8 then 4 plus low four bits, selection from
bits above those low eight modulo 14). RDTSCP, eight-count bins capped
at 65528, then p99, subtract empty mean per call. Indicative host
timestamp counts only. The brackets exclude later minimum reduction,
and the sample unit differs from the broader [S127](t594-s127-deadlines.md)
stages. Neither sum these estimates nor infer wall speedup.

## Selection

The largest individual probe is the 8042. Preserve live keyboard signals
for BAT, scanning, delayed response and typematic changes. No safe global
invalidation exists. A quiet RTC or PIC during POST cannot justify removing
either callback. Check which input facts are already owned and invalidated
at the keyboard boundary before proposing any coalescing. DMA ownership,
FDC readiness and model deadlines also remain live.

Choose work whose dependencies can be enumerated. EGA line length, field
period and blank start depend on CRTC, sequencer, EGA enable and VGA
selection. Compute at the two register-write sites and on controller
configuration, sequencer configuration, VGA selection and reset. Keep
zero period for invalid modes. Store three private 32-bit values, no
new public interface. Preserve dynamic phase, IRQ, blink, capture and
clock conversion on every observation. This removes the same calculation
from deadlines, advancement, status, blanking and diagnostics. Cost of
geometry reconstruction changes from per read to per mode update.
The scheduler still visits every provider. No claim of fewer callbacks.

A private check recomputed the original geometry at the five read sites.
For valid results compare all three fields, otherwise require zero period.
The diagnostic check precedes its short circuit, so read-site checks are
not exact original call counts. Initial private generator and compile
failures were corrected before either checked run. No production edits.

| Width | Checks | Valid | Updates | Mismatches |
| --- | ---: | ---: | ---: | ---: |
| x64 | 123965431 | 117377671 | 222 | 0 |
| x86 | 127296570 | 120708810 | 222 | 0 |

Both probes on both widths reached linear 7C00h at 41,855,658 refreshes,
tick 292,192,777 and sampled PC/tick hash 35c50eb4849b55ed.
The measurement and checking probes do different work. Their elapsed
times and cycle counts are not an A/B comparison. The checks exercised
one real firmware path, not every mode or all receiver Apps. No Setup,
interactive Window, RDP or release qualification in this research step.

The proposed private production diff is +35/-28. S140 must confirm the
non-instrumented comparison, mode changes and reset on both widths,
then verify release receivers. S141 continues the interaction study,
prioritizing costs by per-call work times frequency and requiring a
specific invalidation or short-circuit proof for each omitted query.
