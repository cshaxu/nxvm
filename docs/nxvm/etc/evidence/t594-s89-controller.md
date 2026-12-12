# T594 S89 - CPU wait and 8042 controller delivery

NXVM M5 at cba8a4381. [Release receipts](t594-s89-controller.json).
Reproduce with apply.py and qualify.py in build/t594-s89 from the
repository root using the existing cached graphs. The driver reuses
the S69 command inventory with a fresh profile destination. Run
receipt.py after the four scoped source and binary commits.

## Code review

The CPU consumes a pending wait stall as before and clears the byte
only when set. Entry initialization remains unconditional. The other
three control requests retain their existing implementations. CPU
+1/-1. No scheduling, atomic stop or retirement boundary change.

The 8042 keeps three private countdowns at the width of the values
loaded. Every subtraction compares wide elapsed time with the current
countdown first, so casting the smaller elapsed operand is exact.
A partial serial delay cannot deliver bytes and an empty queue with
no delay cannot start a transfer. Still clear expired delays, offer
queued bytes when elapsed is zero, and run response, BAT and repeat
processing in their original order. No change to keyboard link,
public timing, controller callbacks or platform input. Controller
source +7/-6, private header +3/-3. Two manifests +3/-3 in total.

## Before feedback

Source hashes match the selected [S87 wait clear](t594-s87-retirement.md)
and [S88 controller](t594-s88-scheduler.md). S88 includes both together
on the real PC110 with diagnostic counters and matched all 134 guest
checkpoints on both widths. The 8042 saves 24 bytes per controller and
avoids an idle serial clear and drain attempt. This is a reduction in
work. No claim of proportional end-to-end speedup.

## Qualification

Shared ec7a78332, PC e08d4f51a, MyNES b0a412236, MyRaidenII 9d1396742.
Both stable Ninja/ccache graphs trained fresh feedback. Each verified
497 strict compilation rows. All sixteen deployed files match the PE
width, product, version and deployment hash. Rechecked committed bytes.
All non-executable assets and selected sources retained their hashes.

| Width | Unit | Integration | DOS seconds | Pen seconds |
| --- | ---: | ---: | ---: | ---: |
| x64 | 718/718 | 48/48 | 22.892 | 42.328 |
| x86 | 717/717 | 48/48 | 28.872 | 55.476 |

The first run passed without skips, including the native MyNES Window
test on both hosts. That does not resolve the earlier intermittent failure.
One hidden desktop launch per width used deployed MyPC110 copies on
private inputs. Both reached full DOS frame 67ceedb2 then 640x475 pen
calibration 68a22286, paused, resumed and exited. Times are cumulative
from launch. No interactive RDP or MyOB300 pointer measurement here.
