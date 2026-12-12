# T594 S91 - OEM relative motion in MyOB300

Baseline 401784042. See [S90](t594-s90-pointer.md) for driver calibration
and the original measurements. [Receipts](t594-s91-motion.json) record
hashes, procedures, per-step event counts and arrow positions.

## Change and review

Only the MyOB300 Machine input adapter converts relative motion to OEM
counter units. Use 8 counts horizontally and 5 vertically per normalized
unit. Saturate each report at +/-320 and +/-240 respectively, the tested
large stroke from S90. These are measured compatibility choices for the
installed driver. There is no dependency on the guest mode or desktop
geometry. Multiply in 64 bits before clamping. This deliberately limits
very large coalesced reports and cannot bound the sum of multiple reports
between reads. No new state or public API. The same mapping applies in DOS.

The board and controller still own raw counts, 12-bit wrap, buttons,
sensing and IRQ12. Existing raw controller tests are unchanged. The driver
test reads the ports after a normal movement and both signed extremes
including the high byte on X. No change to Window, other Apps, guest
acceleration, trails, original configuration, firmware or disk.

## Windows 3.1 observation

Boot fresh private desktops and wait for Program Manager region 302f07c5.
Use the S90 normalized Window injection point and controller logging on
private links only. Capture the visible arrow from (320,240) to (0,1).
Report the end of the first positive capture, before old trail images
have disappeared. Only the initial monotone stroke counts for arrival.
Subsequent direction changes can leave an old arrow in the corner.

| Input per report | Reports | x64 capture ms | x86 capture ms |
| --- | ---: | ---: | ---: |
| (-8,-6) | 160 | 447.96 to 461.82 | 400.14 to 425.81 |
| (-320,-240) | 12 | 148.85 to 173.11 | 135.39 to 155.40 |

One fresh observation per cell. Both widths delivered every report in
these four strokes. The small stroke produced (-64,-30) at the controller.
The x64 original took 2273.72 ms for the same input train, about 4.9 times
the new observed time. No x86 pre-change ratio. The large stroke delivers
the same counts as before. Its prior x64 median was 152.20 ms and fastest
133.94 ms. No speedup claimed for saturated motion. Sampling intervals,
driver acceleration, time between posts and scheduling affect these
observations. They do not measure the physical mouse or RDP transport.

After the stress stroke at the corner, four tiny positive steps followed
by four negative steps reached the ports without visible motion. Test fine
control separately at the center to avoid confusing edge clipping with
missed events.

Both widths showed the same center sequence, (321,247) through
(324,250) then (323,249) through (320,246). The first movement shifts
the apparent starting Y by six pixels as in S90. Later movements are
one pixel each. Individual observed capture ends ranged from 28 to
192 ms. Higher sensitivity does not solve guest frame latency.

## Delivery

Source c5e829126 and MyOB300 0.5.0594 pair d86294c33.
Cached gcc Release graphs with the existing S89 Core feedback. Both
repository.myob300-desktop-data and myob300.unit/board passed on both
architectures, including the added X high-byte check. The production
pair matched the build outputs byte for byte. All other fourteen
executables retained their S89 bytes. No Shared change or full-suite
rerun. No physical or RDP mouse trial.

Use the checked-in desktop probe separately for release verification.
The first x64 attempt timed out waiting for the Window while the x86
build was active. A second reached Program Manager but timed out
waiting for pause. No evidence identifies the cause. Recheck without
changing the test, input files or timeouts. Both release copies reached
the checkpoint, paused, resumed on the same Window and exited cleanly.
The earlier intermittent failures remain unexplained.
