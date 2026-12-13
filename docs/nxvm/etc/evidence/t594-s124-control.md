# T594 S124 - Scope control timing work to the instructions that use it

[Receipts](t594-s124-control.json). Base 34fb489b8, Shared 586b8caef.
[Previous near-only alternative](t594-s123-phases.md).

## Decision and review

Keep the dispatch change. cpu_timing_model.c +144/-169 including moved
cases, source manifest +1/-1. Same 53 case labels. No API, state,
instruction execution, timing formula, BIOS, speed or media changes.

- Keep prefix checks and the 8088 short condition first. Return the
  ordinary stack, near call/jump/return, loop and halt cases before
  inspecting protection, privilege and task transfer. Segment POP still
  checks protection where required. The remaining switch handles the
  complex transfers including FF, which can be far or near.
- Read ModRM only for BOUND, POP and FF. POP requires a present /0.
  FF rejects a missing byte instead of using extension 8 and falling
  through. ENTER reads its immediate directly. Remove the unused width
  calculation. Gate inspection still uses its own actual operand width.
- Same privilege is true outside PE or in protected non-VM operation
  at unchanged DPL. Preserve TR changes, gate parameter reads, stack
  additions and preview before interrupt entry. Use the same far return
  calculation for CA and CB while selecting the original distinct form.
- No early opcode predicate paid by all other forms. GCC -O3 timing
  object text (size tool) A/B/C in bytes was 87620/87472/87600 on x86
  and 72364/72300/71708 on x64. Stack subtraction in the evaluator was
  88/96/88 and 104/120/104 bytes respectively. These reflect the
  private builds, not final LTO layout. Constant time and space remain.

## Non-PGO check

Rebuild both profiled units without feedback. Repeat S123 through first
7C00h in hidden private Machine sessions with verified standard speed,
hashed copies and overlay storage. No intervening trace instrumentation.
A is base, B matches the S123 patch digest, C is the delivered dispatch
except for one blank line. All six reached 41,855,658 refreshes and
292,192,777 ticks. Worker cycles in billions, widths concurrent.

| Width | Order | A | B | C |
| --- | --- | ---: | ---: | ---: |
| x64 | ACB | 114.109 | 110.136 | 107.088 |
| x86 | BCA | 141.615 | 150.810 | 154.307 |

The initial x86 C result was 9.0% above A. Cross the same x86 A/C
executables on logical CPUs 2 and 6, one pair at a time with opposite
placements. The first A ran on CPU 2. No x64 guest in these pairs.
All endpoints matched. Some early pairs overlapped scratch compilation.

| A logical CPU | A | C |
| ---: | ---: | ---: |
| 2 | 127.560 | 147.998 |
| 6 | 154.770 | 134.937 |
| 6 | 149.507 | 124.969 |
| 2 | 127.650 | 142.657 |

CPU 2 finished with fewer cycles in all pairs regardless of variant.
Balanced means 139.872 versus 137.640. Placement and load matter.
No consistent large penalty established and no guaranteed speedup.
Select C for reduced work and source duplication.

## Equivalence scope

Scratch comparison of A/B/C evaluator results on each width checked
8 profile values, 8 mode/privilege/TR combinations, all primary bytes,
32 ModRM values (step 8), lengths 1/4/7, zero prefixes. Matched status,
ticks, timing result bytes and next-component output for 1,572,864
tuples per width. Stub preview varies availability and supplies three
components. A first incomplete harness omitted the descriptor bus and
faulted. Reran with a deterministic descriptor read provider. This
matrix does not execute guest instructions or prove prefix or bus
behavior. The real execution path and existing regression tests do.

## Release at standard speed

Reused both cached Ninja graphs and verified S120 PGO inputs. Hidden
private Consoles confirmed standard speed before start. Same S120
protocol with isolated overlay copies and DeskPro Console instead of
Window. Measure wall seconds from start submission until the complete
Setup welcome with Enter instruction remains unchanged for one second.
Exclude the confirmation second. Check one Enter to stable defaults
then pause and exit. Each row compares A (previous assets) to the
published dispatch version. x64 and x86 run concurrently pinned to 2
and 6. Order within each width is explicit.

| Product | Width | Order | A s | New s | Enter A/new ms |
| --- | --- | --- | ---: | ---: | ---: |
| My5160 | x64 | A first | 35.281 | 35.547 | 469/469 |
| My5160 | x86 | New first | 35.281 | 35.281 | 437/484 |
| My5170 | x64 | A first | 26.797 | 25.985 | 235/485 |
| My5170 | x86 | New first | 33.907 | 34.391 | 469/296 |
| MyDeskPro386 | x64 | A first | 75.578 | 66.594 | 328/187 |
| MyDeskPro386 | x86 | New first | 89.141 | 100.531 | 610/359 |
| MyDeskPro386 | x64 | New first | 61.407 | 65.219 | 188/234 |
| MyDeskPro386 | x86 | A first | 97.141 | 86.828 | 329/328 |

DeskPro x64 means 68.4925 to 65.9065 and x86 93.141 to 93.6795.
Both comparisons reversed sign. The first of each pair was slower
in every DeskPro run. No causal conclusion from the order association.
One pair each on the two IBM machines. No stable large boot gain or
regression demonstrated. Continue investigating per-refresh retirement
cost instead of treating a local simplification as the full remedy.

## Qualification

13 focused cases per width. Cached full builds and specialized checks,
497 strict entries per width, 52 source and 208 test manifest entries.
x64 718 unit and 48 integration, x86 717 unit and 48 integration, no
failures or skips. Serial LTRANS warning remains. Verified PE widths,
product and version, publisher and committed hashes of all 16 EXEs.
40 non-EXE assets preserved. No manual desktop or RDP qualification.
