# S172 paired review

[Clock controls and corrected AT repeats](t594-s172-review.json).
Use [all original pairs](t594-s172-pairs.md) for the notebooks and
[corrected AT pairs](t594-s172-pio.md) for AT. These are comparisons
of time to the same visible task on one host. Different amounts of
internal work preclude a throughput ratio per guest instruction.

## AT

The [device trace](t594-s172-order.md) exposed a genuine PIO error.
The corrected payload, overlay and return-status tests replace any
inference from boot alone. Distinguish the independent floppy effect.

In isolated copies of the corrected diagnostic AT, preserve flags
at fdc_return and add 0 or 1 to the low BIOS tick word at 0040:006C
only when the saved CX and DX are 0E0A and 0100 (sector 531).
The two ROMs differ at byte 3755 alone. One Soft pair read 273
sectors on both. Alternate order for eight WHP pairs, zero first on
odd trials. All eight zero runs gave 278, all eight plus-one runs
273. The extra suffix was always 1, 0, 19, 1, 0 with 15 more IRQ6
acknowledgements. Every DMA sector completed and the Board returned
the exact source bytes on all 30 diagnostic boots. No guest change
or clock adjustment in the shipped images.

Changing the BIOS timer increment to zero throughout yielded 294
on both. Increment four or omitting INT 1Ch still yielded 273/278
in single trials. Subtracting one or two on the sector return yielded
273/273. The decisive variable in the paired intervention is the
guest-visible time at this read. S170 already observed separate BIOS
calls. Classify as timing-dependent guest metadata requests, retaining
the real additional work. No inference about DOS internal algorithms.

Repeat [worker spans](t594-s172-spans.md) with corrected plain objects.
Soft worker 2.601 s, CPU 2.469 s, Machine residual 94.03%. WHP worker
2.418 s, CPU 2.344 s, VP 62.12%, residual 34.93%. Of 28704 exits,
28141 port, 463 memory, 14 interrupt windows and 86 cancels. No VP
exception exit. Keep S170's bounded guest divide probe separate.

With the [twelve-key method](t594-s172-input.md), published first
echoes in ms were Soft 19.067, 19.125, 17.109 and WHP 17.205, 47.995,
47.789. Across 36 keys each, medians were 11.885 and 32.491. Retain
the latency regression despite the faster prompt. Repeat P3 against
297903355 with one warm-up and three alternating pairs per link.
Prior to current Soft median 1313 to 1297 ms, changes +31, -62, -46.
WHP 1140 to 1141 ms, changes -31, +32, -47. Neither shows a consistent
direction. Prior WHP has the old BIOS. Only compare prompt time.

## MyOB300

Both builds reach Main and all eleven icons sooner on WHP. The
published DOS boot reverses this ranking. Keep the separate first DIR
result, 1546 versus 203 ms, and the Soft one-second miss. The
[device observations](t594-s172-order.md) and
[write repeat](t594-s172-pio.md#ob300-write-classification) reconcile
disk order and time fields. Non-timer vectors match. DMA programming
alone gives no payload comparison. No VP exception exit in the sample.
The isolated [S171 desktop and Word qualification](t594-s171-receivers.md)
covers application input. No Word latency inference from Main.
After the VP and unclassified worker work, MMIO emulation was the
largest measured helper, then address mapping. Preserve prior Soft
variation including the slower third boot.

## DSTN MyPC110

Retain the earlier DOS regression and the subsequent Digitizer gain
in both series. The seed control preserves the direction. Non-timer
vectors and ordered disk reads match. No writes or DMA transfers
observed. The 641 exception exits on the diagnostic link represent
management returns. S171 validates the management state, strict reload
profile, bounded polling, F12, reset and cold path separately.
Only the host profile may alter poll visibility. The normal boots
require no keys. No Digitizer input latency claim. Mapping together,
MMIO emulation, register writes and port emulation follow the VP and
residual by measured share. Keep the slower prior-to-current Soft
comparison open. No TFT or historical CPU fidelity claim.

## Limits and disposition

All three pairs reached the required endpoints, paused, resumed and
exited under Standard. Retain the S170 and S171 failure and restart
checks for the S173 repeat. The common ABI does not imply identical
ISA, x87, faults or clock behavior. Exact software requirements stand.
The timer IRQ counts are workload observations under different
execution contracts. No full guest fault log or proof of fault parity.

[Fixed controls](t594-s172-controls.md) support compute and direct
memory gains and the cost of frequent port and display exits. The
[span definitions](t594-s172-spans.md) apply throughout. Counter
perturbation varies. Worker publication and pacing are small measured
shares. Host frame conversion, input queue, parity, device deadlines,
inline scheduling and host I/O lack independent clocks here. Keep
them in their enclosing spans or outside the worker. Neither the VP
interval nor the large Soft residual establishes pure CPU time.
No tuning or relaxation of prescribed devices follows. Carry these
measurement limits, AT echo, PC110 timing and the first DIR miss to
T review. Recheck lifecycle and deployed checkpoints in S173.
