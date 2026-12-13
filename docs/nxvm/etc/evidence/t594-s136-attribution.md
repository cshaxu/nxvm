# T594 S136 - DeskPro x86 fixed-work timer attribution

[Receipts](t594-s136-attribution.json). Research only against 31ab8053a.
[S135](t594-s135-timers.md) took 4.969 s longer to stable Setup in two
x86 pairs. Only 1.6485 s of that difference was charged as process CPU
time. This study separates the two code changes from where they link.

## Matched intervals

Use the S134 private integration session, verified overlay copies,
standard speed confirmed before every start, x86 logical processor 6,
GCC -O3 with both profiled units rebuilt without feedback. The first
scratch link had duplicate DMA and PIC names. Rename all exposed
functions in each private board copy before linking. No product edits.

Link PIT and board translation units from 457370727 and 31ab8053a
together. At each 65,536-refresh boundary select the PIT advance and
rising/falling gate implementation with bit 0 and the board after-advance
implementation with bit 1. Unchanged functions stay in the current
copy. No guest reset at block boundaries. Rotate masks within groups
of four blocks with a deterministic offset and XOR with the run ID,
in order 0, 3, 1, 2. Each of 639 intervals runs once with each mask.
All four passes must agree on boundary PC, refresh count, guest ticks,
rolling hash and cumulative PIT and after-advance call counts.
Compare worker cycles by differencing QueryThreadCycleTime at block
boundaries. Independently time every 251st call in each bracket via
RDTSCP including dispatch. The after bracket includes other devices.

All four passes match through 41,855,658 refreshes, PC 7C00h, guest
tick 292,192,777 and hash 35c50eb4849b55ed. Each reconstructed arm
covers 62,061,721 PIT and 66,639,740 after-advance calls. Times below
sum matched blocks across runs and are not individual launches.

| New code enabled | Worker cycles, billions | Sum of block ms |
| --- | ---: | ---: |
| Neither | 157.400 | 91638 |
| PIT only | 156.824 | 91550 |
| RTC guard only | 156.921 | 90299 |
| Both | 155.281 | 90856 |

Across both settings of the other bit, worker cycles fall 0.705%
with PIT and 0.643% with RTC. The respective sampled spans fall
11.622% and 10.902%. The combined worker difference is -1.346%.
Splitting at blocks 290 and 455 (approximately first and last memory
count from S131), both versus neither is -1.079%, -1.017%, -1.988%.
The direct benefits are small at whole-machine scale. Sampled spans
also vary with the other bit. Do not add these observations together
or extrapolate from preboot to full Setup.

Receipt sums by mask contain worker cycles, wall ms, PIT samples
summed in timestamp units, after samples summed in timestamp units
and the two call counts. Contrasts report aggregate percent, median
per-block percent and count of improved blocks. Combined compares
mask 3 to mask 0 on the first four columns.

## Layout control

Verify released DeskPro A and B hashes, then inspect GNU objdump
symbols. For x86 the scheduler and Machine run entry points do not
move. PIT advance shrinks from 4368 to 3584 bytes between symbols.
ExecIns shifts from 0x4fd520 to 0x4fd220 with the same 10000-byte
span and normalized disassembly fingerprint. Normalize instruction
addresses and symbolic targets only. This does not measure CPU cache
misses. The x64 ExecIns shift is 448 bytes and the fingerprints differ.

Build three separate non-PGO Machine images without the alternating
dispatcher or sampled timing. A and B use old and new production code.
C uses B with 768 additional unexecuted bytes after the two changed
objects. Verify Machine run and after-advance addresses match across
images, B and C PIT entries match and C restores A's CPU refresh
address. This isolates a group of downstream placements, not just
one function. No padding belongs in the product. Run ABCCBA serially
to 18,874,368 refreshes, before the first memory count.

All six controls reach PC ff5c8 at tick 137384090 with hash
e0791627d89caa72. Worker cycles in billions, in chronological order
within each image, with elapsed ms in the last column.

| Image | First | Second | Elapsed ms |
| --- | ---: | ---: | ---: |
| A | 72.162 | 66.995 | 37203 / 35422 |
| B | 69.678 | 63.909 | 36562 / 34594 |
| C | 70.157 | 64.016 | 36828 / 33328 |

B versus A averages -4.00% in cycles and -2.02% elapsed.
C versus A averages -3.58% and -3.40%. Restoring the group placement
does not erase the worker improvement. The difference between
B and C is smaller than the spread within each arm. These non-LTO
controls do not reproduce the full release link.

## Extended control

Link cached CPU and memory objects with the S135 x86 feedback
digests verified, without link-time optimization. Keep the same
within-image block design with run order 2, 1, 3, 0 but remove all
per-call timestamp probes. Their four counters now read zero by
construction. Capture the Machine presentation every 8 ms and require
the Enter instruction before stopping at 58,195,968 refreshes. No
keyboard event, window or CLI observer. The 639-block initial span
ends at 41,877,504, 21,846 refreshes past the first boot PC.

## Limits and next control

Two attempts with initial XOR 0 exited 0xC0000005 after the speed
check and before any endpoint output. The first three successful
masks did not show this. No stack was captured at failure. The first
debugger invocation left no transcript. A second captured normal
inferior exit. A subsequent plain run with the same executable hash
and argument completed. Keep both failures in the receipt. They are
not passing observations. A mask ID selects a rotation, not old or new
code for an entire run. No evidence ties this to a particular timer
implementation or proves a released product crash.

Among the completed unmonitored runs, all 888 block boundaries match.
PC fdf51, tick 399267571 and hash 18675d34bde680e1 at stop. Both
changes together use 194.650 versus 197.533 billion worker cycles
(-1.459%). The final 249 blocks alone show -1.177%. Substituting
the debugger observation only as a sensitivity check gives -1.861%
over all blocks. These are conditional samples, not reliability
qualification. Do not credit them as an end-to-end improvement.

Direct service and the independent layout controls did not reproduce
the S135 regression. Keep that release measurement as observed. The
remaining difference between these controls and a user run includes
full LTO, actual Console delivery, process versus worker costs and host
scheduling. Do not change the timer implementation or insert padding
based on those observations. Prioritize isolating the private probe
exception before further optimization or release. Reproduce from
the verified x86 Machine graph with the ordinary frame reader at 8 ms,
no input, masks 2/1/3/0 and the same 888-block stop. Compare an
unmodified production timer path with the dual-object harness. Require
location evidence before attributing a product defect.

Research only. No production, public API or artifact change. No new
full suite, real desktop or RDP qualification. No changes to shared
repositories, guest media or user configuration.
