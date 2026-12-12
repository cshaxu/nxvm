# T594 S63 - PC110 release attribution

The same pen prompt is reached in every completed observation. The latest
published pair is slower in these paired runs. Do not infer an opcode cause
or a stable percentage from release images. [Receipts](t594-s63-boot.json).

## Measurement

Clean ecfa8e9cd (S62), previous 5c925e5c2 (S59), intermediate b7a6d90be
(S61). Git supplied earlier release bytes directly to isolated work trees.
For each start, fresh copies of the same two CMOS seeds, INI and overlay
disks preserve relative layout. The private desktop native fixture from
test/app-myob300/integration filters MyPC110 instead. The JS observer measures
from start and checks the whole client every ~300 ms, using the first frame
for each marker. Times below are elapsed seconds. The memory line means
20096 KB OK. The DOS marker is Starting PC DOS with either cursor phase.
Transition means the first 640-wide capture at least 475 high. It can be
transient. Pen means the actual 640x475 location request, CRC 68a22286,
not a completed calibration. Selected frames were inspected visually.

| Image, launch order | Memory | DOS | Transition | Pen | DOS to pen | Process CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| S62 x64 | 7.419 | 24.481 | 41.418 | 46.647 | 22.166 | 46.188 |
| S59 x64 | 7.736 | 24.389 | 37.608 | 42.039 | 17.650 | 41.656 |
| S59 x86 | 9.356 | 28.843 | 45.826 | 51.645 | 22.802 | 51.609 |
| S62 x86 | 6.436 | 27.874 | 47.392 | 53.571 | 25.697 | 53.484 |
| S62 x64 sampled separately | 6.232 | 19.807 | 35.200 | 39.876 | 20.069 | 39.922 |
| S59 x64, affinity 4 | 8.312 | 23.444 | 36.399 | 40.864 | 17.420 | 38.703 |
| S62 x64, affinity 4 | 7.677 | 23.840 | 38.097 | 43.278 | 19.438 | 41.875 |
| S61 x64, affinity 4 | 7.951 | 23.631 | 37.816 | 42.418 | 18.787 | 40.375 |

The x64 reverse-order pair sets affinity mask 4 on the disposable App child
alone. The 4.608 s unpinned gap narrows to 2.414 s. The DOS-to-pen interval
accounts for 4.516 and 2.018 s respectively. On x86 the same interval costs
2.895 s more even though the DOS marker is earlier. Process CPU broadly
tracks elapsed time. The sampled S62 observation also shows large absolute
run variation. Frames do not prove identical retired work. No source speedup,
refresh rate, idle-time percentage or statistical guarantee follows.

## Sampling and routing

The separate x64 observer samples the busiest selected thread from about
three seconds in. It obtained 1,944 RIP samples, zero failures and 0.146 s
accumulated suspension. Relative offsets map to the preceding text symbol
in the exact PE using its preferred base and nm. Inlining and sampling skid
prevent exclusive costs. This does not measure every presentation thread.

| Symbol | Before DOS | DOS to transition | Transition to prompt |
| --- | ---: | ---: | ---: |
| ExecIns | 96 | 102 | 30 |
| execution_refresh | 64 | 86 | 21 |
| Machine run | 51 | 60 | 14 |
| All samples | 890 | 810 | 244 |

The first three account for 524 samples. Scheduler advance and physical
reads add 81 and 80. Keyboard projection and signal read total 68. The
release disassembly places 45 and 25 samples immediately after REP MOVSL
and STOS in ExecIns (RVA 1020f2 and 10206a). These copy 228 checkpoint
bytes and clear 96 timing bytes. Keep exception recovery and the existing
single timing owner. Counts do not establish the removable cost.

- ExecPrefetch already copies the available bytes into opcodes. A successful
  first _s_read_cs hit copies the first byte out of prefetch and writes it
  back to opcodes. Investigate direct use of the already delivered first
  byte at initial dispatch. Keep the single fetch path for missing bytes,
  prefixes crossing a limit, wrapping, faults and invalidation. A nonzero
  oplen by itself is not a proof of validity across the entire instruction.
- The 8042 adapter repacks keyboard signals into a narrower record. The
  LED field and callback ownership differ. Never retain signals across
  callbacks or attach chips directly to each other's private state.
- Do not substitute a host sleep, firmware address exception or predicted
  device result for observed guest execution. Leave asynchronous entry and
  the Machine retirement checks live.

## Decision and limits

S61 sits between the pinned endpoints, 1.554 s above S59 and 0.860 s below
S62. S61 changed the scheduler and S62 the 486 AGI calculation. Both
intervals and all three CPU totals differ. One sample each, changed layout
and retained profiles do not isolate either patch. Next compare identical
guest work without PGO, count actual first-byte opportunities and timing
and check architectural state and guest ticks before accepting any shortcut.
Use separate release receiving. No performance rollback from these data alone.

All eight completed runs preserved inputs and passed pause, resume and
clean exit. The first S62 x86 attempt stopped on EBUSY. The fixture sends
frame-ready before closing an exclusively opened file. Subsequent scratch
runs close it before notification. No committed test change. One invalid
scratch width label and an unmatched affinity edit stopped before launch.
The original title-only native fixture digest is recorded in the
[S59 receipt](t594-s59-fdc-delivery.json). No manual RDP test, full suite,
new build or deployment. No production changes. Scratch only includes
generated captures, scripts and private inputs. The guest modified its
private DSTN CMOS copies. Owner seeds are untouched.
