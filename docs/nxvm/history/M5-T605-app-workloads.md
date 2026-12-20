# M5 T605 App test workloads

## S2 admission and S3 changes

Admission c87c61872 follows withdrawn S1. See the
[historical ledger](M5-T605-app-workloads-proposal.md#s2-workload-ledger)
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
[former follow-up](M5-T605-app-workloads-proposal.md#guest-execution-and-isolated-app-budgets)
originally covered those missed budgets, the relinked executable timing investigation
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

## Owner closure

The owner accepted the delivered performance and removed guest execution
and isolated App budgets from the queue. This closes T605 through S8.
The former T606 S1 is [S5](M5-T605-portable-tests.md), with no second
task or duplicate delivery. This disposition supersedes earlier open
status in this record. The [proposal](M5-T605-app-workloads-proposal.md)
and [unmeasured targets](#outstanding-performance-evidence) remain
historical. Retain the independent PC110 POST 102 risk in the
[review ledger](../states/TODO.md). No new code, product or source input.

### Cumulative review

From 59c091776 before S2 through ab35b113e, including S5 and retirement.
Git diff shortstat for src and test excluding Markdown gives +905,
-13132, net -12227. Including cmake, tools and root CMakeLists.txt
gives +1043, -13790, net -12747. No product binaries counted.

1. Boundary validation passed. S3 and S6 retain actual guest checkpoints,
   error and timeout results. S8 checks receiver identities and uniqueness.
2. Layering passed. App probes consume Shared presentation. S8 removes
   board dependencies on exclusive controllers. HDC owns one chip and
   the media registry still owns both drive inputs.
3. Redundancy passed. S3 reuses capture buffers and rejection baselines.
   S8 deletes the duplicate controller lifecycle and video personality.
4. Complexity reviewed below. Removed product paths dominate the decrease.
   Added decisions preserve final floppy instruction limits, text capture
   failures, buffer lifetimes, real Setup readiness and POST detection.
   Named video wait checks replace old names. The high video test score
   reflects retained register cases in one test entry.
5. Analyzability passed. S6 documents probe lifecycle and cleanup. S8
   covers DMA rollback, port collision and both strict compiler matrices.
6. Performance accepted with limits. S7 App work was 1077.202 s.
   S8 cached build was 16.471 s and continuation 239.982 s. The roughly
   five-minute combined estimate is not a measured fresh run. No isolated
   App, shared minute or four-slot budget certification.
7. Test correspondence passed. See S4, S5, S7 and S8 failure records.
   Final S8 selection reconciles 1445 executed, 30 resumed and 82
   equivalent rows. All 85 removals align with the owner retirement.
   No extra archival rerun.

### C function review

Source-level C and header definitions across both snapshots, without
macro expansion. Count one plus if, loop conditions, case, ternary,
and short-circuit operators excluding comments and literals. Changed
function scores total 5362/1997 with maximum 261/243. A dash means
absent. The table includes removed source files for historical audit.

| File | Before/after |
| --- | --- |
| src/app-mydeskpro386/d4_memory.c | mydeskpro386\_d4\_apply\_control 6/-, mydeskpro386\_d4\_setup\_blocks\_extension 2/-, mydeskpro386\_d4\_setup\_read 3/-, mydeskpro386\_d4\_setup\_write 2/-, mydeskpro386\_d4\_setup\_query 2/-, mydeskpro386\_d4\_control\_read 14/-, mydeskpro386\_d4\_control\_write 11/-, mydeskpro386\_d4\_control\_query 7/-, mydeskpro386\_d4\_parity\_fault 3/-, mydeskpro386\_d4\_memory\_write\_observer 4/-, mydeskpro386\_d4\_memory\_config\_is\_valid 2/-, mydeskpro386\_d4\_memory\_configure 8/-, mydeskpro386\_d4\_memory\_reset 3/- |
| src/app-mydeskpro386/d4_platform.c | mydeskpro386\_d4\_platform\_create 17/-, mydeskpro386\_d4\_platform\_destroy 4/-, mydeskpro386\_d4\_platform\_configure\_memory 2/-, d4\_board\_reset 5/-, d4\_board\_refresh\_nmi 1/-, d4\_board\_finalize 1/-, mydeskpro386\_d4\_platform\_binding 1/-, mydeskpro386\_d4\_platform\_reset\_latches 2/-, mydeskpro386\_d4\_platform\_after\_pit\_reset 2/-, mydeskpro386\_d4\_platform\_reset\_refresh 2/-, d4\_timer\_status 4/-, d4\_refresh\_output 6/-, mydeskpro386\_d4\_platform\_cpu\_hold\_asserted 4/-, mydeskpro386\_d4\_platform\_kbc\_command 9/-, mydeskpro386\_d4\_platform\_refresh\_request 4/-, mydeskpro386\_d4\_platform\_refresh\_complete 3/-, mydeskpro386\_d4\_platform\_refresh\_nmi 8/-, d4\_failsafe\_output 3/-, d4\_port\_read 6/-, d4\_port\_write 7/-, mydeskpro386\_d4\_platform\_clear\_iochk 4/-, mydeskpro386\_d4\_platform\_iochk\_output 2/-, mydeskpro386\_d4\_platform\_report\_iochk 3/-, mydeskpro386\_d4\_platform\_observe 3/- |
| src/app-mydeskpro386/firmware_map.c | mydeskpro386\_external\_rom\_is\_valid 4/-, mydeskpro386\_external\_rom\_create 11/-, mydeskpro386\_firmware\_configure 5/-, mydeskpro386\_firmware\_reset 2/-, mydeskpro386\_firmware\_provider 1/- |
| src/app-mydeskpro386/machine_config.c | mydeskpro386\_core\_config\_initialize 2/-, mydeskpro386\_values\_create 4/- |
| src/app-mydeskpro386/machine_construction.c | mydeskpro386\_materialize\_controllers 5/-, mydeskpro386\_topology\_materialize 3/-, model40\_selected\_board\_factory 5/-, mydeskpro386\_materialize\_plan 3/- |
| src/app-mydeskpro386/machine_plan.c | mydeskpro386\_materialize\_profile 13/-, mydeskpro386\_capture\_fdc\_terminal 3/-, mydeskpro386\_configure 1/-, mydeskpro386\_notify 2/-, mydeskpro386\_machine\_plan\_create 3/-, mydeskpro386\_observe 5/- |
| src/app-mydeskpro386/main.c | main 1/- |
| src/x86-nxvm/board-base/hdc.c | x86\_nxvm\_board\_hdc\_configure 5/5, hdc\_irq 2/2, hdc\_register 8/8, hdc\_port\_read 5/5, hdc\_port\_write 11/4, hdc\_dma\_read 3/3, hdc\_dma\_write 3/3, hdc\_dma\_terminal 2/2, x86\_nxvm\_board\_hdc\_initialize 15/9, x86\_nxvm\_board\_hdc\_service\_ata\_dma 4/4, x86\_nxvm\_board\_hdc\_reset 3/2, x86\_nxvm\_board\_hdc\_advance\_at 3/2, x86\_nxvm\_board\_hdc\_next\_due\_tick 10/4, x86\_nxvm\_board\_hdc\_clear\_configuration 3/2, x86\_nxvm\_board\_hdc\_irq\_pending 3/2 |
| src/x86-nxvm/board-base/machine_board.c | x86\_nxvm\_board\_hdc\_topology\_is\_valid 33/26, x86\_nxvm\_board\_configure\_hdc 22/18 |
| src/x86-nxvm/board-base/machine_plan.c | x86\_nxvm\_board\_plan\_validate 41/38 |
| src/x86-nxvm/board-base/vadp.c | video\_register 28/25, x86\_nxvm\_board\_vadp\_config\_is\_valid 8/5, x86\_nxvm\_board\_vadp\_configure 40/36 |
| src/x86-nxvm/chips/hdc/hdc.c | x86\_hdc\_is\_compaq\_wd\_40mb 2/-, x86\_hdc\_current\_head 5/4, x86\_hdc\_lba\_mode 5/4, x86\_hdc\_command\_is\_read 3/2, x86\_hdc\_command\_is\_write 3/2, x86\_hdc\_command\_is\_long 4/3, x86\_hdc\_select\_wd\_step\_rate 3/2, x86\_hdc\_refresh\_compaq\_selection\_status 3/-, x86\_hdc\_resolve\_sector 24/23, x86\_hdc\_load\_sector 16/13, x86\_hdc\_execute\_command 51/47, x86\_hdc\_read 27/24, x86\_hdc\_write 34/34, x86\_hdc\_reset\_controller 5/4 |
| src/x86-nxvm/chips/video/video.c | x86\_video\_ega\_output\_active 13/9, x86\_video\_ega\_cpu\_memory\_disabled 4/3, x86\_video\_compaq\_b000\_compatibility\_contains 6/-, x86\_video\_ega\_planar\_offset 10/8, x86\_video\_ega\_cpu\_aperture\_contains 3/2, x86\_video\_ega\_underline\_scan 2/1, x86\_video\_ega\_write\_observer 9/8, x86\_video\_ega\_cursor\_phase\_mask 2/-, x86\_video\_ega\_text\_phase\_mask 8/8, x86\_video\_status 27/25, x86\_video\_compaq\_io\_route\_active 6/-, x86\_video\_write\_crtc\_index 4/4, x86\_video\_read\_crtc\_data 5/5, x86\_video\_write\_crtc\_data 9/9, x86\_video\_write\_cga\_lightpen 8/3, x86\_video\_read\_status 14/11, x86\_video\_read\_compaq\_control\_mode 3/-, x86\_video\_write\_compaq\_control\_mode 4/-, x86\_video\_write\_compaq\_miscellaneous\_output 4/-, x86\_video\_read\_compaq\_input\_status\_0 7/-, x86\_video\_write\_compaq\_feature\_control 4/-, x86\_video\_read\_compaq\_environment 3/-, x86\_video\_read\_compaq\_display\_type 3/-, x86\_video\_read\_compaq\_initial\_mode 3/-, x86\_video\_register\_read 36/32, x86\_video\_register\_write 28/25, x86\_video\_configure\_ega\_personality 6/4, x86\_video\_cecg\_config\_is\_valid 6/-, x86\_video\_configure\_cecg 5/-, x86\_video\_reset 14/11, x86\_video\_ega\_cursor\_bounds 7/2, x86\_video\_capture\_planar\_text\_glyphs 2/1, x86\_video\_capture\_text\_snapshot\_from 66/65, x86\_video\_ega\_text\_display\_address 4/-, x86\_video\_ega\_text\_pixel 24/23, x86\_video\_ega\_diagnostic 18/16, x86\_video\_io\_route\_active -/4 |
| test/app-mydeskpro386/diagnostic/model40/model40_byob_dos_boot_probe.c | vm\_byob\_fdc\_port\_record 3/-, vm\_byob\_hdc\_port\_record 3/-, vm\_byob\_fdc\_terminal\_observe 4/-, vm\_byob\_fdc\_retirement\_record 7/-, vm\_byob\_model40\_video\_retirement\_record 12/-, vm\_byob\_cmos\_retirement\_record 9/-, vm\_byob\_retirement\_sample 204/-, vm\_byob\_retirement\_observe 1/-, vm\_byob\_trace 79/-, vm\_byob\_model40\_memory\_write\_sample 30/-, vm\_byob\_paused\_write\_sample 8/-, vm\_byob\_paused\_sample\_smoke 20/-, vm\_byob\_snapshot\_has 6/-, vm\_byob\_snapshot\_has\_prompt 8/-, vm\_byob\_send\_f1 5/-, vm\_byob\_text\_memory\_has 8/-, vm\_byob\_print\_text\_rows 9/-, vm\_byob\_memory\_has 7/-, vm\_byob\_memory\_equal 5/-, vm\_byob\_snapshot\_checksum 3/-, main 251/- |
| test/app-mydeskpro386/diagnostic/model40/vm_model40_retirement_capture.c | model40\_capture\_record\_post\_c0\_point 8/-, model40\_capture\_key\_matches 19/-, model40\_capture\_record\_key 6/-, model40\_capture\_form\_name 76/-, model40\_capture\_operand\_name 4/-, model40\_capture\_is\_prefix 12/-, model40\_capture\_opcode\_index 4/-, model40\_capture\_is\_coprocessor\_escape 4/-, model40\_capture\_group\_extension 17/-, model40\_capture\_form\_matches 23/-, model40\_capture\_record\_post\_c0\_io 10/-, model40\_capture\_record\_d4\_timer\_io 10/-, model40\_capture\_c0a\_reached 6/-, model40\_capture\_has\_fdc\_read\_data 9/-, model40\_capture\_observe 100/-, model40\_capture\_emit\_terminal\_bytes 5/-, model40\_capture\_emit 3/-, model40\_capture\_emit\_post\_c0\_history 9/-, model40\_capture\_emit\_d4\_timer\_history 5/-, model40\_capture\_create\_session 15/-, model40\_capture\_synthetic\_c0\_smoke 12/-, model40\_capture\_synthetic\_key\_mapping\_smoke 5/-, model40\_capture\_synthetic\_c0a\_smoke 13/-, model40\_capture\_synthetic\_fdc\_read\_data\_smoke 6/-, model40\_capture\_synthetic\_c1\_transfer\_smoke 9/-, main 182/- |
| test/app-mydeskpro386/integration/ini_cmos_seed_smoke.c | main 7/- |
| test/app-mydeskpro386/integration/model40_frame_start_smoke.c | observe\_frame 6/-, wait\_for\_frame 4/-, main 18/- |
| test/app-mydeskpro386/integration/product/vm_model40_console_ini_smoke.c | main 3/- |
| test/app-mydeskpro386/support/d4_platform_interface.h | model40\_d4\_factory 2/-, mydeskpro386\_d4\_platform\_attach 3/- |
| test/app-mydeskpro386/support/model40_interface.h | vm\_test\_model40\_d4\_observe 4/- |
| test/app-mydeskpro386/support/model40_session_assets_interface.h | vm\_model40\_fixture\_machine\_create\_from\_assets 5/-, vm\_model40\_fixture\_cmos\_seed 2/-, vm\_model40\_fixture\_create\_bytes\_with\_floppy\_format 1/-, vm\_model40\_fixture\_create\_bytes 1/-, vm\_model40\_fixture\_create 1/- |
| test/app-mydeskpro386/support/profile_interface.h | vm\_test\_profile\_construction 2/-, vm\_test\_profile\_is\_model40 2/-, vm\_test\_profile\_model40\_rom 2/- |
| test/app-mydeskpro386/unit/d4_memory_transaction_smoke.c | observe\_iochk 2/-, configure\_d4\_memory 10/-, exercise\_d4\_memory 7/-, filler\_read 1/-, filler\_write 1/-, filler\_query 1/-, filler\_observer 1/-, filler\_fault 1/-, run\_case 31/-, main 4/- |
| test/app-mydeskpro386/unit/d4_port_b_assembly_smoke.c | d4\_test\_ports 3/-, port\_assembly\_attach\_d4 3/-, main 2/- |
| test/app-mydeskpro386/unit/d4_prefetch_locality_smoke.c | d4\_advance 8/-, test\_cpu\_prefetch\_grant 1/-, d4\_trace 7/-, main 19/- |
| test/app-mydeskpro386/unit/d4_refresh_deadline_smoke.c | main 31/- |
| test/app-mydeskpro386/unit/d4_refresh_fixture.c | test\_model40\_refresh\_set\_pending 1/-, test\_model40\_refresh\_is\_pending 1/-, test\_model40\_refresh\_hold\_matches 2/-, test\_model40\_refresh\_reset\_is\_clear 3/- |
| test/app-mydeskpro386/unit/machine_d4_refresh_hold_smoke.c | refresh\_trace 4/-, refresh\_dma\_read 3/-, refresh\_program\_dma\_channel2 1/-, refresh\_find\_transaction\_after 7/-, refresh\_find\_hold\_after 6/-, refresh\_has\_cpu\_transaction\_between 7/-, refresh\_non\_d4\_contract 12/-, main 54/- |
| test/app-mydeskpro386/unit/model40_dma_deadline_smoke.c | configure 2/-, main 2/- |
| test/app-mydeskpro386/unit/model40_floppy_geometry_smoke.c | main 28/- |
| test/app-mydeskpro386/unit/model40_plan_smoke.c | main 7/- |
| test/app-mydeskpro386/unit/model40_rom_layout_smoke.c | vm\_model40\_rom\_read 2/-, main 21/- |
| test/app-mydeskpro386/unit/mydeskpro386_d4_platform_smoke.c | core\_machine\_port\_b\_exclusivity 14/-, read\_refresh\_count 1/-, mydeskpro386\_d4\_speed\_command\_contract 14/-, main 133/- |
| test/app-mydeskpro386/unit/vm_model40_byob_boot_media_smoke.c | main 11/- |
| test/app-mydeskpro386/unit/vm_model40_byob_smoke.c | refresh\_count\_matches 4/-, advance\_to\_first\_pit\_edge 12/-, short\_video\_copy\_is\_bounded 6/-, observation\_argument\_contract 5/-, main 55/- |
| test/app-mydeskpro386/unit/vm_model40_cecg_cpu_video_gate_smoke.c | main 6/- |
| test/app-mydeskpro386/unit/vm_model40_cecg_feature_environment_smoke.c | main 14/- |
| test/app-mydeskpro386/unit/vm_model40_cecg_input_status_smoke.c | main 6/- |
| test/app-mydeskpro386/unit/vm_model40_cecg_io_base_smoke.c | main 10/- |
| test/app-mydeskpro386/unit/vm_model40_cecg_odd_even_smoke.c | vm\_model40\_cecg\_session\_write 1/-, vm\_model40\_cecg\_select\_ega\_320 1/-, main 18/- |
| test/app-mydeskpro386/unit/vm_model40_cecg_smoke.c | main 15/- |
| test/app-mydeskpro386/unit/vm_model40_cmos_seed_smoke.c | vm\_model40\_cmos\_read 1/-, vm\_model40\_cmos\_write 1/-, vm\_model40\_cmos\_checksum\_is\_valid 3/-, vm\_model40\_cmos\_seed\_matches 9/-, vm\_model40\_cmos\_seed\_bytes 2/-, vm\_model40\_cmos\_seed\_session\_create 2/-, main 17/- |
| test/app-mydeskpro386/unit/vm_model40_composition_smoke.c | model40\_clock\_inputs\_match 17/-, main 93/- |
| test/app-mydeskpro386/unit/vm_model40_d4_a20_reset_smoke.c | main 17/- |
| test/app-mydeskpro386/unit/vm_model40_d4_compatibility_smoke.c | vm\_model40\_d4\_read 2/-, main 24/- |
| test/app-mydeskpro386/unit/vm_model40_d4_map_smoke.c | read\_byte 2/-, write\_byte 1/-, write\_word 1/-, read\_word 2/-, main 2/- |
| test/app-mydeskpro386/unit/vm_model40_d4_parity_smoke.c | d4\_parity\_capture\_registration 3/-, read\_byte 1/-, write\_byte 1/-, main 24/- |
| test/app-mydeskpro386/unit/vm_model40_dma_smoke.c | main 15/- |
| test/app-mydeskpro386/unit/vm_model40_fdc_smoke.c | floppy\_channel\_matrix 16/-, model40\_fdc\_command 4/-, model40\_fdc\_result 7/-, model40\_fdc\_write\_dma2 9/-, main 140/- |
| test/app-mydeskpro386/unit/vm_model40_hdc_smoke.c | read\_first\_sector 29/-, main 10/- |
| test/app-mydeskpro386/unit/vm_model40_machine_contract_smoke.c | model40\_kbc\_extension\_contract 19/-, main 109/- |
| test/app-mynes/diagnostic/owner_rom_probe.c | probe 8/7 |
| test/app-mynes/unit/core/snapshot_smoke.c | reject\_unchanged 1/1, invalid\_fields 2/2, mapper\_restore 15/14, reject\_against -/1 |
| test/app-myob300/integration/desktop_native.c | capture 35/36, start 9/9, close\_probe 14/15, wmain 36/39 |
| test/app-myraidenii/unit/core/graphics_smoke.c | graphics\_tile\_layers 20/12 |
| test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c | qualify\_guest 27/28 |
| test/app-nxvm/integration/dos/nxvm_control_lifecycle_smoke.c | wait\_for\_prompt 12/12 |
| test/app-nxvm/integration/dos/nxvm_dos_keyboard_smoke.c | vm\_dos\_keyboard\_has\_text 6/6, vm\_dos\_keyboard\_has\_prompt 7/7, vm\_dos\_keyboard\_report\_failure 7/7 |
| test/app-nxvm/integration/dos/nxvm_dos_mem_fault_smoke.c | vm\_dos\_mem\_fault\_has\_prompt 7/7 |
| test/app-nxvm/integration/dos/nxvm_dos_prompt_smoke.c | has\_dos\_prompt 8/8 |
| test/app-nxvm/unit/firmware/floppy_smoke.c | run\_to 6/8, check 73/73 |
| test/app-runos/integration/product/native.c | boot\_sp2 11/11 |
| test/x86-core-soft/machine/machine_prefetch_locality_smoke.c | cecg\_aperture\_wait\_contract 3/-, d4\_cecg\_memory\_class\_contract 2/-, cecg\_port\_wait\_contract 6/-, main 2/2, video\_aperture\_wait\_contract -/3, video\_memory\_class\_contract -/2, video\_port\_wait\_contract -/6 |
| test/x86-nxvm/board-base/at_assembly_smoke.c | topology\_values 11/10 |
| test/x86-nxvm/board-base/board_compaq_cecg_contract_smoke.c | invalid\_cecg\_is\_failure\_atomic 3/-, main 14/- |
| test/x86-nxvm/board-base/board_compaq_cecg_cpu_video_gate_smoke.c | query\_route 2/-, main 6/- |
| test/x86-nxvm/board-base/board_compaq_cecg_odd_even_page_smoke.c | write 1/-, read 1/-, write\_at 1/-, read\_at 1/-, select\_ega\_320 1/-, select\_ega\_text 1/-, main 42/- |
| test/x86-nxvm/board-base/board_compaq_hdc_dual_drive_smoke.c | test\_native\_create 3/-, test\_native\_destroy 2/-, x86\_nxvm\_test\_compaq\_hdc\_query 3/-, x86\_nxvm\_test\_compaq\_hdc\_read 6/-, x86\_nxvm\_test\_compaq\_hdc\_write 6/-, x86\_nxvm\_test\_compaq\_hdc\_read\_record 2/-, x86\_nxvm\_test\_compaq\_hdc\_write\_record 2/-, x86\_nxvm\_test\_compaq\_hdc\_format 1/-, x86\_nxvm\_test\_compaq\_hdc\_fdc\_direction 3/-, x86\_nxvm\_test\_compaq\_hdc\_install 5/-, main 75/- |
| test/x86-nxvm/board-base/board_compaq_hdc_machine_smoke.c | x86\_nxvm\_test\_compaq\_hdc\_machine\_fdc\_query 3/-, x86\_nxvm\_test\_compaq\_hdc\_machine\_fdc\_read 5/-, x86\_nxvm\_test\_compaq\_hdc\_machine\_hdc\_query 3/-, x86\_nxvm\_test\_compaq\_hdc\_machine\_hdc\_read 5/-, main 15/- |
| test/x86-nxvm/board-base/composition/board_ega_registration_transaction_smoke.c | expect\_routes 4/3, test\_video\_registration\_routes 24/23 |
| test/x86-nxvm/board-base/composition/port_assembly_fixture.c | port\_assembly\_hdc\_transaction 47/37 |
| test/x86-nxvm/board-base/hdc_fixture.h | hdc\_observe 2/2 |
| test/x86-nxvm/board-base/port_assembly_board_fixture.c | test\_port\_assembly\_hdc\_setup 5/3, test\_port\_assembly\_hdc\_try 3/2, test\_port\_assembly\_hdc\_address\_read 1/-, test\_port\_assembly\_fdc\_address\_read 1/- |
| test/x86-nxvm/chips/hdc/hdc_contract_smoke.c | run\_compaq\_drive\_address 11/-, run\_wd\_parameters 38/36, run\_mfm\_ecc 24/18, main 14/14 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | main 190/190 |
| test/x86-nxvm/chips/video/compaq_cecg_contract_smoke.c | main 47/- |
| test/x86-nxvm/chips/video/compaq_cecg_feature_environment_smoke.c | main 18/- |
| test/x86-nxvm/chips/video/compaq_cecg_input_status_smoke.c | main 23/- |
| test/x86-nxvm/chips/video/compaq_cecg_io_base_smoke.c | main 11/- |
| test/x86-nxvm/chips/video/compaq_cecg_odd_even_page_smoke.c | write 1/-, read 1/-, select\_ega\_320 1/-, main 30/- |
| test/x86-nxvm/chips/video/compaq_ega_personality_smoke.c | configure\_ega 2/-, main 10/- |
| test/x86-nxvm/chips/video/ega_planar_smoke.c | ega\_planar\_ram\_gate\_matches 17/15 |
| test/x86-nxvm/chips/video/ega_sequencer_smoke.c | main 9/9 |
| test/x86-nxvm/chips/video/video_contract_smoke.c | sequencer\_character\_clock\_deadline\_matches 33/28, programmed\_blank\_endpoints\_match 67/65, planar\_text\_pixels\_match 171/158, planar\_text\_geometry\_matches 41/39, live\_font\_snapshot\_matches 29/26, main 261/243 |
| test/x86-nxvm/integration/dos/pc_profile_floppy_boot_matrix.c | boot\_text\_has 7/8, boot\_terminal 12/11, boot\_post\_reports\_keyboard\_failure 4/3, main 35/35 |
| test/x86-nxvm/integration/product_ini_identity_smoke.c | main 36/36 |
| test/x86-nxvm/machine/support/nxvm_presentation_capture.c | test\_nxvm\_machine\_capture\_presentation 13/9, capture -/6, test\_nxvm\_machine\_capture\_dos\_text -/6 |
