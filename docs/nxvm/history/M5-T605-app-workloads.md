# M5 T605 App test workloads

## S2 admission and S3 changes

Admission c87c61872 follows withdrawn S1. See the
[historical ledger](../proposals/m5-app-acceptance-performance.md#s2-workload-ledger)
for the same owner boundaries in T604 S13. Only Windows. No warmup,
baseline rerun, guest modifications, clock changes or deadline changes.

- My5160, My5170, MyDeskPro386 and NXVM use the shared test reader
  for DOS glyph polls. Read the published frame once, copy at most 2000
  glyph bytes and avoid clearing a full pixel buffer. Graphics cannot
  satisfy a text checkpoint. Preserve full frame diagnostics. Standard
  Setup and Turbo floppy boots are separate contracts.
- NXVM retains single steps until boot entry for media changes. Only
  batch the payload ending in CLI and HLT, charging the same budget.
- MyPC110 and MyOB300 reuse two size-sensitive DIBs. Clear before each
  PrintWindow, flush and compare all bytes. Keep fresh CMOS, real guest
  arrivals, control actions, exact pixels and media hashes. Soft firmware
  probes still observe POST, DMA, FDC, timer and interrupt boundaries.
- MyNES serializes a stable rejection baseline once per state. Check the
  entire state after every rejected input, including all CNROM banks.
  Keep the different ROMs and frame, text and trap checks.
- MyRaidenII selects transparent tiles in the same loaded bank instead
  of reloading all images four times. Keep all five draws and colors.
- RunOS reads the entire disk in larger blocks for both hashes. Use
  the existing process wait to poll login without the extra 800 ms sleep.

## S4 qualification

Initial run cd5a0af3-58e1-4452-b505-6699a5a9a613 stopped dispatch after
repository.myob300-desktop-data caught a changed PNG digest. Both real
desktops completed. Restore default deflate and retain the existing
byte digest, CRC and full pixel readback. Desktop script changes are
outside handoff.js runtime leaves. A new publication was required.
The failed attempt cost 356.522 s including 126.883 s build and
472.089 cumulative batch seconds across 27 batches. Keep both receipts.

Cumulative Ninja edge seconds by source or unique test/product output
owner. Entries show compile count/seconds and EXE count/seconds.
First build includes shared receiver relinks, two mixed archive actions
(4.20 s), two configuration passes (28.4 s) and generation (16.7 s).
Recovery reused all configurations, no archive work. Publication is
stage plus install in ms for the accepted run. Mixed timings stay joint.

| Owner | First C | First link | Recovery C | Recovery link | Publish ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| x86-nxvm | 8/34.74 | 2/2.37 | 0 | 0 | - |
| Mixed | 0 | 3/8.16 | 0 | 0 | - |
| NXVM | 16/74.17 | 109/339.43 | 2/5.61 | 3/10.13 | 44.2 |
| My5160 | 2/4.47 | 4/14.57 | 2/6.22 | 2/7.59 | 31 |
| My5170 | 2/4.66 | 13/36.62 | 2/5.68 | 2/6.93 | 31 |
| MyDeskPro386 | 2/4.62 | 46/97.53 | 2/5.72 | 2/5.94 | 29.7 |
| MyPC110 | 2/5.70 | 5/24.49 | 2/5.70 | 3/9.93 | 68.6 |
| MyOB300 | 3/12.15 | 3/8.71 | 2/5.68 | 3/6.62 | 43.1 |
| MyNES | 4/9.48 | 4/6.06 | 2/4.70 | 2/2.70 | 15.2 |
| MyRaidenII | 4/10.54 | 4/7.45 | 2/4.61 | 2/4.30 | 23.8 |
| RunOS | 2/17.01 | 4/5.10 | 1/5.04 | 3/2.87 | 16.1 |

No duplicate output within either build. Other shared owners had no
reported compile, archive or EXE actions. Repeated release work across
attempts is charged to recovery.

Accepted run d8c9b814-18b7-492b-9e6d-7cf7ef79d477 took 288.232 s.
Prepare 6.168, build 20.490, candidates 1.874, preflight 0.009,
discovery 1.331, verification 3.275, publication 0.447, checkpoint
0.316, tests 251.404 and finish 2.916 s. This recovery and the failed
attempt cost 644.754 s together excluding diagnosis and Git. The
first attempt did not finish the test suite. No second baseline run.

Both widths passed source gates (24.609 and 24.309 s overlapping).
All 1603 prior registrations plus 37 repository rows, including 171
integrations overall. 1558 direct, 82 equivalent, zero historical test
reuse. Workload inventory 1081 source paths. All 20 published hashes
matched, including RunOS preview. Frozen identities matched ac7526e3.
No identical duplicate object digest per source within one ABI.

Seconds from owners.json, supervisor logs and JUnit. Span covers first
through last batch including gaps. Joint phases are not assigned to
Apps. Batch work 1632.156 s, JUnit 1571.330 s. Batch span 220.37 s
across 179 batches, about 7.41 of 8 slots occupied on average. The
final tail waited on DeskPro Setup. No four-slot or isolated speed claim.

| Owner | Direct | Equivalent | Checks | Unit | Integration | JUnit | Batch work | Span |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lib | 143 | 17 | 0 | 42.55 | 18.24 | 55.04 | 60.79 | 138.48 |
| emulator | 40 | 6 | 0 | 8.95 | 0 | 7.71 | 8.95 | 126.78 |
| x86-debug | 18 | 6 | 0 | 7.21 | 0 | 6.01 | 7.21 | 42.04 |
| x86-ibmpc | 14 | 6 | 0 | 4.23 | 0 | 3.18 | 4.23 | 39.55 |
| x86-core-base | 30 | 4 | 0 | 3.44 | 0 | 2.77 | 3.44 | 38.31 |
| x86-core-soft | 376 | 13 | 0 | 169 | 0 | 165.46 | 169 | 81.02 |
| x86-core-whp | 12 | 0 | 0 | 1.47 | 7.49 | 8.24 | 8.96 | 8.97 |
| x86-nxvm | 462 | 11 | 0 | 149.39 | 0.46 | 144.55 | 149.86 | 64.14 |
| repository | 22 | 15 | 130.74 | 3.48 | 0 | 127.66 | 134.22 | 199.28 |
| mynes | 123 | 1 | 0 | 15.97 | 68.02 | 76.36 | 84 | 89.55 |
| myraidenii | 29 | 1 | 0 | 11.05 | 8.63 | 18.29 | 19.68 | 74.45 |
| nxvm | 127 | 1 | 0 | 53.44 | 101.14 | 146.74 | 154.57 | 101.28 |
| myob300 | 4 | 1 | 0.55 | 1.09 | 121.3 | 121.6 | 122.94 | 124.77 |
| mypc110 | 41 | 0 | 0 | 2.16 | 362.86 | 360.35 | 365.02 | 180.64 |
| my5160 | 8 | 0 | 0 | 0.81 | 56.59 | 55.62 | 57.4 | 86.35 |
| my5170 | 18 | 0 | 0 | 3.15 | 50.43 | 51.47 | 53.58 | 82.02 |
| mydeskpro386 | 63 | 0 | 0 | 17.54 | 128.51 | 143.3 | 146.05 | 109.27 |
| runos | 28 | 0 | 0.78 | 3.88 | 77.59 | 76.96 | 82.25 | 129.06 |

## Findings and disposition

Excluding repository rows, cumulative work grew from 1411.799 to
1497.936 s. Nine Apps alone grew from 1004.375 to 1085.488 s.
Unit 61.926 to 109.091, integration 941.043 to 975.068, checks 1.406
to 1.329 s. These are single observations under concurrency.

- Snapshot 6.164 to 5.436 and graphics 4.919 to 3.128 s combined.
  Unmodified MyNES NROM 11.25 to 13.40 and MMC3 TMNT3 7.79 to 9.45.
  RunOS SP2 26.025 to 22.731. NXVM keyboard 10.629 to 9.884 and
  lifecycle 11.424 to 10.672. Floppy unit 8.017 to 8.868 despite fewer
  machine calls. No proof of a net App-wide gain.
- Matching first-build link outputs to CTest commands isolates 28
  NXVM x64 unit executables at 36.463 versus 6.055 s. 26 exceeded
  one second versus one before. The other seven took 2.536 versus
  2.108 s. Even topology and ownership cases without DOS polling
  increased. JUnit includes process startup. It cannot identify the
  cause of the common launch delay. DeskPro D4 and Machine contract
  tests also rose from 0.11 and 0.13 to 1.00 and 1.01 s.
- My5160 and My5170 floppy 15.761 to 17.608 and 19.876 to 23.322.
  DeskPro floppy 53.659 to 56.146 and Setup 61.856 to 62.849.
  Firmware work remains compulsory. MyPC110 cold 62.611 to 67.451,
  resume 70.817 to 75.055 and desktop 153.514 to 157.310.
  MyOB300 desktop 118.771 to 121.031 s. Capture counters below.
  Poll cadence 0.3 s. These host intervals can overlap guest execution.
  The remainder includes waiting and lifecycle work and cannot be
  charged entirely to guest CPU.

| Probe | Frames | Allocations | Input ms | Stage ms | Capture ms | Hash ms | PNG ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| PC110 fresh | 171 | 11 | 61 | 18 | 5944 | 64 | 339 |
| PC110 cycle | 311 | 17 | 54 | 19 | 15224 | 100 | 272 |
| OB300 cycle | 385 | 16 | 115 | 26 | 15320 | 306 | 1979 |

## Quality and follow-up

Seven-point review covered validation at existing boundaries, one-way
test dependencies, shared observation and immutable reference reuse,
bounded loops, named capture ownership and counters, measured workload
and source-matched checks. No production or public Machine API change.
No skipped cold starts or reduced vectors. Match all checks to the same
accepted receipt before deleting temporary media.

All four named PCs still exceed 100 cumulative integration seconds.
No new isolated proof for the shared minute or private 120 s targets.
Prior RunOS and MyNES private evidence remains historical. The
[queued follow-up](../proposals/m5-app-acceptance-performance.md#guest-execution-and-isolated-app-budgets)
owns those missed budgets, the relinked executable timing investigation
and fresh isolated evidence. Functional delivery closes T605 with these
performance limits explicit.

S3 P1-P5 d0f1ecd5a through f9873e4b6 and S4 P1-P4 b93c06c13
through 88a0abdb8 delivered by owner. Both run cleanup previews and
application agreed on 1017 files, 577006765 bytes and zero remaining
selected targets. Retain receipts, logs and persistent build caches.

## S5 allocation correction

[Portable test import](M5-T605-portable-tests.md) retains S1 P1-P9
originally labelled T606 in Git. The owner reclassified the completed
import as T605 S5 before S6. Retire T606 as a historical alias and
preserve bcb77d32f and all predecessor IDs. This one-off exception
does not change shared allocation rules. No replay or history rewrite.

## S6 workload repairs

Owner admission f5e292ad3. Base bcb77d32f, all nine Apps, Windows only.
Shared owns root unit links, NXVM owns PC fixture composition, Setup
and desktop tests, MyNES owns its ROM driver. S7 includes MyRaidenII
and RunOS publication. No guest, production source, ABI or Soft timing
change. One combined acceptance after code complete, no control runs.

- S4 relinked 28 of the x64 NXVM unit executables in its first attempt.
  S5 only linked release outputs and two RunOS helpers, yet 29 of the
  33 x64 unit EXEs excluding the timed floppy and script entries still
  exceeded one second. Median CTest time was 1.283 s, against 0.197 s
  for x86. Relinking alone cannot account for the delay. JUnit includes
  startup and teardown. It cannot attribute host internals.
- Give native App units deterministic PE link timestamps. Preserve
  release timestamps. Split presentation capture out of the PC session
  archive. Ninja capture dependency count x64 93 to 15, x86 80 to 10.
  This removes 148 unrelated link edges for capture edits. The first
  migration still relinks consumers. No simulated rebuild or claimed
  cache saving. All 442 x64 and 438 x86 flagged EXEs had zero PE time.
- Use Setup's existing Enter prompt and the actual window arrival.
  Keep Standard speed, screen, follow-up Setup and pause assertions.
  For all six MyNES ROMs observe the driver's trap/breakpoint signal
  after every slice instead of copying full CPU state. Keep both frame
  types, 20000 slices and final trap proof.
- S5 cffd349c captured POST 102 after stop/start, following successful
  fresh and first two cycle arrivals. The documented 640x400 error
  images 481bc974 and d92cec49 alternated 127 times. Second phase
  at 71.791 s, last at 303.554 s. The new predicate recognizes that
  pair in either order and rejects the run after normal cleanup. This
  would identify that failure 231.763 s before the last error frame.
  Never accept either image or auto-retry. Retain the original deadline.
  See [historical timing evidence](../etc/evidence/t594-s171-receivers.md#pc110-overrun-replay).
  Only the PC110 probe child runs at above-normal Windows priority to
  limit host scheduling interference. This is not a guarantee against
  preemption. Keep the 498-tick policy, 3 ms limit, fresh CMOS, inputs,
  real reset, stop/start, screenshot, hashes and orderly exit.
- Seven gates reviewed. Existing registration and driver boundaries,
  no duplicate emulator or success path, single comparison for the
  two blink phases, named helpers and bounded waits. Test-only inputs
  retain previous ownership. Measure joint phases and per-owner work.
  One observation per required path. No isolated or four-slot inference.

## S7 qualification

Run cd982281-9e96-4eb1-909c-a3440479aeab, publication
ab30d3a2-10c2-421c-848e-9a7876865855. One attempt 415.987 s.
Preparation 5.956, build 133.777, candidates 1.894, preflight 0.014,
discovery 1.974, verification 3.420, publication 0.509, checkpoint
0.391, tests 264.793, finish 3.255 s. Build included 28 compiler,
six archive and 425 EXE actions. Two main configurations took 14.1 s
each in parallel. Checks took 37.730/37.696 s overlapping. All 20
hashes matched. Pin ed6c36a5 matched all eight trees. Same selection
as S5 by graph, group and name. All 1433 units, 171 integrations and
38 checks passed, 1560 direct, 82 equivalent, no history or retry.
181 batches, 1627.432 cumulative seconds over 220.194 s span,
7.39/8 slots, JUnit 1565.740 s. End tail DeskPro and NXVM media.
Span includes gaps. Batch work includes supervisor overhead.

| Owner | Direct | Equivalent | Checks | Unit | Integration | JUnit | Batch work | Span |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lib | 143 | 17 | 0 | 48.18 | 18.32 | 60.55 | 66.5 | 142.03 |
| emulator | 40 | 6 | 0 | 9.46 | 0 | 8.42 | 9.46 | 123.89 |
| x86-debug | 18 | 6 | 0 | 7.95 | 0 | 6.97 | 7.95 | 46.99 |
| x86-ibmpc | 14 | 6 | 0 | 4.86 | 0 | 3.89 | 4.86 | 43.8 |
| x86-core-base | 30 | 4 | 0 | 3.22 | 0 | 2.4 | 3.22 | 42.56 |
| x86-core-soft | 376 | 13 | 0 | 155.6 | 0 | 152.21 | 155.6 | 81.04 |
| x86-core-whp | 12 | 0 | 0 | 1.65 | 9.16 | 10.05 | 10.81 | 10.81 |
| x86-nxvm | 462 | 11 | 0 | 141 | 0.9 | 136.47 | 141.9 | 56.9 |
| repository | 24 | 15 | 143.84 | 6.08 | 0 | 140.07 | 149.93 | 199.73 |
| mynes | 123 | 1 | 0 | 24.65 | 55.22 | 74.22 | 79.86 | 91.33 |
| myraidenii | 29 | 1 | 0 | 14.28 | 8.2 | 21.35 | 22.48 | 77.41 |
| nxvm | 127 | 1 | 0 | 55.99 | 103.56 | 151.75 | 159.54 | 104.13 |
| myob300 | 4 | 1 | 0.49 | 1.81 | 122.83 | 123.85 | 125.13 | 128.89 |
| mypc110 | 41 | 0 | 0 | 6.81 | 347.69 | 349.16 | 354.5 | 170.41 |
| my5160 | 8 | 0 | 0 | 1.23 | 53.46 | 53.13 | 54.69 | 86.59 |
| my5170 | 18 | 0 | 0 | 3.02 | 45.71 | 46.42 | 48.73 | 80.1 |
| mydeskpro386 | 63 | 0 | 0 | 22.97 | 125.68 | 145.76 | 148.65 | 107.99 |
| runos | 28 | 0 | 0.67 | 4.7 | 78.24 | 79.07 | 83.61 | 125.91 |

Ninja cumulative seconds by unambiguous owner. Publication stage plus
install from release/timings.json. Do not distribute mixed graph phases.

| Owner | C | Archive | EXE | Publish ms |
| --- | ---: | ---: | ---: | ---: |
| Mixed | 0.60 | 3.69 | 10.25 | - |
| x86-nxvm | 2.34 | 0 | 73.25 | - |
| NXVM | 15.78 | 0 | 272.63 | 55.1 |
| MyPC110 | 4.23 | 0 | 47.74 | 77.7 |
| MyOB300 | 10.85 | 0 | 10.49 | 54.6 |
| My5160 | 5.31 | 0 | 19.56 | 38.9 |
| My5170 | 5.66 | 0 | 32.61 | 40.2 |
| MyDeskPro386 | 5.64 | 0 | 98.54 | 39.3 |
| MyNES | 8.42 | 0 | 103.80 | 25.8 |
| MyRaidenII | 3.95 | 0 | 31.91 | 27.7 |
| RunOS | 5.39 | 0 | 6.41 | 12.6 |

### Performance disposition

| App work, seconds | Checks | Unit | Integration | Sum |
| --- | ---: | ---: | ---: | ---: |
| S4 | 1.406 | 109.091 | 975.068 | 1085.488 |
| S5 initial including failure | 1.616 | 234.236 | 1215.162 | 1451.014 |
| S5 successful batches only | 1.616 | 234.236 | 996.043 | 1231.895 |
| S7 | 1.153 | 135.451 | 940.598 | 1077.202 |

S5 successful work replaces only the 368.767 s failed batch with the
149.648 s success from f733b5f0. It is not a separate full wall time.
S7 used 12.56% less App work than those successes and 0.76% less
than S4. S4 took 288.232 s with different build and repository work.
Do not attribute those differences solely to these edits.

PC110 passed fresh plus cycle checkpoints at rows 23, 50 and 74.
Desktop 157.739 s, dual-width resume 69.713 and cold 59.307 s.
One pass cannot exclude future POST 102. OB300 desktop 122.522 s
including 384 captures with 16 allocations. DeskPro Setup 59.242
and floppy 56.090 s remain distinct mandatory runs. My5160/My5170
Setup 36.136/22.797 s. MyNES integrations 55.22 s against 62.20
in S5. MyRaidenII graphics 3.092 and RunOS SP2 23.078 s.

### Outstanding performance evidence

The 33 NXVM x64 EXEs now have a 1.252 s median with 29 over one
second. x86 median 0.151 s with none over one second. Same x64 slow
count as S5. Deterministic output and narrower dependencies did not
eliminate that cost. The four named PCs still exceed 100 cumulative
integration seconds. The combined run cannot establish the standalone
60/120 s budgets or four-slot target. Preserve these as open T605 work.
Separate host process creation and initialization from measured test
body and guest service using normal future receipts. Preserve the
historical failure, require actual timer observations before claiming
a product timing fix, and never infer independent App passes.

S6 P2-P5 1e7b5202e through ea3de76a5. S7 P1-P4 601c7ad64
through 141b0ffd9. Each push verified. Cleanup removed all 80
reviewed targets, 547 files and 454157608 bytes. Retain receipts,
JUnit, failure history and durable caches. S7 functional delivery
complete. T605 performance acceptance remains open.

## S8 retirement

Owner approved the product withdrawal, 17 releases, and removal of
the two exclusive controllers, their fixtures and the single-chip HDC
lifetime change. Td S206 changed the matrix. Review from 7b4053cf6
through 84c21d073. P1 4e3fdd721 removed the fixed App and assets.
Shared P2 6fe6f6b92 removed the exclusive video and disk implementations.
P3 bde1045bf updated orchestration. P4-P7 published per owner, each
push checked. Historical performance figures remain as measured.

Caller audit found only CGA, generic EGA/VGA or separate C&T on
the remaining PCs. Retain CGA lightpen, VGA DAC mask and EGA route
rollback at the last generic read port. Preserve IBM WD1003, Xebec,
ATA master/slave media, DMA, generic wired reads and the 386 timing
contracts. Rebuild consumers together after the configuration layout
and protocol enum change. No mixed binary compatibility claim.
The frozen eight tree IDs match ed6c36a5.

Windows Large. ffe7125c failed the release inventory check before
publication because the removed pair was still indexed. Stage removal.
c7c417f1 rebuilt the shared surface in 435.918 s and exposed a static
rule requiring a retired wired port. Verify the actual route creation,
DMA binding and rollback. a0e9d61e built in 16.471 s and published
a5481298. The old receiver-count assertion failed. Compare the exact
owner set and uniqueness. Resume 2b639e88 with only test/tools/application.js
changed in 239.982 s. No repeat publication. Both strict matrices
passed (373 x86 and 394 x64), 172 batches passed with 1445 fresh
tests, 30 accepted from the same publication and 82 equivalent rows.
The 1642 to 1557 selection delta contains exactly 63 withdrawn App
rows and 22 dedicated device rows. All 17 release hashes and the
RunOS preview matched. No standalone timing conclusion. Keep the
[S7 gaps](#outstanding-performance-evidence) open.

After process exit removed 632 files (549780530 bytes) across the
failed and final runs. No selected residue. Preserve recovery evidence
and Ninja, compiler and tool caches under Shared ownership. Retired
Ninja outputs are cache history only, not deployable inventory.
Remove the S8 task scripts after the record push.
