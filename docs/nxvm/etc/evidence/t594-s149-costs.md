# T594 S149 - Intel execution timing data flow

[Measurements and candidate diff](t594-s149-costs.json). Baseline
8715b8237. Private research only. No change to installed executors,
profiles, product artifacts, firmware, defaults or public interfaces.

## Fixed work

Run My5160, My5170 and MyDeskPro386 using the S106 hashed overlay
inputs. Read back standard speed before start. Measure from first CPU
execution refresh to linear 7C00h. GCC Release -O3, no feedback or LTO
in the privately compiled CPU instruction, timing, memory and machine
loop units. Link the cached board and App dependencies. Separate affinity
masks 4 and 64, x64 AB and x86 BA. All arms agree on sampled PC and
tick positions every 65,536 rounds and at exit. Hash the timing tuple
after each selection, including cost, key, formula inputs, origin, form,
repeat phase, event subtotal at selection, unallocated flag and target
component count. No claim that this covers later asynchronous delivery
or proves all CPU state equivalent.

| Machine | Refreshes | Ticks | Selector calls | Ledger attempts | Dynamic attempts | Dynamic hits |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| My5160 | 9,869,854 | 90,161,555 | 9,869,854 | 27,156,721 | 6,772,622 | 353 |
| My5170 | 17,180,772 | 80,696,354 | 17,180,768 | 45,539,476 | 12,292,982 | 0 |
| MyDeskPro386 | 41,855,658 | 292,192,777 | 41,855,658 | 107,791,768 | 0 | 0 |

8088, 80286 and 80386 traces match across widths including per-opcode
counts and ledger winners. An attempt means a call via timing_try.
The 286 passed the selector predicate and immediately failed the
dynamic evaluator's profile predicate. The 8088 determined the primary
shape for dynamic arithmetic before the normal primary evaluator
repeated that classification on most misses. The two former primary
switches explicitly rejected the forms already handled upstream.

## Ranking

Independently sample a single category per selection using the high
five bits of a 32-bit LCG, seed 12, multiplier 1664525, increment
1013904223. RDTSCP histograms saturate at 2047. Subtract an adjacent
empty pair after taking the lowest 99% of both. Weight by actual calls
per selection. The sample tuple is total calls, retained observations,
retained sum. Index by timing origin for hits and origin plus 16 for
misses. 34 counts prefix scans, 35 counts nonzero prefixes, 36 formula
detail collection, 37 empty pairs and 38 total selections. The op rows
give hex opcode, executions, attempts and origin:count pairs.
Approximate TSC units per selection include instrumentation. Child and
parent estimates overlap. Very small residuals are not precise.

| Work | 5160 x64/x86 | 5170 x64/x86 | DeskPro x64/x86 |
| --- | ---: | ---: | ---: |
| Whole timing selection | 130/186 | 102/164 | 214/324 |
| Dynamic arithmetic rejection | 13/19 | 5/4 | 0/0 |
| Primary rejection | 9/14 | 7/13 | 12/17 |
| Control and stack success | 10/10 | 17/28 | 103/164 |
| Prefix count | 3/6 | 3/6 | 3/6 |
| Next instruction preview, separate run | n/a | 10/18 | 93/170 |

- Runtime Machine already omits optional formula diagnostics. None
  of these runs called the detailed collector. Keep diagnostic and
  test paths, where requested. Do not cache prefix results across
  restart, exception, preview or REP boundaries for this cost.
- String/port misses look frequent but also clear repeat state.
  Preserve that owner, its table, priority and all accepted prefixes.
- Control transfer preview is the leading DeskPro target. Of 12,582,023 previews, 9,739,281 targets were in the prefetch
  window and 7,642,334 differed from the expected next address.
  The preview tuple gives calls, addresses in the prefetch window,
  mismatches with the expected next linear address, repeated addresses
  at a 256-slot research-only direct index, successes, summed lengths,
  two sample counts, sixteen length buckets, then trimmed count and sum
  for empty and preview probes (4095 cap). A repeated linear address
  proves neither unchanged bytes nor permission to reuse a fetch.
  Keep target observation before interrupt entry, page and CS checks,
  bus faults, self-modification and read-only translation semantics.
  Follow [S85](t594-s85-preview.md) when auditing the actual fetch work.

## Primary fusion

Move the legacy model to its existing primary switch after shape
selection. Keep 8086 and 8088 operand calculations and use the existing
EA, word transfer and segment additions once. The 80186 dynamic base
already includes EA. Preserve its independent odd and segment terms
and unattributed form. An evaluator's explicit origin survives, otherwise
the selector supplies the ledger's default. Existing overrides are
control L2 and 486 source or L2. The NEC selector is separate. Remove
the redundant private declaration. Estimated production +38/-111,
net -73 lines before any final comment edits. No new state or ABI.

Independent synthetic differential, per width, 552,960 rows across
8086, 8088, 80186, 80286 and 80386. F6/F7/69/6B, all ModR/M bytes,
six prefix sequences, nine paired operand patterns and both address
parities. Ten output values per case including acceptance, ticks,
key, form, origin, formula inputs, repeat phase, allocation, event time
and repeat latch. Both arms and widths match byte for byte. These
include synthetic records, not a claim that every encoding retires.

| Machine | x64 A/B ms | x86 A/B ms |
| --- | ---: | ---: |
| My5160 | 18875/18890 | 18891/18891 |
| My5170 | 16172/16594 | 23157/22016 |
| MyDeskPro386 | 59750/59594 | 73813/70593 |

A and B pairs in the JSON store thread cycles then ms. The x64 5160
elapsed result is near its pacing limit while thread cycles rose 8.2%.
Isolate the selector with a private eight-opcode MOV, XOR, CMP, AND,
INC and ADD register/memory mix, 8 million calls per arm on one logical
processor, ABBA per width. No Machine speed setting applies. Same
ticks-plus-key totals. Average thread cycles per call:

| Profile | x64 A/B | x86 A/B |
| --- | ---: | ---: |
| 8088 | 114.05/79.32 | 133.15/87.16 |
| 80286 | 91.11/79.05 | 110.48/81.44 |
| 80386 control | 71.31/61.40 | 90.54/76.94 |

The unchanged 386 algorithm also varied. This mix cannot isolate code
placement or machine scheduling. Retain the fusion for its removed work
and smaller implementation. Do not promise a matching boot gain.
Require actual release validation in S150. No production tests, new
build publication, desktop, RDP or complete Setup claim for S149.
