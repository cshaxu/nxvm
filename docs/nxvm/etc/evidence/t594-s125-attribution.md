# T594 S125 - DeskPro pre-boot retirement attribution

[Measurements and selected delta](t594-s125-attribution.json). Base
426ef6bd7. Research only. Same hidden standard-speed integration session,
disposable S106 DeskPro overlay copies, x64 CPU 2 and x86 CPU 6 as
[S124](t594-s124-control.md). Non-PGO GCC -O3 with both profiled units
rebuilt. Stop before the first refresh at 7C00h. Every run here matched
41,855,658 refreshes and 292,192,777 guest ticks. No ROM modifications.

## Attribution

Choose one span per sampled refresh using xorshift32 seed 49373,
shifts 13,17,5. Sample after ten refreshes then every 8 to 71
refreshes, interval from the low six bits and span from bits 8 up
modulo 14. Accumulate paired RDTSCP readings for all occurrences of
the chosen span until the next refresh. Include zeros for no calls.
Bin down to eight TSC units, saturate at 65528, cap each distribution
at its own 99th percentile, subtract empty pair capped mean times
sampled calls per refresh. Raw binned means and counts retained.
These are approximate host timestamp units per refresh. Separate
samples, instrumentation, overlap within parent categories, differing
tail caps and host preemption preclude exact subtraction or summation.

| Span | x64 | x86 |
| --- | ---: | ---: |
| Entire interval | 2696 | 3546 |
| CPU refresh | 926 | 1227 |
| - ExecIns | 547 | 727 |
| - timing selection | 321 | 427 |
| Scheduler | 1113 | 1550 |
| - deadline selection and slice limit | 347 | 484 |
| - arbitration | 191 | 276 |
| - before internal | 299 | 400 |
| - after internal | 262 | 395 |
| PIT within before | 203 | 278 |
| Profile within before | 25 | 26 |
| RTC, keyboard, PIC within after | 158 | 211 |
| Video within after | 100 | 172 |

The CPU accumulates external waits, Core publishes them after refresh.
The scheduler alone is about 41-44% of sampled interval cost. Deadline
selection averages 1.057 calls per refresh and the before phase 1.598.
No justification for skipping a deadline across arbitrary I/O. Revisit
individual deadline providers next. S115 and S122 already removed idle
arbitration work and zero PIT deliveries. No change to their ordering.

## Selected EGA change

The deadline provider asks for IRQ and blink edges. EGA advancement
computes the same phase for the IRQ and movement. Normalize once per
operation, not across calls. The register set may have changed.
Share the private phase reduction with status and diagnostics. Keep
the original invalid geometry path, including sequencer gating in the
geometry check. Handle the pending IRQ before returning from within a
field. When the checked narrow sum is below period, the quotient is
zero and the remainder is the sum. No field transition can mark text
dirty. Keep multi-field and wide elapsed paths intact. No extra state.
Net +5 lines (+22/-17) in one private source, unchanged public surface.

Both widths count 106,048,203 of 106,048,204 phase queries in range.
62,970,461 of 62,978,644 valid advances stay within the field. Only
8,183 need the general advance. Counts from a separate instrumented
candidate do not measure saved hardware divisions.

Same-process old/new synthetic EGA exercise in ABBA ABBA order,
six million deadline/advance pairs per block, cycling 1-8 ticks and
clearing each raised IRQ. 800 by 368 dot period, blank at line 350,
text pixels with blink. All 16 blocks agree on event checksum, phase,
field and generation. Mean worker cycles in millions:

| Width | Original | Selected | Reduction |
| --- | ---: | ---: | ---: |
| x64 | 376.03 | 286.96 | 23.7% |
| x86 | 540.30 | 404.17 | 25.2% |

Separate synthetic equivalence check per width across 1,024 register
settings, 9 phases, 11 elapsed lengths including 64-bit maximum and
all 32 fields. Compared event status and distance, video status and
complete post-advance chip bytes. 3,244,032 equal tuples each, including
347,008 IRQ raises and 288,600 dirty changes. Does not directly check
the diagnostic read or downstream presentation.

Whole Machine A/B worker cycles in billions to boot sector: x64 AB
113.166 to 102.023, x86 BA 133.449 to 146.389. First run slower
in each order as in S124. The isolated check ran during the counted
pass. These single pairs cannot prove a whole-product speedup or
regression. Require release order control, both widths and real Setup
in S126. No desktop, product rebuild or full test claim in this S.

Discarded an unbalanced PIT sample bracket in the first private probe
and a private link with reused instrumented object. Corrected the
bracket and separated object names before obtaining these results.
