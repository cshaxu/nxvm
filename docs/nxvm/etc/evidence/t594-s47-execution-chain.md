# T594 S47 - Remaining PC110 execution-chain investigation

Status: research delivery against 0e49048f1, pending coordinator acceptance.
No production implementation or new publication is claimed. Current is authoritative.
[Machine-readable observations](t594-s47-execution-chain.json).

## Actual receiving and attribution

The unchanged published x64 executable reached the genuine 640x475 pen-location
screen (CRC 68a22286) in 76.938 seconds during native instruction-pointer sampling.
Reported process CPU time at that observation was 76.125 seconds; initial process
CPU time was 0.078125 seconds. First observed DOS CRC f6f9c88f was at 56.167 seconds.
The 6,414 RIP samples incurred 0.709 seconds of accumulated suspension, with no
sampling failures. Mapping uses the exact executable symbols and preferred PE
image base, not the ASLR load base. Sampling is statistical and includes inlined
work; symbol counts are not exclusive function timings. This is a published-PGO
observation, not a source optimization speedup estimate.

Pause/resume/normal exit passed. Original INI, both CMOS files and disks retained
their hashes. No pen location input or calibration completion was injected.

A separately instrumented no-PGO build reached the same prompt. Its final counters
include the observation/cleanup tail and therefore are not exact equal-work
endpoints for speedup claims:

| Operation | Count |
| --- | ---: |
| CPU refresh boundaries | 119,793,122 |
| Scheduler calls | 119,876,513 |
| Advance slices | 121,957,064 |
| Deadline selection | 69,802,915 |
| Board keyboard signal reads | 191,760,043 |
| Board DMA request queries | 191,759,979 |
| FDC advance calls | 121,957,064 |
| FDC inactive after head-unload processing | 118,055,583 |

The last row means no execution, reset, byte/service gate, seek, head-load or
head-unload work remained at that inspection point. It does not prove the head
unload processing earlier in that same call did nothing. Instrumentation copies
live sources into disposable scratch; it changes no production source or assets.

## Whole-chain ownership review

| Path | Current behavior and disposition |
| --- | --- |
| Core clock publication | One elapsed tick owner; advances split at the next deadline. Preserve order and exact tick count. |
| Deadline selection | FPU, CPU WAIT, refresh and Board select the earliest observable event. The one-tick query shortcut and PIT projected deadline already exist. Do not introduce a second cached deadline without enumerating I/O/MMIO/reset/rebind invalidation. |
| Bus arbitration | DMA clock advances even when refresh owns the bus. Preserve that phase, wait quanta, READY, LOCK, HOLD grant/release, CPU write-buffer and prefetch publication. A negative DMA query falls through to controller service. It is usually redundant, but the existing secondary-master-clear regression proves a live exception. The selected combined prototype aligns the board observation before removing the Core fallback. |
| Before-internal Board | PIT, profile advancement, PIC refresh, FDC/HDC readiness have deliberate order. Media newly ready at this tick cannot move before the completed PIC arbitration. Do not batch this whole phase blindly. |
| Internal readiness | FPU and NEC WAIT are profile/retirement sensitive. Retain their existing owner and initial-POLL boundary. |
| After-internal Board | RTC, keyboard, PIC and video advance after Core readiness. Keyboard BAT, response gates and repeat are externally affected; a permanent idle cache needs real mutation ownership, not a guessed idle flag. |
| FDC inactive work | Head-unload currently loops over all four drives even with an empty mask; seek already has an empty-mask return. A mask guard is a separate safe local candidate. Do not skip elapsed-tick publication or readiness sampling for active operations. No claimed throughput gain yet. |
| Keyboard signal transport | The board converts a keyboard snapshot to KBC input, and both deadline and advance consume it. No proven lifetime spans those callbacks: earlier progression can change state. Do not cache across them. Further simplification must remain in the keyboard/KBC owner. |
| PC110 profile | ES488 absolute deadline and UART advancement are registered production paths; retain audio/HLT deadline and device order. No PC110-specific bypass. |

## Selected temporary prototype

Owners: X86 Core Machine arbitration and the X86 NXVM Board DMA observation.
The initial Core-only prototype nested the request decision in the existing
supported-HOLD branch (+8/-4). A sequential no-PGO real-boot pair reached the
prompt at 87.012 seconds baseline and 85.156 seconds candidate. Both preserve
original inputs and normal lifecycle. This one pair is not a robust speedup
estimate, and that Core-only prototype is NOT eligible for integration.

The actual reason is existing board_dma_channel_smoke.c's secondary-master-clear
case: primary channel 2 remains active, secondary master clear removes its grant
and masks the cascade, has_pending_request returns false, but direct service
still completes the primary transfer. Therefore false does not currently prove
that advance does nothing. The initial blanket inference was disproved by the
existing test, before any production modification.

