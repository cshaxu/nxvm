# T594 S154 - Direct vertical interrupt level

[Receipts](t594-s154-level.json). Baseline 0c612fe91. Shared 1d0006df0.

## Implementation and checks

The existing x86_video_advance now returns lib_bool, the post-advance
vertical interrupt level. Recompile consumers with the header. The only
production caller is Board-Base VADP. Video owns the same predicate
for the explicit bus observation. Timing advancement and the predicate
are private. One board function drives the existing lease. Reset and
successful port writes still resample the bus. No additional state,
clock, IRQ route, persistent cache, thread or guest timing change.
A lowered line with a pending latch is restored even with zero elapsed
ticks in the extended display authority test.

Production +60/-35 including removal of the nested raster block and
reindentation. Regression +4, manifests +4/-4. Total +68/-50.
The positive net replaces an observation of unrelated fields on every
advance. No change to CPU, Lib, Emulator, product code or media.

Repeat [S153](t594-s153-level.md) with the previous functions extracted
from 0c612fe91 and the final chip and board code. Both definition
orders match all 1,200,000 transitions, 252 edges and 154 reassertions
each. Median thread cycles per call without feedback:

| Device | Order 1 old / new | Order 2 old / new |
| --- | ---: | ---: |
| Idle disconnected | 30.23 / 20.82 | 30.87 / 23.18 |
| Masked | 31.15 / 22.76 | 33.05 / 22.93 |
| Enabled | 32.07 / 20.80 | 33.19 / 22.89 |

These are isolated device costs. Private hook builds are not product
binaries. Both widths passed the three display, CECG and chip contracts.

## Six release pairs

Same [S152 method](t594-s152-preview.md), serial x64 standard speed,
each old then new, one sample per version. Same four native probe and
preparation input hashes. Reused identical CPU feedback. Elapsed and
process CPU in seconds. Confirmation time excluded.

| Product | Old | New | Elapsed change | CPU old / new | Cycle change |
| --- | ---: | ---: | ---: | ---: | ---: |
| nxvm | 2.047 | 1.875 | -8.4% | 1.734 / 1.641 | -8.2% |
| my5160 | 35.297 | 35.281 | <0.1% faster | 32.969 / 31.844 | -3.0% |
| my5170 | 24.563 | 22.109 | -10.0% | 22.125 / 20.391 | -8.4% |
| mydeskpro386 | 67.359 | 68.234 | +1.3% | 61.531 / 60.797 | -1.0% |
| myob300 | 83.275 | 81.075 | -2.6% | 75.516 / 73.812 | -1.5% |
| mypc110 | 45.606 | 45.027 | -1.3% | 43.062 / 43.016 | -0.1% |

DeskPro elapsed increased 875 ms with fewer cycles and less process
CPU. My5160 elapsed remained nearly fixed. Both portable products
use other display devices. Their timing variation cannot be attributed
to the VADP reduction. No controlled whole-system percentage claim.

The first receipt check flagged unequal full OB300 PrintWindow CRCs
35e6ac67 and c67671e0. Both met the predeclared Program Manager region
302f07c5 for over one second. Additional byte comparison found exactly
x 416 through 639 on row zero darker by 85 per RGB channel on B,
unchanged alpha. Every other pixel matches. B matches the prior
S152 full-frame CRC. Consistent with the [S70 decoration effect](t594-s70-capture.md)
but the OB300 guest surface was not separately captured here. Retain
the mismatch and exact byte checks in the receipt. No image modification
or claim of whole-frame equality. PC110 full CRC 68a22286 matches.

Cached sixteen releases verified against PE and deployment hashes and
committed bytes. 41 non-EXE files preserved. Passed 718 x64 and 717
x86 unit cases plus 48 x64 integrations without skips. No x86
integration or performance runs, interactive RDP or DIR measurement.
Keep this local reduction. The shared CPU and scheduler budget remains
open, particularly costs also incurred by the two portable machines.
