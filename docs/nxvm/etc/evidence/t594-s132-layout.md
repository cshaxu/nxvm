# T594 S132 - Scalar port timing and layout controls

[Receipts and candidate](t594-s132-layout.json). Research on 414badf9a.
The [S131](t594-s131-release.md) linked images differ at two timing
call boundaries. Separate these from the algorithm in a private
diagnostic. No production flag changes or compiler attributes proposed.

## Fixed guest work

Use the S131 standard-speed DeskPro Machine and disposable overlay
copies. Recheck speed before every start. GCC -O3 without feedback on
the two profiled units. Link without LTO. Compile four private copies
of timing and timing model together per arm. One common indirect call
selects the arm, changed only every 262144 CPU refreshes. Force both
the scalar/string and 386 fallback evaluators out of line in A and D,
inline in B and C. A/B use the delivered code and D/C use the smaller
port selection. The scratch compiler warned about the requested inline
attribute without inline declaration. Checked object symbols on both
widths for the expected separate labels only in A/D.

Serial runs pinned to processors 2 and 6 with starting arm indices
0312 x64 and 2130 x86. Rotate modulo four. All eight runs matched all
160 interval PCs and guest ticks and the S129 sampled hash through
refresh 41855658 at 7C00h, tick 292192777. Each arm therefore covers
the entire workload across runs. QueryThreadCycleTime includes the
harness. Receipt runs are indexed by starting arm with output hash,
total cycles and elapsed ms. Quarter sums group 40 intervals each.

| Width | A/B/C/D billion cycles | Inline A to B | Inline D to C | Algorithm A to D | Algorithm B to C |
| --- | --- | ---: | ---: | ---: | ---: |
| x64 | 99.294/99.562/100.226/100.425 | +0.27% | -0.20% | +1.14% | +0.67% |
| x86 | 134.861/134.944/132.784/134.382 | +0.06% | -1.19% | -0.36% | -1.60% |

The two call boundaries alone do not reproduce a 10% x64 loss here.
The diagnostic changes code placement and compilation. It cannot
isolate all release PGO and LTO effects or claim a boot gain.

## Isolated selector

Per width compare 240640 synthetic cases for return, ticks and full
context bytes. Use all primary bytes, eight explicit profiles, five REP
values and four prefix/length and initial repeat conditions. Cross
PE and VM with all DPL and IOPL combinations on the eight port opcodes.
Both widths matched. The initial duplicate-definition harness link
was discarded. Compile the comparison as a private whole program.

Time four million calls cycling through the eight scalar port opcodes
under normalized 386 inputs per sample. This has no machine clock.
Medians of eight samples each then four further runs of eight per arm
with the same executable and order 0110100110010110. Verify identical
accumulated ticks, status and form checksum. Follow-up tuples contain
baseline and candidate cycle medians and number of lower paired samples.

| Mode | Initial x64/x86 | Follow-up x64/x86 |
| --- | ---: | ---: |
| Real | -15.42% / -18.32% | -19.69% / -11.40% |
| Protected | -21.93% / -1.84% | -17.85% / -9.71% |
| Permission | +10.14% / -13.17% | -16.46% / -3.31% |

The initial permission result varies widely. 30 of 32 further x64 pairs
favored the candidate. Whole model object text including read-only
data drops 70672 to 70496 bytes x64 and 86976 to 86632 x86.

## Selection

Take +16/-37. The existing classifier can return strings, four
consecutive scalar forms or the sentinel. String and sentinel paths
return first. Real mode uses the classified form directly. Protected
mode uses the four rows in enum order and the existing boolean permission
predicate. Keep string port timing separate because its repeat setup and
iteration rows differ. No change to bus operations or public contracts.
Retain the smaller path on local evidence, verify actual releases next.
No published artifacts or desktop verification in this research step.
