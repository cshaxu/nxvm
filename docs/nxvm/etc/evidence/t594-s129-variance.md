# T594 S129 - Launch variance and CPU timing dispatch

[Receipts and selected change](t594-s129-variance.json). Research only,
base e1283de2c. Same standard-speed hidden DeskPro Machine session,
overlay hashes and cached link graph as [S127](t594-s127-deadlines.md).
Compile the profiled objects with GCC -O3 without feedback. Pin x64 to
logical processor 2 and x86 to 6. Launch the same binary per width alone,
together twice, then alone in reverse order. Measure first CPU refresh
to first 7C00h. Verify speed before start. All eight runs reached
41,855,658 refreshes and tick 292,192,777. A rolling check of PC and
ticks every 65,536 refreshes matched across runs. This is a sampled
trace and excludes Setup. Preserve the [S128](t594-s128-dots.md)
release measurements separately.

| Mode | x64 seconds | x86 seconds | x64/x86 thread cycles, billions |
| --- | ---: | ---: | ---: |
| Alone 1 | 57.125 | 78.172 | 109.06 / 148.17 |
| Together 1 | 58.141 | 84.563 | 109.51 / 152.32 |
| Together 2 | 68.531 | 86.953 | 106.82 / 143.39 |
| Alone 2 | 48.797 | 76.828 | 94.50 / 137.11 |

Concurrent mean elapsed grew 19.59% and 10.66%, worker cycles 6.27%
and 3.66%. Each concurrent elapsed sample exceeds both solo samples for
that width. Even solo x64 shifted by 8.328 seconds. Host placement,
scheduling and frequency were not isolated individually. This shows
why concurrent timing is a weak basis for attributing small differences.
Use sequential releases for performance comparisons, keep parallel builds.

## CPU dispatch

Inspected WAIT and FPU polling. External TEST, ESC restart and delayed
completion prevent inferring inactivity from profile alone. Preserve
their observation order. Instead inspect the integer timing path, where
string and scalar port classifications precede most other cost rows.
An x64 trace of the first opcode after prefixes reached the same guest
endpoint and hash. Of 41,855,658 selections, 3,513,775 used string
opcodes, 3,696,596 scalar ports and 34,645,287 neither.

Compare the current evaluator with each candidate in one executable.
For all 256 opcodes compare string membership and positive form, then
cross eight explicit profiles, five repeat values, four lengths/prefix
patterns, three protection/privilege inputs and both initial repeat
states. Compare status, ticks and all context bytes in 245,760 cases
per build per width. Both passed. This includes synthetic combinations,
not a claim every CPU admits every form. Existing 486 callers use the
form only on positive membership. No changes to timing rows, permission
checks, operand-width handling, continuation or truncated-input behavior.

Replay the opcode order alone under normalized 386 inputs, one-byte
records with no prefixes. Use two ABBA blocks, measuring worker cycles.
This isolates the evaluator and does not reproduce full guest state.

| Draft | Width | Baseline / draft million cycles | Change |
| --- | --- | ---: | ---: |
| Merged switch | x64 | 356.50 / 370.08 | +3.81% |
| Merged switch | x86 | 443.19 / 414.92 | -6.38% |
| Indexed | x64 | 416.27 / 378.00 | -9.19% |
| Indexed | x86 | 450.33 / 365.19 | -18.91% |

Separate harness builds differ in absolute costs. Compare within pairs.
The switch retained range branches and added a register save on x64.
The selected version uses one 128-byte read-only classification by
opcode pair, delays transfer-plan initialization to the string path,
and removes redundant 8088 scalar plan writes. Whole model object
size-tool text including read-only data went from 71,708 to 70,672
bytes x64 and 87,600 to 86,976 x86. The merged switch alone gave
71,364 and 87,632. Static counts of one symbol can shift with outlining.

Select the indexed +34/-59 change for S130. No second timing path,
public surface or dynamic cache. The isolated saving is a small fraction
of total cycles and cannot establish an end-to-end gain. No new assets,
full suite, manual desktop or RDP verification in this research step.
