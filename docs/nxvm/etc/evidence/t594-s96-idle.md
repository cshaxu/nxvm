# T594 S96 - Idle board dispatch during Windows startup

Baseline 199452faa. [Summary and digests](t594-s96-idle.json).
This measures scheduler demand with no mouse input. It cannot validate
physical sensitivity or replace the [motion tests](t594-s95-arm.md).

## Original hardware cross-check requested by the owner

[HP US6476795](https://patents.google.com/patent/US6476795) identifies
the OmniBook 300 paw and points to [HP US5428355A](https://patents.google.com/patent/US5428355A/en).
The latter's driver initialization, calibration and coordinate transform
describe 12-bit radial and angular counters. One radial period is 40.96 mm
over 4096 counts. The nominal screen mapping area is one inch by three
quarters of an inch, represented as 2560 by 1920 working units. Treat
these as nominal values. Physical travel, projection and sensitivity
are distinct. See also the [shared part number and diagnostics](t594-s92-input.md).

The patent embodiment gives 5847 angular counts per radian. S95 uses
5157 from the supplied driver calculation. Retain the shipping software
as the projection target. Neither number proves the exact encoder
constant of the owner's physical unit. Four working units per normalized
640 by 480 input pixel follows from the nominal plane if the host span
represents one working span. The mapping of a host input unit to physical
travel remains policy. No HP specification for host acceleration follows
from those figures. Keep the earlier independent per-axis gains removed.

## Fixture and comparison

The first x64 run failed with EBUSY opening native-frame.bin. The native
probe announced the frame through unbuffered stdout before closing its
exclusive writer. The JS consumer could read immediately. Announce success
only after successful close and local cleanup. No retry. Exclude this
partial boot. Rebuilt the native fixture and passed the App board and
repository data checks on both widths.

Used isolated desktops and copies of the same System Card, C disk, CMOS
and INI. Recompiled CPU instructions and memory without profile use and
linked private counters into Machine, scheduler, Board advance, Board
deadline and the App board. The same private executable per width ran
with the normal binding and with just its two optional timing callbacks
nulled at setup. The latter is invalid for merged strokes. Never deploy it.
Ran x64 active then off, x86 off then active, no concurrent boots.

Sample at entry and then every 262144 executor refreshes. Record cumulative refresh count, elapsed guest tick,
linear PC and delta of QueryThreadCycleTime excluding the trace write.
Reset these interval counters after each record, in order:

- Profile deadline calls, calls with motion pending, profile advances,
  advances with motion pending.
- Primary PIT calls and nonzero inputs, RTC calls and nonzero inputs,
  FDC and HDC Board advance calls.
- Board deadline queries, DMA pending, PIT channel zero projected ahead
  at the current advance tick, scheduler slices, shortened slices.

Compare the longest common prefix of count, tick, PC and counters 4
through 14 inclusive. The key digest covers those integer arrays as
compact JSON. Checkpoints do not compare every instruction or the
partial tail. Require the original Program Manager region CRC 302f07c5,
pause, resume, exit and unchanged input hashes on every completed boot.

## Decision

All four runs matched 380 complete blocks, 99,614,720 refreshes ending
at tick 555,328,830. The bound profile saw 104,326,515 deadline calls
and 105,655,391 advances with zero pending motion. Disabling the pair
increased x64 thread cycles by 0.54% and reduced x86 cycles by 1.26%
over that prefix. All 381 x64 blocks and 380 x86 blocks matched within
each pair. The same 105,655,391 Board HDC advances occurred across
the common prefix of each run.

One pair per width with counter writes in the active callbacks cannot
isolate dispatch cost or establish a throughput win. Keep the existing
optional callbacks. Do not add a second scheduler or drop pending
motion delivery. Do not repeat the [rejected zero-tick guards](t594-candidate-disposition.md)
based on frequency alone.

Next investigate the configured HDC on the common path. Board advances
both attached units and queries pending service independently. The chip
writes zero to next_service_tick even when idle. Preserve elapsed time,
Xebec and ATA phases and real zero-delay service at tick zero. Measure
pending versus idle work before changing the chip. No production changes,
release refresh, RDP, physical input or repository-wide qualification here.
