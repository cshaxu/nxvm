# T594 S110 Release phase and code audit

Recomputed the [S109 measurements](t594-s109-stable.json) from adjacent
markers. Each entry is B minus A in milliseconds and billions of process
cycles. Negative means less. The phases end at first KB, Setup detection
and complete Enter instruction. These standard-speed observations include
all process threads. They do not measure isolated CPU instruction cost.

| Machine and order | Start to KB | KB to detection | Detection to prompt |
| --- | ---: | ---: | ---: |
| 5160 x64 | +16 / -0.05 | -32 / +1.81 | +16 / +0.35 |
| 5160 x86 | 0 / +0.42 | +16 / -1.08 | -16 / -0.11 |
| 5170 x64 | -374 / -0.30 | -5157 / -7.98 | -265 / -0.30 |
| 5170 x64 reverse | +47 / +0.05 | +344 / +0.31 | +63 / +0.08 |
| 5170 x86 | +265 / +0.44 | +2001 / +3.27 | +15 / +0.07 |
| 5170 x86 reverse | -94 / -0.26 | +1704 / -0.11 | +109 / +0.25 |
| DeskPro x64 | -1500 / -1.47 | -4952 / -5.51 | -392 / -0.41 |
| DeskPro x64 reverse | -5750 / -4.03 | -9969 / -11.75 | -578 / -0.53 |
| DeskPro x86 | +4969 / +8.07 | +3813 / +8.17 | -125 / -0.04 |
| DeskPro x86 reverse | +10296 / +8.05 | +469 / +3.04 | -15 / -0.24 |

First KB is a counter, not the end of POST. For DeskPro x86 both pairs
already show about eight billion extra cycles by that early point.
The last phase costs slightly less. On 5170 x86 the middle phase
accounts for most of the elapsed change but cycles disagree by order.
Pacing can mask cycle changes on 5160. No measured change in elapsed
time there proves a specific limiting mechanism.

## Linked code

Verified all twelve executable hashes against S109. Compare b518a2c46
with a287ba9bc using nm -n and objdump -d --no-show-raw-insn. For
DeskPro compare symbol spans to the next higher text symbol, stripping
instruction addresses, numeric targets before named labels and comments.
Spans include alignment. The only production source diff is PIT.

| DeskPro symbol | x86 span bytes A to B | x64 span bytes A to B |
| --- | ---: | ---: |
| x86_pit_write_register | 1088 to 1136 | 1136 to 1168 |
| x86_pit_advance | 4368 to 4368 | 3712 to 3712 |
| x86_pit_ticks_until_next_output | 1328 to 1328 | 1120 to 1120 |
| x86_core_machine_run | 9120 to 9120 | 9264 to 9264 |
| x86_core_machine_advance_scheduler | 4752 to 4752 | 3952 to 3952 |
| _e_loopcc.lto_priv.0 | 240 to 240 | 272 to 272 |
| _e_jcc.lto_priv.0 | 192 to 192 | 144 to 144 |

Only the write function differed in normalized instructions in this
sample. Advance moved 48 bytes on x86 and 32 on x64, Jcc moved 64 on
both, and the other listed entries stayed put. DeskPro .text grew
64 bytes in each width. 356 x86 and 536 x64 matched text names moved
64 bytes (nm names with leading underscores stripped, last occurrence).
No evidence of a changed CPU algorithm in those spans. Address movement
alone does not establish an instruction cache or branch prediction cost.

## Decision

Keep the measured latch work reduction from [S107](t594-s107-pit.md).
Test the early path at fixed work before another whole boot. Hold all
other code fixed and vary PIT placement independently of latch behavior,
checking elapsed ticks, edges and observed counts. Include small and
zero device advances because board_advance.c calls the chip after
source-to-device clock conversion even when no device tick elapsed.
Do not add padding to production or infer a regression from total
elapsed time alone. No new guest runs, build changes or publication.
