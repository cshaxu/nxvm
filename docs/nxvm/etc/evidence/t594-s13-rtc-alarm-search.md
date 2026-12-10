# T594 S13 RTC alarm-search reduction

## Observed workload and owner

The exact S12 published x64 code was sampled on a private, unswitched Windows
desktop using the original guest inputs. During twenty seconds after Program
Manager appeared, RTC next-IRQ calculation accounted for 236 of 1,289 worker
samples. Two samples at a disassembly-verified register location captured
register B=0x22 and alarm 0x24:00:00: BCD, 24-hour mode, alarm enabled, periodic
and update interrupts disabled. This is a time-weighted diagnostic, not a
percentage of calls or a promise of equivalent end-to-end speedup.

The original query repeatedly searches for a match over a maximum 25-hour
civil-day horizon, although normal time cannot encode hour 24. No guest write
is corrected: the RTC continues to store and expose exactly those registers.

## Change and equivalence

RTC remains the only calendar, alarm and deadline owner. Two private predicates
recognize encodings that can match normal time, using the existing encoder and
decoder. They preserve high-two-bit wildcards, BCD round-trip validation, binary
values and AM/PM hour encoding. Only a normal current second/minute/hour allows
early rejection. Malformed current time retains the old increment/search path.
Valid alarms still use the existing search, including daylight transitions.

The IRQ reducer also avoids the search when a known deadline is no later than
the next second update: no alarm can affect its minimum. This is a separate
optimization; it does not address the sampled alarm-only workload. Advancement
still updates every enabled cause, including simultaneous AF/PF/UF. No cache,
new state, public API, guest timing change or App condition was introduced.

## Focused proof and no-PGO comparison

Both widths passed 8,192 seeded reference-versus-current deadline comparisons
and 512 additional impossible-alarm cases, using the S12 source as reference.
The corpus includes normal and malformed calendar times, formats, daylight,
wildcards, enables and periodic phases. Status and exact output agree.

The existing calendar test now derives reachable field codes from actual RTC
advancement and register reads, then queries all 256 values in three fields
and four formats (3,072 combinations). It verifies query purity, preservation
of invalid programmed values and output preservation on failure. The second
extension exercises an impossible alarm alongside a periodic deadline and
simultaneous periodic/alarm/update delivery. Existing daylight, rollover,
wildcard, divider and phase tests remain intact. Both RTC tests passed on
both widths; no new test target or fixture framework was added.

Fixed-work standalone binaries used -O3 with no PGO. Each case makes 200,000
queries while varying second/periodic phase; returned digests match.

| Host | Alarm only, reference/current CPU time | With periodic, reference/current CPU time |
| --- | --- | --- |
| x64 | 0.048 / 0.005 s | 0.047 / 0.002 s |
| x86 | 0.055 / 0.006 s | 0.058 / 0.004 s |

These short process-clock observations support the reduction in search work;
they do not quantify whole-machine speedup. Impossible alarms and dominated
queries now do bounded field comparisons rather than the existing horizon
search. Valid standalone alarms and abnormal current time retain that search.

## Actual-change and similar-path review

Production is +29/-0 lines in the existing RTC implementation; the existing
calendar test is +63/-0. Two manifests change one hash each. The helper pair
owns field-range/encoding validation and complete alarm feasibility, with no
forward-only wrapper or mirrored validity state. The positive code increase
removes runtime search work without broadening the component contract.

Review covered rtc_ticks_until_alarm, x86_rtc_ticks_until_irq, register writes,
reset, advance, alarm matching and Board deadline consumption. Only the query
work changes; no early return suppresses the independent periodic/update
sources. Actual advancement remains necessary and is not replaced by a host
clock or a bulk state shortcut. Lib, Emulator, X86 Core, other chips and App
source are unchanged.

Core CPU/memory PGO counters are reused from S12: neither of the two profiled
translation units nor the training workload changed. Counter hashes and the
actual compiler flags are verified. RTC fixed-work proof remains PGO-free.
The full receiving build/test and Windows checkpoints are recorded at delivery.

## Evidence identities

- Fixed-work output: `eef310b4ec3bc50b4ca3f831f1f48c482e4615c62b1389953a5997280e1cf673`.
- Focused tests: `3e0c5dcd3b1e64f669fa4f137ee10d23507c0c6b58179c467d199a2a62b859de`.
- Published S12 RTC register samples: `8ad0addc93e451d81217e8cf641863e50ff2bba54312ec9933d1a4e1581507fb`.

## Full release and native receiving

Both x64 and x86 passed all 716 unit and 48 integration cases, with no skipped
case. The original cached trees built and deployed all sixteen EXEs in 276.38 s;
PE width, version, stripped layout and deployed hashes were verified. The
[release receipt](t594-s13-rtc-release.json) records each artifact, source,
qualification stage and the exact dual-width DOS comparison. User media,
configuration and snapshots were not changed.

The first DOS pair was prior/selected on x64 and selected/prior on x86. Boot
was 26.032/27.610 s on x64 and 33.125/36.187 s on x86; first DIR was
2.094/2.219 s and 2.734/3.015 s respectively. Candidate key echoes stayed below
250 ms and pause below one second. These single pairs show no DOS gain; the
one-second DIR target remains open. They do not establish a repeatable
normalized CPU regression.

Native Windows receiving used the exact released x64 EXE, a private unswitched
desktop and identical copied card/disk/CMOS inputs. Both versions reached the
same Program Manager and final icon signatures, paused, resumed the original
window and exited with stage=0/product_exit=0. Because the initial historical
comparison slowed, the unchanged S12 EXE was run again immediately after S13.
This extra check does not rerun the full suite or rebuild anything.

| Observation | Historical S12 | Current S13 | Immediate S12 recheck |
| --- | ---: | ---: | ---: |
| Program Manager wall seconds | 50.500 | 66.609 | 63.454 |
| Program Manager process CPU seconds | 47.312 | 50.500 | 49.703 |
| Identical icon digest a28eca09 wall seconds | 69.047 | 86.437 | 85.907 |
| Identical icon digest process CPU seconds | 65.218 | 66.531 | 68.250 |
| Desktop interval wall seconds | 18.547 | 19.828 | 22.453 |
| Desktop interval process CPU seconds | 17.906 | 16.031 | 18.547 |

The unchanged reference also slowed substantially against its historical wall
measurement. In the immediate pair, desktop interval CPU cost falls 13.6% and
wall time falls 11.7%; total time to the icon checkpoint is essentially unchanged.
Startup remains slower in the candidate (wall +5.0%, CPU +1.6%); do not advertise
an overall boot speedup or explain every remaining difference as scheduling.
The field-query fixed-work proof and the localized desktop result justify this
bounded search reduction. The wider protected-mode execution cost remains the
next investigation, not an excuse to claim the machine is now fast enough.
Physical mouse response, RDP input and x86 Windows desktop latency were not
measured. The full x86 unit/integration qualification is a separate result.

Coordinator review retains the existing valid-alarm/DST search and malformed-time
fallback for their distinct semantics. There is no duplicate production engine,
new persisted state or public contract. S13 is eligible for automatic acceptance
once its complete product-scoped delivery is pushed; T594 is not complete.

- Windows s13 probe SHA-256: `ee7335a9815ca35d30e1c82246e6ef5eba5251fbb9b44443f49f3c83a6f6cbe8`.

- Windows s12-recheck probe SHA-256: `6685c7b5571f2db45904aa50e2ff60ebd21b89a36cb7fac5677cc00d9d824717`.
