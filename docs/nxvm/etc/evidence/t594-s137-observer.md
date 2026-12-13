# T594 S137 - DeskPro observation failure

[Receipts](t594-s137-observer.json). Research only. Verified the
[S136](t594-s136-attribution.md) probe digest before launch. Standard
speed queried before start, private verified overlays, x86 CPU 6.
All runs serial and hidden.

## Location and mechanism

GDB caught SIGSEGV on thread 1 of the original dual-object probe
at 56,057,807 refreshes. The worker stack was in display publication.
The faulting main+564 byte store matches the inlined palette index
write in test/x86-nxvm/machine/support/nxvm_presentation_capture.h,
not the worker. Align main+564 with the executable disassembly and
the preceding palette lookup loop. The helper converts every pixel
of a bound graphics frame before the caller can filter on text.

The test array is sized from 640 times 350 (224,000). The producer
validates against X86_VIDEO_PIXEL_CAPACITY (368,640). A separate
private observation at the validated conversion exit on the ordinary
single-timer path recorded 640 by 200 followed by 640 by 456,
kind 7 (pixel-exact text). The latter needs 291,840 entries, 67,840
beyond the old array. Polling at 8 ms missed that transient geometry
on the instrumented run. This explains intermittent exposure. The
actual dimensions at the original two failures were not recorded.

## Controls and disposition

The single production timer control with the original reader reached
the Enter instruction normally under GDB. The debugger command
returned 1 because it asked for registers after normal inferior exit.
Two single-timer controls using a private larger fixture and range
check reached the same prompt. The second also logged the producer
geometries. All three completed at 58,195,968 refreshes, PC fdf51,
tick 399267571, hash 18675d34bde680e1. No performance inference.
The single successful original reader run does not qualify a reader
whose result depends on polling phase.

The unbound helper also copies only the old array length, losing
valid tail pixels. Transfer both paths to S138. Check real indexed
conversion at 640 by 480 and the existing maximum text raster. Keep
the existing palette limit. No evidence requiring a timer change,
guest geometry clamp or release EXE change. Retain S135's actual
release measurements separately. No new desktop or full suite claim.