The revised combined prototype makes Board's observation include an already
active primary service even when the secondary cascade request is masked. It
retains secondary controller disable, active secondary service and secondary
requests; a new primary request still requires the cascade request. It uses one
local boolean, no persistent cache. Then a negative observation really implies
no service for this production provider, allowing the Core-only idle callback
to disappear. Core still preserves true-request failed-grant fallback, wait
quanta, legacy unsupported profiles, absent-provider behavior, zero clocks,
refresh ownership, and all subsequent CPU bus/prefetch operations.

The temporary existing board test changes only that observation assertion to
true; it retains active-channel, exact transferred byte, memory and transfer-count
checks. Existing masked-idle, disabled-controller and terminal-count coverage
remains unchanged. This is not permission to erase the live continuation.

The existing executor DMA fixture covers 286/386/Am386/486, wait quanta, READY,
LOCK and grant-clears-request. It lacks a no-request assertion for the zero-wait
branch. Extend that fixture for this branch rather than adding a standalone test.
The existing prefetch fixture omits dma_request and must retain its callback.
The temporary x64 and x86 executor (including the idle zero-wait assertion), prefetch and
board-DMA regressions all pass. The prefetch test retains its instrumented
scheduler compile definitions; the DMA test retains its same-owner source
inclusion and allocation-failure seam. Temporary harness linking initially used
the wrong object substitution for those two arrangements and was corrected;
these were harness build errors, not product test failures.

Expected permanent surface: Core scheduler +8/-4; Board query approximately
+4/-2; a short callback-contract clarification; existing tests about +10 to +25
lines and one corrected observation, plus manifests. No new public entry point,
state, clock, product predicate or independent execution path. The production attachment registration and existing fixtures were reviewed.
Board is the only production DMA service provider; null-provider and zero-tick
compatibility remain. Both-width temporary regressions pass.

The combined unprofiled x64 prototype reached the genuine prompt at 80.274
seconds, with original inputs unchanged and pause/resume/exit passing. This is
6.738 seconds less than the earlier 87.012-second baseline observation. The
three variants were sequential single observations, not randomized repeated
trials; no exact fixed-retirement throughput or stable percentage is claimed.

## Fixed-work proof and receiver

Both widths execute exactly 4,000,000 instructions and 16,000,000 guest ticks.
Final CPU snapshot digest 10656384557048646478, EIP 65520, DMA clock count,
4,000,000 request observations, 46,875 actual service ticks and ordered service
digest 17094182896212081793 are identical. Only idle DMA callback count changes:
4,000,000 to 15,625. This uses a neutral synthetic attachment, not PC110 hardware;
board continuation and masks are covered by the separate owner fixture.

Single source-run timings: x64 2.593 to 2.281 seconds; x86 2.355 to 2.393 seconds.
The x86 difference is about +1.6%, not evidence of a large regression or a stable
improvement. Keep the structurally justified reduction and verify the integrated
release; do not discard it solely on this one short probe. Actual boot and fixed
work measure different things and are not combined into one speedup percentage.

Implementation receiver: S48. Integrate the paired Core/Board reduction, clarify
that DMA request includes service in progress (the clock callback separately owns
clock phase), extend the existing zero-wait/secondary-reset assertions, and update
manifests. Include the proven empty-head-mask return in FDC's existing unload
helper (+1 source line): no mask means its four loop bodies cannot mutate state.
Retain the chip's elapsed-tick assignment, active media sampling and all other
advancement. Existing FDC timing/head-load/unload tests remain the receiver; no
new test framework or unmeasured FDC speedup claim.

Expected production +13/-6 plus a short contract comment. Test changes remain
in existing executor and DMA fixtures. Run both-width owner and inner-component
regressions; cached full sixteen-product publication and mandated full dual-width
qualification follow for the actual Shared change. Recheck released PC110 prompt,
normal lifecycle and input identity. This research does not qualify future EXEs.

Do not fold speculative permanent deadline or keyboard caches into S48. Their
mutation boundaries are not proven. Core CPU checkpoints and event ordering stay
intact; a later integrated hotspot review determines further work rather than
assuming the small accepted reduction solves the entire startup problem.

## Verification limits

No permanent source, test, manifest or EXE change. S46's 716 unit and 48 integration
per width qualify the unchanged baseline only. No new full-suite, manual RDP,
release-PGO speedup or full pen calibration claim. This is research evidence,
not completion of T594 or resolution of all PC110 latency.


## Delivery review and cleanup

Reviewed the actual paired source patch, original secondary-reset fixture,
modified temporary assertions, full counters and timing limitations. Production,
permanent tests, manifests and all sixteen assets remain unchanged from
0e49048f1. Documentation, line-ending and diff gates pass. All task-native
processes exited. The real cleanup tool previewed and then removed only the
reviewed task scratch: 846 files, 88,901,990 bytes; [cleanup receipt](t594-s47-cleanup.json).
Build trees and caches remain intact. Scripts, patches, receipts and hashes are
archived with machine-local paths parameterized. Coordinator acceptance follows
this research P; no production performance completion is implied.
