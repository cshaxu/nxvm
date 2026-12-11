# T594 S48 - Idle DMA service and FDC head scan

Status: executor implementation, qualification and publication complete; coordinator acceptance follows pushed delivery.
Baseline: S47 closure 3efc407bc. The [accepted research](t594-s47-execution-chain.md)
owns prototype measurements and their limits; these are not release measurements.

## Ownership and actual implementation

| Surface | Added/deleted/net | Responsibility |
| --- | --- | --- |
| Core Machine scheduler | +8/-4/+4 | A false DMA service observation no longer falls through to idle service in the existing supported-HOLD branch. |
| Core attachment comment | +2/-1/+1 | Clarify pending or ongoing service; clock phase remains in dma_ticks. |
| Board DMA observation | +4/-2/+2 | Active primary service remains visible after secondary master clear; new requests still need cascade eligibility. |
| FDC head-unload helper | +1/-0/+1 | Empty mask bypasses four provably inactive scan bodies. |
| Existing executor test | +8/-0/+8 | Zero-wait idle request must not produce a grant or invalid service callback across supported CPU profiles. |
| Existing board DMA test | +1/-1/0 | Assert active service observation after secondary clear while retaining exact transfer/state checks. |

Production total +15/-7, net +8; existing test code +9/-1, net +8.
Four manifests change six hashes. No new API, type, signature, persistent state,
thread, callback or clock. The new cascade eligibility boolean is local to one
observation. Lib, Emulator, Debug and App production source are unchanged.

## Actual-change review

- Board is the only production DMA service provider. Core's optional-provider
  behavior and unsupported-HOLD CPU profiles retain their prior path.
- A false Board observation now implies no service: disabled secondary stops
  service; enabled secondary active/eligible channels are reported; primary
  active service is reported independently of a newly masked cascade request.
  A new primary request still requires that cascade request. Disabled primary
  cannot claim primary work. No controller state is cached or mutated by query.
- True-request failed-HOLD fallback, READY gating, wait quanta, LOCK behavior,
  refresh occupation, CPU write-buffer/prefetch progression and trace ordering
  remain in their original paths. A zero-tick call retains existing behavior.
- The secondary-master-clear transfer regression is preserved, not bypassed.
  Its query expectation changes to reflect existing active work; all channel,
  transferred byte and count assertions remain.
- FDC still publishes elapsed ticks and processes pending/active operations.
  The new return is inside the head-unload helper only. When its existing mask
  is zero every original loop condition is false, so no effect is removed.
- No firmware loop bypass, synthetic input, product predicate or timing downgrade.
  Existing instruction checkpoint and event publication contracts stay intact.

## Qualification plan and boundary

Use the existing aggregate Ninja trees and persistent ccache; retain the valid
PGO profiles because neither trained CPU nor memory source changed. Run complete
unit/integration suites in both widths with unchanged registrations and budgets,
then publish all sixteen EXEs through the existing product builder. Verify every
PE width, version and publication hash and all original owner-input hashes.
Restore aggregate registration after per-product publication. Observe actual
released PC110 to the genuine pen-location prompt and verify lifecycle and input
identity. No manual pen calibration or RDP interaction is claimed.

Both aggregate builds and all 716 unit plus 48 integration tests per width
pass, with zero failures/skips (1,528 test executions). Registrations match
S46 and the restored aggregate trees. All sixteen actual product publications
pass PE width, version and hash checks; all eleven owner INI/CMOS hashes remain
unchanged. Existing valid PGO caches were retained, not retrained or removed.

## Actual release receiving

The published PC110 x64 reaches the genuine pen-location page in **80.857s**,
and x86 in **92.019s**. Both reach 640x475 pixel checkpoint 68a22286,
then pass pause/resume/normal exit and original-input hash checks. These are
single native hidden-desktop release-PGO observations, not manual RDP or
completed pen calibration. S46 release observations were 75.168s and 98.920s;
these separate observations do not establish a stable speedup percentage.
The controlled no-PGO workload/state/tick and single actual-boot comparison
remain in S47; they are not substituted by the PGO receiving result.

All full suites use unchanged budgets; no skipped failures, firmware shortcut,
product-specific branch or guest timing downgrade. Existing historical CPU
warning exemptions remain; this is not an exemption-free compilation claim.
The retained [machine-readable receipt](t594-s48-idle-device-service.json) owns
commands, suite names, source/artifact/input hashes and probe scripts.
T594 and the broader PC110 latency objective remain open.

## Bounded same-host release comparison

The initial x64 observation was slower than historical S46, so the executor
ran the exact committed 3efc407bc binaries sequentially, then repeated only
new x64. Old x64 reached the endpoint in 73.219s; new x64 repeat in 72.625s.
Old x86 first attempt failed the probe's stable-window-handle assertion after
22.439s; this is retained as a failed observation, not counted as passing.
One x86-only retry reached the endpoint in 98.297s, versus new x86 92.019s.
Successful runs retain lifecycle and original-input checks. No full-suite or
build was repeated for this follow-up; production source and publication hashes
were unchanged throughout.

The same new x64 binary produced 80.857s then 72.625s: a stable x64 slowdown is
not demonstrated, and no stable x64 percentage gain is claimed. The successful
sequential comparison suggests a shorter x86 run, with single-pair limitations.
The original failed baseline probe is not blamed on the new production change;
its exact cause is not established. These limitations remain separate from
1,528 passing qualification tests and the successful initial dual-width new
publication receiving. Source optimization acceptance rests on the paired DMA
contract, exact-work/state/tick proof and reduced idle callbacks, not cherry-picked
release timing. No additional speculative controller cache was introduced.

## Delivery hygiene

All qualification, receiving and bounded comparison processes exited before
cleanup. The real cleanup tool previewed then deleted only hash-reviewed S48
scratch: 796 files / 78,254,477 bytes. [Receipt](t594-s48-cleanup.json).
Stable Ninja trees, ccache and valid PGO profiles remain. Original INI/CMOS/media
hashes and all sixteen publication/source identities were rechecked before
archive. No protected input or copied executable probe is added to source control.

Shared source is pushed as cd0806597; MyNES and MyRaidenII receiver publications
are pushed as 563e7a10d and 842dd719e. NXVM P4 carries this evidence and the
twelve PC publications; coordinator closure is a separate governance P.
