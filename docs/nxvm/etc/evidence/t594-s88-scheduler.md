# T594 S88 - PC110 scheduler and 8042 serial work

Baseline 636b38e98. [Private variants, hashes and results](t594-s88-scheduler.json).
Use the S83 prep.py with matrix.py and trials.py from S75 in a new
build/t594-s88. Run probe.py, controller.py, combo.py and archive.py
in sequence from the root with the cached Release graphs. Replace the
two profiled objects without feedback. No production or user asset edit.

## Firmware work

Use a private desktop and copies of the default DSTN inputs. Each interval
ends just before the next CPU refresh after 262,144 calls. The 134 S81
checkpoints end at 35,127,296 calls, tick 220,580,144 and PC FC852.
They exclude the final tail to the visible Starting PC DOS frame. Compare
the same tick and PC in each interval and use the machine thread's cycle
counter, excluding file output. The trace builds also carry S87 wait.

| Count to checkpoint 134 | Both widths |
| --- | ---: |
| Scheduler slices | 35,900,522 |
| Over one tick, invoking deadline selection | 22,408,382 |
| Shortened by selection | 745,892 |
| Board deadline calls | 22,408,382 |
| Coherent primary PIT projection ahead | 21,409,922 |
| DMA pending at board deadline | 0 |
| Nonzero primary PIT advances | 7,462,532 |
| Nonzero RTC advances | 219,029 |
| Nonzero keyboard clock advances | 35,900,522 |

The trace columns after thread cycles are slices, queries, shortened
slices, short and long samples, empty interval sum, then five pairs of
short and long interval sums, nonzero primary PIT, RTC, KBC and VADP,
board queries, DMA pending, PIT projection hit and one unused zero.

Sample every 521st slice. Subtract the checkpoint's mean empty timestamp
interval from each phase mean. Report the median across checkpoints with
at least 50 samples of the given length, 114 for short and 134 for long.
Host timestamp units. Do not add these medians to estimate elapsed time.

| Host and remaining ticks | Refresh and deadline | Arbitration | Board before | Core internal | Board after |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 one | 11.7 | 86.5 | 80.6 | 24.6 | 89.6 |
| x64 multiple | 250.7 | 121.3 | 132.6 | 28.2 | 99.1 |
| x86 one | 17.0 | 97.2 | 122.5 | 19.7 | 137.0 |
| x86 multiple | 319.4 | 127.3 | 167.1 | 21.1 | 146.4 |

The first interval includes the refresh hold check. The second starts
with slice length and guest tick assignment. These are instrumented
estimates with sample overhead and outliers. Longer steps do different
work. The deadline phase is the largest measured phase for those steps.
A rare split does not prove a deadline can be omitted. Prior PIT/RTC
zero-tick board guards had adverse x86 evidence in the
[candidate review](t594-candidate-disposition.md). Keep rational phases,
PIT invalidation, trace delivery and callback order. Retain DMA arbitration
even when the observed deadline did not have a request. No blanket cache.

## Local reduction

The controller has three private remaining times set from unsigned
32-bit durations or zero. Each only decreases until reloaded. Compare
the full 64-bit elapsed value first. Subtraction only runs below the
remaining value, so narrowing its operand is exact. Keep wide elapsed
time for keyboard advancement and public deadline outputs.

A partial serial delay remains positive and drain would return immediately.
With zero delay and an empty serial queue, drain also returns before any
endpoint access. Skip just that work. On expiry clear even if the last
byte was already consumed. On a queued byte with no delay still attempt
delivery, including a zero-time call. Continue through delayed replies,
BAT and repeat handling in all cases. Preserve the separate post-dequeue
drain because intervening work may change eligibility.

The existing controller contract ran with both matched private layouts.
Per width and variant 32,928 combinations compare selected counters,
timers, FIFO, output, observation and deadline results over pulse,
serial and response timer seeds, FIFO, pending and queue combinations
and elapsed through UINT64_MAX. All output digests agreed. Synthetic
states exercise the arithmetic and ordering, without claiming all are
reachable. Ten million idle calls per sample, median of four thread
cycle means per arm.

| Width | Controller bytes old / new | Idle cycles old / new |
| --- | ---: | ---: |
| x64 | 600 / 576 | 34.46 / 32.69 |
| x86 | 544 / 520 | 34.03 / 32.38 |

## Combined receiving before feedback

| Arm | x64 thread Gcycles / DOS s | x86 thread Gcycles / DOS s |
| --- | ---: | ---: |
| Trace with S87 | 45.385 / 26.221 | 58.589 / 31.855 |
| Plain first | 46.559 / 27.468 | 57.594 / 31.612 |
| S87 wait | 45.999 / 25.184 | 60.438 / 32.504 |
| S87 and controller counters | 44.272 / 24.125 | 57.135 / 30.951 |
| Plain second | 43.443 / 23.187 | 59.287 / 33.385 |

The two controller counters in the combined probe count initial serial
checks and cases with zero remaining time and no queued byte at that
point. Both counted 35,900,542 on each width. That includes 20 advances
outside the regular post-clock call count. Status, command and dequeue
paths can perform zero-time advances. The probe does not assign the 20
to individual callers. Retain all non-serial controller work.

All ten launches matched all 134 tick and PC markers, then the DOS frame
67ceedb2, pause, resume, exit and unchanged original inputs. Each width
used the same pinned child placement. The trace and combined arms include
extra counters and host sampling. The x64 combined time is between
controls. The x86 combined time is below both controls. Too few runs to
distinguish a stable startup gain. No interactive desktop or pen timing
in this step.

Select the exact controller patch and S87 wait-only clear for S89 on
the strength of smaller state, fewer redundant operations and preserved
guest work. Verify their recorded source hashes, update both manifests
and qualify all sixteen receiving releases. No public layout, callback,
deadline algorithm or guest timing model changes.
