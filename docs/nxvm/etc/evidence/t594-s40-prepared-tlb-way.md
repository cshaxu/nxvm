# T594 S40 - Prepared TLB way reuse

## Scope and design review

Receive the exact CPU-only design from [S39 research](t594-s39-windows-throughput.md).
The stack-local translation records the already found TLB way instead of a hit
Boolean. Both fields occupy one byte (`lib_bool` is `lib_u8`); no public layout,
persistent CPU state, cache capacity, guest timing or App behavior is changed.

The sole fill operation validates the prepared slot's live valid bit and linear
tag before reusing it. If either changed, or no hit was prepared, it invokes the
existing search. It still rewrites the complete entry and updates the existing
replacement tree. It does not bypass permission checks, accessed/dirty writes,
dirty-transition walks, faults, or the preview path's no-publication rule.

The existing TLB fixture adds one controlled second-page walk invalidation. A
warm first-page hit precedes a crossing word read; the test verifies invalidation
was reached, the returned word is intact, and the prepared first-page translation
is republished. The existing profile loop covers 386, AM386SXLV and 486. No new
test target, fixture framework or production test interface is introduced.

Actual source diff: CPU **+12/-8 (net +4)**; existing TLB test **+34/-0**; two
manifests each **+1/-1**. Existing search, fill and replacement remain the only
owners. No Lib, Emulator, App implementation or media input is modified.

The actual-change sweep covers both fill call sites. A walk passes the existing
way-count sentinel; a prepared hit passes its local way. The designated
initializer preserves zero initialization of every other translation field.
Commit still exits before publication for non-paging/preview cases. A surviving
tag is sufficient because fill still publishes the prepared physical address
and attributes, exactly as the old search-then-fill did; it does not retain a
possibly changed entry payload. Invalidated or replaced slots use the original
lookup/replacement policy. No additional decoder, external bus call or timing
charge is introduced.

## Performance boundary

S39's equal-work, non-PGO screens retain identical final data and guest ticks on
both widths. Their short durations do not prove a throughput gain. This change
is selected for eliminating unnecessary bounded repeated work under the owner's
incremental optimization criterion, not for a measured Windows speedup.

This optimization acts on paging translations. It is not evidence of improving
Windows 3.1 standard mode's non-paged execution. The observed remaining Windows
program-launch and pointer experience continue to require generic execution,
memory and device-scheduling investigation; no pointer multiplier is changed.

## Qualification and publication

The bounded hidden qualification driver uses the existing two Release Ninja
trees and repository ccache. It refreshes the two source-matched PGO profiles
separately from S39's source comparison, builds all targets, runs each width's
registered unit and integration suites, and publishes all sixteen products.
[Qualification receipt](t594-s40-prepared-tlb-way.json) retains stage outcomes,
log/JUnit hashes, exact test names, owner-input hashes and final artifact identities.

The x64 complete 527-action build passes in 194.75 seconds. Its 716 unit and
48 integration tests pass with no skips, in 330.27 and 108.64 seconds. Both
JUnit name sets match current registration and the S38 retained sets exactly.
The build log contains only the existing LTO wrapper's serial LTRANS warnings,
not a new source warning. x86 also completes all 527 build actions in 211.33
seconds, all 716 unit tests in 126.99 seconds, and all 48 integration tests in
134.16 seconds. There are no failures or skips. Its test name sets also exactly
match registration and S38; four suites total 1,528 executions.

All sixteen products publish successfully through the existing build recipe.
Independent review matches every deployed SHA-256 to its final publication
receipt, verifies its PE architecture and current version string, and confirms
all eleven retained owner INI/CMOS inputs are unchanged. PC Apps retain 0.5.0594,
MyNES 0.0.0044 and MyRaidenII 0.0.0007; PC110 keeps its approved unversioned
filenames. The CPU source hash exactly matches S39's screened candidate.

This is full registered build/unit/integration qualification for both widths,
not an exhaustive ISA proof or physical RDP pointer assessment. No new desktop
latency or application responsiveness gain is claimed. Generic Windows execution
performance remains open in T594, particularly the non-paged execution path.

Final documentation and LF gates pass. Native process inspection confirms the
qualification/publication jobs exited. After archival, the real cleanup tool
previewed and deleted all 32 owned scratch files (2,430,326 bytes); stable Ninja
and ccache trees remain. [Cleanup inventory](t594-s40-cleanup.json) records the
exact files, hashes and successful deletion. No failed stage required a rerun.
