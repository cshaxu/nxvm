# T594 S94 - OB300 OEM calibration and reversal

At 4602afd60 the product still uses S91 gain. [S92 HP sources](t594-s92-input.md)
identify the assembly. [S93](t594-s93-travel.md) rejected a rectangular
travel model after the observed edge delay. This study distinguishes
driver calibration from mechanical travel and from host speed.

## Original OB300 evidence

Owner-supplied System 1.0 ABA file archive, read in memory. SHA-256:

- OBMOUSE.DRV c493e47ca1b057e4dab8d67c061c20bf2be74deb99104a2e7dd433c82692f102
- OBMOUSE.COM f6d7f681ca6501d5a7b2d4f7ef862fc0452105798d50cc9998d8cd283a8f08f4

Checked OEM movement at file offsets 0849h and 3328h respectively,
and Windows initialization around 06EDh. Both consumers unwrap two
12-bit counters, negate the horizontal count and track moving
reference bounds of 3000 and 1800 counts. A single 2950-count change
can thus appear as 114 counts the other way. For Windows, the upper
two bits of the final byte supply buttons. No separate end-stop bit
was consumed in that movement calculation. This does not establish
that the hardware has no end-stop sensors.

The Windows driver starts with reference distances 1628 and 900,
uses both axes to project the arm position, and applies a movable
sensitivity region before output clipping. Treating the raw channels
as proportional screen X and Y misses the cross-axis dependence.
These are software observations. Neither the window sizes nor the
approximate HP 800 diagnostic counts establish a host multiplier.

## Live check

[Run and checkpoints](t594-s94-mouse.json). Private x64 S91 instrumented
desktop, Windows 3.1 Program Manager 302f07c5 with original trails.
Used normalized synthetic reports before KVM queuing. On each final
controller read, sampled the previous guest calibration on the executor
thread via observational memory inspection. Compared each sample with
the next for prior input, signed rollover, reference distances and
projected sensitivity-region limits. No memory writes. A fixed code
offset fingerprint differed between archive and live inspection
(paging active, physical inspection, different instruction offsets).
Do not assume binary identity. Verified behavior independently.

All 423 reports reached the final port read. All 422 available pairs
matched, profile 3 throughout. The last report has no following sample.
Observed both ends of both calibration intervals. With S91, 80 reports
of (-4,-3) at 15 ms took the references to (3000,0). Then 100 reports
of (+1,+1) at 16 ms advanced by (800,500) to (2200,500). Estimated
pre-clip output after this reversal was (171,-59) in driver units.
The screenshot independently shows (43,1), consistent with vertical
clipping. First positive modeled horizontal output was on reverse
report 67. No dropped movement is required to explain this case.
Pause/resume/exit and original-input hashes passed.

## Decision

Reject both gain by feel and the inference that any edge delay proves
lost IRQs. Investigate a bounded virtual arm projected from host motion
before the existing counters. Preserve OEM calibration, settings and
trails. Distinguish host placement policy from physical encoder specs.
No production, release, x86, physical mouse or RDP qualification here.
