# NXVM verification audit

Use [verification_audit.js](verification_audit.js) from the repository root
to compare **completed** local CTest runs. The [review mode](#serial-review-after-paired-units-m5-td-s189-p7)
also runs the read-only governance checks. All modes emit JSON to stdout.
None configures, builds, runs CTest, publishes, writes receipts or
grants permission to skip a gate. Follow the
[execution rules](../../docs/rules/EXECUTION.md#command-and-automation-tools).
Node handles structured records, checksums and joins between named cases.

## Commands

Run from CMD. The examples use local historical inputs when available.
Do not recreate a missing receipt or run against a directory in use.

```cmd
node tools/nxvm/verification_audit.js full build/t595-whp/s8 build/t595-whp/s10
node tools/nxvm/verification_audit.js units build/t595-whp/s11 build/t595-whp/s12
node tools/nxvm/verification_audit.js full BEFORE AFTER STANDALONE
```

Replace the uppercase paths with two complete aggregate runs and an optional
directory containing both widths of independent suite results. Compare
only the independent names against AFTER at the same width. A different
build, compiler, media set or command may provide different coverage even
when all names match. Keep raw output local because arguments and paths
may include machine-specific values.

- `units` requires x64-unit and x86-unit. `full` adds x64-build, x86-build
  and x64-integration. Use bare step names or prefix each step with the
  directory basename and a hyphen, as in `s10/s10-x64-unit.log`.
- Independent suites use bare `<width>-<package>` names for x86-core-base,
  x86-core-soft and ibmpc-hardware, plus x86-core-whp on x64 only. Independent
  build durations are excluded from the package test sum.
- Supply a .log plus .xml for tests, a .log for builds and exactly one
  .json or .receipt per step. JSON records include name, command arguments,
  return code, elapsed seconds, log SHA-256 and for tests the JUnit digest,
  total and bad-case list. Compact receipts begin with seconds and one
  SHA-256 separated by a space. Only that matching file is authenticated
  against the recorded digest. Compact records lack command and return
  code evidence. Preserve those gaps even when the report is readable.
- The reader expects this project's CTest JUnit format and ordinary CTest
  output with one Passed line per whitespace-free case name. It checks
  counts, distinct names, run status, failure and skip markers and recorded
  digests. Ninja failure markers invalidate a log. Nested CMake errors can
  be expected output from negative tests. A nonzero exit and a path identify
  the first unusable step. Fix the input selection or investigate the run.
  No partial comparison is emitted.
- Inspect `changes` for added or removed names and AFTER minus BEFORE
  seconds. A coverage change is reported even on exit zero. `covered` lists
  receipt-backed files. `slowest` gives the three longest cases per suite.
  `sumSeconds` adds recorded durations. Concurrent steps overlap, so use
  measured start and end times for a future pipeline comparison.

## First review on 2026-12-15

The owner approved independent read-only tooling and notes during S13.
The study leaves the active packet, build graph, production files, frozen
trees, required suites and publication unchanged. Scope follows the
[throughput study](../../docs/nxvm/states/QUEUE.md#verification-throughput-study).
Inputs are existing local build records. No guest content is packaged.

| Serial step | S8 seconds | S10 seconds |
| --- | ---: | ---: |
| x64 build and specialized checks | 373.83 | 190.13 |
| x86 build and specialized checks | 414.55 | 190.28 |
| x64 units | 548.03 | 598.79 |
| x86 units | 341.09 | 388.17 |
| x64 integration | 172.51 | 180.20 |
| Total | 1850.01 | 1547.57 |

Builds shortened by 407.97 seconds while tests grew by 105.53 seconds.
Inputs and cache state differ. No scheduling gain is established. Unit
names stayed at 736 and 730. Integration added
`x86-core-whp.integration/deadline` for 62 total. S11 and S12 unit receipts
sum to 626 and 685 seconds with the same names.

The seven S13 standalone suites reported 859 cases, all present by name
in S10 at the corresponding width. A separate same-basename comparison
of the top-level EXEs in each standalone test directory against the
matching Release test directory found 810 pairs. None had identical
bytes (size first, then SHA-256). The other cases have no such pairing.
Keep independent dependency and aggregate checks. Consolidate analysis
of their receipts and failure reporting first.

## Scheduling decisions to investigate

1. Examine the two configured Release Ninja graphs from build-unit-tests
   and verify-current-specialized-gates, also build-integration-tests
   on x64. A preliminary traversal of build.ninja found 75 same-target
   custom commands with matching tails after the working directory prefix.
   Check actual child commands, input paths, generated state and writes
   before grouping any. Keep width-specific compile, registration and
   artifact checks separate. One Ninja invocation per graph already
   deduplicates shared prerequisites.
2. Prioritize the long Lib selftests. In S10 lib.types-layout-selftest
   took 147.43 seconds on x64 and 115.67 on x86. Test scheduling these
   early with ordinary units under a single process budget, accounting
   for their compiler children. Preserve serial tests, timeouts and every
   failure. Keep GUI and performance runs exclusive. Do not run competing
   publishers or concurrent writers to the same build tree.
3. Compare identical work and cache conditions under the queued pilot.
   Reject scheduling changes on lost coverage, regressions or unproven
   isolation. A digest or a matching test name cannot establish reuse.
   Keep the full production and final acceptance matrix.

## Regression checks for the reader

Replay the two aggregate examples and compare the totals and the one
added case above. A full comparison against a units-only directory must
fail. With disposable copies, change one digest, test name, skip count,
run status or return code, or truncate an XML file. Each must produce a
nonzero exit. Keep the original evidence unchanged.

## Specialized gate inventory

From CMD, with both cached Release graphs already configured and idle, run

```cmd
node tools/nxvm/verification_graph.js
```

[The graph reader](verification_graph.js) uses Ninja's read-only
`-t query` and `-t commands -s` tools. It walks the phony edges of
`verify-current-specialized-gates`, stops at custom actions and checks
each command against the generated build.ninja line. It does not execute
the commands, configure a tree, or rewrite evidence. Use the installed
Node and Ninja from the selected build environment.

The reader strips only the recognized CMD prefix that switches to the
corresponding Release directory. It compares the remaining command text
and reports the original per-width command digests. The scanner expects
the current Windows Ninja layout and single-line CMake commands. An
incomplete query, changed graph during traversal, unverified command
association or missing literal file aborts the report. A new or unknown
group always requires manual review. No classification grants reuse.

### Second review on 2026-12-15

The owner requested the second phase of the parallel read-only review.
Both graphs had 84 distinct actions. Each of the 168 generated commands
also matched an independent line-by-line comparison. The vocabulary
alias resolves to one actual action per width. Removing the alias saves
no execution.

| Group | Actions per width | Disposition |
| --- | ---: | --- |
| different-command | 9 | Keep both invocations. Includes CPU fixtures, current artifact, deferred ownership and selftest, direct compilation, strict smoke coverage, unit aggregate, separation and registration. |
| literal-review | 27 | First pilot candidates. The current scripts use 137 distinct per-script input references across 59 repository files. Compare actual expanded reads before sharing a result. |
| indirect | 44 | Keep separate pending input enumeration. 42 scripts use glob or path existence tests. Collaborator plan and debugger checks construct paths from variables. Include absent paths and additions in invalidation. |
| live | 2 | Recheck documentation against the final packet and integration INI membership against current assets. |
| nested | 2 | Review child operations separately. Never share across a publication or a changed Git inventory. |

The 75 matching command tails include the last four rows. The two
nested checks have different input lifetimes.

- Product artifact roots include publication definitions and PE
  verification, enumerate deployed EXEs and inspect imports. Publication
  definitions alone do not publish an executable when included here.
- Global fixed-width vocabulary includes the frozen Lib checker, runs
  29 negative CMake probes and enumerates tracked and untracked files
  using Git. Retain every probe, its exit code and expected rejection.

The literal group requires identical commands, no observed build
prerequisite, a repository root argument, a narrow list of CMake
operations and explicit root-relative reads. The JSON gives script
digests, per-target paths and a shared input hash table. This is a
lexical review of the current sources. It cannot prove CMake semantics,
environment identity, concurrent stability or equivalent failure output.
The hashes cover the observed checkout only.

Latest local Ninja log entries for the 27 candidates summed to 31.911
seconds on x64 and 36.361 on x86. Entries can overlap or belong to
different invocations. These are action sums, not elapsed savings.
A future pilot should first compare expanded inputs, diagnostics and
negative controls on an isolated snapshot. Keep the original graph as
the control, invalidate on any difference and use the queued measurement
budget. Prioritize scheduling long unit selftests over reducing these
small checks. No gates or test cases were removed.

Reader controls used an unchanged literal check and in-memory variants
with a write, include, child command, glob, relative read, existence
check and build-directory reference. Each variant left the literal
group. A repository-parent path was rejected.

## Standalone and aggregate overlap

From CMD run the following after all ten test reports have settled.

```cmd
node tools/nxvm/verification_audit.js overlap build/t595-whp/s13
```

This mode uses the two unit, one x64 integration and seven package
receipts in a single directory with bare step names. It applies the
same log and XML checks as the other modes. It reads the current
CTestTestfile.cmake registrations under the reported local build trees
without invoking CTest. Leave the graphs and binaries idle during the
scan. Historical receipts do not establish that the present executable,
registration or environment matches the one at run time.

The join key is width and case name. The reader expects direct CMake
registrations with a quoted or bracketed case name and an absolute
executable. A missing peer, duplicate name, unsupported registration
or mismatched standalone inventory prevents a complete report.
It compares raw command text and properties after separating the working
directory and omitting generator backtrace metadata. An omitted directory
defaults to the local registration directory. Native executable digests
come from the actual command paths. A command group includes the case ID,
launcher, arguments and remaining properties. The working directory is
deliberately outside the group key to expose work worth investigating.
No result establishes full environment equivalence or grants reuse.

### Third review on 2026-12-15

The owner prioritized removing work before considering concurrency.
The review used the S13 logs and current registrations at the P2 baseline.
All 859 independent cases were found in the corresponding aggregate
suite, including seven WHP integrations. No pair shared an effective
working directory. Remaining registered properties matched in every pair.

| Observed difference | Pairs | Standalone case seconds | Aggregate case seconds |
| --- | ---: | ---: | ---: |
| Native executable bytes | 804 | 277.115 | 399.254 |
| Script arguments | 17 | 56.274 | 80.660 |
| Script launcher only, given equal arguments | 14 | 11.378 | 13.122 |
| Same script command, distinct working directories | 24 | 26.832 | 29.679 |

The earlier 810 same-basename pairs counted directory entries, including
files outside direct native test commands. Use the 804 registration-based
pairs for this comparison. Retain them. A byte difference alone says
nothing about the underlying semantic difference. Keep the 17 inventory,
negative-fixture and link checks with differing arguments. The 14 x86
Base and Soft launchers used a different CMake distribution from the
aggregate. A separate local hash comparison confirmed different binaries.

Across widths and contexts the same command and property signatures
appear three times for 14 Base and Soft checks and four times for five
X86-NXVM checks. These 62 invocations sum to 69.633 case seconds,
including the first invocation of each signature. This view overlaps
the pair table. Do not add the two views or infer wall or CPU savings.

Prioritize the two test-types-boundary checks (14.062 and 11.578 case
seconds for X86-NXVM and Soft). They scan source trees with the shared
vocabulary verifier. Keep host-source exclusions and include checks
distinct per package. Test ownership also loads the registration helper.
Manifests depend on directory membership as well as file contents.
The reviewed same-command scripts showed reads, scans and validation,
with no direct fixture writes identified. Prove expanded paths, indirect
includes, environment and failure parity before sharing any result.

The long Lib layout and boundary selftests do not appear in the seven
independent suites. Their work directories and recursive fixtures need
separate analysis. No removal, schedule change, frozen edit or change
to the required verification matrix occurred in this review.

## Phase 4 (M5 Td S189 P4) — count repeated work before scheduling

Run on an idle checkout with the registrations described above.

```cmd
node tools/nxvm/verification_audit.js work build/t595-whp/s13
```

The overlap audit now compares lengths before hashing equal-length
executables. Replaying S13 against P3 produced identical classifications
and timings from the logs for all 859 pairs. Of 804 native pairs, 797
differed in size and seven required hashing. Instrumented EXE reads fell
from 1,608 (1,066,131,998 bytes) to 14 (2,398,456 bytes). These are
application reads, not physical disk traffic or elapsed time. The native
summary counts distinct executable paths and the subset hashed.

The work command skips native binaries and lists each package root once.
It models the reviewed CMake scripts using current files and registrations,
without executing tests. Recheck the model when scripts or options change.
The second column applies observed multiplicities to successful runs.
The last column assumes one call per P3 signature solely for comparison.

| Selected operation | S13 shape | Once per signature |
| --- | ---: | ---: |
| Script launches | 62 | 19 |
| Recursive globs | 57 | 17 |
| READ | 7,362 | 2,039 |
| STRINGS | 3,921 | 1,105 |
| SHA256 | 2,730 | 752 |

The six source and test roots cover 758 distinct inputs including six
manifests. An independent raw-byte SHA256 and CR check passed for all
752 listed members. Counts omit script parsing, metadata and nested
include lookups. STRINGS counts once regardless of bytes consumed.
Host exclusions still allow scalar checks in the types script.

For a future approved pilot, share one immutable listing per root and
raw-byte digest per member within a run. Preserve independent membership,
CR, ownership, type and corpus decisions and their diagnostics. Text reads
can normalize line endings, so a text digest cannot replace a file digest.
Require identical inputs, working-directory semantics, tool and environment
before combining invocations. Keep mutable negative fixtures separate.
For example, types_layout_selftest changes the fixture between subprocesses
and checks distinct rejections. No CTest registration, release gate or
parallelism setting changed here.

## Current-tree preflight (M5 Td S189 P5)

Use the shortest command that answers the diagnostic question. No build
directory or prior receipt is needed. Run from an idle checkout.

```cmd
node tools/nxvm/verification_preflight.js --manifests
node tools/nxvm/verification_preflight.js
```

The second command includes the first. Do not run both in a routine
check or add either to a mandatory suite. Both print one JSON report to
stdout and return nonzero on failure. Check the exit status first.
A failed report contains the first error and completed work. CMake
diagnostics go to stderr. No verdict is saved or reused across processes.

The manifest pass lists each Base, Soft and NXVM source and test package
once. Only listed regular files are read. A single buffer per member
feeds both the CR scan and raw SHA256. The report includes manifest
digests, member counts, bytes and milliseconds. This narrow reader expects
the current uppercase v1 format with LF, one header and sorted unique
members. It deliberately rejects CRLF and repeated headers even if a
CMake reader normalizes or skips them. Use the original registered
checker to resolve any disagreement.

The full command then starts one CMake process with a 120 s diagnostic
timeout. It calls four ownership, two Types, two corpus, four CPU and
one Machine script in separate function scopes. NXVM host exceptions
come from the current literal host_sources declaration. A changed
registration shape requires review. Each begin marker must match its
completion. The report records the command, status, duration, check
names and stdout digest. There is no parallel execution, negative
fixture replay, build graph edit, product change or release credit.

Run `node tools/nxvm/verification_preflight_test.js` after reader
changes. It checks read counts and malformed or missing inputs in memory.
After registration changes compare the 13 labels and diagnostics with
independent script invocations and review the six manifest roots again.
The selection is fixed to the P4 study. It cannot detect new registrations
or prove equality across working directories, tools or environments.

On 2026-12-15 at c228442a6 plus this tooling, the six original CMake
manifest invocations passed and the other 13 standalone status outputs
matched their batch segments after line ending normalization. The pilot
used the S13 work inventory for the original arguments, a single local
CMake on PATH and the repository root for every working directory.
After a separate batch for output comparison, 19 individual launches
took 25.564 s summed (including 5.201 s for manifests). The subsequent
full Node command took 12.337 s including startup, 0.278 s in manifest
processing and 11.865 s in CMake. The 752 members totaled 10,385,622
bytes. This one serial observation includes order and cache effects.
It establishes neither a scheduling result nor a full-suite speedup.
Injected nonzero, empty and duplicate child results all failed the CLI.
The owner requested continuous completion within the independent tooling
exception. All required suites, frozen paths and active T596 records
remain under their original owners.

## Registered compilation checks (M5 Td S189 P6)

On 2026-12-15 the owner extended the work to completion beyond the
standalone preflight. This change affects the NXVM verification scripts
used by the existing verify-strict-cpu-smoke-coverage and
verify-direct-compilation-matrix targets. No graph edits, registration
removals, new build steps, parallel runs or cross-run caches. The active
T596 packet and its unit work remain independent.

Each invocation queries Ninja once for its own validated target set.
The shared CMake helper indexes compile lines by object owner and
repository-relative source, including generated sources. It requires the
current GCC/Ninja -o CMakeFiles owner and -c path shape. Missing or
ambiguous matches fail. The flags must be separate tokens. The strict
inventory still requires 44 distinct targets and sources. The direct
matrix still classifies each row separately. A second gate, width or
checkout always gets a fresh snapshot. No previous log grants credit.

The same generated Release script commands were run directly before
and after the edit at b7006d2e0, with their own build directory, tools
and inventory. Both widths returned identical success markers.

| Gate | Width | Rows | Before (s) | After (s) |
| --- | --- | ---: | ---: | ---: |
| Strict CPU | x64 | 44 | 8.310 | 1.286 |
| Direct | x64 | 544 | 15.958 | 1.898 |
| Strict CPU | x86 | 44 | 8.938 | 1.154 |
| Direct | x86 | 519 | 15.565 | 1.848 |

Both direct matrices were entirely retained strict. Per width the two
checks now use two Ninja processes instead of 45. These are individual
serial observations with uncontrolled host load, not full suite timings.
All 84 specialized actions per graph remain. Neither build tree was rebuilt.

The temporary td-s189-p6 fixture used real Ninja phony targets with
distinct owners and identical source basenames in separate directories.
Both gates accepted valid rows and rejected wrong owner, wrong directory,
noncompile output, duplicate compile mapping, absent target and each of
four missing flags replaced by a suffixed lookalike. The direct gate
also rejected duplicate rows and strict-as-deferred and accepted a
genuine deferred row. All 23 controls passed. The three temporary files
were removed with the shared cleanup tool after exit. No new third-party
inputs, product behavior, deployment or release credit.

## Serial review after paired units (M5 Td S189 P7)

For unchanged-release work, run this once after both unit receipts and
the documents are final. Replace both arguments with the approved
completed run and committed release evidence for that task.

```cmd
node tools/nxvm/verification_audit.js review build/t596/s2 docs/nxvm/etc/evidence/t595-s13.json
```

Use the repository root and an idle checkout. This mode actually runs
the NXVM documentation, LF and pinned eight-tree checks. Do not immediately repeat
them on the same snapshot. It never starts CTest or writes a build
tree. It expects x64-pair-unit and x86-pair-unit log, XML and receipt
sets from the current Release trees. The XML must be digest-covered.
The reader compares case names between log and XML, compares totals
against the two release gates and reports the sorted name digests.
A compact receipt does not attest command, exit code, input freshness
or exact historical case identity. Preserve the original commands,
return codes, failed attempts and task-specific review.

The release inventory is read from the starting HEAD. The tool checks
eight software pairs and three WHP variants. It reads each of 19 EXEs
and eight INIs once, comparing the same bytes with evidence SHA256
and committed Git blob identity. Each of the 16 package manifests
receives the P5 membership, LF and digest pass once. No separate
preflight is needed for this manifest inventory. The registered tests
remain mandatory. This mode cannot qualify a new release or substitute
for a live hardware, import, provenance or ABI review.

Any failure returns nonzero. Inspect error, completed steps, duration,
arguments, exit statuses and output digests. Do not use partial results
for approval. Resolve changes to HEAD, inputs, roster or evidence before
running the affected checks again. A clean exit is scoped to these
checks and cannot attest an otherwise dirty or changing checkout.

The owner requested complete delivery with workload reduction first.
T596 S1 and S2 receipts each reported 736 and 730 successful cases,
27 deployed files and 1,061 members. Incorrect evidence and traversal
were rejected. Six in-memory controls rejected a missing row, bad
digest, conflicting INI, invalid path, wrong machine and duplicate row.
The S1 earlier failed run was retained. No validation waiver, result
cache or scheduling change was introduced. Retain serial width execution.
The overlapping selftests use mutable fixtures and locks, and the S1
higher-job run had timeouts. No isolated concurrency comparison or
performance claim is made. These changes leave CURRENT, product
binaries and the frozen trees untouched.

## Static script batch (M5 Td S189 P8)

Run `cmake -P tools/nxvm/verification_static.cmake` for the 27 reviewed
source-only checks. It includes each original NXVM verifier in a fresh
function and policy scope and stops on the first fatal error. Keep the
original target for isolated failure investigation. No generated path,
media, probe, tool invocation or directory scan belongs in this group.

On 2026-12-15 the owner requested the remaining efficiency phases.
At db2c41afb during S4, the two Release graphs pointed at the same
CMake, explicit source root and scripts. The 27 individual invocations
and batch in each working directory had identical stdout and stderr
after adding the begin and passed markers to the reference and
normalizing line endings. Observed x64 9.024 s versus 0.777 s and x86
8.560 s versus 0.435 s. Single observations include host load.

This separate entry does not alter the live S4 graphs, mandatory suites,
frozen trees, product or delivery. No source import. Do not add an
extra precheck to a run that already invokes the aggregate.

## Paired static review (M5 Td S189 P9)

From the repository root with both generated Release trees idle, run
`node tools/nxvm/verification_pair.js`. This single diagnostic includes
the P8 batch. Do not run a separate inventory or P8 as prerequisites.

A fresh Ninja traversal must match both generated command lines,
the CMake selected on PATH and the pinned 27-script cohort. Check the
driver and each script against the reviewed bytes. Every named file
must resolve locally. Verify both build.ninja files, CMake, the
driver, scripts and 59 distinct direct inputs before and after the batch.
Only an ordered set of 27 begin/pass pairs and a zero exit permits the
two-width summary. No success is persisted. The process fingerprints
the environment without printing its values. The identity describes
this observation only. It cannot authorize a future skip. Snapshot
checks cannot detect a transient edit restored between observations.

Pin changes require renewed working-directory and output comparisons,
inspection of every read and of any environment or side-effect dependency.
If a check stops qualifying, run the registered targets independently.
Never extend reuse to compiler, SDK, generated, media, fixture or live
tests using these source-only assumptions. The tool is separate from
the mandatory aggregate and makes no changes to unit coverage.

`node tools/nxvm/verification_pair_test.js` checks positive membership
and marker ordering, changed launcher, cohort, target, path, script,
command and input, failed or interrupted child and missing, repeated
or reversed markers. These controls and a live pair passed on 2026-12-15.
The owner requested reuse after reducing the work. No cross-run cache,
new concurrency or frozen changes.

## End-to-end comparison and receipt review (M5 Td S189 P10)

Run `node tools/nxvm/verification_audit.js matrix build/t595-whp/s13`
for one full set of completed receipts. Append a second directory to
report changes in each step's duration and added or removed cases.
Use bare step names. The 19 steps comprise seven independent build
and test pairs, two aggregate builds, two unit labels and one x64
integration label. Matrix review also requires the aggregate strict
CPU, direct compilation and scalar probe success markers. A log digest
alone can describe an interrupted build. Even these markers do not
prove exit status. Keep the original return codes and verify each
compact receipt's covered field. Do not mix runs or reuse verdicts.

On 2026-12-15 the owner requested complete verification measurement.
Historical S13 replay returned 2,387 case observations across 19
steps. The 1,551 s sum consists of 167 s independent work, 528 s
aggregate builds, 682 s aggregate units and 174 s integration. A
same-run comparison returned zero changes. The prior full and unit
modes passed. An in-progress S4 compact build receipt without the
direct compilation marker was rejected. This says nothing about
subsequent recovery. Both individual compilation checks still passed
directly on both regenerated trees. No second build or CTest writer
was started in trees owned by S4.

### Measured source-only path

The baseline launches each original script in both width directories.
The paired path includes Node startup, graph inspection, all fingerprint
checks, one CMake batch and JSON receipt. Compare the exact stdout
and stderr digests after framing the baseline stdout with begin and
passed markers. Require an unchanged paired identity across observations.

Two live series failed the identity control during Release regeneration.
Discard both. In seconds, the first warmup was 18.029 / 4.154,
then 20.156 / 3.977 and 17.654 / invalid. The next warmup was
16.939 / 3.752, then 17.423 / 3.699 and 19.684 / invalid.
For the final three pairs, copy the 59 inputs, verifier scripts,
driver and readers into an isolated task directory. Copy each
build.ninja and CMakeFiles/rules.ninja with only the repository root
relocated. Run no build from those copies. The 142-file temporary
tree was previewed and removed after exit via the shared cleanup tool.

| Order | Individual seconds | Paired seconds |
| --- | ---: | ---: |
| Warmup, individual first | 18.365 | 3.831 |
| Paired first | 20.475 | 3.484 |
| Individual first | 24.686 | 5.415 |
| Paired first | 31.722 | 4.949 |
| Median | 24.686 | 4.949 |

All three measured pairs matched the warmup outputs and identity.
The paired median was 80.0% lower for this 27-script group. The
measurements include background load. Never subtract this result from
the historical suite sum. Scheduling stays serial across widths.
No new timeout, gate waiver, build graph change, frozen edit, shared
fixture change or application release. A fresh full-matrix comparison
requires two completed runs with controlled inputs and exclusive
ownership. The active release run does not provide such a comparison.

## Default static aggregation (M5 Td S189 P11)

The owner requested default integration and measurement after P10.
When the dependency DAG is enabled, the normal
`verify-current-specialized-gates` target now depends on
`verify-static-source-checks` once per tree. The next normal CMake
regeneration picks this up. No extra command or opt-in is needed.
The same roster registers the 27 individual targets and runs their
scripts in separate scopes. Keep an individual target for diagnosis.
Do not add it as another aggregate dependency. New members must be
source-only, with no child operations, side effects, generated inputs
or working-directory assumptions. Renew the P9 review and pins if
the roster or driver changes.

The graph inventory shows actual aggregate actions. Paired diagnostics
also inspect the underlying independent commands. A partially regenerated
pair is rejected. Each default tree deliberately executes its own batch.
There is no persistent cache or cross-width release substitution.

### Verification on 2026-12-15

The isolated td-s189-p11 copy used P10 at 72b7b9377, the eight tracked
INIs, Release Ninja with the two local GCC toolchains, WHP on x64 only
and the dependency DAG enabled. The first configuration lacked the
INI files. Adding the tracked inputs allowed both configurations.
For each width the default aggregate went from 84 direct dependencies
to 58. Replacing the new action with the 27 independent commands
reproduced the complete original sorted set of script commands.
CTest discovery before and after matched exactly (797 x64, 778 x86).
A missing board deadline binding failed both the batch and the
individual target with the same diagnostic. Restored the fixture.
Paired tests covered both graph layouts and mixed-version rejection.

On the regenerated graphs use Ninja with one job, x64 then x86.
Compare the 27 individual targets with the new batch. Check all 27
success markers against the original graph and verify batch order.
Times include Ninja startup and both widths in seconds.

| Order | Individual | Default batch |
| --- | ---: | ---: |
| Warmup, individual first | 23.226 | 1.895 |
| Batch first | 21.708 | 1.847 |
| Individual first | 20.896 | 2.156 |
| Batch first | 20.693 | 2.448 |
| Median | 20.896 | 2.156 |

The median fell 89.7% for these static checks. Full CTest execution
was not repeated in the release owner's trees. The earlier completed
S13 and S4 matrices took 1,551 and 1,587 summed step seconds. Both
precede default integration. S4 adds the mapping test in standalone
WHP and aggregate integration. The previous partial S4 receipt is
superseded by the complete replay. Neither sum measures this edit.
No product, frozen tree, release input or test registration changed.

## Native unit scheduling pilot (M5 Td S189 P12)

The owner requested parallel work after P11. This experiment tests
whether a single four-slot CTest queue shortens the tail left when the
two Release widths run one after another with four slots each. The
process cap is unchanged between arms. This is a separate diagnostic,
never a replacement for the registered suites.

```cmd
node tools/nxvm/verification_parallel.js build/t596/s4
node tools/nxvm/verification_parallel.js build/t596/s4 --pool
node tools/nxvm/verification_parallel.js build/t596/s4 --pilot
```

The first command is a read-only estimate. It validates prior unit
logs, XML and receipts, reads both registration files, checks executable
widths and hashes, then estimates completion by assigning longer cases
first to the earliest available slot. Estimates exclude contention and
launch overhead. Use --pool for one shared queue or --pilot for the comparison.
Both include planning. Run only on
an idle host with no build, performance measurement or GUI work.

Only eight reviewed V30 cases per width qualify. A changed path,
argument, property, timeout outside 30 or 90 seconds, serial flag, lock,
fixture, processor request or environment override rejects the trial.
Keep Lib layout, Emulator and X86-NXVM verifier negatives exclusive.
Never pool compilation, reconfiguration, publishers, host devices, GUI,
media, WHP, timing probes, or unidentified work. No change to public
components, release settings or default job counts.

The pilot copies the 16 binaries once to a fresh build/parallel-*
directory. Each measurement gets its own test directory, CTest history
and per-case working directories. One CTest process at a time owns all
four slots. The original case names carry width prefixes. Preserve
timeouts and compare every output with the recorded unit output.
Record the command, return code, elapsed time, hashes, observed case
seconds and maximum duration. Case seconds sum elapsed test times,
not processor time. Abort on failure without retry. Keep the attempt
for diagnosis. After reviewing the results use the shared cleanup tool
with the reported build-relative name. Do not combine previous trials.

### Pilot results on 2026-12-15

Used completed S4 unit evidence after the product measurements. Selected
control flow, mode transition, flags, transfer, nominal transfer,
segment, bit field and escape on both architectures. The estimate was
8.580 versus 7.149 seconds. The first preparation stopped before CTest
because a slash in a case name was used as a file separator. The fixed
version keeps the original CTest names and uses separate safe filenames.

One warmup followed by three alternating pairs. Seconds include the
CTest processes and exclude copying, planning and receipt validation.
The last two columns show separate / pooled values.

| Order | Separate | Pooled | Sum of case seconds | Slowest case |
| --- | ---: | ---: | ---: | ---: |
| Warmup, separate first | 13.783 | 7.802 | 38.868 / 30.046 | 5.712 / 5.041 |
| Pooled first | 9.788 | 8.279 | 30.014 / 31.010 | 5.092 / 5.262 |
| Separate first | 9.704 | 7.792 | 30.556 / 29.820 | 4.884 / 5.020 |
| Pooled first | 9.710 | 7.966 | 30.078 / 30.395 | 5.277 / 5.127 |

Median 9.710 versus 7.966 seconds (18.0% lower). All 128 observations
matched output hashes, with no skips, failed tests or retries. Peak
four verified on all 12 logs. Cross-width overlap occurred in every
pooled run and no separate run. The sum of measured case durations
rose from 90.648 to 91.225 seconds. The benefit is reduced idle time
and one fewer CTest launch, not cheaper individual CPU operations.
A separate --pool smoke run took 12.539 seconds with peak four and
overlap. Do not extrapolate to host loads or the complete unit suite.
Eight registration exclusions and five malformed concurrency traces
were rejected. Keep default scheduling unchanged outside this opt-in
diagnostic. No registered test has been removed or rescheduled.

## V30 scheduling limits (M5 Td S189 P13)

On 2026-12-15 the owner requested further parallel scheduling work.
The original 16-case selection is still available. Use `--v30` for
27 explicitly reviewed V30 cases per width. The same exact registration
checks apply. Commands remain argument-free, native and isolated.
The planner reads each Release executable once. A live run stages the
same bytes that were hashed, with one in-memory copy per executable
until staging completes (about 35 MB for this inventory).

```cmd
node tools/nxvm/verification_parallel.js build/t596/s4 --v30 --slots=6
node tools/nxvm/verification_parallel_test.js build/t596/s4 build/t596/s5
```

Both examples are read-only. The first reports a plan for each budget
from two through the smaller of host parallelism and the selected cap.
The cap defaults to four and accepts integers 2 through 8. Pick the
smallest budget within 2% of the fastest modeled pooled time. This
heuristic avoids extra slots for negligible projected gains. It does
not model changing host contention. Both comparison arms use that
same count. The lower bound is the larger of the slowest case and
the sum of case seconds divided by the number of slots.

For a live diagnostic only, add `--pool` or `--pilot` to the first
command in an idle window under the P12 exclusions. The second command
checks the budget and trace controls. With a second directory it fixes
the order and slot choices from the first run before using the separate
standalone observations for replay. Output digests must match. The two
build contexts have different binaries and the replay cannot substitute
for timing either one.

| Slots | S4 separate | S4 pool | S5 replay separate | S5 replay pool |
| ---: | ---: | ---: | ---: | ---: |
| 4 | 64.977 | 64.940 | 44.977 | 38.061 |
| 6 | 57.973 | 43.297 | 42.062 | 30.876 |
| 8 | 57.973 | 32.482 | 42.062 | 30.876 |

All values are modeled seconds. The 16-case gain does not generalize
to the 54-case four-slot estimate. In the independent replay the
longest case limits both six and eight slots. Keep four as the
default ceiling. CTest discovery in a fresh copy verified all 54
names, commands, labels, working directories, timeouts and their order.
The active S5 release suite retained exclusive execution. No live
54-case timing claim, production schedule change, frozen edit, source
import or release credit.
