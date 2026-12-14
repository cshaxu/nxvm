# T594 S153 - Deliver the current video IRQ level

[Raw results](t594-s153-level.json) at 3d74eed60. Research only.

Board-Base advances VADP after PIC delay. Each configured adapter then
calls x86_video_observe_bus just to obtain vertical_interrupt. That call
also evaluates CPU memory disable, graphics and sequencer state. The
producer already knows the pending latch and CRTC 11h bit 5. Compute
the level once on return and retain a single predicate for explicit
bus observations. Do not add a second latch or alter deadline selection.

NXVM and DeskPro use EGA IRQ9. My5160 and My5170 have no connected
vertical IRQ. Board creation requires VADP topology. PC110 and OB300
set display topology NONE and use their own displays. No change to
their event delivery expected. There is one production advance caller.

A successful port write can acknowledge, mask or unmask the interrupt
independent of time. Keep the explicit refresh there and after reset.
Reconfiguration of a configured VADP is rejected. Binding starts with
the PIC source deasserted. PIC reset refreshes existing levels. Preserve
a full level delivery even for zero ticks, including a high latch after
an independently lowered line. Finalization deasserts its lease.
A missing lease may skip reporting only, never raster advancement.

## Fixed work

Private GCC x64 -O3 without LTO or feedback on the tested video and
adapter sources, existing PIC implementation. Same executable contains
both versions in separate chip and adapter translation units. Swap
definition order and repeat. Affinity mask 4. No Machine clock, ROM,
guest boot or desktop. Times do not predict whole-machine gains.

Per order compare 400,000 advances per mode, alternating connection,
configured state, forced source release, latch clear and register mask
at periods 2003, 5501, 1103, 4096 and 3001. Use zero every 251 steps,
otherwise 4294967297 every 271 steps, otherwise index modulo 127.
Compare IRQ source, PIC levels, pending, raster and field phase,
deadline status and distance after each advance. Both orders matched
all 1,200,000 steps. Of 252 line changes, 154 restored a previously
pending high level. This deliberately stresses independent changes,
not an observed frequency on guest hardware. Reject edge-only reporting.

For timing use ticks 0 through 15 repeating for four million calls per
block, ABBA three times. Synthetic unconnected idle, masked EGA and
enabled EGA (360000 dots, blank 320000, clear latch every 16384 calls).
Fields in each row are mode, variant (0 original, 1 level), thread
cycles, raster phase, field phase and slave levels. All final tuples
match per mode. Median thread cycles per call:

| Mode | Order 1 old / new | Order 2 old / new |
| --- | ---: | ---: |
| No line | 26.63 / 17.10 | 26.07 / 15.82 |
| Masked | 29.09 / 18.39 | 28.17 / 18.73 |
| Enabled | 29.74 / 18.94 | 27.73 / 18.54 |

Select current level on the existing advance return for S154. Check
the actual ports, reset and race-free delivery with existing fixtures,
then qualify six standard-speed x64 pairs and both release widths.
