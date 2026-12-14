# T594 S158 - Shared register selection

[Receipts](t594-s158-registers.json). Baseline 74c4353cc.
Retain [S157 R](t594-s157-decoder.md) as a structural simplification.
The two ModR/M fields share byte and wide offsets and width-specific
copies to temporary operands. Real GPR write tracking is unchanged.
The EA and SIB logic from the prior accepted release remains intact.
No ABI, mutable cache, guest timing or app-specific path. Shared
32ab4ca36 changes production +44/-221 and manifest +1/-1. No test
source change. Production hash matches the standalone R experiment.

## Scope and result

The two controlled layouts in S157 reduced filtered mean local decoder
cost about 6%. The standalone non-feedback DeskPro check averaged
-0.70% process cycles. These numbers describe different workloads.
Both widths passed the nine focused CPU cases before feedback. Refreshed
both release profiles and checked all 16 PE identities, version strings,
deployment hashes and committed bytes, 41 unchanged non-EXE files and
497 strict entries per width. Four Core and NXVM manifests verified.
Cached full qualification passed 718 x64 and 717 x86 units and 48 x64
integrations, no skips. No x86 performance or integration run. No
interactive RDP, DIR latency or game-playability claim.

## Six release pairs

Serial x64 standard, no turbo measurements. Same endpoints as
[S156](t594-s156-decoder.md). Start to first stable frame in seconds,
confirmation excluded. A old, B new. The initial pairs ran A then B,
second B then A, third A then B. Process cycle change per pair.

| PC | A | B | Cycle change |
| --- | ---: | ---: | ---: |
| NXVM | 1.938 | 1.625 | -2.8% |
| My5160 | 35.297 | 35.281 | +2.2% |
| My5170 | 18.000 | 19.125 | +2.1% |
| MyDeskPro386 | 54.844 | 59.000 | +8.3% |
| MyDeskPro386 reverse | 64.687 | 54.984 | -10.5% |
| MyPC110 | 43.491 | 41.162 | -5.9% |
| MyOB300 | 79.500 | 97.873 | -2.5% |
| MyOB300 reverse | 75.304 | 154.367 | +16.7% |
| MyOB300 with periodic CPU readings | 81.716 | 82.613 | -1.1% |

DeskPro mean process cycles decreased 1.9%. The repeated large S156
loss did not recur. PC110 reached the intermediate DOS signature at
24.670 / 25.041 seconds. OB300 elapsed increased in all three pairs.
The large reverse-order gap was 79.063 seconds against a CPU-time
difference of 10.953 seconds. In the final pair, at 80 seconds the
processes had used 67.078 and 65.969 CPU seconds. At the endpoint
they had used 68.391 and 67.984. No consistent increase in processor
work was measured. Wall-time variability is unresolved. Do not attribute
all waiting to the host or conclude a general boot speedup. Further
OB300 work should separate scheduling and guest pacing from CPU work.

An extra OB300 B attempt lost the private helper output at status after
69.828 seconds of observations. The helper exited nonzero without a
valid endpoint. The cause was not determined. Preserve this failure
separately from the successful logged reverse pair. Both successful
primary OB300 captures matched full CRC 35e6ac67. The reverse pair
matched c67671e0. The third pair had those two known hashes respectively.
The Program Manager region matched 302f07c5 throughout the successful
endpoints. The test media were isolated copies.
