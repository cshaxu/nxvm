# T594 S172 worker intervals and prior builds

[Raw counts, digests and prior pairs](t594-s172-spans.json).
Use [P1](t594-s172-pairs.md) for release experience and
[P2](t594-s172-input.md) for the separate DOS and input measurements.

## Disjoint intervals

One diagnostic per plain x64 link. Reuse P1 objects and library order,
adding GNU link wrappers in ignored scratch only. Same Standard speed,
overlays, CMOS and supervision. Observe the first Machine run thread.
Read QPC on wrapper entry and return, charge the previous category,
then switch to the child or restore the parent. Start at first run,
end at last observed boundary. Include the P1 console echo dwell or
Window pause and resume inside that interval where applicable.
Read thread kernel plus user time at first run and via a retained thread
handle at exit. This includes shutdown after the last boundary. It has
100 ns units and coarser accounting granularity. Per-thread wall spans
sum exactly to the 10 MHz QPC interval. Nesting returned to zero on
every link. No time from other threads is added to the span sum.

| Link | Worker interval s | Thread CPU s | Machine residual % | In VP % | Display % | Pacing % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| AT Soft | 2.626 | 2.547 | 94.51 | N/A | 1.35 | 0.45 |
| AT WHP | 2.344 | 2.297 | 35.37 | 61.38 | 0.06 | 0.01 |
| OB300 Soft | 59.948 | 59.188 | 92.75 | N/A | 2.40 | 0.99 |
| OB300 WHP | 35.106 | 34.547 | 23.67 | 60.93 | 0.29 | 0.03 |
| PC110 Soft | 41.117 | 40.484 | 94.99 | N/A | 1.30 | 0.61 |
| PC110 WHP | 33.634 | 33.047 | 19.94 | 63.69 | 0.21 | 0.03 |

Display covers worker publication including checks that return early.
It excludes independent host presentation. Pacing covers the call,
including checking whether to wait. The Machine residual excludes
wrapped children and includes internal device, timer and scheduling
work, plus Soft execution or WHP preparation and completion. Outside
covers gaps between outer calls. No wrapped waiting advance or dirty
bitmap call recorded. This cannot rule out other waits or memory costs.
The VP wall interval includes host scheduling. No native instruction
count. The Soft executed field is the sum of successful run results.

| VP exit | AT | OB300 | PC110 |
| --- | ---: | ---: | ---: |
| Port | 28363 | 1808538 | 2234915 |
| Memory | 463 | 235325 | 91838 |
| Interrupt window | 12 | 421 | 64 |
| Exception | 0 | 0 | 641 |
| Cancel | 138 | 330 | 45 |
| Total | 28976 | 2044614 | 2327503 |

Each port and memory exit matched one corresponding emulation call
by count. The SDK reason values are recorded in hex. PC110 exception
exits use the management return path in whp_complete_exit. They
cannot be counted as 641 guest faults. For OB300 the exclusive MMIO
helper took 6.63 percent and the port helper 2.19 percent despite far
more port exits. Map and unmap took 3.94 percent together. For PC110
the respective shares were 3.69, 3.01 and 4.94 percent, with register
writes another 3.19 percent. These are measured call costs, excluding
nested port map, mapping and register operations. They omit inline
work and cannot estimate the gain from eliminating exits.

Diagnostic endpoint versus P1 uninstrumented median in percent,
Soft then WHP, was +3.54/-2.72 AT, -14.11/-1.37 OB300 and
-13.59/-1.18 PC110. Host variation and timing effects prevent
using this comparison as an overhead correction. Keep the detailed
spans separate from release performance. Counter calibration, finer
device attribution and matched workload controls remain open.

## Previous qualified releases

Read prior blobs from 297903355. Verify SHA-256 against Git and compare
current deployed bytes under the same P1 harness. Each pair array in
the receipt stores prior then current. Warm up current then prior.
Alternate prior first, current first, prior first. Preserve all measured
runs. Confirm equal non-executable inputs per pair and AC power.
Times are medians in ms. Percentages compare current to prior per pair.

| Checkpoint | Prior | Current | Changes in order, percent |
| --- | ---: | ---: | --- |
| AT Soft prompt | 1328 | 1266 | -4.74, -6.84, -2.39 |
| AT WHP prompt | 1125 | 1172 | 0.00, +8.72, +1.28 |
| OB300 Soft complete Main | 51720 | 50325 | -2.74, -2.03, +9.80 |
| PC110 Soft Digitizer | 37479 | 38346 | +9.20, +1.38, +1.76 |

AT WHP echo medians were 31 and 62 ms with the coarse probe. Keep
that and the slower prompt under review. OB300 Soft Program Manager
medians were 37882 and 37872 ms. Its last run was slower at both
checkpoints. PC110 Soft DOS medians were 20348 and 20946. All three
pairs were slower at both checkpoints. Preserve prescribed timing and
investigate the host cost separately. No claim of unchanged speed.
The old PC110 default was DSTN and created a zero-byte TFT placeholder.
The first attempted warm-up failed the current no-TFT-file assertion.
Repeat both sides with the old link alone required to create an empty
placeholder while preserving the independent host seed. The current
link still produced no TFT file. All accepted boots reached the two
DSTN screens without setup keys. No previous PC110 WHP release existed.
The prior OB300 WHP preview never qualified. Neither supplies a
previous production baseline.
