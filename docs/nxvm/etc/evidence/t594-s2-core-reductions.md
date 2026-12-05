# T594 S2: Core repeated-work reductions

Baseline: 583ef2714, with production through 50860418a. The owner accepted
S1's research and authorized implementation on 2026-12-04. This delivery
consumes A1/A4/A7 in the [ledger](t594-s1-execution-architecture.md).

## Implementation and actual-change review

| Owner/file | Change | Added | Deleted |
| --- | --- | ---: | ---: |
| Core cpu/cpu_timing.c | Consume the existing prefix boundary; retain formula flags and evaluator order | 3 | 6 |
| Core machine/memory.c | Reuse read-populated plain-page proofs for writes; retain the common write-effects tail | 10 | 3 |
| Core machine/machine_scheduler.c | Skip unused provider-clock conversion; reuse the pre-arbitration refresh query | 17 | 17 |
| Core machine/machine.h | Return the existing refresh fact from the private helper | 1 | 1 |
| Core test cpu/cpu_prefix_attributes_smoke.c | Execute five prefix forms on 386/486 and check formula flags | 33 | 1 |
| Core test machine/machine_memory_device_registration_smoke.c | Check warm-cache parity/observer effects and reject noncanonical booleans | 13 | 1 |
| Core test machine/machine_prefetch_locality_smoke.c | DMA creates a refresh request; prefetch must remain blocked | 24 | 0 |
| Core test machine/machine_rational_clock_smoke.c | Reset-only provider and rejection of late binding | 16 | 4 |

Production: +31/-27, net +4. Tests: +86/-6, net +80. The source estimate was
+31/-26; the final reviewed integration has one additional deletion.
No test framework, test target, public API, persistent state, alternate executor
or machine-specific branch is introduced. Three manifests change nine hash
lines; version bookkeeping changes one header line and three preset targets.

Coordinator review retains these boundaries:

- Prefix parsing remains owned by the existing decoder/timing path. NEC's
  earlier selection path and dynamic formula inputs do not move.
- Writes only consult existing page proofs; they do not populate or evict the
  read cache. The invalid-boolean check precedes the shortcut. Mixed mappings,
  provider routes, fault results, snoops, parity and observers retain their
  existing paths. Allocation, owner removal, reset and decode-change
  invalidation remain unchanged.
- A provider is frozen before execution. Reset still resets its clock phase.
  A provider without advance_time cannot consume a converted clock value;
  binding a new consumer after execution is already rejected.
- Refresh sampling is reused only before arbitration. DMA and completion may
  change the request; the later post-DMA query remains. Zero-tick and occupied
  refresh handling preserve their prior observable sequence.
- A2/A3/A5/A6/A8/A10/A11 retain the reasons recorded by S1. In particular,
  instruction restart snapshots and synchronous transaction notification are
  not removed. The 8042/RTC changes remain assigned to S3.

Lib, Emulator, X86 Debug, X86 IBM PC and App source are unchanged. X86 NXVM's
only source change is the shared PC version, 0.5.0594. Six PC products receive
that identity; MyNES 0.0.0044 and MyRaidenII 0.0.0007 retain theirs.

## Verification record

Both stable Ninja trees were reused. Changed Core PGO inputs were retrained
using the repository's existing trainer, then normal profile-use builds were
restored without warning exemptions. Training took 48.394 seconds on x64 and
54.647 seconds on x86. Focused qualification passed 28/28 per width, including
the extended existing fixtures; no new registrations were needed.

One optional x64 CTest JSON-inventory process produced no output for 197.714
seconds. Only that verified discovery process was stopped; no test was running.
The unchanged registration inventory from S1 selected the focused tests, whose
actual CTest execution and 28-test counts were checked. This abandoned
discovery command is not reported as a passing test. Source/manifest,
documentation and whitespace checks also passed before publication.

Full qualification completed:

| Architecture | Focused | Full unit | Full integration |
| --- | ---: | ---: | ---: |
| x64 | 28/28 | 717/717 | 48/48 |
| x86 | 28/28 | 717/717 | 48/48 |

No failed or skipped test remains. The full integration targets also built
their receiving executables. These results cover the configured suites, not
every possible guest program or manual desktop/RDP experience. No new measured
product speedup or guest-latency-budget claim is made.

The [verification record](t594-s2-verification.json) preserves command results,
log hashes, initial publication hashes and final sixteen-artifact identities.
All sixteen products were built through the existing all-products entry.
Superseded 0593 EXEs were removed only after all replacements passed their
identity checks. Non-EXE asset contents remain byte-identical.

The final immutable-artifact guard detected an expected build side effect:
run-integration-tests relinked vm-0-5-0594 and its existing POST_BUILD rule
deployed the default NXVM pair again. Both final files equal the actual tested
build-tree products. Their PE width, 0594 identity and stripped-debug sections
were rechecked, and final hashes replace the initial hashes in the delivery
inventory. The other fourteen files did not change. No production/test failure
was hidden by this reconciliation and no duplicate build/test run was needed.
An initial scratch check incorrectly required an empty COFF symbol table;
the existing release contract is --strip-debug, not --strip-all. Inspection
confirmed the actual link flags and absence of compiler-debug sections in all
sixteen files; ordinary symbols are not compiler debug information.

Coordinator actual-diff review found only the admitted four Core files, four
existing tests, three manifests, release identity/presets, task documents and
sixteen receiving artifacts. There are no changes to user INI/media/snapshot
contents, sibling repositories or App source. S2 is delivered for owner
acceptance; S3 and S4 are not admitted by this delivery.

Shared implementation is committed and pushed as 9e4b3ba9f. Receiving artifacts
are separately pushed as MyNES dea07daf7 and MyRaidenII f64eb9482; NXVM P4
delivers the six PC pairs and this evidence. After confirming task processes
had exited, the repository cleanup tool previewed and removed 44 S1 generated
EXE/object/archive files (12,125,828 bytes). Small replay inputs and raw S2 logs
remain only for pending owner review, under S2's existing scratch budget.
Persistent Ninja/ccache trees and older tasks' materials were not removed.
