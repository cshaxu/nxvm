# T594 S79 - Machine deadline and advance review

Reference 87af79229. Select the [receipt](t594-s79-periodic.json)
patch for S80, x86-nxvm/chips/rtc146818/rtc.c +16/-14. Its base digest
matches [S19](t594-s19-rtc-periodic-release.md). No new state, public
interface, scheduling shortcut or production change in this review.

## Selection

[S76](t594-s76-polling.md) measured 5,461,385 and 3,257,885 deadline
selections in the two polling intervals. One tick already skips deadline
selection. The count of slices ending before the target does not bound
the number of queries needed to prove safe progression.

- Core checks FPU completion and CPU WAIT. Keep the V30 retirement
  exclusion, immediate observations and refresh precedence. An absent
  FPU profile still owns a valid state object. Preserve the one clock.
- Board PIT projections already cover coherent intervals. DMA requests
  at selection and arbitration observe different boundaries. A primary
  grant may survive a secondary clear. Never infer no work from cascade
  bit zero alone. Preserve the board's existing grant test.
- PIC refresh precedes media readiness. PIC propagation follows keyboard
  progress. Serial, delayed reply and BAT publication can change keyboard
  observations within a slice. FDC and HDC still need absolute elapsed
  ticks on idle paths. Retain callbacks and ordering. The PC110 UART and
  audio deadlines also bound idle progression.
- The RTC is independent of these ordering questions. Both PC110 and
  OB300 use 32768 ticks per second. Factor only arithmetic shared by
  periodic flag generation, IRQ prediction and square-wave observation.
  The result is recomputed from live state on each call.

## Arithmetic

For divisor D > 0, previous phase P < D and frequency F = 2^shift,
the next edge is R = D - (P F mod D) scaled units away. R is in [1,D].
A partial advance A crosses an edge iff A F >= R. A whole second always
crosses an enabled edge. The next tick is ceil(R/F), unchanged. The
upper half of the wave starts when R <= floor(D/2), also for odd D.
Shift zero remains disabled. D and partial are at most 32 bits and
shift is at most 15. With power-of-two D the low bits suffice for
modulo even if P F exceeds 32 bits. Otherwise keep the narrow or wide
remainder. PF now needs at most one remainder in place of two divisions.
Keep previously latched PF, PIE independence and calendar update order.

## Proof and limits

Extract scripts into one new scratch directory and run run.py from the
repository root with the release graphs available. Both before and after
objects passed existing RTC contract and calendar tests on both widths.
Each executable matched 1,179,648 cases, 164,210 IRQ callback invocations
and digest 59d1861f3d631ffb. Exercise 12 divisors, 128 control encodings,
128 phase/enable samples and six elapsed values. Compare status, tick,
square wave, callback levels, C flags, phase and time fields before and
after. Alarm and date behavior remain covered by the calendar test.

Median microseconds for two million calls, three observations per arm,
pinned QPC wall time without feedback. Register A 26h. The advance
stress clears C every iteration to exercise PF arithmetic.

| Width | D | Deadline | Advance | Square wave |
| --- | ---: | ---: | ---: | ---: |
| x64 | 32768 | 11082 to 10551 | 16214 to 12407 | 7449 to 5616 |
| x86 | 32768 | 16234 to 14648 | 46169 to 31691 | 17296 to 10244 |

The x86 maximal-divisor deadline median rose from 17861 to 18483 us
with overlapping samples. Other timing details are in the receipt.
This is conditional device work. PIE may be off and many slices deliver
zero RTC ticks. No attribution of PC110 boot seconds to these reductions.
S80 must compare joint fixed work and qualify real deployments separately.
No full suite, interactive desktop, external media or release in S79.
