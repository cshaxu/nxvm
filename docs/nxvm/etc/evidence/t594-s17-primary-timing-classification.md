# T594 S17 primary timing classification

## Scope and actual-change review

Admission 010b03592 receives the exact hybrid candidate selected by
[S16](t594-s16-desktop-execution-research.md). Only the private primary-shape
classifier in X86 Core and its source manifest change. Existing early
IMUL/MOV checks remain; later mutually exclusive opcode families use one
switch instead of successive family tests. Existing field assignments,
ModRM group checks, truncated-input rejection and partial writes on rejection
are preserved. Both callers retain their evaluation order and side effects.

`git diff --numstat` counts production C +35/-33, net +2; manifest +1/-1.
Test source changes are zero. The switch expands explicit opcode labels but
removes the serial family predicates. Complexity remains bounded O(1); this
is a reduction in branch work, not an asymptotic claim. There is no new API,
mutable state, decoding owner, table, thread, timing value or product branch.
Lib, Emulator, X86 NXVM and App production sources remain unchanged.

The applied function is byte-identical to S16's screened candidate. The
recorded typed no-PGO differential harness checks 3,801,088 cases per width,
including all fields written on rejection, null/truncated inputs and SETcc
third-byte classification. Final harness hashes match S16's committed receipt.
Existing execution/timing tests remain the runtime regression owners; a
permanent copy of the old implementation is not added to the test corpus.

The S16 local-cycle results remain the algorithm evidence: mixed x64 -8.29%
and x86 -1.87%; ALU -8.68%/-8.44%; rejected controls -25.55%/-14.45%.
MOV is -0.10%/+2.79%. These distributions are synthetic, not a Windows
instruction histogram, and cannot establish a whole-desktop percentage gain.

## Qualification procedure and invocation correction

Use the existing stable x64/x86 Ninja/ccache trees, one completed build per
width and existing timing tests before full unit/integration qualification.
The first full-test invocation supplied a relative TestDirectory to the
bounded runner, which both changes its working directory and passes that
directory to CTest. CTest rejected the resulting duplicated path before any
test ran. The temporary orchestration now supplies the resolved absolute
directory. Preserve the failed invocation/log hash separately; completed
builds and focused tests are not repeated. No production or formal test-tool
change is needed for this invocation error.

PGO is separate from primary algorithm measurement. Existing counters cover
the unchanged instruction and Machine memory translation units. Their source
identities and both widths' counter hashes match S15; the changed timing-model
translation unit is not instrumented. Reusing those valid counters avoids
unnecessary retraining while rebuilding changed dependents normally.

## Receiving boundary

After full qualification, publish all sixteen EXEs and verify their PE widths,
versions and exact deployment hashes. Compare the saved published S15 MyOB300
x64 with the new published executable on identical disposable guest inputs.
The private native desktop probe records first Program Manager and complete
Main icons separately, checks the established icon digest and normal
pause/resume/exit, and records process CPU/cycles without suspending threads.
Original media must remain unchanged. This receiving pair measures a PGO
release, not the no-PGO algorithm experiment. Physical RDP interaction and
native x86 Windows latency are not claimed by the x64 receiving pair.

## Results and qualification boundaries

The [release receipt](t594-s17-classifier-release.json) records all sixteen
published hashes/PE widths/current versions, source hashes, unchanged valid PGO
counters and stage durations. Each width passes 13 focused timing tests, 716
unit tests and 48 integration tests. Manifest, whitespace and NXVM documentation
checks pass. All sixteen artifacts changed and are delivered together.

Two initial reference runs ended with Windows status 0xC000013A before the
complete-icon checkpoint. Neither is a usable performance pair; both logs and
artifact identities remain in the receipt. The first cleanup also encountered
an asynchronously held temporary disk; it did not alter the source media.
After confirming those owned processes had exited, the probe recorded console
control events while preserving default handling. The completed pair recorded
no control events, sampling or thread suspension. The original interruption
cause is unproven. A separately running user MyOB300 was not terminated; host
contention and frequency variation remain limits of this single ordered pair.

| Published x64 checkpoint | S15 reference | S17 candidate |
| --- | ---: | ---: |
| First graphics, wall seconds | 27.438 | 27.422 |
| Program Manager, wall seconds | 54.000 | 57.125 |
| Complete icons, wall seconds | 70.266 | 72.469 |
| Icon interval, wall seconds | 16.266 | 15.344 |
| Icon interval, process CPU seconds | 15.484375 | 12.859375 |
| Icon interval, process cycles | 30,415,321,724 | 25,877,401,792 |
| Complete-icon cumulative CPU seconds | 65.140625 | 63.859375 |
| Complete-icon cumulative process cycles | 129,638,045,878 | 127,465,411,162 |

The icon interval improves in this pair, but cumulative wall time increases.
Do not attribute all phase differences to the classifier or claim a stable
15% desktop gain. Overall CPU/cycles fall modestly; the earlier synthetic
proof is the evidence for reduced classifier work. Both final images contain
the complete Main group (digest a28eca09), 640x480 paused surface, resume on
the original window and exit zero. Visual inspection agrees with the digest.
Original System Card, disk and seed CMOS hashes are preserved.

Coordinator actual-change review confirms one classifier, unchanged callers,
exception/form/tick behavior and no public or persistent-state growth. The
compiled switch changes individual artifact sizes by 0--1024 bytes; a source
net increase of two lines is justified by explicit disjoint cases and fewer
serial predicates, not described as a storage reduction. Existing timing
fallback/repeat-state behavior remains at its owner. Windows desktop latency
is not solved. The next research receiver must target remaining CPU/memory/
device dispatch work with finite equivalence proof, rather than throttle
presentation or add a product-specific path.

