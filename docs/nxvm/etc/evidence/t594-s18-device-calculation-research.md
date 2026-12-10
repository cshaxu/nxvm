# T594 S18 remaining device calculation research

## Scope and frozen evidence

This research follows S17 release c7148d142 and closure 3b6f47e6a. S16's
exact-code desktop profile identifies execution, memory and device queries as
remaining costs. This batch decides three specific mechanisms; it is not a
new whole-tree performance claim. Production, tests, configuration, media and
all sixteen published executables remain unchanged. The
[receipt](t594-s18-device-calculation-research.json) preserves both widths'
results, compiler mode, source identities and temporary probe hashes.

## Selected: RTC periodic rate as a shift

Owner: src/x86-nxvm/chips/rtc146818/rtc.c. Current rtc_periodic_hz always returns
zero or a power of two. The low four Register A bits select the rate; divider
encodings 00h/10h/20h are active. Rates 1/2 map to 256/128 Hz for 20h and
32768/16384 Hz for the other active dividers. Rates 3--15 map to
2^(16-rate). None of the nonzero frequencies is 1 Hz, so shift zero is an
unambiguous disabled sentinel.

Replace that private helper with rtc_periodic_shift. It rejects inactive
dividers and rate zero, then returns (9-rate) for the 20h rate-1/2 aliases
and (16-rate) otherwise. Keep rtc_divider_hz because update-window timing
still genuinely consumes the oscillator frequency. There is no duplicate
rate map, new table, public contract or stored derived state.

Three existing consumers use the shift:

- Advance: replace multiplication by the periodic frequency with the same
  unsigned 64-bit left shift. Preserve periodic flag generation without PIE,
  calendar update and IRQ edge handling, including already-latched PF.
- IRQ deadline: retain phase remainder modulo ticks_per_second, including
  the existing narrow/full-width branches. Only the final ceiling division
  changes to ((remaining - 1) >> shift) + 1.
- Square wave: explicitly reject disabled shift zero, then use the same
  shifted phase, modulo and half-period comparison.

For a valid RTC, remaining = divisor - remainder is in [1, UINT32_MAX].
Therefore subtracting one cannot underflow, and shifting by 1--15 followed by
one cannot overflow. It is exactly ceil(remaining / 2^shift). Multiplication
by 2^shift and unsigned shifting have identical modulo-2^64 behavior. The
arbitrary configured timebase is still used: this does not assume a power-of-
two ticks_per_second or change a hardware model, phase, clock or timing grade.

The complete scratch candidate is +15/-17 production lines, net -2. Only the
RTC implementation and X86 NXVM source manifest would change. Existing test
source need not grow: rtc_contract already checks divider aliases, disabled
rates, nontrivial timebases, periodic phase formulas, cause/enables and IRQ
edges; rtc_calendar owns calendar/alarm cases. Board RTC/CMOS tests verify
wiring. Reassess actual gaps when applying, but do not permanently duplicate
the original production implementation or add a new test target.

## Equivalence and cost proof

Both complete RTC sources compile as separate translation units with the
actual private structure and project Types. Function names are prefixed only
inside disposable research copies so the two owners can link in one probe.
No replacement scalar layout or mock arithmetic implements either side.
GCC uses -O3 -fno-lto and no PGO on both widths.

Each width compares every Register A byte and Register B byte, five timebases
(1, 17, 32768, 1193182, UINT32_MAX) and four valid phase boundaries (zero, one
where representable, midpoint, final tick). This is 1,310,720 query/square-wave
cases. Return status, exact output and query nonmutation must match. Five
elapsed values per state (zero, one, timebase-1, timebase, timebase+1) give
6,553,600 advance comparisons of the entire resulting state. Null query
arguments are checked separately. Timebase one deliberately repeats some
phase boundary values; counts are executions, not distinct physical states.
This finite matrix does not enumerate every possible 64-bit phase; the
arithmetic argument above covers the transformed identity, while existing
fixtures retain external IRQ callback and lifecycle coverage.

