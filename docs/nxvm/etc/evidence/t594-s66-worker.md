# T594 S66 - PC110 worker cost and decoder layout

[Measurements, scripts and compiler offsets](t594-s66-worker.json) on
d98ad595c with the [S65 release](t594-s65-opcode.md). Each run used the
same x64 PE, original INI, CMOS seeds and two disk hashes. All reached
the private desktop 640x475 locator CRC 68a22286, paused, resumed and
exited with source inputs unchanged. Only the two middle child processes
had affinity mask 4 applied. No host policy or product setting changed.

## Timing

Seconds from start, first sampled DOS and pen frames. GetThreadTimes
uses user plus kernel time relative to the initial snapshot. The same
thread led both checkpoints in each launch. Thread enumeration samples
only this child at markers without suspending it. Short-lived threads can
escape the snapshots. Accounting granularity, frame sampling (~300 ms),
and separate reads limit precision. Busiest thread is a worker proxy,
not a symbol-level attribution.

| Order | DOS elapsed | DOS busiest | Pen elapsed | Pen process | Pen busiest | Pen process Gcycles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Default 1 | 25.999 | 25.734 | 47.868 | 47.625 | 47.281 | 95.01 |
| Mask 4 first | 23.816 | 22.422 | 41.900 | 40.313 | 40.094 | 80.33 |
| Mask 4 second | 22.510 | 21.672 | 40.511 | 39.203 | 38.984 | 78.59 |
| Default 2 | 25.327 | 25.125 | 47.213 | 47.094 | 46.828 | 93.92 |

The busiest thread accounts for over 99% of process CPU in all four
observations. DOS-to-pen cost on that thread is 21.55 and 21.70 s under
default scheduling and 17.67 and 17.31 s with mask 4. The elapsed means
are 47.541 and 41.206 s. Process cycles also fell. This cannot be
explained entirely by a longer wait off CPU in the default runs.
The earlier S65 6.902 s wall/process gap did not recur. These four runs
do not identify migrations, core class, hardware frequency or the
precise cause of variation. A visual marker cannot prove identical guest
work. Keep default scheduling for users and hold placement fixed for
paired source comparisons. No new affinity policy or UI shortcut.

## Architecture decision

- The Machine loop reads ticks and event_ticks from a by-value result.
  Disassembly of both released machine_run symbols immediately after
  _execution_refresh shows field loads (x64 offsets 0x48 and 0x28, x86
  pairs starting at 0x20 and 0x40). No out-of-line timing capture or
  full result copy here. A borrowed pointer would expose internal storage
  without removing a demonstrated copy.
- Machine already opts out of completed observations when appropriate.
  Preserve standalone observations, asynchronous reuse and fault recovery.
  Do not suppress 486 access accounting based on the absence of a debugger.
- Current private decoder stores count, length, bytes and CS/IP after
  512 memory records and 32 observed values. Moving those fields before
  oldcpu moves opcodes from offset 4939 to 357 on x64 and 4907 to 325 on
  x86. Total sizes stay 4968 and 4936. Preview can copy one contiguous
  region ending at oldcpu, 380 instead of 356+32 bytes on x64, 348
  instead of 324+32 on x86. The two trailing dispatch flags are only
  consumed by execution handlers, which preview must never call.
  Keep the checkpoint and all debugging capacity. Verify the full private
  layout rebuild, preview paths, profile rebind, fault, memory, timing and
  fixed work before adoption. No speed claim from offsets alone.
- cpu.c state initialization and reset each immediately recheck context
  after rejecting null inputs. Flatten those redundant blocks. Retain
  the outer validation and distinct reset state semantics. No cycle
  savings assumed for removing compiler-eliminated conditions.

No production build, release refresh, test suite or manual RDP run in this
research step. No user media, shared ABI or other product changes.
