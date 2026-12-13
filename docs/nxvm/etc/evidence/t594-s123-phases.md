# T594 S123 - DeskPro instruction attribution before DOS

[Counts, samples and selected source delta](t594-s123-phases.json).
Base ddcc8727c, following the [release comparison](t594-s122-pit.md).
Research only. No firmware, release, manifest or production edits.

## Same work

Use the integration session with disposable copies of the DeskPro INI
and the S106 hashed overlay inputs. Verify standard speed before start.
Pin x64 to logical processor 2 and x86 to 6 concurrently. Reuse the
Release graphs with GCC -O3, rebuilding cpu_instructions.c and memory.c
without PGO and linking without LTO. Observe the linear PC immediately
before each execution refresh. Stop on the first boot sector entry at
7C00h. Neither the Setup welcome nor the Enter response is included.

The census records the last non-prefix primary opcode selected in
ExecIns, using a sentinel for refreshes without such a selection.
This counts refreshes including repeats, not architectural retirements.
Both widths agree on the complete histogram, 41,855,658 refreshes and
292,192,777 guest ticks, matching the S121 boot checkpoint.

The eleven high-frequency sites in the S121 memory interval each
execute 983,040 times. They represent 10,813,440 refreshes (25.8%).
Two shift/rotate and two byte MOV sites, plus one each for STOS,
LOOP, SAHF, LAHF, LODS, XOR and LOOPE. No evidence for replacing this
mixed workload with one bulk memory operation.

## Where the worker spends time

Every 251st refresh, take RDTSCP immediately before and after CPU
refresh and at the next observation. Median elapsed TSC units below
are quantized down to multiples of eight. The gap includes probe
bookkeeping, timing capture, retirement, board service, waiting,
possible preemption and boundary checks. It cannot isolate device cost.
Samples include counter overhead and periodic sampling may alias.
They are not host CPU cycle counts or guest time. Do not add medians
to predict wall time. The receipt retains quartiles for large groups.

| Primary | Refreshes | x64 CPU / gap | x86 CPU / gap |
| --- | ---: | ---: | ---: |
| Short JMP | 5,868,404 | 896 / 1296 | 1176 / 1776 |
| Near CALL | 1,937,354 | 1560 / 2360 | 2056 / 3160 |
| STOS | 1,753,554 | 1160 / 1296 | 1656 / 1720 |
| LOOPE | 1,255,185 | 1200 / 1456 | 2096 / 1920 |
| LAHF | 1,245,204 | 456 / 960 | 680 / 1520 |

## Direct near control timing

Three primary opcodes E8/E9/EB together account for 7,805,847
refreshes (18.65%). This counts opportunities, not guaranteed calls
to a specific timing evaluator. Keep admission and prefix validation
first. Select the same direct form, zero additions and next-term
evaluation together before inspecting far privilege, task switch,
gate and ModRM details. Those reads have no side effects. Preserve
target preview before interrupt entry, unavailable target handling,
faults and existing clock grades. No state or dispatch table.

Private GCC x64 objects confirm the baseline reads mode and extracts
ModRM bits before dispatch. The variant branches to the near result
before those loads. x86 also branches before the main indirect switch.
Other forms pay an extra predicate. Both paths remain constant time.

## Fixed-work check

Remove opcode recording and per-step timestamps. Measure worker
QueryThreadCycleTime deltas from first refresh to boot entry. Only
cpu_timing_model.c changes between A (original) and B (+4/-6).
One pair per width. Both endpoints matched the census on both builds.

| Width | Order | A billion cycles | B billion cycles | Change |
| --- | --- | ---: | ---: | ---: |
| x64 | AB | 101.332 | 102.816 | +1.46% |
| x86 | BA | 142.417 | 146.726 | +3.03% |

No speedup demonstrated. With one pair, host load, layout and other
forms' extra predicate cannot be separated. Do not claim a proven
regression either. Keep the simplification under study in S124 by
moving operand and protection work to consumers inside the existing
dispatch. Compare against the recorded early branch and original on
matched work before release. No new model-specific behavior.
This research does not qualify the candidate for distribution.

A first scratch link caught reuse of an instrumented object by stem.
Use a separate untraced object name for both variants. No measurements
from the failed link. No release rebuild, desktop or suite rerun.
