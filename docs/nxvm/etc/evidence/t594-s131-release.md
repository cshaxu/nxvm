# T594 S131 - Standard-speed release attribution

[Receipts](t594-s131-release.json). Research only. Compare the S128
release at 62287e26f (A) to S130 at 1f6ea405a (B). Verify PE hashes
against the delivery records. Only standard speed, queried before each
start. Reuse private S106 overlay copies and verify hashes before and
after. DeskPro uses Console in the disposable INI. IBM uses the original
Console configuration. No original INI or media edits.

## Hidden Console

Pin the guest process to logical processor 2 for x64 or 6 for x86.
Run one at a time. Time from sending start to the first visible Setup
welcome with its Enter instruction unchanged for one second. Exclude
that confirmation second. Press Enter once (30 ms requested hold),
then require the default settings text to persist another second.
Confirm pause and exit. Poll with 12 ms sleeps before Enter and 5 ms
after it. Windows tick resolution, scheduling and display delivery
limit precision. Do not combine Enter samples with earlier scan rates.

| DeskPro | First KB ms | KB to detection ms | Detection to stable ms | Stable ms | Enter ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 B | 24188 | 41140 | 2110 | 67438 | 203 |
| x64 A | 19906 | 42625 | 1953 | 64484 | 218 |
| x64 A | 19000 | 39359 | 1954 | 60313 | 281 |
| x64 B | 22328 | 45453 | 1969 | 69750 | 203 |
| x86 A | 32250 | 64031 | 2797 | 99078 | 266 |
| x86 B | 26562 | 51422 | 3125 | 81109 | 297 |
| x86 B | 27062 | 57750 | 3078 | 87890 | 312 |
| x86 A | 29063 | 61218 | 3172 | 93453 | 266 |

DeskPro x64 mean 62.3985 to 68.594 s (+9.93%), process cycles to
Enter prompt +8.07%. 3.805 s of 6.1955 s additional time precedes
even the first KB counter. Both orders slower again. x86 mean 96.2655
to 84.4995 s (-12.22%), cycles -10.75%. Its direction changed from
[S130](t594-s130-classification.md). Within one image the largest
range is 4.171 s x64 and 6.781 s x86. Enter improved on x64 this time,
but worsened on x86 again. Host scheduling, retraining and launch
order remain confounders. No proof of a universal throughput gain.

## Linked code

Disassemble the four released DeskPro images with the matching GNU
objdump. Record the distance to the next symbol, disassembly line
count, named call sites and timing callees. Both A widths call the
string/port and 386 fallback functions directly inside execution
refresh. Both B widths lack those calls and standalone text labels.
The refresh span grows from 14,080 to 14,608 bytes x64 and shrinks
from 18,352 to 17,872 x86. ExecIns spans stay at 10,256 and 10,000.
This is evidence of changed optimization boundaries, not a measure of
executed instructions or proof that instruction cache misses caused
the x64 slowdown. The S130 within-image control held layout fixed and
used out-of-line evaluators. It cannot rule out this release effect.

| IBM control | A ms | B ms | Enter A/B ms |
| --- | ---: | ---: | ---: |
| My5160 x64 | 35281 | 35296 | 454/469 |
| My5160 x86 | 35297 | 35313 | 422/453 |
| My5170 x64 | 20532 | 20172 | 187/171 |
| My5170 x86 | 31140 | 28187 | 281/281 |

One pair each, BA x64 and AB x86. My5160 is within a timer step.
My5170 recorded a reduction, particularly x86, with no replication
to establish its magnitude. No manual Window or RDP qualification.

## DeskPro Machine control

Use the integration session with standard speed, private overlay inputs,
GCC -O3 without LTO at link, recompile the profiled CPU and memory units
without feedback, and reuse cached libraries. The other two private
units record refresh and timing-selection visits. The reader polls the
published frame every 8 ms and reports approximate transitions to the
worker every 256 refreshes. Phase 3 alone is a synchronous PC check.
One Enter through Machine after a second, no CLI or native keyboard.
The probe process stops at the first default settings observation.
Elapsed time from first refresh includes instrumentation and cannot be
substituted for release time.

| Phase | x64 s cumulative | x86 s cumulative | Refreshes x64 / x86 cumulative |
| --- | ---: | ---: | ---: |
| 1 First KB OK | 24.609 | 31.844 | 19022080 / 19020032 |
| 2 Final 2048 KB OK | 37.328 | 49.235 | 29839616 / 29841664 |
| 3 First boot PC 7C00h | 55.484 | 71.938 | 41855658 / 41855658 |
| 4 Setup detecting | 77.047 | 97.532 | 56151552 / 56145664 |
| 5 Enter prompt | 79.390 | 100.563 | 58002176 / 58001664 |
| 6 Enter request | 80.406 | 101.579 | 58715904 / 58510848 |
| 7 Defaults | 80.625 | 101.875 | 58892800 / 58689280 |

Both match S129 at tick 292192777 and sampled PC/tick hash
35c50eb4849b55ed (every 65536 refreshes) on entry. The memory count
finishes about 12 million refreshes before boot. Firmware accounts
for about 72% of visits to the prompt. The extra second before Enter
adds different amounts of guest work. The response itself takes about
177k and 178k refreshes, not a matched instruction trace.

Receipt phase arrays contain refresh count, linear PC in hex, tick,
ms, worker cycles and rolling hash. Top opcode counts exclude prefixes.
PC samples every 251st refresh use 16-byte blocks modulo 1 MiB and
omit blocks with at most 20 hits per interval. These are frequencies,
not time shares. Release interval arrays record the five timing columns
above followed by process cycles in millions to the prompt and from
Enter to defaults. Log hashes refer to transient outputs.

## Next decision

In the x64 control E4h occurs 2,068,138 times before boot and
1,757,402 more before detection. E6h adds 856,609 during that load
interval. The same timer sites recur as in [S121](t594-s121-phases.md).
The classifier has already resolved the real-mode form, but the 386
path selects a protected pair before checking PE in each arm. Investigate
moving the mode decision ahead of this second selection. Confirm what
GCC already folds. Preserve REP rejection, permission rows, form IDs and
repeat state. Compare a fixed-work control without feedback, then
isolate effects of link layout before crediting any release change.
Do not bypass a single port transaction or infer idle time from PC.
