# T594 S15 direct-index page proofs

## Implemented boundary

Baseline: S14 research fbb8e9400, released S13 6ee8347e5. The selected
[research](t594-s14-protected-memory-research.md) includes positive and negative
native pairs; the original desktop-latency goal remains open.

Only X86 Core Machine implementation changes. A private sixteen-slot capacity
owns the array and index mask. A full page-key comparison rejects collisions;
a miss uses the original proof classifier. The FIFO second-slot check and
replacement shift are removed. No guest data, dynamic provider acceptance,
second memory route, public API or new helper is introduced.

All existing explicit proof invalidations now clear the entire array:
backing replacement, owner removal, non-notifying range reindex, address-clear
mask changes and notified decode changes. Reset/finalize already clear the
complete data structure. Construction-only registration precedes frozen proofs;
its existing ownership remains. Decoded provider masks retain their separate
meaning and existing invalidation, not merged into page proofs.

The existing registration fixture grows its own RAM to 128 KiB and reads a
colliding ordinary RAM page between ROM reads. Its subsequent range changes
also exercise a slot beyond zero/one. No new fixture, test target or framework.

Actual production diff: +14/-18, net -4 across memory.c, memory.h and
memory_interface.c. Existing test: +7/-1, net +6. Two manifests are refreshed.
The private RAM data structure grows by 56 bytes; guest memory and public ABI
are unchanged. Lib, Emulator and App source remain unchanged.

## Actual-change review

The coordinator reviewed the three production diffs and the existing test,
including the callers of page_route. Single-page bounds are checked before
using a proof; full-key matching prevents low-bit collisions from returning
another page's route. The highest 32-bit physical page still fits the existing
key encoding, and zero remains the invalid key. The capacity is private and
fixed at the power of two used by the index mask.

Read hits retain the existing RAM parity check, ROM mapping read, or live
provider resolution. Writes conservatively decline replacing a device proof
and use their existing fallback. Neither hit nor miss adds a guest transaction
or suppresses a dynamic provider query. Prefetch eligibility and public input
validation remain owned by their existing paths. Reset and finalize clear the
whole private data object; the five explicit invalidation sites use the array's
actual size. No production switch retains a rejected FIFO experiment.

## Verification and release receiving

Source corpus dependency gate, both manifests, documentation governance and
whitespace checks pass. Initial Release build correctly refused obsolete PGO
counts (coverage mismatch); no warning was suppressed. After disabling the
old profile, each width passed all six selected memory/ROM/prefetch cases:
device registration, reconfiguration, inspection, immutable ROM mapping,
ROM-route transactions and prefetch locality. The existing formal tool
refreshed training in both original Ninja trees and reactivated the profiles.
PGO covers memory.c as well as CPU instructions; these release profiles are
separate from S14's primary no-PGO fixed-work comparisons.
The two superseded stable profile-counter files per width were inspected,
hash-recorded and copied into S15 disposable evidence before replacing that
counter directory. Build trees and ccache remain intact.

The isolated regression mutation restored the old two-slot non-notifying
invalidation: that executable failed (exit 1), while the current implementation
passed (exit 0). This demonstrates that the extended existing test rejects
stale proofs outside the old two slots, rather than merely exercising the new
lookup.

The first complete x64 qualification passed 716 unit and 48 integration cases;
x86 passed 716 unit cases but its integration run passed 47/48. The existing
MyNES native-window test failed its unchanged 3000 ms runtime-event assertion.
It was not rebuilt by S15 and does not link X86 Core. An unchanged isolated
rerun passed in 0.26 seconds; that does not establish the intermittent cause.
The initial failure log is retained. Repeating only the affected x86 integration
group passed all 48 cases in 253.44 seconds. No timeout, assertion or MyNES
source was changed to obtain a pass. Both widths now have complete passing
716-unit/48-integration coverage, with that initial failure explicitly retained.

All sixteen EXEs were rebuilt and published using the original cached Ninja
trees. Publication took 280.48 seconds. PE width, existing per-product version,
asset set and deployed hashes match; source and current PGO counters stayed
frozen throughout qualification. The release receipt records individual
identities, test logs and the failed-then-passing MyNES observation.

The ordered x64 published pair uses S13 first and S15 second, the same private
unswitched desktop probe, pinned host affinity, disposable disk/card copies and
CMOS seed. The main icon region reaches the identical a28eca09 digest. Both
captured final desktops visibly contain the complete Main group. Both pause,
resume in the same window and exit successfully. This is native window
receiving, not a physical mouse/RDP responsiveness test.

| Checkpoint | S13 wall seconds | S15 wall seconds | S13 process CPU seconds | S15 process CPU seconds |
| --- | ---: | ---: | ---: | ---: |
| Program Manager | 84.328 | 74.031 | 55.093 | 48.656 |
| Complete icons | 111.828 | 95.265 | 71.093 | 63.953 |
| Program Manager to icons | 27.500 | 21.234 | 16.000 | 15.297 |

The icon interval uses 32,862,566,680 versus 30,087,722,228 process cycles
(-8.44%); process CPU time falls 4.39%, wall time 22.79%. The differing wall/CPU
ratios demonstrate host scheduling variability: do not attribute the entire
wall-time difference to source changes or promise a universal gain from one
ordered pair. The PGO-free algorithm evidence remains the separate S14 fixed
read replay, including its negative native experiments. This release is a
qualified incremental reduction; the desktop latency objective remains open.

Coordinator actual-change review accepts this batch for scoped delivery under
the owner's automatic optimization acceptance. No unverified RDP input,
x86 Windows timing, Word/Excel functionality or whole-repository absence of
defects is claimed. Closure additionally requires pushed commit identity and
clean worktree verification.

## Closure

Release e81bc4a18 is pushed; Shared implementation is 677f7dc32. Coordinator
verified remote identity and a clean worktree, then confirmed owned jobs had
exited. Reviewed cleanup removed only S14/S15 temporary directories: 178,231,848
bytes and 739 files. Necessary measurements and hashes are retained above and
in the release receipt; persistent caches and original media are unchanged.
S15 is accepted and closed. T594 and the remaining desktop latency stay open.
