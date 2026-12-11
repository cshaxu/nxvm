# T594 S38 - Integrate screened instruction handoff reductions

Status: implementation and release qualification complete; awaiting pushed delivery review.
Baseline: S37 acceptance `ce7b60717` and its
[screened designs](t594-s37-instruction-handoff-research.md).

## Actual source review

`src/x86-core/cpu/cpu_instructions.c` changes +8/-1. Its SHA256 is
`9db694836de85c5fe840b9d6356affad4c12ea71a3db84b7bdddff36db14294e`, exactly the
S37 isolated scalar candidate. The existing record owner still checks capacity,
records the range, zeros the value, copies it, handles watchpoints and increments
the count in that order. Only exact 1/2/4-byte values select constant-length
copies. Six-byte descriptors, segment fragments and all other lengths retain the
same variable copy. No cast to a potentially unaligned scalar pointer is added.

`src/x86-core/machine/retirement_observation_interface.c` changes +7/-7. Its
private helper receives `lib_u32 formula_inputs` rather than capturing another
whole timing result. Eligibility and publication reuse their existing phase's
value; instruction entry still captures its own phase. No instruction execution,
driver callback or asynchronous dispatch occurs between the reused capture and
the helper. The ordinary no-observer route remains unchanged.

Total production +15/-8, net +7; manifest +2/-2. No production/test file, public
API, persistent state, memory route or fixture framework is added. No Lib,
Emulator, X86 Debug/IBM PC/NXVM or App production source is changed. Existing
CPU/Machine tests own verification; the S37 helper screens remain research
evidence rather than another permanent test suite.

## Qualification boundary

Manifest and X86 Core dependency gates pass. The CPU source change invalidates
the prior PGO counters, so both stable Ninja trees are temporarily configured
without profile use, trained through the existing Core workload/tool, then
configured with new source-matched counters. This is separate from the already
recorded S37 no-PGO comparison; release PGO is not evidence for that comparison.
Stable trees and the repository ccache are reused, not replaced or cleared.

The hidden bounded driver next builds all targets and runs all unit and
integration registrations for each width, then uses the existing sixteen-product
publisher. Final review must check complete JUnit case sets, deployed PE/version
and publication identity, unchanged owner inputs and the actual final diff.
No completion or desktop performance claim is made while those stages run.

## Intermediate qualification

x64 profile refresh and the complete 527-action build succeeded. All 716 unit
tests passed without skips (319.08 seconds), followed by all 48 integration
tests (141.45 seconds). The integration registration includes Windows 3.1,
PC110 firmware, desktop contracts and native audio; it is not a fresh measurement
of MyOB300 desktop latency. x86 profile refresh and complete build also succeeded;
its 716 unit and 48 integration tests all pass with no failures or skips. The x86
integration run took 180.29 seconds. Final sixteen-product publication remains
active at that intermediate checkpoint. Final identity review is recorded below.

## Owner feedback for the next receiving investigation

The owner reports smooth but sluggish/short-feeling mouse movement after entering
OB300 Windows, and slow program launch. These are not yet attributed to the same
cause. Read-only inspection finds Window motion scaled by content/client size
with fractional remainders retained; the OB300 Machine callback forwards deltas
unchanged, and the OEM model adds them one-for-one to wrapping 12-bit counters
(with the documented X-axis sign convention). The original Windows OEM driver
then interprets those counts. The existing mouse evidence establishes movement
and buttons, not calibrated physical travel or latency.

S39 will distinguish final pointer displacement from time to consume a fixed
movement sequence, then separately inspect program-launch latency. A low gain
must not be assumed to be CPU starvation, and raising gain must not hide a slow
guest. No mouse implementation or user setting is changed in S38; its current
qualification and publication continue uninterrupted.

## Final qualification and publication review

Both source-matched PGO training stages succeeded. Full builds took 196.27 seconds
(x64) and 202.71 seconds (x86). Each width passed all 716 unit and 48 integration
tests with zero failures or skips. The final JUnit names exactly match both the
current registrations and the S36 baseline sets. x86 unit time was 118.74 seconds.
Desktop-labelled and native-audio registrations passed; no fresh physical RDP or
MyOB300 program-launch performance measurement is claimed.

The publisher completed fifteen files, then failed only its last copy because
the existing MyOB300 x64 process held the output EXE open. Its link had succeeded.
Under the owner's standing authorization, the exact target process was closed;
the existing publisher copied that already-built EXE successfully. The initial
nonzero stage is preserved alongside its explicit resolution, not rewritten as
a successful first attempt. No other product was rebuilt or test rerun for this.

All sixteen final EXEs match their per-product publication SHA256, PE architecture
and current product version. Eleven INI/CMOS inputs match the original hashes.
The [full receipt](t594-s38-handoff-reuse.json) records case names, durations,
artifact identities, source hashes, profile-counter hashes and copy resolution.
PGO release qualification is separate from S37's no-PGO candidate evidence.
No source, test or configuration outside the admitted X86 Core files was changed.

Documentation governance, repository LF and final whitespace checks pass. Native
process inspection confirmed all owned jobs exited; the real cleanup tool then
previewed and removed 29 scratch files (876847 bytes), preserving both stable
caches. The [cleanup inventory](t594-s38-cleanup.json) retains all file hashes.
Final production diff is +15/-8, manifest +2/-2, with zero test-source changes.
Sixteen receiving binaries and task evidence are separate from these code counts.

Scoped pushed commits: Shared implementation `4d5ec7950`, MyNES artifacts
`2bd639984`, MyRaidenII artifacts `52b0cf840`. The NXVM delivery carries the
twelve PC artifacts and this qualification record; acceptance is separate.
