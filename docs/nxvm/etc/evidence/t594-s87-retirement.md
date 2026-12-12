# T594 S87 - Pending retirement and idle request writes

Base 37e5245f9. [Probe sources, disassembly excerpts and raw data](t594-s87-retirement.json).
Private variants only. The published binaries remain S86.

## Where the second visit goes

The [S83 loops](t594-s83-polling.md) still match on both widths.
In every sampled 486SX case 300,002 refreshes caused 600,004 Machine
loop entries and 300,002 pending visits. The Am386SXLV controls used
300,002 entries and no pending visits. The zero maximum instruction
bound sends SX through begin_retirement_wait even without external wait
ticks. The subsequent visit checks shutdown, debug pause, stop, reset,
refresh and hold. The pending path also handles READY, external wait,
partial tick budgets and event-only rounds. A callback during execution
may have changed these conditions. Keep their priority and sampling points.
The second visit does not run the instruction a second time.

Sample every 127th refresh after setup. For each of five phase runs
and five SX loops, sum across the three instruction positions and
divide by sample count. The table shows medians of 25 means in host
timestamp units with the empty interval shown separately.

| Width | Empty | After refresh to pending | Re-entry to pending branch | Pending checks to event split | Through retirement publication |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 | 77.79 | 95.01 | 87.36 | 82.71 | 120.30 |
| x86 | 78.04 | 101.11 | 92.02 | 92.15 | 140.93 |

The last interval includes the retirement checks, clock publication
and return to retirement_complete. Timestamps and sample bookkeeping
disturb these short regions. Individual means include large outliers.
The control re-entry is relatively small in this neutral fixture.
Actual board callbacks and device time can differ. Doubling loop
entries does not establish a twofold speed opportunity.

## Same guest work, no feedback

Recover matrix.py and workload.c from S83 in a fresh build/t594-s87.
Use prep.py then measure.py, narrow.py --resume, factor.py --resume,
check.py, process.py and archive.py from the repository root. The two
resume calls reuse the immediately preceding binaries by name. A first
setup guard rejected an ambiguous source substitution before any results.
The corrected script matches the full clear assignment. Reuse plain
and phase builds only where their source is unchanged. Keep the stable
Ninja graphs. The two feedback objects are replaced by their unprofiled
counterparts and probes run with child affinity mask 4.

Each executable checks all ten S83 results including executed count,
ticks, PC, EAX, EDX and port count and digest. Each width also matched
the four extracted consumers on null and 256 field values each, full
context bytes and repeated consumption. Out-of-domain values exercise
the implementation only. Source checks cover wait, debug, stop and
reset. Preserve hard reset priority and the separate atomic stop request.

Median thread cycles per instruction, four runs of five loops per
profile in the factorial comparison. The order reverses and rotates.

| Width and guest | Base | Reset only | Wait only | Both |
| --- | ---: | ---: | ---: | ---: |
| x64 Am386SXLV | 352.5 | 357.2 | 330.7 | 353.4 |
| x64 486SX | 336.9 | 323.3 | 319.3 | 327.5 |
| x86 Am386SXLV | 488.5 | 517.5 | 485.3 | 483.0 |
| x86 486SX | 487.1 | 492.3 | 468.5 | 493.2 |

The earlier combined comparison moved x64 Am386SXLV from 323.0 to
344.1, SX from 297.8 to 307.4. Isolation matters. Even identical plain
executables varied substantially across batches.

An independent ABBA and BAAB process check used identical EXEs and
ten guest cases per launch. Median process cycles in millions changed
from 1,336.5 to 1,404.6 on x64 and 2,012.8 to 1,979.7 on x86 with
only wait guarded. The x64 wait variant spanned 1,223.2 to 1,608.0.
Its thread subtotal spanned 1,174.5 to 1,559.4. Even with equal guest
work and placement the spread is mostly inside the measured execution
interval. This can account for variation without different instruction
counts. It does not establish the cause of the S86 PC110 spread. The
900 checked case executions include this control. No new boot run.

## Disposition

- Leave Debug and stop alone. In the S86 released PC110 Machine run
  function and both plain probe binaries the zero cases already skip
  stores. No change to request arbitration.
- Keep the existing reset clear. The guarded version changes code
  layout and removes a store but had mixed receiving including two
  slower x86 medians. Its condition also needs an enum check. No
  consistent advantage for combining it with wait.
- Select only the wait clear in cpu.c for the next combined release.
  Replace the unconditional clear in consume_wait_stall with
  `if (stalled) context->instruction_wait_stall = LIB_FALSE;`.
  The input already feeds a branch. Both plain probes and PC110 releases
  load then clear the byte before testing. Both wait probes branch
  around the clear for zero. This saves one store per ordinary completed
  refresh without changing return values, field ownership or order.
  Keep the unconditional initialization at refresh entry. Use wait_hash
  from the record, not the two-edit diagnostic patch. Existing lifecycle,
  WAIT, shutdown and partial-retirement tests remain required.
- Next inspect the elapsed-time and attachment path under fixed work,
  including costs absent from the neutral model. Keep the wait change
  in the combined comparison. No standalone speedup, production edit,
  release replacement or complete test suite is claimed here.
