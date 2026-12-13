# T594 S145 - Where My5170 spends its boot work

[Measurements](t594-s145-scheduler.json) on 5a43d41b4, after the
[S144 keyboard change](t594-s144-keyboard.md). Select the redundant
one-tick refresh boundary for S146. Do not cache the global minimum.

## Scope and controls

Private GCC Release builds reused the two Ninja library graphs and
recompiled the feedback-sensitive CPU instruction and memory units at
-O3 without profile use. Real My5170 binding, firmware, Machine and
Session, original INI copy and hash-checked DOS 5 Setup overlay. Check
standard speed through the Machine before start. Pin x64 to logical CPU
2 and x86 to 6. The widths ran concurrently. Each worker sampled linear
PC and elapsed ticks every 65,536 CPU refreshes. Fold with unsigned
64-bit multiply by 16777619 then XOR PC and ticks from zero.
Observe existing text snapshots for "Setup is determining" and
"To continue Setup, press ENTER", without waiting for a desktop.
This is a Machine study. Display publication is asynchronous, so only
the first 7C00h boundary and fixed work endpoints support exact comparisons.

Cumulative worker measurements without span sampling (trace0).
CPU seconds include kernel and user time since thread creation, elapsed
starts on the first CPU refresh. Counters and the display observer
remain enabled. Other host scheduling and pacing can both contribute
to the difference. These are not user-release timings.

| Width | Checkpoint | CPU refreshes | Guest ticks | Worker CPU s | Elapsed s |
| --- | --- | ---: | ---: | ---: | ---: |
| x64 | Boot sector | 17180772 | 80696354 | 13.25 | 14.47 |
| x64 | Setup detection | 25589893 | 128075120 | 23.55 | 26.14 |
| x64 | Setup prompt | 27043215 | 135218491 | 25.22 | 28.11 |
| x86 | Boot sector | 17180772 | 80696354 | 20.83 | 23.36 |
| x86 | Setup detection | 25588446 | 128067674 | 34.52 | 47.64 |
| x86 | Setup prompt | 27044871 | 135226939 | 36.77 | 52.44 |

BIOS already takes about half the worker CPU. The x86 elapsed gap
during Setup cannot be charged to the CPU interpreter from these data.
In trace1 sample one round in 64 with a deterministic LCG, bracket
each span with RDTSCP, cap samples at 8191 and sum the lower 99%.
Subtract the empty bracket mean after the same trim and normalize
by sampled rounds. Approximate TSC units per refresh through prompt:

| Width | CPU instruction | Deadline | Arbitration | Board before | Internal | Board after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 | 558 | 191 | 55 | 128 | 8 | 165 |
| x86 | 777 | 287 | 84 | 219 | 12 | 323 |

CPU execution is the biggest individual span. Collectively the steps
repeated on every scheduler slice are comparable. Independent trimming,
instrumentation inside the enclosing spans and possible overlap make
these ranks unsuitable for adding up to a total or predicting a speedup.

## Deadline provenance

In owner0, record the first owner to set each strictly smaller positive
minimum. Resolve ties in callback order and credit forced one-tick
service to the conservative gate. My5170 has no profile hold override.
Both widths agree exactly at the boot sector and 27,100,000 refreshes.

| Step | Live boot | Merged boot | Live fixed end | Merged fixed end |
| --- | ---: | ---: | ---: | ---: |
| Slices | 23064489 | 18899774 | 38342883 | 31519702 |
| Queries | 21833597 | 18503645 | 35931624 | 30651859 |
| Splits | 5237936 | 1073221 | 10148003 | 3324822 |
| Board refresh splits | 4182136 | 0 | 6937266 | 0 |

