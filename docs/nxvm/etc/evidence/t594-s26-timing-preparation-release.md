# T594 S26 primary timing preparation qualification

## Implementation and ownership

Baseline 6360fe512 closes S25 research. S26 installs the exact selected patch
from that [research](t594-s25-timing-work-research.md), whose finite differential
and no-PGO actual CPU/Core results remain the pre-publication evidence.
Production cpu_timing_model.c changes +12/-25, net -13 lines; one source manifest
hash changes. Test code, public declarations and persistent state are unchanged.

The primary evaluator reuses the existing 386-family predicate locally. Only
80386 and AM386SXLV skip legacy segment/LOCK scans whose results they do not
consume. Their separate source-prefix admission and live lock semantics remain
unchanged. Other profiles retain the original legacy scans.

The one-caller primary transfer-plan helper previously received a non-null
classified shape, copied its form and always marked itself complete. Its local
aggregate and impossible failure check are removed. The form comes directly
from that same shape, and the existing word-transfer calculation runs only for
families consuming it. String plans still own real transfer/completeness facts;
they are retained. There is no second classifier or replacement execution path.

Full exception rollback, task-switch checkpoints, Debug entry snapshots,
evaluator priority and repeat-state side effects are untouched. All products
use the existing shared CPU owner; no Windows, OB300 or App-name branch exists.
The existing primary/prefix/legacy/protected/fault/repeat tests cover the owner;
S25's actual-source finite differential corpus is research evidence, not a new
permanent mirror implementation or inflated unit-test suite.

## Qualification boundary

The active packet owns the incomplete qualification status until results are
recorded. The sole background runner uses existing Ninja/ccache trees, publishes
all sixteen EXEs through BuildProducts.cmake, runs a serial native icon comparison,
then builds and executes complete unit/integration routes on each host width.
It does not compare native latency concurrently with build/test load.

The two PGO-trained source objects (CPU instructions and Core memory) are
unchanged. Their valid core-pgo-ram-span counters remain in use; no warning
suppression, counter regeneration or cache clearing is introduced. The changed
timing model is not one of those instrumented source objects.

Byte comparison confirms that the production timing source is exactly the S25
screened candidate. SHA-256 comparison against the S24 release receipt confirms
all four x86/x64 retained training-data files are unchanged. This excludes an
accidental candidate substitution or retraining from this batch; it does not
prove identical final generated code or eliminate host variation.

The native receiver uses the prior published x64 EXE and the newly deployed
x64 EXE, disposable copies of approved card/disk/CMOS and a hidden unswitched
native desktop. It requires the complete icon-region digest a28eca09, followed
by pause at 640x480, resume in the same window and exit zero. It records process
CPU and wall checkpoints separately. It does not prove physical RDP or new
native x86 Windows interaction. Original input hashes and owner INIs must stay
unchanged. No completed release or desktop improvement is claimed here before
the runner and actual-change review finish.

## Publication and preserved failure

The first publication stopped after 416.789 seconds at the DeskPro386 x64
deployment: the owner-launched published EXE was still running, so Windows
rejected replacement with `Permission denied (output)`. Compilation and the
PE architecture check had succeeded. The exact owning process was identified
and terminated under the owner's standing permission; no unrelated process,
source, cache or test predicate was changed.

After confirmed runner exit, publication resumed only the remaining five x64
products through the existing configure and `publish-<app>` targets. That
sequence completed successfully in 136.511 seconds. The original failure log
and receipt remain retained. The continuation records target completion and
post-deployment hashes; its inherited child output did not preserve separate
publisher hash lines, unlike the first eleven artifacts.

All sixteen deployed EXEs now pass PE architecture, current product version,
artifact inventory and SHA-256 checks. All non-EXE assets match the pinned
pre-change hashes. This is publication evidence, not yet a claim that native
receiving or the full unit/integration suites have completed.

Final artifact verification detects and accounts for the normal test-build
relink of default NXVM: both qualification build logs link vm-0-5-0594.exe,
perform its architecture check and deploy it through the existing post-link
rule. The final two assets match those exact build outputs and the retained
default-profile caches. Their post-test hashes supersede the earlier publisher
hashes; the pre-test verification receipt is preserved. Other products retain
their published hashes, and all forty non-EXE assets remain unchanged.

## First native pair: adverse result retained

Both receivers reach the same complete icon digest and pass pause/resume/exit.
This first pair is not a performance acceptance:

| Checkpoint | Reference wall / CPU seconds | Candidate wall / CPU seconds |
| --- | --- | --- |
| Program Manager | 68.531 / 46.875 | 92.156 / 50.265 |
| Complete icons | 89.515 / 61.046 | 119.390 / 66.546 |
| Icon phase difference | 20.984 / 14.171 | 27.234 / 16.281 |

