# T594 S64 - Pre-PGO source attribution and initial opcode reuse

Baseline d96d6197a. [Measurements and exact scratch diff](t594-s64-fetch.json).
The experiment changes neither deployed software nor the stable profiles.
The only production differences since 5c925e5c2 are the scheduler
(S61 b7a6d90be) and 486 address dependencies (S62). S63's release observations
included code layout and profile effects. They are separate from these runs.

## Controlled workload

Use the two stable Ninja Release graphs. Derive the original GCC commands for
memory.c and cpu_instructions.c without feedback flags. Also compile
machine_scheduler.c and cpu_timing_model.c for their corresponding revisions.
Prepend all four objects in the same order before the unchanged Machine, CPU
and FPU archives. The only graph sources using feedback were the first two.
Link the unchanged [S52 workload.c](t594-s52-retirement-handoff.json) with
O3 and LTO. Run on mask 4 in order S59, S61, S62, direct, then reverse.
Use process user plus kernel time, elapsed time and process cycle counters.
Counter-instrumented trials are excluded from these means.

| Image | x64 CPU s | x64 elapsed s | x86 CPU s | x86 elapsed s |
| --- | ---: | ---: | ---: | ---: |
| S59 | 5.4453 | 5.9661 | 7.8750 | 8.4335 |
| S61 | 5.4766 | 6.0403 | 7.8203 | 8.7884 |
| S62 | 5.8750 | 6.5230 | 7.7500 | 8.2601 |
| Direct | 5.5859 | 6.2098 | 7.7813 | 8.3754 |

The S62 x64 cost increase versus S61 was 0.8125 s on the first pass,
then -0.015625 s in reverse. This pair does not establish a stable AGI
regression. Direct versus S62 reduced CPU time on both x64 passes
(mean 4.92%). x86 split directions, mean 0.40% higher. Do not claim a
general x86 speedup. All 162 cases agree across widths and variants on
profile, mapping, cache, retirement count 1,549,105, ticks, stop and EDX
15,552. AM386SXLV and 486SX cover three mappings each, plus the 486
cache-enabled versions. This loop exercises FAT12 work, not firmware.

## First-byte ownership

ExecFetchBoundary resets the decoded length. ExecPrefetch either keeps the
verified range or performs the ordinary logical read bounded by page, segment
and profile. It copies the available bytes and sets oplen. At initial primary
dispatch the valid first byte is already present. The old hit copied it to a
local and then stored it back into the same decoder record. No guest read,
memory callback, page check or bus service can be saved on this hit.

The scratch change initializes the existing is_prefix local to false. Only
the first iteration may consume opcodes[0] directly, with a valid prefetch,
nonempty range, original EIP and no V30 upper-bit truncation. Subsequent
prefix iterations retain _s_read_cs, including length and wrapping checks.
The 8080 branch remains earlier. Breakpoint and failed fetch returns remain
earlier. Preview, ordinary operands, prior-instruction recovery, timing,
observations and the sole primary dispatch are unchanged. No new cache or
durable state. The diagnostic provider borrows an observation, not authority
to rewrite the live instruction. Do not extend eligibility to arbitrary
bytes using oplen alone.

In a separate shadow build each eligible local byte was compared against
the original read and exception flag. On each width 13,941,945 of
16,083,945 primary-loop visits qualified, zero mismatches. The rest include
prefix continuations. Fourteen existing tests relinked with the uninstrumented
candidate CPU object passed on each width. These include wrapped immediate
and length checks, faults, signals, queue handling, debug, cache, 486 timing,
V30 native, 8080, lock and REP, Machine locality, executor and paging.

## Actual PC110 workload

The same four source object sets were linked separately into the x64 PC110
graph with one identical scratch Machine observer. No PGO, no change to the
published images. Every 2^20 CPU refresh calls the observer records elapsed
guest ticks and linear PC before refresh, current worker user plus kernel
time and wall clock. These rounds can include REP continuations or faults.
The number is not a retired instruction count. The [S52 private desktop
observer](t594-s52-retirement-handoff.json) used an unchanged INI copy,
fresh copies of both CMOS seeds and overlay disks and affinity mask 4 for
the owned process. Order S62, direct, S61, S59. First observed Starting PC
DOS with either cursor phase, then the full 640x475 prompt CRC 68a22286.
The observations include polling uncertainty and the log itself. Normal
pause, resume and exit succeeded. Original inputs retained their hashes.

| Source | DOS s | Prompt s | Worker CPU s to common round |
| --- | ---: | ---: | ---: |
| S62 | 25.574 | 45.991 | 42.984 |
| Direct | 25.009 | 45.445 | 42.578 |
| S61 | 26.692 | 48.345 | 44.984 |
| S59 | 25.391 | 47.193 | 43.594 |

All 66 checkpoints coincide, including round 68,157,440 at 343,935,115
ticks and linear PC 1,245,741. The JSON stores these common values once
and per-case relative CPU seconds and elapsed milliseconds. The records
do not assert identical intermediate state at every instruction.

## Review decision

The release ordering in [S63](t594-s63-boot.md) does not reproduce here.
The latest pre-PGO baseline reaches the prompt 1.202 s before S59, with
no evidence of additional guest work. A release-only difference can include
training, layout and host variation. None is established as the sole cause.
Keep the S61 and S62 simplifications. Direct saves 0.406 s worker CPU at
the common point and 0.546 s elapsed to the prompt in one run. Most of the
observed difference is before DOS. This is not a reliable boot speed claim.

Select the +8/-2 first-byte change for S65 on confirmed duplicate work
and no substantial observed regression. Retain the exact reviewed guard,
verify the manifest, retrain both widths and receive all sixteen products
and suites. No manual RDP, x86 native boot or new release in this step.
