# T594 S141 - Scheduler interaction budget

Research at d58320701. [Measurements and candidate](t594-s141-interactions.json).
Serial hidden runs, standard speed read back before every start,
[S106](t594-s106-setup.json) private hashed overlays only.

## My5170 control

Recheck the [S140](t594-s140-geometry.md) release anomaly before further
attribution. A and B are identical to the earlier deployed x64 images
(verified against their S135 and S140 hashes). Use the same hidden
Console, stable Welcome for one second, one Enter to defaults and pause.
Alternate logical CPU and version, then reverse the entire order so each
cell has the same mean run position. Each key encodes CPU, arm and index.
Mark tuples hold elapsed ms, process cycles and CPU ms at that text.

| CPU | A stable seconds | B stable seconds | A / B mean CPU seconds at prompt |
| --- | --- | --- | --- |
| 2 | 19.047, 19.719 | 25.672, 20.640 | 18.594 / 21.321 |
| 6 | 27.141, 25.468 | 23.907, 22.360 | 24.336 / 22.625 |

At CPU 2 the mean elapsed difference is +3.773 s. At CPU 6 it is
-3.171 s. Equal-weight means are 22.844 s A and 23.145 s B.
No doubling here. The first S140 mask-4 pair spent much more time
outside process CPU accounting. This control also shows substantial
variation in charged cycles across placements with the same image.
The earlier penalty is real as observed but not a repeatable factor
of two from B. There is no corresponding proof of a general win.
Host contention, frequency, link layout and guest-path variation are
not separated by this sample. Keep raw rows, never compare the best
of one batch to a different batch.

## Per-event cost

Follow the S139 private non-feedback Machine method from first CPU
refresh to linear 7C00h. Pin x86 to logical processor 6, x64 to 2.
Count board pending queries from deadline selection and arbitration.
For every query compare the candidate with the live two-controller
reference. Count the 8042 endpoint snapshot assignments, including
BAT re-reads, excluding the inline delayed-response predicate. Compare
scan set, effective scanning, BAT, repeat bytes and ticks against the
preceding sample (initial all-zero value).

Both widths reach the same 41,855,658 refreshes, tick 292,192,777
and sampled PC/tick hash 35c50eb4849b55ed. Same counts on both.
Instrumented run times are not performance comparisons.

| Board observation | Count |
| --- | ---: |
| DMA queries | 111729752 |
| Positive | 38091 |
| Proven idle | 111691661 |
| Cascade updates | 7740 |
| Successful service steps including grants | 5120 |
| DRQ writes | 2162 |
| Controller writes | 458 |
| Keyboard snapshots | 112627492 |
| Changed snapshots including first | 5 |
| BAT ready | 6268 |
| Repeat present | 0 |
| Scanning | 112627139 |
| Serial queued on observation | 0 |
| Keyboard deadline queries | 45987724 |

DMA and keyboard lines in the receipt follow table order. The 8042
deadline and advance paths need current keyboard input. The reading
depends on commands, parameter state, reset, BAT consumption, host
keys and typematic countdown. Some inputs can change synchronously
during a reply. Do not copy an idle result across these boundaries.
Similarly DMA clock advancement and refresh arbitration precede
service. A deadline query cannot substitute for a later request.
Retain device ordering and all clock, HOLD, grant and service calls.

## Selected for S142

There were about 14,435 pending queries per cascade update. Reuse
the Board's existing cascade maintenance on register writes, request
changes and successful service steps. A private boolean in primary
controller data defaults to false (unknown) at allocation and reset.
Only prove idle when primary does not request service and the secondary
is absent or has neither an active channel nor requests. Reuse the
existing primary enabled/request/grant expression, including an
active primary after secondary master clear. Any uncertainty uses the
unchanged live predicate. This avoids reading controller signals in
99.966% of these observations. Extra update work includes reading the
secondary signals when primary is quiet. No asymptotic claim for a
single query and no change to the number of scheduler visits.

Port reads consume terminal flags and toggle register byte selection,
not DRQ, masks, modes or grants. Page writes only affect addressing.
Terminate sets EOP, with release during service. Grant establishment
has no intervening external callback before cascade update. Active
transfers can invoke providers, so cache no positive answer. Release
and masking during terminal callbacks can only remove service unless
a provider changes DRQ, which already updates cascade. The contract
excludes recursive advance, reset and destruction. No assumption
that a disabled secondary or masked cascade cancels a primary grant.
See [S48](t594-s48-idle-device-service.md).

Run the existing channel fixture with a private differential predicate,
then 4,096 deterministic trials per controller count (one and two),
channel 2, varied modes and counts, twenty one-tick advances each.
Exercise register writes during service, including mask and master
clear, callback request deassertion, reassertion and termination.
Each width recorded 268,235 comparisons including 268,231 additional
checks, 15,159 callbacks and 6,217 terminal callbacks. No differences
there or in the real DeskPro observations. This is sampled coverage,
not proof of every legal register sequence. Proposed +14/-4 in private
DMA bus source and header. No release or full test run in this
research step. Recheck non-feedback matched work, board contracts
and published receivers during implementation. No Window or RDP test.