The wall/CPU disparity shows differing scheduling exposure, but does not explain
away the CPU increase. S25's no-PGO fixed-work results cannot override this
release observation. After complete qualification stops consuming host CPU,
one reversed-order pair will retain process-cycle checkpoints as well. This is
an evidence-led follow-up to a negative result, not repeated qualification until
a favorable sample appears. No production change or timing relaxation is made.

## Qualification progress

The complete x64 repository-only unit route passes 716/716 tests, exit zero,
in 291.49 CTest seconds (292.742 seconds including its bounded wrapper).
Its build completed in 158.987 seconds. X64 integration also passes 48/48,
exit zero, in 215.01 CTest seconds (216.395 seconds including the wrapper).
X86 also passes all 716 unit tests and all 48 integration tests, exit zero;
CTest times are 126.47 and 251.06 seconds respectively (127.630 and 252.394
seconds with wrappers). Its test build takes 150.556 seconds. The complete
qualification runner exits successfully before the reversed native comparison
starts. Performance acceptance remains separate from these functional passes.

## Actual release generated-code review

Disassembly of the exact reference and candidate MyOB300 x64 EXEs confirms
that the candidate tests the existing 386-family predicate before the legacy
scan and branches around it. The deployed binary therefore contains the intended
change; the adverse result is not explained by a stale artifact.

The primary cost function starts at 0x140049f50 in both images. Its disassembly
has 2,071 versus 2,083 instruction rows; the last instruction begins at
0x14004c17b versus 0x14004c1bc. These are static instruction rows, not executed
work or a performance estimate. Execution-refresh and ExecIns move forward
by 64 bytes in the candidate. Thus source net reduction does not imply smaller
generated code or identical surrounding layout. No causal cache/layout claim
is established by these addresses; the adverse native pair remains unresolved
pending the reversed observation.

## Reversed pair and disposition

After all qualification processes exited, the reversed pair ran candidate first,
reference second. Both again reached a28eca09 and passed pause/resume/exit.

| Checkpoint | Reference wall / CPU seconds | Candidate wall / CPU seconds |
| --- | --- | --- |
| Program Manager | 64.422 / 46.312 | 51.703 / 47.609 |
| Complete icons | 81.875 / 60.093 | 66.031 / 61.500 |
| Icon phase difference | 17.453 / 13.781 | 14.328 / 13.891 |

The reversed icon phase consumes 27,171,447,814 reference process cycles versus
27,860,722,469 candidate cycles, approximately +2.54%; CPU time is +0.80%.
Wall time favors the candidate while CPU/cycles do not. Neither pair is dropped,
and no statistical confidence or identical host scheduling is asserted. The
first pair's large increase does not repeat at that magnitude; these data do
not establish a desktop speedup or completely explain the earlier fluctuation.

The coordinator selects the simplification under the owner's explicit policy:
remove actual unused work/intermediate representation, preserve semantics,
retain reasonable structural reductions without demanding a large DIR/desktop
gain, and investigate unfavorable evidence. S25's controlled no-PGO RAM results
and finite equivalence proof support the reduction; complete release tests and
both native functional checkpoints pass. The selected patch is retained as
structural improvement, not sold as a Windows performance fix. The remaining
desktop cost and release/no-PGO discrepancy stay with open T594 for fresh
execution attribution rather than another product-specific bypass.

## Actual-change review and limits

The sole production delta is cpu_timing_model.c +12/-25, net -13, counted with
`git diff --numstat -- src test`; manifest metadata is separately +1/-1. No
permanent test code, public API, persistent state, Lib/Emulator or App source
changes. The removed primary-plan helper has no surviving source/test caller.
The `segment_override`, `lock_prefix`, `uses_386_ledger` and transfer-plan sweep
confirms that retained scans serve non-386 consumers, while string plans have
real completeness/transfer responsibilities. Full entry checkpoints and repeat
side effects retain their single existing owners. No compatibility path,
hardware timing downgrade, new cache or duplicated executor is introduced.

Both widths pass all 716 unit and 48 integration tests, and sixteen artifacts
are verified. These passes do not establish that the whole tree has no defects
or that Windows is now fast. Native receiving here is x64 on an unswitched
Windows desktop; physical RDP and native x86 Windows interaction were not
performed. The [receipt](t594-s26-timing-preparation-release.json) retains all
stage results, adverse observations, source/artifact identities and hashes.

After all owned processes exited and receipts were saved, the formal cleanup
tool previewed and removed S25/S26 scratch: 256 files, 181,953,697 bytes.
Copied System Cards, disks and fixture INIs matched their reviewed hashes;
original media, stable Ninja/ccache trees and older native-probe inputs remain.
The [cleanup receipt](t594-s26-cleanup.json) records both preview and apply.
