# T594 S92 - OmniBook mouse travel and latency

Research baseline daa2bba40. The owner confirms effective movement but
reports excessive sensitivity. S91 is an empirical gain, not an original
hardware specification. Preserve the stock trail. No executable change.

## Hardware and software evidence

- HP OmniBook 300/425/430/530 Service Manual 5965-0244,
  [PDF page 13](https://www.elhvb.com/mobokive/edwin/laptops/HP/OmniBook%20300%20425%20430%20530.pdf#page=13)
  identifies mouse 5061-4390 for all four models.
- HP OmniBook 800CS/CT Service Manual F1360-90049,
  [parts list](https://www.elhvb.com/mobokive/edwin/laptops/hp/omnibook/service/OB800_sm.pdf#page=13)
  identifies PAW MECHANICAL 5061-4390. Its
  [mouse diagnostics](https://www.elhvb.com/mobokive/edwin/laptops/hp/omnibook/service/OB800_sm.pdf#page=40)
  report approximate travel of 2950 horizontal and 1695 vertical mickeys.
  Cross-checked local editions (PDF pages 40 and 41). Same assembly is
  strong L2 evidence. The OB300 electronics and exact count limits have
  not been independently measured. Do not assign L3 or infer CPI.
- Local HP OmniBook Quick Start Guide 1-8 and Operating Guide 1-8, 9-16,
  11-11 describe calibrating opposite corners of finite travel. Mouse >
  OmniBook > Sensitivity changes local control. Trails are separate.
- Re-read the original FAT using the S90 config reader. SYSTEM.INI uses
  OBMOUSE.DRV, MOUSE.INI OEMMOUSE with horizontal and vertical sensitivity
  50 and active acceleration profile 4. WIN.INI has MouseSpeed and both
  thresholds zero, MouseTrails 7. Configuration alone does not establish
  which fields the OEM driver applies. No guest settings were edited.
- [T592](t592-s3-ob300-popout-mouse.md) establishes OEM I/O and the
  counter model. A 12-bit rollover period is not mechanical travel.

## Decision

The host supplies relative movement scaled to content coordinates, with
device and window dependencies. The controller receives counts. No source
establishes a host-unit to mickey multiplier. S91 scales a sequence of
small reports totaling 640 by 480 units to 5120 by 2400 counts before
guest processing. That exceeds the reference travel if a host content
span is intended to represent one mechanical span. Its independent
per-report caps also depend on event coalescing. Do not present 8 and 5
as hardware constants or tune the guest disk to mask the discrepancy.

Next compare one content span per mechanical span as an explicit host
policy with separate per-axis fractional carry, finite travel, reversal
and reset calibration. Preserve real counter wrap and guest speed controls.
Check equal summed movement at different packet sizes and actual OEM
calibration before replacing the existing policy. The reference counts
alone cannot prescribe a physical host mouse speed.

## Timing evidence

[Private observation](t594-s92-input.json) uses the S91 sweep, motion
and locator scripts plus the recorded private instrumentation on x64.
Program Manager 302f07c5, original inputs unchanged, pause/resume/exit
passed. All 92 reports reached the controller and 92 final port reads
were observed. Across 12 isolated steps the first final port read was
1.49 to 4.48 ms after submission. The first changed capture began at
3.70 to 19.37 ms. These timestamps do not identify physical latency or
guarantee the first capture already contains a complete arrow. Paint
timestamps include PrintWindow. The capped aperture log covers only early
writes. The original trail remains visible.

Of 454 planar captures, 396 unchanged ones used 35.15 ms total over
roughly 7.4 s. Median 85.65 microseconds. Changed captures took a median
86.2 microseconds. Direct snapshot callers and forced captures still
require complete output. No new dirty-state path or scanout optimization
justified for this symptom. No Shared code, media or release changes.
