# T594 S50 - Dormant FDC work delivery

Status: executor implementation and qualification complete; coordinator acceptance follows delivery.
Baseline e268fc08e. [S49 research](t594-s49-fdc-idle-research.md) owns the
no-PGO finite/fixed-work evidence and its limits.

## Actual change and review

| Surface | Added/deleted/net | Purpose |
| --- | --- | --- |
| FDC chip advance/deadline | +5/-1/+4 | Publish elapsed time, then skip proven inactive work; reject no-deadline before unused minimum evaluation. |
| Existing FDC contract test | +3/-1/+2 | Preserve caller output when no deadline exists. |
| Two manifests | Two changed hashes | Bind source and test corpus to these exact files. |

No exported API, type, state, clock, thread or new helper. No changes to Lib,
Emulator, X86 Core, App source, firmware, INI/CMOS/media. Production patch is
exactly the screened S49 patch; existing tests retain active operation, media
qualification, pending reset/head/seek/overrun and backward/large elapsed checks.
No permanent finite-state framework was added.

The early return is deliberately after absolute elapsed publication. It applies
only to COMMAND/RESULT and excludes asynchronous reset, seek/head-unload masks
and service timeout. Byte-gate helpers cannot mutate these non-executing phases,
even for an unusual gate-bit combination. All executing, head-load and pending
command/completion phases retain the original path and callback order. The
existing deadline predicate is unchanged; moving its rejection only eliminates
minimum comparisons whose guards are all false. INVALID_STATE still leaves the
output untouched. Other chips and Board callbacks retain their original owners.

## Qualification boundary

Use existing stable Ninja trees, persistent ccache and valid CPU/memory PGO
profiles. Those trained sources are unchanged, so no profile retraining or
cache clearing is required. Full registered dual-width unit/integration suites
and sixteen actual publications must pass; restore aggregate test registration
after publishing. Verify PE widths, versions, source/artifact hashes and original
owner inputs. Actual released PC110 must reach checkpoint 68a22286 and pass
pause/resume/exit on copied media. No manual RDP or completed pen calibration
claim. Local S49 chip timings cannot be reported as whole-machine acceleration.

## Executed qualification and receiving

Both x64 and x86 passed all 716 unit and 48 integration tests: 1,528 cases,
zero failures and zero skips, using unchanged budgets. Cached aggregate build
elapsed times were 147.0s/161.0s; the full sixteen-product publication took
459.4s. All sixteen deployed PE widths, current versions and publication hashes
were verified. Eleven original owner INI/CMOS inputs stayed identical; original
PC110 media hashes also passed receiving. Stable Ninja/ccache and valid CPU/memory
PGO profiles were retained. Both aggregate graphs were restored and their exact
registered suite names match the suites actually run.

Actual published PC110 reached the genuine 640x475 pen-location checkpoint
68a22286 in x64 **81.218s** and x86 **86.776s**. Both then passed pause/resume,
normal exit and original-input checks. Tests use the native Window path on a
private desktop without switching the user's desktop; this is not manual RDP
validation or completed pen calibration. No pen input was injected.

S48's initial release observations were 80.857s/92.019s, with its same x64 binary
also reaching 72.625s on a bounded follow-up. S50's sequential observations do
not demonstrate a stable x64 speedup; the shorter x86 observation is not a
controlled whole-machine percentage claim. S49's no-PGO fixed-work equivalence
and local work reduction justify this small owner-local integration separately
from the PGO publication. The remaining 81--87s startup is still an open T594
performance problem, not a solved user-experience objective.

The [machine-readable receipt](t594-s50-fdc-idle-delivery.json) retains exact
commands, suite names, hashes, probe scripts and receiving records. Historical
CPU warning exemptions are unchanged; no exemption-free whole-tree claim is
made. No test timeout, compiler warning policy or firmware path was relaxed.

## Actual-change review and hygiene

Reviewed the exact production/test diff and two manifest entries, all sixteen
published identities, source hashes, owner hashes, task packet and proposal.
The retained single chip advance/deadline path owns all device state; no second
clock, cache, rollback or product-specific bypass was introduced. Counted with
`git diff --numstat` over the two C files: production +5/-1/net +4, existing
test +3/-1/net +2. Manifests add two replacement hash lines (+2/-2).

Both owned background jobs and their native probe processes exited before the
real cleanup tool previewed and removed only 315 reviewed scratch files,
24,649,677 bytes. [Cleanup receipt](t594-s50-cleanup.json). Stable caches and
other task directories remain. No protected media or copied probe EXEs enter
Git. Documentation/LF/diff gates precede scoped delivery and coordinator review.

Shared source is pushed as ed77e8b65; MyNES and MyRaidenII receivers are pushed
as 84be0074e and f85db1223. NXVM P4 carries twelve PC publications and this
evidence; the coordinator closure is a separate governance P.
