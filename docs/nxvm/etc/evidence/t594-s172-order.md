# T594 S172 device order and AT PIO defect

[Receipts](t594-s172-order.json) at 7831923e1. Diagnostic plain links
reuse the P1 Standard harness. Link wrappers record acknowledged PIC
vectors, DMA memory cycles, selected port writes and Board media calls.
Hash compact JSON arrays in order, excluding record positions. Use
rolling 64-bit payload fingerprints (multiply by 131 then add each
byte), and the S170 DMA digest per channel. These are comparison aids,
not collision proofs. Check event count against the trace capacity.
The first OB300 full-write probe stopped early. The replacement keeps
the first 512 writes per selected port plus all FDC command bytes,
rolling counts across all writes and complete IRQ and media sequences.
No capped port prefix proves whole-run identity. No trace timing is
used as release performance evidence.

## Notebook results

| DSTN PC110 or OB300 | OB300 Soft / WHP | PC110 Soft / WHP |
| --- | --- | --- |
| HDD reads | 584 / 584 | 1828 / 1828 |
| Overlay writes | 99 / 99 | 0 / 0 |
| Vector 76h | 690 / 690 | 1838 / 1838 |
| Timer vector 08h | 396 / 325 | 129 / 473 |
| Port 43h writes | 1130155 / 128883 | 230221 / 19386 |

Both pairs agree on the ordered sequence of vectors excluding timer
08h, disk requests interleaved with 76h, and DMA programming at ports
00h through 0Fh. No DMA memory cycle was observed there. Do not claim
DMA transfer coverage from programming alone. Timer interleaving and
polling differ under the two clock contracts. PC110 matched all read
fingerprints. OB300 matched addresses and directions, with 42 write
and two read fingerprint differences. The differing reads at zero-based
indices 437 and 438 (sectors 351 and 318) returned their own latest
overlay writes. All four read-after-write comparisons on each side
passed, including two reads of 2294. Guest write content still needs
classification. Original inputs stayed unchanged.

## AT divergence

In order3 both links wrote four single-sector CHS reads requesting
LBA 0, 63, 0, 0. Soft supplied exactly those 2048 bytes. WHP fetched
0, 63, 64, 65, 66 and returned a different 1024-word stream. Another
WHP run (order) fetched 0, 63, 0, 1, 2. Both reached the A prompt.
The usual endpoint alone misses this defect.

The controller in x86-nxvm/chips/hdc/hdc.c enters pending service
with BSY set after the last word. Its task file ignores parameter
writes while busy. The old project BIOS in app-nxvm/firmware/disk.asm
read status only once at both final blocks and reported success even
on 80h. Faster guest progress could submit the following task before
completion. The control assembled a temporary project ROM waiting for
BSY to clear, failing on timeout, ERR or DRQ. All six wait1 through
wait3 traces returned the exact expected bytes. No controller, service
clock or Soft timing modification. This diagnostic does not qualify
the repaired production build.

The original paired DMA address and payload prefix matched for 273
floppy sectors. Each returned byte matched its source offset. After
AUTOEXEC.BAT at 531 the host link additionally requested 1, 0, 19,
1, 0 (FAT, boot and root directory). Each added read cost three IRQ6
acknowledgements. Without the fixed disk the counts were 273/280 and
the prefix changed, with the same final five extra requests. With
the temporary correction the WHP counts were 273, 278 and 276. The
additional reads can persist independently of the ATA defect.
[S170](t594-s170-at.md#evidence-and-limitations) observed distinct
guest BIOS requests. Keep the exact guest decision under investigation.
