# T594 S73 CPU cache range invalidation

Base ae41a03a0. [Scripts, patch and observations](t594-s73-range.json)
use the S68 scratch compiler and private PC110 observer without PGO.
The instrumented x64 run reached DOS at 23,817 ms (67ceedb2) and the
pen screen at 42,268 ms (68a22286). Lifecycle and original input
hashes passed. Concurrent work makes these times unsuitable for speed
comparisons. The candidate ran only in the differential harness.

## Work between rounds 8,388,608 and 16,252,928

Subtract the first two cumulative rows. After the round count each
group records calls and the histogram of sets with zero through four
valid ways. Groups cover short ranges, 64 KiB from 30000h with SMM
active then inactive, and other wide ranges. Only the two SMM groups
changed, each by 26,553 calls with 2,681,853 empty, 690,378 single
and 26,553 double entries. Skipping empty sets removes 21,454,824
of 27,190,272 source tag comparisons. All 6,797,568 sets still need a
mask test. Complexity and storage bounds stay unchanged.

The last four columns cover 30000h through 3FFFFh. The interval had
13,462,547 normal CPU cache queries, 8,736,075 fill queries,
8,736,075 first-byte route resolutions and no later-byte resolutions.
There is no repeated sixteen-byte route walk to eliminate here.
The PC110 firmware overlay uses raw CPU-only selection before decoded
aliases. Its cache probe refuses this region. A proved page shortcut
in Machine memory.c would bypass priority and visibility checks.
Preserve the overlay, page invalidation, prefetch and pending write
invalidation, DMA snoops and CPU store filtering.

## Selection

Compare the actual bus invalidation and CPU function against six
scratch variants on both widths. Each matched 32,768 deterministic
full contexts per width, including mask and tag collisions, address
limits, short and wide ranges, preview and queued writes. These reuse
the same vectors. The ABBA mean elapsed milliseconds below cover
400,000 wide invalidations with nonmatching tags. Short controls use
16 million calls. All checksums matched.

| Width | Empty | 16 occupied | 128 occupied | Single byte dense | Four bytes empty |
| --- | --- | --- | --- | --- | --- |
| x64 baseline to skip | 189.5 to 50 | 197 to 67.5 | 176 to 174 | 155 to 137 | 166.5 to 146 |
| x86 baseline to skip | 247.5 to 60 | 234.5 to 70.5 | 212.5 to 271.5 | 191 to 225.5 | 239 to 248.5 |

Choose skip (+8/-6) for S75. An empty mask cannot lose more bits.
The short path is unchanged, so its movement illustrates timing
variability. Check the dense x86 penalty against representative work
in integration. Unified loops (range, span, once, tag) changed short
work and incurred dense penalties. Narrowing just wide arithmetic
(wide) raised dense x64 from 133 to 183 ms. Keep existing arithmetic.
No guest speedup claim. Include cache reset and snoop regression
coverage when integrating.
