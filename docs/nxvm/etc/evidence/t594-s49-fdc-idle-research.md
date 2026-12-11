# T594 S49 - Dormant FDC work

Research baseline f0e7d12c9. No production, permanent test, manifest, configuration
or publication change. [Receipts and exact prototype](t594-s49-fdc-idle-research.json).
The owner priority is PC110 startup to the real pen-location prompt; this chip
screen does not claim a measured whole-machine speedup.

## Current chain and selected design

S47 observed 121,957,064 FDC advances and 118,055,583 inactive states after
head-unload processing. S48 already guards the empty unload mask. Current
advance_at still enters the remaining phase, reset, seek, DMA/NDMA and service
checks when nothing can happen. next_due_tick already computes a complete
pending predicate but waits until after all minimum-deadline checks to reject it.

Selected single-file patch: +5/-1, net +4 in chips/fdc8272/fdc.c.

1. Keep null/backward-time validation and absolute elapsed publication first.
   Return early only for COMMAND or RESULT phase with no reset, seek mask,
   head-unload mask or service timeout pending. No cached idle flag or callback.
2. Move the existing !pending deadline return immediately after that predicate.
   No pending fact, deadline calculation, error code or output contract changes.

The normal phase path remains the sole implementation. No Board polling bypass,
new timing source, interface, thread, persistent cache or product condition.

## Preservation proof

| Owner path | Why it is retained or has no effect in the early-return case |
| --- | --- |
| Elapsed publication | Always executed before the new guard; earlier timestamps remain rejected. |
| COMMAND/RESULT | Neither is HEAD_LOAD, PENDING_COMMAND/PENDING_COMPLETE or an executing transfer. Result bytes and partial command stay intact. |
| Reset completion | Any reset_pending prevents the guard; reset IRQ/Sense causes retain order. |
| Head unload/seek | Any nonzero pending mask prevents the guard, preserving deadlines, physical step/pin callbacks and completion order. |
| DMA and NDMA byte gates | Both publication helpers return without mutation in non-executing COMMAND/RESULT even if a gate bit is set. Those bits are not silently cleared by the optimization. |
| NDMA request | Requires an executing phase, so COMMAND/RESULT cannot publish one. |
| Service timeout | Any service_pending prevents the guard, including unusual combinations with COMMAND/RESULT. |
| Active media removal | Executing and HEAD_LOAD phases never use the early return; pin/media observations stay live. |
| Deadline rejection | When the already-existing predicate is false, all later candidate clauses are false; return INVALID_STATE without modifying caller output. Pending command/completion still return the current tick first. |

The exact guard does not depend on an undocumented assumption that pending
byte flags are cleared outside execution. A naive phase-only return was not
selected because asynchronous reset, head unload and seek can coexist with
COMMAND/RESULT. Unknown phase values retain the old path.

## Verification and workload

Both x64 and x86 use their existing Ninja command definitions and strict owner
compile flags, with no PGO in the compared chip/probe objects. No new CMake tree
or production test framework. Baseline and candidate run all four existing FDC
fixtures: contract, records, causes and allocation (16 fixture executions).
The allocation test retains its owner-local allocator injection/source inclusion.

A disposable probe includes the existing causes fixture, then compares all ten
phases, 128 pending-bit combinations, DMA/NDMA, ready/not-ready and five times:
backward, same, deadline, later and UINT64_MAX. Each width executes 25,600 cases
per variant. Full chip data, relevant fixture state, deadline status/output and
ordered IRQ/DRQ/pin/step/terminal callback digest match baseline/candidate.
This deliberately includes unusual flag/phase combinations; it is not a claim
that all such states are reachable hardware configurations. Existing fixtures
supply actual command, transfer, reset, timing and failure regressions.

The no-PGO fixed probe runs 200 million advance/deadline pairs, retaining final
elapsed=200 million, 200 million INVALID_STATE results, unchanged output sentinel
and zero callbacks. Identical final digest in both variants per width:

| Width | Baseline seconds | Candidate seconds |
| --- | ---: | ---: |
| x64 | 2.755 | 2.187 |
| x86 | 2.650 | 2.004 |

These are sequential single observations including process startup, not a
stable percentage or application speedup. The initial 20-million-work screen
was only 0.2 seconds and too short for reliable timing (x64 0.205/0.213,
x86 0.262/0.213); it is retained rather than hidden. The longer screen changes
only workload size, not source design. Fixed operation count/state/callback
checks remain exact. No production attributes or optimizer-suppression flags
were added; volatile call targets exist only in the disposable probe to keep
its operation count meaningful.

## Neighbour review and receiver

KBC endpoint sampling spans genuinely mutable BAT/response/repeat boundaries;
no cross-callback cache was selected. PIC already skips zero pending timers,
and clock conversion already has identity/small-integer paths. DMA semantics
are the accepted S48 owner pair; avoid reintroducing the rejected Core-only
shortcut. This S does not expand into new public signal formats or chip caches.

S50 should integrate the exact two-site FDC patch, update its source manifest,
and reuse existing elapsed/reset/head/seek/media/service tests. Add only a small
output-preservation assertion to the existing INVALID_STATE deadline check if
needed; no permanent 25,600-case matrix or new fixture framework. Then complete
mandated cached dual-width qualification, sixteen publications and actual PC110
receiving. All S48 published artifacts remain unchanged during this research;
its existing full qualification is baseline evidence, not proof of future code.

No actual guest boot was rerun for this sub-second-local design screen. Full
product speedup, manual RDP and pen calibration are unverified here. The concrete
work reduction is selected for immediate implementation, not an indefinite
candidate. T594 and overall PC110 latency remain open.

## Delivery review

Actual source-equivalent diff, fixture wiring and receipts were reviewed. All
1,513 tracked source/test/asset file hashes remain equal to f0e7d12c9. Owned
processes exited; preview-first cleanup removed 116 reviewed scratch files,
3,471,021 bytes. [Cleanup receipt](t594-s49-cleanup.json). Stable build/cache
trees remain. Documentation/LF/diff gates and scoped research push precede
coordinator acceptance. No release artifact refresh is warranted for this
research-only S.
