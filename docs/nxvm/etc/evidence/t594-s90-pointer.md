# T594 S90 - MyOB300 Windows 3.1 pointer travel

Baseline b1e054bab. [Private probe recipes and observations](t594-s90-pointer.json).
The owner wants movement of the pointer itself measured with the stock
trail. No changes to the installed products, guest settings or shared
components in this investigation.

## Measurement

Compile a scratch copy of the Window component and OB300 port adapter
against the cached x64 Release graph. Use compile.py x64 then native.py
x64 for the private desktop helper. Reuse desktop_probe.js through
sweep.py x64 NAME with motion.js and plan.json from each recorded plan.
series.py and calibrate.py drive the repeated and scaled trials. Never
put the private command or logging code into a product. The single-move
first run preceded the helper's burst support. The final helper closes
the capture file before announcing it to JS. Two preliminary launches
failed before normal completion, including a file-sharing error. Both
retained input hashes. Neither is counted. Twelve observations completed
with pause, resume, exit and input integrity. Frames and media stayed
in temporary work directories. No system-wide pointer injection.

Use original disk, System Card and CMOS copies. Wait for Program Manager
region CRC 302f07c5 at 640x480 and check the arrow at (320,240).
Post relative deltas to the existing Window motion queue just after
coordinate conversion. Record host performance counters for Window
queue, Window delivery, App receipt and the guest read ending at 23Bh.
Read the native client with PrintWindow. The detector matches the
13-row black diagonal of the pointer and accounts for its tip offset.
A positive corner observation is (0,1), the visible clamped arrow.
For monotonic motion from center the first such arrow is the leading
pointer. Do not wait for previous images to disappear. Missing matches
during shape changes or overlap cannot establish absence. Report the
end of the first positive capture, an upper observation time. Timing
starts before the sender starts. Capture, scheduling and sampling add
uncertainty. This measures neither physical input nor RDP transport.

## Results

Each of three fresh boots used 12 stress reports of (-320,-240).
The first matching capture intervals were 129.65-152.20, 138.43-162.01
and 123.26-133.94 ms. The fastest observed completion was 133.94 ms,
median 152.20 ms. All three runs delivered all 12 reports and read them.
This is a stress reference within the tested profiles, not a physical
limit. Sleep(8) did not imply 8 ms between reports. Use the actual
measured intervals in the record.

One (-320,-240) report moved from (320,240) to (279,196). It reached
the final port read in 2.27 ms. Forty (-8,-6) reports with the same
sum ended at (280,197). All 40 were delivered and read. A separate
diagnostic input copy with only MouseTrails changed from 7 to 0
ended at (279,196). The trail affects the old images but does not
explain short travel. Keep it unchanged. The first attempt to automate
the copy control was denied by review for possible original disk writes.
A separate exclusive new file was used instead with source hash checks.

Use the same 160-report plan of (-8,-6), with the following synthetic
count conversions before the Window queue. One fresh boot per arm.
The measured input trains lasted 2.49 to 2.65 seconds. Arrival can
precede the end of the train.

| Counts per input X / Y | First positive capture ms | Post count / last port reads |
| --- | ---: | ---: |
| 1 / 1 | 2273.72 | 160 / 160 |
| 4 / 3 | 674.69 | 160 / 160 |
| 6 / 4 | 679.34 | 160 / 159 |
| 8 / 5 | 409.63 | 160 / 160 |

The 6 / 4 case delivered all 160 App events. The hardware exposes
cumulative counters, so a read count alone cannot prove a lost delta.
The fine sequence near center at 8 / 5 reached (321,247), (322,248),
(323,249), (324,250) on successive unit diagonals and retraced them
to (320,246). Stock unit movements often produced no visible change.
The initial desktop arrow can shift a few pixels on first movement.

## Decision

Select 8 / 5 for the OB300 host-to-controller adapter. These are
empirical compatibility values for the installed OEM driver, not a
measured hardware constant. Keep raw 12-bit counter wrap, IRQ12, sensing,
button edges, shared Window scaling and guest acceleration intact.
Protect large deltas before multiplication. Recheck very large motion,
direction reversal, fine steps, matched continuous travel, original
trails and both host widths in S91. The synthetic changes above do
not prove deployed speed or correct behavior of aggregated input.