The fixed-cost probe makes 100 million deadline calls per arm with PIE,
Register A 26h and timebase 1193182, varying valid phase. Three rounds alternate
arm order on the same logical processor. Every arm has checksum 58310886135.
Thread-cycle medians:

| Width | Reference cycles | Candidate cycles | Change |
| --- | ---: | ---: | ---: |
| x64 | 1,854,642,872 | 1,501,946,308 | -19.02% |
| x86 | 2,270,835,431 | 1,886,315,997 | -16.93% |

Each candidate arm uses fewer cycles than its reference round, but raw
variation remains in the receipt. This is one specific periodic-query load,
not the Windows instruction/device distribution. Disassembly of the complete
IRQ function contains one fewer hardware divide on both widths (12 to 11,
10 to 9 respectively, including unrelated inlined alarm divisions). The
mathematical hot-path identity, not the whole-function count alone, explains
the removed variable division. No new native desktop or full-suite release
qualification occurs during this documentation-only research.

## Other batch members and similar-path sweep

### Keyboard observation: retain current boundary

board-at/kbc.c adapts x86_keyboard_get_signals to the 8042 input contract.
The two copied structures describe distinct chip boundaries: keyboard signals
include LED state, whereas the controller consumes scanning, BAT, scan set and
repeat readiness. The adapter is a measured cost but not a duplicate device
state owner. S3 already reduced deadline observation to one call, serial
admission to one observation and removed idle BAT consumption.

Current advance observes after possible output-port callbacks, serial drain
and delayed reply publication. It re-observes after BAT enqueue because IRQ
callbacks may change state. The repeat sink enters the existing transport.
A snapshot carried from deadline to advancement can become stale after port
writes, BAT/reset, host key admission, response consumption or callbacks.
Skipping zero-tick advance is also invalid as a blanket rule: it can publish
pending work. No cross-call snapshot, packed public flag vocabulary or second
getter is selected merely to reduce copy size. A future frequency reduction
requires an explicit caller-owned validity interval and real callback proof;
this batch does not restore previously rejected blanket caching.

### Physical page geometry: retain separate meanings

machine/memory.c currently has a two-entry decoded-provider geometry mask
and S15's sixteen direct-index route proofs. The mask records overlapping
registration ranges in precedence order; it is reusable even when a dynamic
provider currently declines. A route proof establishes whole-page plain RAM,
immutable ROM or a single live provider. Live acceptance is still queried.
Cross-page, decode-mask and partial-range paths retain full resolution.

A route-proof hit already bypasses the geometry-mask scan. Combining the two
arrays does not remove two lookups on that hot path; it changes eviction and
requires carrying a 64-bit candidate mask on entries that do not need it.
Provider registration/order changes and unregister clear geometry; mapping,
address-mask and owner changes invalidate the appropriate proofs. Inspection
and writes have different admissibility and must not inherit a read's live
acceptance. No evidence here justifies merging the caches or caching query
results. S15 remains integrated; an unmeasured larger cache is not selected.

Queries used: locate all rtc_periodic_hz/rtc_divider_hz consumers, all
keyboard_inputs/get_signals callbacks, all route_pages/page_route_keys reads,
classify/resolve paths and registration/invalidation operations in the two
packages. CPU memory-read transaction ownership, instruction/reset/SMM
provenance and scheduler advancement were read as the outer boundaries; no
lane widening, bypass or scheduler policy change is part of this design.

## Implementation receiver

The next bounded S should apply only the screened RTC shift representation,
verify exact candidate identity, reuse the named RTC/chip/board tests on both
widths, then perform required cached full qualification and sixteen EXE
publication. Retain no-PGO algorithm evidence separately from the eventual
published Windows receiving result. Actual implementation review must check
all three rate consumers and the surviving oscillator-frequency owner.

S18 is research only. Scratch build/t594-s18 transfers to that immediate
receiver under the existing 1 GiB and bounded-process limits, then must be
archived and cleaned. Neither a production optimization nor desktop speedup
is delivered by this research commit.
