# T594 S143 - Keyboard endpoint cost

Research at fff206b2e. [Raw cycles per iteration and selected patch](t594-s143-keyboard.json).
[S141](t594-s141-interactions.md) counted 112,627,492 observations
and five distinct transitions including initial assignment before
DeskPro boot sector entry. A snapshot can change synchronously.
Do not infer that only five reads were necessary.

## Method

Private Release GCC -O3, no LTO or profile feedback. Pin x64 to
logical CPU 2 and x86 to 6. Compile the keyboard and controller in
separate translation units. Extract the Board-AT callback with the
same attachment type, rename it observe and compile separately. Run
the existing controller contract before each measurement, including
the existing 1,000 advance observation count, startup BAT, parameter
interleaving, serial and FIFO saturation, repeat and scan set tests.
Use a fresh controller and keyboard for the idle measurements only.
Connect the measured callback to a real Board keyboard pointer in
this quiet interval. No active input, output, IRQ or repeat during
the timed loop. Restore fixture binding before destruction.

A uses the current five-field conversion. B returns the existing
keyboard signals unchanged. C also deletes the LED field from the
private build to test the compact return cost. C cannot ship because
keyboard LED observations are part of the chip contract. A and B
preserve the same 12-byte chip result. The controller callback
returns 8 bytes on A and C and 12 on B.

Run all six permutations of A/B/C twice per width. Rotate the first
loop by round modulo five. Each loop issues 1,500,000 iterations.
QueryThreadCycleTime measures the current thread. Columns in rows
are direct chip getter, indirect Board reader, controller deadline,
advance one tick, then deadline and advance together. The latter
three include Board and keyboard work. The first two sum all five
transport fields with weights 1,1,3,5,7 for ticks, scan set, scanning,
BAT and repeat length. Both deadline loops require no event.
Every run returned checksum 18,000,000 and zero accumulated ticks.
Info arrays hold image hash, callback and chip sizes, iterations,
checksum and tick sum. The fixture and Board source hashes identify
the originals. These are chip loops without a Machine speed setting.
No whole-system, guest clock or desktop timing is inferred.

| Median cycles | Chip | Board incl. chip | Deadline | Advance | Both |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 A | 7.00 | 29.69 | 27.11 | 28.03 | 57.08 |
| x64 B | 7.15 | 10.03 | 19.22 | 18.04 | 33.93 |
| x64 C | 8.00 | 8.84 | 12.94 | 14.62 | 25.93 |
| x86 A | 12.35 | 32.93 | 31.62 | 33.75 | 68.90 |
| x86 B | 12.36 | 15.95 | 25.92 | 24.02 | 46.52 |
| x86 C | 8.82 | 10.55 | 16.78 | 16.12 | 36.50 |

Do not subtract these independent loops as exclusive attribution.
Result consumption and register allocation differ. In both widths B
cost less than A in all 12 Board, advance and combined comparisons.
Deadline was lower in 11 of 12 x64 and 10 of 12 x86 comparisons.
GCC emitted three shifts and three ORs after calling the getter in
the x64 A adapter. B forwards the result without this repacking.
The x86 A adapter also loads and combines stack fields after the
call. B removes this step. This supports eliminating translation,
not caching input or deleting controller policy.

## Selection

Implement B. The keyboard owns scan set, effective scanning, BAT,
LEDs and repeat count and deadline. The controller uses only the
transport subset. Keep all live reads, notably after BAT acceptance,
delayed responses, keyboard command parameters and serial delivery.
Keep the same single callback and existing test observation count.
No added accessor, persistent state, bit packing or new dependency
direction. The controller already uses keyboard translation and the
corpus explicitly permits this edge. Change its existing CMake link
from PRIVATE to PUBLIC because the interface now names that type.

The proposed patch passes git apply --check. It changes the callback
return ABI and removes the duplicate controller type, requiring a
coordinated rebuild. Only Board-AT and the contract fixture supply
the callback in this tree. The private compile exercised the type
change and equivalent bodies. The selected include placement and
CMake propagation still need real build qualification. Patch estimate
+13/-33 in five files before manifests. No production files changed
in this study. Next verify the real boot endpoint before feedback
then release and measure standard-speed Setup including both orders
on DeskPro. No App, full-suite or interactive verification here.
