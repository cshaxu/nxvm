# T594 S32 - Live device-page write reuse

Status: implementation reviewed and full release qualification passed;
scoped delivery and coordinator acceptance follow. Admission baseline: `5c29846fe`.

## Implementation and actual-change review

The production change is exactly S31's archived design: `memory.c` adds five
lines and removes three. Writes reuse an existing LIVE page's provider identity
through the same span resolver used by reads. No helper, interface, persistent
state, allocation, second resolver or cached device acceptance is added.

The page proof still checks the full physical-page key and same-page length.
Its classifier excludes aliases, raw decoding and CPU-only live providers.
Writes do not create a new LIVE proof; cold-write classification retains its
RAM-only behavior. ROM proof values remain distinct and never authorize writes.
Invalid boolean input bypasses the hint and reaches ordinary validation.

The resolver consumes the hint but still calls the provider query with WRITE
access. Query failure propagates through the existing failure observer;
UNSUPPORTED declines without invoking the provider write. Write callback
failure, accepted-prefix semantics, ordinary backing fallback, snoops, parity
and write observers remain owned by their existing paths. No guest clock or
timing formula changes. Read/prefetch consumers retain their separate access
contracts; explicit route queries still perform their ordinary resolution.

## Existing regression extensions

The existing registration smoke test adds 39 lines and removes four. It checks
dynamic query failure and decline after a read has warmed the route, exact
query/write counts and WRITE access, invalid input, cross-page writes, address
line changes, range reindexing, and a newly warmed destination. Existing partial
claims, ROM, registration, observers and failure cases are retained. No new test
framework or production test entry is introduced. Both manifests change one row.

Both x64 and x86 passed the six affected memory/ROM/prefetch tests without PGO:
registration, reconfiguration, inspection, ROM route transaction, immutable ROM
mapping and prefetch locality. The focused runs took 5.597 and 0.453 seconds;
these are qualification durations, not performance comparisons.

Both changed manifests, the X86 Core inward CPU/FPU/Machine dependency gate,
NXVM documentation governance, repository LF check and `git diff --check`
passed on the reviewed worktree. The complete runtime qualification below is
separate evidence.

S31's fixed-work experiment is reused because the production patch is identical:
one million writes still make one million device queries and writes, while
candidate-route searches fall from one million to zero. See the
[research receipt](t594-s31-desktop-reassessment.md). Its short instrumented
loop is not evidence of a Windows desktop speedup.

## Completed qualification

Release PGO training has completed separately for both architectures in the
existing stable Ninja trees. All sixteen EXEs were published successfully in
577.145 seconds. The existing serial-LTO worker warning remains visible; no
warning policy changed. The hidden pipeline then completed the test targets
and dual-width unit/integration suites. No new physical RDP or native desktop
latency measurement is claimed by these qualification tests.

The complete x64 test-target build passed in 186.122 seconds, followed by all
716 registered unit tests passing in 332.061 seconds. All 48 x64 integration
tests then passed in 148.490 seconds, including the five desktop-labelled
contracts and native MIDI output. x86's complete build passed in 175.849 seconds,
all 716 unit tests in 110.921 seconds, and all 48 integration tests in 186.535
seconds, again including five desktop-labelled cases and native MIDI. No cases
were skipped. Durations are not cross-architecture performance comparisons.

The full build legitimately relinks some Apps after the first publication.
The existing publisher copied those ten current build outputs after tests,
without rebuilding. The other six artifacts retain their initial publication
hashes. The [final receipt](t594-s32-live-write-release.json) verifies all sixteen
deployed SHA-256 values, PE widths and embedded versions against the publisher
or exact current Ninja output. PC remains 0.5.0594, MyNES 0.0.0044 and MyRaidenII
0.0.0007. No user INI, CMOS, disk, snapshot or external input was changed.

## Cleanup and acceptance boundary

After the qualification process and its children exited, formal preview and
Apply removed only `build/t594-s32`: 28 files / 877,637 bytes. The
[cleanup inventory](t594-s32-cleanup.json) retains hashes and sizes. Stable Ninja
and ccache trees remain intact. The source/test delta is +44/-7; the two manifest
rows add +2/-2. Shared source, MyNES artifacts, MyRaidenII artifacts and NXVM
artifacts/documents are separate commit targets. T594 remains open: removing
this route lookup is proven, but no new Windows desktop speedup is claimed.

Scoped implementation commits: Shared `490704541`, MyNES artifacts
`c357bb655`, and MyRaidenII artifacts `bdd803893`. NXVM delivery and acceptance
are recorded by the task history after the remote is verified.
