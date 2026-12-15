# NXVM verification audit

Use [verification_audit.js](verification_audit.js) from the repository root
to compare **completed** local CTest runs. It only reads files and emits
JSON to stdout. It never configures, builds, tests, publishes, writes
receipts or grants permission to skip a gate. Follow the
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
  x86-core-soft and x86-nxvm, plus x86-core-whp on x64 only. Independent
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
