# T594 S172 fixed work and observer cost

[Samples and original boot sector source](t594-s172-controls.json).
For mechanism isolation only. No production guest, ROM or application
changes. Use the P1 plain AT x64 executable and [P3](t594-s172-spans.md)
link alternately. Assemble with NASM -f bin and pad the 512 bytes with
zeroes to 1474560 bytes. Boot the isolated floppy overlay in Console,
no HDD, Standard confirmed before start. Use the isolated desktop,
fresh processes and the same probe for all four combinations.

Wait for MARK0. For each stage wait 200 ms, send x, read the visible
console until the next marker, then pause and exit after MARK5. Require
the expected key in the guest. Guest loops execute with maskable
interrupts disabled. Keyboard service and marker output run with
interrupts enabled. Verify the arithmetic result and last word of
each memory sweep. Each row in phases contains last missed poll and
first hit in QPC ms, process CPU ms and host cycles. Timer due after
2 ms per miss. Short durations include BIOS input, wake, publication
and capture. Never subtract a single empty measurement as a constant.

One warm-up block then three measured blocks. Blocks one and three
run Soft before WHP, bare before observed. Reverse both orders for
zero and two. Times below are medians in ms. The last two columns
give minimum and maximum paired observed minus bare, including noise.

| Work | Soft bare | WHP bare | Soft delta | WHP delta |
| --- | ---: | ---: | --- | --- |
| Marker only | 14.334 | 3.360 | -2.009 to 8.156 | -2.842 to 13.873 |
| 524288 arithmetic iterations | 995.897 | 8.078 | 23.515 to 81.610 | -1.016 to 2.549 |
| 40000 RAM word writes | 97.553 | 13.390 | 0.046 to 13.879 | -13.220 to 12.320 |
| 40000 port 61h reads | 58.980 | 810.398 | 7.851 to 10.631 | -21.566 to 10.695 |
| 40000 text VRAM word writes | 93.942 | 1191.533 | 0.599 to 11.673 | -32.198 to 70.482 |

The two memory stages differ only in the segment argument to paint.
Both write twenty complete 80 by 25 screens worth of words. WHP RAM
and arithmetic were near the input and observation floor. Port reads
and text VRAM were slower on WHP in every measured block. Observed
WHP whole-run memory exits were 40063 each, with 40646, 40638 and
40643 port exits including firmware and marker work. These counts
support a high cost for exit-heavy paths. Do not assign every exit
to the timed loop or infer the guest instruction count from exits.
Only final markers are required. Guest screen writes do not imply
that the host converted or presented twenty frames.

Instrumentation perturbs Soft in all four nonempty controls. On WHP
the sign varies by pair, so these observations cannot support a
universal overhead correction. Even the largest observed differences
do not reverse the port or text-memory ranking. The controls explain
why a faster compute path alone cannot predict desktop speed. Do not
transfer the AT cost per access to a different Board or a DOS command.
