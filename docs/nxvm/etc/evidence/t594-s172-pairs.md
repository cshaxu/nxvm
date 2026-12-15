# T594 S172 paired x64 observations

## First batch

[Raw measurements](t594-s172-pairs.json) from source 6797ecee4 and
[S171 deployed hashes](t594-s171-receivers.md#deployment). All 48
accepted intervals are disjoint. Each series has a warm-up pair
(index zero) and three measured pairs in Soft/WHP, WHP/Soft, Soft/WHP
order. No trimming. Times in ms. Summary triples are minimum, median
and maximum. Compute each percentage as 100 times (WHP minus Soft)
divided by that pair's Soft. The median difference need not match
the difference of medians. With three pairs these are observations
on this host. No population estimates or cross-product average.

| Endpoint | Build | Soft median | WHP median | Paired median ms | Paired range in percent |
| --- | --- | ---: | ---: | ---: | ---: |
| AT DOS prompt | No PGO | 1328 | 1141 | -172 | -17.22 to -12.95 |
| AT DOS prompt | Published | 1313 | 1187 | -125 | -18.83 to -8.48 |
| OB300 complete Main | No PGO | 69753 | 35482 | -34271 | -53.96 to -37.33 |
| OB300 complete Main | Published | 68273 | 41346 | -26927 | -43.04 to -37.70 |
| PC110 Digitizer | No PGO | 47481 | 33894 | -13587 | -29.11 to -26.40 |
| PC110 Digitizer | Published | 38080 | 33369 | -4818 | -27.62 to -12.20 |

## Method and exceptions

Windows 11 x64 build 26300, AMD family 26 model 36, Balanced on AC
at both boundaries. Cached GCC Release with empty PGO directory and
no profile use or generate options in the selected commands first.
Repeat with each published executable verified by SHA-256. Publication
includes software profile training. WHP has no software CPU profile.
Same host, default scheduling, fresh processes, original media with
overlays and per-run copies. Confirm Speed standard before start.
Keep product firmware linked, no guest modifications. Record process
CPU ms and cycles from start, including host service. Neither gives
guest instructions, isolated worker CPU or pure VP execution time.

AT used the S170 Console fixture. Resolve media paths in the copied
INI, start at the monitor, sample the A prompt at nominal 20 ms
intervals with GetTickCount64, confirm again after 1100 ms, time X
echo, pause, resume, check Y, pause again and exit. The initial hidden
Console series passed without PGO but unexpected keystrokes invalidated
published pair two and a later pair three echo check. Repeated the
entire AT experiment under the same isolated desktop supervisor as
the Window tests, no-PGO first. Use only hplain and hrelease. Avoid
retaining unsolicited input in the public record. Published echo
took 32/31/31 ms on Soft and 62/62/63 ms on WHP. Keep the regression
open given polling and host tick resolution. See also the unresolved
[floppy traffic difference](t594-s170-at.md#evidence-and-limitations).

Window runs used the desktop probe and the S171 DSTN variant with
native capture on an isolated desktop. Observe changed frames every
300 ms nominally. Include request and capture delays. Verify normal
pause, resume, exit, source hashes and independent copies. No remote
or interactive comparison. First match is a sampled upper bound on
appearance. These runs did not require the S160 one-second dwell.

- MyOB300 uses the visible Main window with hourglass (rows 80 to
  439, CRC c5386efb or 8140448a) and all eleven icons (302f07c5).
  The first medians are 51684/29755 without PGO and 50838/34327
  published, Soft/WHP respectively. The subsequent published phase
  took 17435/7220. Keep the partial desktop separate.
- MyPC110 uses DSTN, Starting PC DOS (67ceedb2 or f6f9c88f including
  cursor) and Digitizer (68a22286). No setup input. First medians are
  26954/27346 without PGO and 21087/27043 published. WHP was slower
  to DOS in all three published pairs. Subsequent published medians
  were 17751/6326. The faster final endpoint hides the earlier delay.
  Use each profile's own S171 guest-created CMOS. The seeds differ
  at offsets 00, 14, 2F, 7C and 7D hex. Only 14 and 2F represent
  the expected x87 equipment and checksum difference.

An additional independent control copied offsets 00, 7C and 7D
from the Soft seed into a temporary WHP copy. Verified the checksum
and kept the distinct equipment bytes. One pair per build reached DOS
and Digitizer with no input. No PGO Soft 24441/43476 and WHP
27937/35053. Published Soft 21957/39592 and WHP 26561/33152.
This reproduces the direction with those three differences removed.
Do not pool the controls with the primary samples.

## Remaining work

This batch measures visible progress only. Keep S172 open for exit
and device attribution, scheduling and presentation, worker CPU and
input checks, prior builds, first DIR, IRQ and DMA ordering, faults,
lifecycle correlation and workload controls. No claim of equal work,
instruction accuracy or causal attribution follows from the timings.
