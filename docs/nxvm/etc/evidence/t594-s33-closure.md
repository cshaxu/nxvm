# T594 S33 - Research closure review

Coordinator review of research delivery through `6989ae1f3`, against the five
S33 proposal criteria. Production instruction SHA256 remains
`d62efd6648e6ce604e9695af73bec2662a5f636b4139e28f609e1fc2b51016c9`.
Actual Git changes since S33 admission are NXVM evidence and CURRENT only;
no source, test package, manifest, INI, media or EXE was changed.

| Required outcome | Evidence and conclusion |
| --- | --- |
| Reconcile inventory and grouped forms | `t594-s33-opcode-reconciliation.json` reconciles all 512 existing rows; `t594-s33-grouped-opcode-review.md` expands all nineteen grouped owners with width, suboperation, addressing, privilege and publication distinctions. Unsupported/default and NEC/FPU boundaries remain explicit. |
| Manual and implementation ownership | Hashed 8086/286/386/486 sources; grouped, routing and arithmetic reviews name the relevant manual sections and concrete owners. S29 family dispositions remain the baseline, updated by S33 findings rather than silently restarting them. |
| Repeated work and necessary behavior | PUSH duplicate preflight, IDIV host width, identical profile branches, BA repeated decode and permission-byte reads are concrete leads. Routing/entry-checkpoint review retains mandatory faults, flags, hidden descriptors, observable I/O lanes and restart state. Existing shift/parity/TLB/prefetch optimizations are not claimed again. |
| Implementation-ready selected designs | Five patches, existing regression owners, exact production estimate +49/-109 and publication boundaries are consolidated in `t594-s33-implementation-review.md`. All patches pass applicability check together. Isolated tests and probes are recorded, including negative/no-gain evidence. |
| Explicit dispositions | Five designs go to the next bounded receiver. Initial permission-byte reuse is superseded by the documented 486 window; 386 behavior remains unchanged. Blanket checkpoint deletion, arbitrary lane merging and removing whole-frame preflight are rejected. Necessary remaining owners are retained. No unowned optimization candidate remains from this research batch. |

Family disposition continuation: arithmetic/flags and shifts retain direct
bounded owners; narrow IDIV is the selected arithmetic exception. Segment/system/
control-transfer reuse from S30 remains implemented, with reload/fault boundaries
retained. Prefix/direct-flag cleanup selects only identical arms. Stack selects
only scalar PUSH. Data transfer and conditional control retain their existing
ordered operand owners. Repetition retains the already integrated consolidation
and interruptible progress. Port I/O selects the 486 permission window, not lane
coalescing. Bit-test selects BA single decode; bit-scan reuse is already in S30.
Escape/undefined/profile admission remains unchanged; FPU/NEC are preservation
consumers, not newly certified ISA implementations.

Coordinator review distinguishes structural evidence from speed claims: scalar
PUSH fixed-work showed no demonstrated throughput gain; identical-arm cleanup
changes generated code outside the edited wrappers; narrow IDIV eliminates two
x86 software-wide division sites. BA and permission reads alter modeled bus
service and must not be described as tick-identical. The second permission
screen checks actual page faults on both hosts (36 cases each), in addition to
672 stable-memory cases each and twelve existing regression executions.

No claim is made that every ISA combination was dynamically executed, that
Windows is now faster, or that all future optimization opportunities are
exhausted. Combined source-level performance and real Windows receiving belong
to implementation, not this research acceptance. The receiver must use small
extensions to existing tests and distinguish source/no-PGO from release/PGO.

Owned cleanup used the real preview/apply tool after native process inspection;
460 files / 101,288,590 bytes removed. Result receipts, rejected/selected patches,
manual hashes and research-program hashes remain in the evidence directory;
see `t594-s33-cleanup.json`. Persistent caches and user inputs remain intact.

Acceptance: S33 research outcomes satisfied under standing automatic acceptance.
T594 performance goal stays open. Next S34 receives all five selected designs;
it cannot claim qualification from S33 isolated screens alone.
