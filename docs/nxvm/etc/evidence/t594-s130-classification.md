# T594 S130 - String and port timing classification

[Receipts](t594-s130-classification.json). Shared bc0288b9e matches
the [S129 indexed candidate](t594-s129-variance.md) byte for byte.
CPU timing model +34/-59, manifest +1/-1. No public changes.

## Review and qualification

One read-only 128-byte map, indexed by paired opcodes. Zero means no
matching row and maps to FORM_COUNT. The named string and port forms
are nonzero byte values. Reuse the existing repeat ledger index to
exclude scalar ports from the 486 repeat, prefix and cache paths. All
private callers pass destinations and consume the form only on a
positive string result. Retain the non-string repeat clear, early
truncation return, 386 permission rows, and 8088 word surcharge.
No new guest state or memory access. S129's 245,760 synthetic cases
per width exercised both classification and state. Isolated replay
reduced evaluator cycles by 9.19% x64 and 18.91% x86.

Six focused cases per width (V30 conditional repeat, 486 nominal and
repeat timing, port I/O, port strings and bus timing). Cached builds,
specialized gates, 497 retained-strict rows each, 52 source and 208
test manifest rows. 718 x64 and 717 x86 unit cases plus 48 serial
integrations per width passed without skips. Serial LTRANS notice
remains. All 16 releases verified by product, version, PE width,
publisher and committed hash. Preserved 40 non-EXE assets. No manual
desktop or RDP verification.

## Serial release results

Previous A at 62287e26f versus B. DeskPro standard speed verified
before start on each hidden Console. Same private overlay inputs.
Run one process at a time, x64 on logical processor 2 and x86 on 6.
Time from start to stable Setup welcome with Enter instruction,
excluding one second confirmation. One Enter to defaults, pause and exit.

| Width | Order | A seconds | B seconds | Enter A/B ms |
| --- | --- | ---: | ---: | ---: |
| x64 | AB | 64.204 | 72.688 | 203/250 |
| x64 | BA | 58.703 | 60.422 | 219/234 |
| x86 | BA | 86.828 | 98.672 | 234/328 |
| x86 | AB | 94.672 | 88.266 | 250/344 |

x64 mean 61.4535 to 66.555 seconds (+8.30%), process cycles to
first welcome +5.85%. Both x64 orders slower. x86 mean 90.750 to
93.469 (+3.00%), cycles +2.55%, direction reversed. All four Enter
observations slower. Neither Setup nor Enter shows an end-user gain.

## Within-image follow-up

Recompile the two profiled units without feedback. In one Machine
executable per width include the previous and current string/port
evaluators out of line. Alternate every 262,144 CPU refreshes, invert
assignment in a second serial boot. Compare interval worker cycles.
All 160 interval endpoints matched by refresh count, PC and guest tick,
including the final short interval to 7C00h (41,855,658 refreshes,
292,192,777 ticks). The S129 sampled rolling hash also matched.

| Width | A/B billion cycles | B lower | Median paired delta | Total delta |
| --- | --- | ---: | ---: | ---: |
| x64 | 104.934 / 104.193 | 81/160 | -0.17% | -0.71% |
| x86 | 133.044 / 131.708 | 84/160 | -1.12% | -1.00% |

Retain the smaller implementation. The same-image preboot control
does not reproduce the release slowdown. It ends before Setup and
changes code layout and profiling. The release difference remains
unexplained. Investigate serial identical-image variation and separate
preboot, DOS load and input intervals before attributing it to layout
or declaring improved performance.
