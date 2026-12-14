# T594 S162 - Preview and rational clock experiments

[Trial counts, hashes and candidate source](t594-s162-preview-clock.json).
Baseline 8dfdb6379. Temporary x64 GCC -O3 experiments without profile
feedback. Direct CPU and clock tests, no whole-machine speed setting,
published binaries or guest media involved.

## Preview

Move only the refill into a private function. A reserves 0x43c8
bytes and probes the stack immediately. B reserves 72 bytes plus saved
registers at entry and tail jumps to the large frame when needed.
The fallback still pays for local setup and adds a control transfer
after the register restores. This reproduces the trade-off from
[S151](t594-s151-preview.md) in the current x64 layout.

Four direct CPU tests per arm passed (bus, exception delivery, cache,
TLB). Across 286, 386, 486SX and V30, exercise all 256 first bytes,
retained lengths 0 through 6, expected address match or mismatch and
success or failed bus transfer. All 28672 output records matched
bytewise including 9776 unavailable outcomes. Compared success,
availability, byte and component counts, observation count and last
address. Checked fixture unchanged except for those read observations.

QueryThreadCycleTime medians. Separate processes first indicated
-20.9% on retained IN and +16.0% with empty prefetch. To reduce
placement and scheduling confounds, link the same two instruction
objects in both orders with renamed external B symbols. In one
process alternate ABBA, 24 samples per arm across orders, 250000
calls each. Cost changed -24.1% retained, -3.1% mismatched expected
address, +6.5% empty and -0.8% extension. Repeat with 262144 calls
each and a fixed shuffled sequence based on S151 frequencies. Count
all additional reads as separate extension cases for this conservative
approximation. Synthetic IN versus NOP data, not replay of guest bytes.

| Mix | A cycles | B cycles |
| --- | ---: | ---: |
| My5170 proportions | 285.85 | 297.25 |
| DeskPro proportions | 241.58 | 241.37 |
| Empty only | 277.80 | 287.48 |

Reject B (+24/-18). It shifts stack allocation later but retains the
large context and imposes extra entry work on the common refill path.
No repeatable mixed benefit to justify that complexity. A future
change would need a smaller actual fetch context or a different
shared operation, not another rearrangement of the same split.

## Clock

Use two million deterministic inputs per candidate against unsigned
128-bit product plus phase, checking both quotient modulo 2^64 and
phase. Includes zero denominator, identity, nonzero phase, maximum
values and the 32-bit transition. Also check null and unchanged
ratio/reset fields. All passed. No change to inverse or reset.

B extracts whole periods first for large elapsed values, then carries
a whole-period accumulator through the ordinary path. C keeps two
separate thresholds with B's accumulator. B saves work for variable
PIT ratios but the isolated 1:4 case regressed 46.4%. C still costs
15.8% more for 256:125000. D keeps wide decomposition away from
ordinary intervals, combines zero and one tick using a single bound
and reuses a wide product instead of decomposing elapsed again.
A 32-bit interval times a 32-bit numerator plus any 32-bit phase fits
in 64 bits. Below twice the denominator, one comparison determines
both quotient and subtraction. For a larger interval the original
whole and remainder calculation stays exact.

Rotate A/B/D in two link orders, twelve samples per arm and mix.
Each sample uses 500000 intervals over five domains with equal
aggregate ticks and final phase sum checked. Synthetic intervals
1 to 5 or 1 to 24. DeskPro ratios use 1:4, 715909:9600000,
256:125000 and two identities. The other two use three identities
plus 1193182 and 32768 over the respective source frequency.
These are arithmetic workloads, not measured device call sequences.

| Mix | Median thread cycles per conversion A / B / D |
| --- | --- |
| DeskPro short | 13.07 / 11.17 / 11.98 |
| DeskPro wider | 13.93 / 13.84 / 12.91 |
| 20 MHz short | 9.33 / 9.35 / 8.99 |
| 20 MHz wider | 11.78 / 10.14 / 9.35 |
| 33 MHz short | 8.59 / 8.63 / 8.51 |
| 33 MHz wider | 10.71 / 9.21 / 9.76 |

Select D (+14/-16) for production qualification. One formula owner,
no cache or layout change. No claim for every individual ratio.
Require six standard-speed x64 pairs, both builds and unit suites
and x64 integrations before delivery.
