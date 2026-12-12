# T594 S59 PC110 enhanced FDC handshake

Baseline: 2280b4f23. The owner resumed PC110 startup optimization. The
[reviewed design and source](t594-s59-fdc-design.md) repair a real command
protocol gap rather than accelerate the guest clock or intercept firmware.

The PC110 BIOS sends 12h and waits to write its parameter. The old Intel-only
decoder instead enters an invalid-command result phase. The chip now owns an
explicit Intel/SMC model selection, the documented perpendicular register and
lock bit, and their distinct software/hardware reset rules. Board initialization
passes the model; PC110 selects SMC. Other products retain Intel. MSR now sets
CB while an incomplete multi-byte command is being received, on both models.

There is one command decoder, parameter/result phase, clock, IRQ and DMA path.
No new helper, test target, thread, queue, firmware modification or CPU timing
change. The public delta is a model enum, a constructor parameter and the
existing Board configuration field. Mutable register values stay chip-private.
Lib, Emulator, X86 Core, X86 Debug and X86 IBM PC source/test trees are unchanged.

## Source-level comparison

PGO was disabled in the same stable Ninja trees for both source versions.
Baseline files were read from 2280b4f23 and the admitted candidate restored
after baseline compilation. No original input was changed. Each case starts
from fresh copies of the same INI, two CMOS files and two disk images. The
terminal is the real Japanese pen-location prompt: full 640x475 pixel CRC
68a22286. Pause/resume retains the Window, then normal exit succeeds.

| Width | Baseline elapsed | Candidate elapsed | Baseline process CPU | Candidate process CPU |
| --- | ---: | ---: | ---: | ---: |
| x64 | 50.955 s | 45.078 s | 50.875 s | 45.3125 s |
| x86 | 63.527 s | 59.282 s | 63.828125 s | 59.546875 s |

Observed elapsed reductions are 11.5% and 6.7%. One run per case, not a
statistical throughput guarantee. Unlike an instruction optimization, truthful
register behavior intentionally changes executed guest work by removing waits;
whole-boot instruction/tick equality is not claimed. The same final frame and
normal lifecycle are required. This does not solve all remaining startup cost.

The native observer is a scratch copy of the existing OB300 private-desktop
fixture with only its Window title filter changed to MyPC110. The JS collector
uses full pixels and the PC110 terminal dimensions. An initial unadapted filter
missed the live window; that owned run was stopped and excluded. This was an
observer error, not evidence of a product timeout. These are real native
CreateProcess/Console/Window/capture paths, not mocked presentation; no manual
RDP input or physical display acceptance is claimed.

## Scope and review

Production: +54/-10, net +44. Existing tests: +69/-7, net +62. Manifests:
nine hash replacements. No test framework growth. Intel and SMC each exercise
all 256 first-byte forms; all 256 perpendicular parameters exercise overwrite
and reserved-bit handling. Existing fixtures cover result, IRQ/DRQ absence,
software/hardware resets, invalid model rejection, Board ports, actual PC110
plan selection, and the previous media/transfer/failure behavior.

My5160 changes only its positional default-model initializer. PC110 changes
its immutable hardware declaration and existing construction assertion. The
complete-controller limitations and same-class sweep are retained in the design
record and the existing PC110 peripheral-fidelity TODO. Unsupported enhanced
commands are not silently accepted.

## Delivery qualification

The [machine-readable receipt](t594-s59-fdc-delivery.json) records commands,
timings, input hashes, source/test hashes, exact diffs and all sixteen deployed
identities. Both stable Ninja trees restored their existing PGO counters.
`BuildProducts.cmake` published all eight products on both widths. The complete
unit/integration build and `verify-current-specialized-gates` passed on each.

| Width | Unit | Integration | Skips |
| --- | ---: | ---: | ---: |
| x64 | 718 | 48 | 0 |
| x86 | 717 | 48 | 0 |

All 1,531 cases passed. The final Release PC110 executables reached the same
pen prompt in 39.043 s (x64) and 53.586 s (x86), with normal pause/resume/exit.
The original x64 Release measured 41.657 s in this S. No old x86 Release
comparison is claimed; the controlled source comparison above covers both
widths. Default DSTN and the admitted owner media were used for these native
measurements; a separate real TFT boot and manual RDP receiving were not run.
Existing dual-width TFT configuration/firmware integration cases did pass.

PE width, product name, retained version and final deployed hashes were checked
for all sixteen. PC family version remains 0.5.0594, MyNES 0.0.0044 and
MyRaidenII 0.0.0007. Original tracked assets, ignored CMOS inputs and PC110
external masters remained byte-identical. No protected input or third-party
source was added. The native observer and source-comparison binaries are
temporary evidence, not released products.

Coordinator actual-change review checked the chip/interface/Board/App diff,
constructor callers, zero/default initialization, command legality, reset and
result ownership, tests, manifests, unchanged inner packages, complete receipts
and artifact identities. This is a bounded startup correction, not a complete
SMC peripheral implementation or a universal emulator-throughput claim.

## Accepted delivery

Source and all sixteen artifacts were pushed in Shared 6b92ad572, NXVM
a8881a2b4, MyNES 503084ad4 and MyRaidenII a5a6cd965. Final artifact hashes
still match the receipt. The coordinator accepted S59 under the owner's
standing automatic S acceptance; T594 remains open.

The [cleanup receipt](t594-s59-cleanup.json) records preview and deletion of
the owned scratch tree: 628 files, 119,243,306 bytes. Owned processes had
exited and necessary evidence was archived first. Stable caches, PGO,
pre-existing task directories and external masters were preserved.