PIT accounts for 1,052,886 other splits through boot. The fixed
end includes 1,083,779 DMA and 203,402 FDC splits on the live build.
My5170 configures an eight-tick refresh occupation. Board-Base leaves
the row pending until completion and requests a one-tick deadline.
Core already knows the remaining duration. The private merged0
counterfactual suppresses only that Board request while occupied,
using a probe-local observation of Core remaining ticks, never
suppressing a different deadline. Some splits change owner.
Net savings at fixed end are 6,823,181 slices (17.8%). Both widths
reach PC F345Dh, tick 135508247 and hash f3a8451b9c931c88 after
observing the prompt. This does not prove every intermediate device
state. With attribution enabled, cycles actually rose from 50.99 to
52.65 billion and 73.89 to 76.92 billion. These single runs had
different host load and probe overhead.

## Lean comparison

Remove per-device attribution and timestamps. In the private B copy
remove the generic pending-row deadline from Board and use the existing
read-only refresh request in Core when no cycle is occupied. Keep
the separate profile callbacks. A uses unchanged sources. Use ABBA
on x64 and BAAB on x86. At 7C00h compare every sampled PC, count, tick
and rolling hash, excluding elapsed time and thread cycles.

All eight runs agree on the 263 checkpoints, tick 80696354 and
hash f057168b9400f80d. Means of two runs per arm:

| Width | A cycles (billion) | B cycles (billion) | Change | A elapsed s | B elapsed s |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 | 33.411 | 28.286 | -15.3% | 18.712 | 15.586 |
| x86 | 43.544 | 39.862 | -8.5% | 23.524 | 23.109 |

The direction of thread cycles agrees in both orders. The x86 elapsed
difference is smaller than the variation between runs. Neither this
small sample nor the instrumented counterfactual isolates host code
layout. Treat the structural reduction as established on this workload
and the throughput magnitude as provisional.

## Ownership and safety requirements for S146

- Core owns grant, completion, hold release and time observation.
  Keep one-tick retry for a request awaiting grant and point service,
  including failed grant under LOCK. Preserve zero-tick admission,
  short run budgets, READY and CPU prefetch and write-buffer visibility.
  Check 7+1 ticks against an eight-tick occupation and single stepping.
- Board owns row, PIT edge and completion. Keep generic and profile
  refresh separate. Check DeskPro D4's own deadline and CPU hold,
  PC110 and OB300 no-refresh providers and unattached machines.
  A custom attachment can have a refresh query without a deadline.
  Check for changed observation semantics before migrating the decision.
- Keep DMA phase advancing but deny grants over the entire occupied
  interval. At each boundary keep arbitration, PITs, profile, PIC
  refresh, FDC/HDC, FPU and CPU WAIT, RTC, keyboard, PIC delay and
  video in order. Explicitly compare IRQ visibility, media readiness,
  cascade and terminal callbacks when a deadline falls inside a hold.
  Service due now, conservative flags and absolute tick overflow must
  retain priority. Compare trace events with the same observable edges,
  not identical counts of idle calls.
- Port writes, MMIO, external input, reset, attachment replacement,
  clock phase, masked/unmasked requests, DMA grants and completion,
  CPU retirement and provider callbacks can all invalidate future
  deadlines. Keep live selection across those boundaries. Do not
  extrapolate any device's answer from the earlier minimum.
- Run actual component regressions, matched non-feedback work and
  standard-speed release checks on the three target machines before
  shipping. No production, media, public API or artifact changes in S145.

## Measurement key

In the JSON, mark holds count, hex PC, tick, thread cycles, elapsed ms,
hex hash, thread CPU in 100 ns, slices, queries, conservative, immediate,
positive and splits. Span rows hold count, raw sum and trimmed sum for
round, CPU, deadline, arbitration, before, internal, after, slice and
empty. Owner rows hold wins, one-tick wins, splits and exact end ties
for none, hold, video, PIT, RTC, DMA, FDC, HDC, profile, keyboard, PIC,
XT, Core and forced. Lean rows hold thread cycles, elapsed ms and
checkpoint digest. Private probes exited at their endpoint. No native
Console, desktop, RDP or full release qualification in this step.
