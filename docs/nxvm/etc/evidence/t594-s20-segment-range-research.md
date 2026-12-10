# T594 S20 protected operand range-check research

## Decision and scope

The owner again identifies Windows Program Manager icon population as the
worst remaining experience. S20 investigates generic protected operand work
behind that phase. It does not infer a Window renderer defect from visible
latency. The earlier [all-thread sampling](t594-s16-desktop-execution-research.md)
places 99.43% of sampled-phase process CPU time in the guest execution thread;
that includes guest video emulation and is not proof that presentation never
contributes to wall latency.

Baseline: S19 closure 213c30445, admission bfc10e2c7. The
[receipt](t594-s20-segment-range-research.json) records the exact sources,
three scratch patches, differential outcomes, raw timed rounds, artifact
identities and scratch hashes. Production, test, configuration and artifact
files are unchanged. All sixteen EXE hashes still match S19.

**None of the three replacements is selected for production.** This rejects
these concrete compiled shapes, not future segment or protected-mode work.
The current range checker remains the sole production implementation. There
is no new compatibility path, compile-time host-width fork, API or cache.

## Existing responsibility and alternatives

The current `_kma_linear_logical` owns permission admission, descriptor range
checks, legacy IDTR behavior and exception selection. Stack and Data repeat
expand-down lower/upper setup. A 64-bit lower bound correctly represents
`limit + 1` even when a 32-bit descriptor limit is UINT32_MAX. The final tail
check avoids offset-plus-width overflow. Permissions and their exception
precedence must remain before range rejection.

Three candidates keep all permission checks and the original byte-tail check:

| Variant | Representation | Actual Git source diff |
| --- | --- | --- |
| V1 | Reclassify Stack/Data after permission dispatch; test `offset <= limit` only for expand-down. | +6/-32, net -26 |
| V2 | Existing Stack/Data arms supply one local expand-down Boolean, avoiding V1's repeated type dispatch. | +6/-32, net -26 |
| V3 | Existing Stack/Data arms join a common range label; reject the exclusive lower bound directly, without the Boolean. | +14/-34, net -20 |

For a 32-bit offset, `offset < (uint64)limit + 1` is exactly `offset <= limit`.
The latter correctly rejects every offset when limit is UINT32_MAX, rather
than wrapping the lower endpoint to zero. Normal segments have no lower
rejection; 16-bit expand-down upper limits still reject empty intervals. The
unchanged upper/tail check retains zero-width admission and span overflow
semantics. No memory, page, bus, device or trace event is removed.

This is distinct from the previous inclusive-last-byte draft: no new
`offset + bytes - 1` arithmetic or weakened error boundary is introduced.
V3 nevertheless adds explicit control-flow joins, so its source reduction
alone does not establish simpler generated execution.

## Correctness and generated-work screen

Each candidate on each host width passes **10,110,080** exact reference versus
candidate comparisons: 1,474,560 permission cases, 6,635,520 range cases and
2,000,000 deterministic mixed cases. The fixture uses actual CPU/context and
descriptor definitions, original exception macros and original function
body; it compares returned address, exception mask and exception code.
Profiles, PE/VM combinations, every segment kind, validity, null/non-null
selectors, descriptor attributes, access/force modes, lower/upper extremes,
zero through 255-byte accesses, wrap and existing exception state are covered.
These finite tests support the explicit interval argument; they are not a
claim to enumerate every possible machine state or execute every instruction.

Separate translation units use O3, no LTO and no PGO. Each timed arm performs
50 million calls with identical input and checksum, alternating order for
three rounds. The process is pinned to one logical processor. Wall-clock
rounds show substantial variation, so V2 and V3 additionally record native
`QueryThreadCycleTime` around the same workload. The native calls exist only
in the disposable research probe, not in production or shared Types.

Median thread-cycle differences (negative is less work measured):

| Case | V2 x64 | V2 x86 | V3 x64 | V3 x86 |
| --- | ---: | ---: | ---: | ---: |
| Protected Data | +22.58% | +4.88% | +7.08% | -8.63% |
| Protected Stack | +29.78% | +10.43% | +0.33% | +0.93% |
| Expand-down Data | +8.85% | +1.84% | +20.68% | -10.92% |
| Real-mode Data | +40.38% | -1.17% | +11.81% | -10.11% |
| Code segment | -7.98% | +13.16% | +16.76% | -2.56% |
| Mixed Data/Stack/Code | +15.88% | +18.92% | +3.42% | +0.43% |

V1 wall medians also worsened the x64 ordinary Data path by 29.23%; wall
results alone are not used as a stable cycle claim. All raw rounds remain in
the receipt, including unfavorable results. V2 and V3 demonstrate that the
remaining x64 regression cannot be attributed only to wall scheduling noise.

Removing a wide C scalar is not automatically fewer machine operations:
x64 handles it natively. These alternatives change branches and dependencies
on the ordinary segment path; x86 can benefit from avoiding multiword work.
Disassembly was inspected, but these data do not isolate a unique branch as
responsible for the entire delta. The extracted-function screen also does
not reproduce whole-executor inlining or establish a Windows speed change.
This is enough to withhold these replacements, not enough to claim that all
segment optimization is exhausted. No production-wide qualification is
warranted for a rejected scratch-only replacement.

## Execution and next boundary

All compiler/probe work ran in bounded hidden background processes. The first
runner guessed a nonexistent prefixed x86 objdump executable; it stopped
before correctness/timing. The actual toolchain objdump path was corrected,
completed compile steps were reused, and that invocation failure is retained.
No product or test failure is hidden by the retry.

The next investigation should follow the actual operand read/write chain,
including transaction preparation, Core routing and video/MMIO reception,
and distinguish ordinary RAM work from guest graphics work. It must retain
AM386SXLV/V30 bus lanes, MMIO effects, ordering, timing, debugger and exception
boundaries. Icon-phase evidence remains the receiving workload; DOS DIR alone
cannot qualify that objective. No next candidate is declared implemented here.

No new full-suite, real Windows desktop or physical RDP test was run in S20.
S19 remains the published, fully qualified baseline. Research results and
hashes are archived before task-owned scratch cleanup; caches and older task
directories are outside that cleanup.
