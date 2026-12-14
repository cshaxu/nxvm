# T594 S169 P40 through P45 - banked firmware and Windows desktop evidence

[Proposal](../../proposals/m5-x86-execution-latency.md) and
[receipts](t594-s169-machine.json). Baseline 7bfb92964.
This batch qualifies shared memory and operand handling. No WHP product
has passed the release gate.

## Hardware execution

- The previous [high operand probe](t594-s169-controller.md) is now a
  native regression. For real-mode high MMIO only, the instruction
  emulator receives segment copies in nonoverlapping 128 KiB slots.
  Preserve the low page offset, invert page translations including CS
  refetch and reject attempted segment changes. The VP retains the
  original register contents. This does not change protected mode.
- The same mapped device bytes now serve software prefetch and a
  hardware loan. A provider can decline any span. Only whole aligned
  pages on proven routes become read-only direct mappings. The card
  keeps the underlying allocation alive, with no bank mirror. Revoke
  the previous page on displacement even if a lower-priority window
  still claims it. In the native test two backing pages yield 31h and
  42h at the same GPA. A different extent withdraws the affected tail.
  That conservative remapping remains a performance candidate.
- GCC 16.1.0 CFG counts over Base memory, memory routes, ROM, plan and
  WHP executor changed from 98 to 101 functions, aggregate complexity
  655 to 690 and 278 to 293 source returns. New translation checks and
  replacing live ranges account for added decisions. The largest
  measured function changed from 20 to 21. This is functional work,
  with no claim of aggregate simplification.

## Engineering probes

The MyOB300 machine first stopped on instruction fetch in a banked
low window. Protected-mode font reads also require the upper card.
A temporary copy made under the wrong A20 decode produced a font load
error and a DOS prompt. That prompt is not successful Windows startup.
The final experiment uses the board's real high and low card routes.

One x64 non-PGO run per binary used the MyOB300 entry, an isolated
desktop and copies of identical inputs. The scratch fixture sent
`speed standard`, checked the response before Start and sampled the
window every 300 ms. It compared rows 80 through 439 using CRC 302f07c5.
Full 640 by 480 PNG hashes also match. Both showed Program Manager with
eleven Main icons. Pause, resume and exit succeeded, inputs unchanged.

| Build | First complete sample | Process CPU |
| --- | ---: | ---: |
| WHP engineering | 82.850 s | 81.078 s |
| Software | 83.167 s | 81.031 s |

The paired binaries predate the extra invalidation for displaced card
windows. The native bank test and release suites ran after that change.
The WHP observation ran to its limit. The software run used that image
as the endpoint. The hardware experiment links a scratch controller and
the real WHP VP without a software CPU. Its 360 ticks per ordinary exit
and half-millisecond cancellation estimate are experimental. The builds
also use different optimization settings. A single 317 ms difference
does not demonstrate a speedup or timing equivalence.

Remaining work includes production controller ownership, device deadlines,
DMA, power management, debug capabilities and the six product builds.
Neither this experiment nor a DOS prompt qualifies a hardware release.

## Source delta
- Shared production, 10 paths, +136 / -56, net +80.
- Shared tests, 4 paths, +105 / -17, net +88.
- MyOB300, 2 paths, +63 / -29, net +34.
