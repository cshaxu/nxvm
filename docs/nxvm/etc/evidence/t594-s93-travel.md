# T594 S93 - Original driver and finite travel

Baseline 0ff5d16ce. See [HP manuals and part identity](t594-s92-input.md).
The OB300 service manual confirms 5061-4390. The OB800 manual reports
approximate travel on that assembly. Neither establishes an OB300
host conversion, IRQ period or CPI. S91's gain lacks hardware authority.

## Method

Private x64 variants of the [S91 probe](t594-s91-motion.md) on the
original Windows desktop with trails. Inject after host normalization.
No physical HP mouse or host DPI measurement. Seven completed runs
preserved inputs and passed pause/resume/exit. One earlier octet run
failed before measurement during native probe cleanup.

[Records](t594-s93-travel.json) group strokes by run. Each row gives
dx, dy, repeat, requested gap in ms, final-port read count, last pair
of 12-bit counters, arrow matches and changed bounds outside the
initial arrow area. Missing matches do not prove a corner hit.

Test policy only. Start centered, clamp accumulated position to
0..640 and 0..480. Round absolute position times travel divided by
span to nearest, halves up. Deliver successive differences with the
existing inverted X. Travel uses 2950 and 1695 as L2 references.
One panel per travel is a host choice.

## Observations

- travel and half. Ordinary steps reach upper left. One full horizontal
  displacement crosses the signed half-period of a 12-bit counter.
  Returning in one stroke left the arrow at (124,1) in travel.
- steps, sense and retry. Immediate interrupt reassertion on read with
  smaller chunks did not reliably restore motion. In sense the guest
  stopped reading during the sequence. Reject an IRQ step inferred
  from the guest's 08h control write.
- timed. Split oversized strokes evenly to at most 320/240 counts
  per report with 10 guest ms between reports. These are experimental
  transport parameters only. One full stroke and 80 smaller steps
  reached identical counters. Separate axis sweeps showed changes at
  column 639 and row 479. After reversal the arrow reached (0,1).
  Returning to counter zero gave (265,143), versus (320,240) at boot.
- fine. 32 unit diagonals and one 32-unit diagonal each advanced
  148/113 counts. Arrow tips differed by one pixel per axis. Two
  reverse strokes of (8,6) after saturation advanced counters by
  74/42 with no visible movement away from (0,1).

## Decision

Do not ship this candidate. Register fidelity alone cannot establish
pointer calibration. Determine the original end-stop signalling and
driver calibration behavior before adopting a transfer function.
No changes to the published S91 pair, guest settings or Shared.
No x86 qualification or physical hardware measurement in this study.
