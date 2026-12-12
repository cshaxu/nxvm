# T594 S67 - Private decoder locality

[Measured layouts](t594-s66-worker.md), [pre-DOS diagnosis](t594-s67-post.md)
and [measurements and qualification](t594-s67-layout.json).

## Changes and review

Shared 41eadfb5c moves count, opcode length, bytes and starting CS/IP
ahead of the private checkpoint. The preview copies a single prefix
ending before oldcpu. Dispatch flags remain at the tail and are used
only by the executing handlers. Neither the full old CPU checkpoint nor
the debug memory and value arrays belong in a lexical preview. No change
to accessible capacity or total decoder size. The separate execution
context still skips the task checkpoint and borrows its memory source.
The single guard at CPU initialization and reset rejects null owners
before mutation. Removing the redundant inner conditions preserves the
two distinct initialization sequences and all their field values.

Reviewed every use of the private layout offsets, profile dispatch,
CPU state initialization, reset, preview, observation and memory arrays.
No public type, guest clock, timing grade, device or affinity change.
No FDC experiment entered the build. Production +43/-54 including
indentation, manifest +3/-3.

## Before feedback

Compiled every CPU translation unit with the matching private header,
plus unprofiled Machine memory, in each architecture. Linked the existing
S52 FAT12 loop. The eight runs cover 72 matching results including
retired counts, ticks and final values. Header and both C hashes match
the deployed source. Process CPU seconds in baseline, candidate,
candidate, baseline order with child affinity inherited from the probe:

| Width | Base | Local | Local | Base |
| --- | ---: | ---: | ---: | ---: |
| x64 | 5.438 | 5.188 | 5.234 | 7.703 |
| x86 | 10.188 | 7.563 | 7.406 | 7.719 |

The local results were below both corresponding baseline observations,
but the baseline spread precludes a reliable magnitude. Keep the simpler
one-copy path. No multiplication of a microbenchmark by boot counts.

## Delivery

Eight focused checks per width before training, including timing preview,
cache, lifecycle, debug, bus timing, faults, prefetch and admission.
Retrained both cached Ninja graphs. Verified all sixteen deployed hashes,
PE widths and product/version bytes. Both direct compilation matrices
retained 497 strict rows and deferred none. Unit 718 x64 and 717 x86,
integration 48 per width, no skips. The deployed MyPC110 pair used the
S66 private desktop observer with default scheduling and fresh copies.

| Width | Starting PC DOS s | Pen prompt s |
| --- | ---: | ---: |
| x64 | 22.807 | 40.826 |
| x86 | 28.536 | 51.806 |

Both reached the same 640x475 CRC 68a22286, passed pause/resume/exit
and left inputs unchanged. One observation per width. The x64 DOS marker
was 2.856 s earlier than the S66 default mean. No causal speedup claimed
given scheduling variation and fresh feedback. No manual RDP validation.
