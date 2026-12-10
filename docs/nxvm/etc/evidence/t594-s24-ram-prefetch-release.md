# T594 S24 ordinary RAM prefetch qualification

## Actual change and ownership

The exact [S23 combined patch](t594-s23-ram-prefetch-research.md) is installed in
`src/x86-core/machine/memory.c`: +6/-4, net +2. Two existing span-contract
comments are corrected without changing signatures. Total counted production
C/H is +9/-7, net +2; permanent test C is +34/-3, net +31. The two manifests
change five hash lines. Counts use git diff --numstat against admission
293e07c78, excluding docs and generated artifacts.

The existing page proof and prefetch operation own the complete admission.
Ordinary RAM can use the already existing copy only without installed memory
parity. Faultable parity reads, aliases, device access and uncertified spans
retain their original owners. CPU/Core trace, hold/lock, cache-control, special
provenance, reset/wrapping and external-cycle guards are unchanged. No new API,
table, persistent state, callback, executor, App branch or compatibility path.
The private byte parity loop is replaced with exact shifts/XORs; scalar data
reads and writes retain the same parity notifications and failure boundaries.

Tests extend two existing fixtures. RAM prefetch proves bytes, lane accounting,
final access and DMA-held rejection. The existing parity fixture rejects live
prefetch without publication, allows observation without fault delivery and
checks all 256 byte values against an independently computed parity bit through
real writes and reads. Existing corruption delivery and write observers remain
covered. No new framework or public test entry is introduced. An early draft
used an address outside the existing write-observer filter; actual fixture
review corrected the test to use that observer's address before its first run.

## Qualification

The [release receipt](t594-s24-ram-prefetch-release.json) records both-width cached builds, existing focused memory
and bus tests, the directly changed immutable-ROM fixture, complete unit and
integration runs, formal publication and all sixteen PE/version/hash checks.
Both architectures pass 716 unit and 48 integration tests, nine focused tests and
one immutable-ROM fixture. No assertion, timeout or warning policy is weakened. Both manifests and the
documentation/diff checks pass. Lib, Emulator, App sources and user INIs/media
are unchanged. Existing product versions are retained and all sixteen EXEs
refresh their build identities through the formal publisher.

Core memory changed, so its prior PGO counters were not reused. The existing
training tool regenerated both configured Core counter files in each stable
Ninja tree; missing-profile and coverage-mismatch errors remained enabled.
S23's comparisons used no PGO; this native comparison uses the actual baseline
and newly built user-style PGO binaries. These are separate measurements.

## Windows receiving

A hidden unswitched Win32 desktop runs each actual x64 executable against the
same checked System Card, private overlay disk and CMOS seed. Original input
hashes remain unchanged. The finite complete-icons digest is `a28eca09`.

| Checkpoint | Reference wall/CPU seconds | Candidate wall/CPU seconds |
| --- | ---: | ---: |
| Program Manager | 53.203 / 47.921 | 49.297 / 44.640 |
| Complete icons | 69.265 / 62.796 | 63.391 / 58.234 |
| Icon phase difference | 16.062 / 14.875 | 14.094 / 13.594 |

Both reach the same complete-icon checkpoint, preserve 640x480 while paused, resume
in the original window and exit successfully. The icon-phase wall reduction
is 12.25% and CPU reduction 8.61% in this single matched pair. This does not
establish a statistical or universal speedup. A short x86 immutable-ROM test
ran near the beginning of the candidate launch; no full build, training or
aggregate ran during the pair. Cumulative latency and source/no-PGO gains must
not be conflated with release PGO results.

No physical RDP interaction or new native x86 Windows receiver was performed.
Double-width automated qualification is not a substitute for those checks.
The remaining approximately fourteen-second icon phase is still too slow;
T594 remains open for further generic execution work.

## Review and cleanup

Coordinator actual-diff review confirms the selected implementation exactly,
Types vocabulary and inward dependency rules, same callback/state owners and
no second route. The two parity algorithms are not both retained; the old loop
is removed. Scalar and span paths remain because their observable side effects
differ, not as competing implementations of one contract. Tests remain under
their owning component and reuse existing coverage instead of duplicating it.

The bounded S23/S24 scratch is archived and removed only after owned processes
exit, using the repository cleanup tool and reviewed generated INI hashes.
Stable caches, original media/CMOS and older input fixtures are preserved.
The [cleanup receipt](t594-s24-cleanup.json) records exact files and bytes. No unrelated edit is hidden
or reverted as part of delivery. The owner's automatic S acceptance applies;
this incremental delivery does not close the overall performance goal.
