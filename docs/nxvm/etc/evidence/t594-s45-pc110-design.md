# T594 S45 MyPC110 boot latency: research and implementation receiver

## Outcome and boundary

S44 is closed at f6ee76add. S45 identifies a concrete shared CPU optimization;
it does not publish a repaired product or claim that PC110 boot is now fast.
The actual endpoint is the Japanese driver asking for the upper-left PAD
location (640x475 client, CRC 68a22286), without synthesized pen input.
The [initial observation](t594-s45-pc110-initial-observation.md) preserves the
initial missing-exit-receipt limitation. The [research receipt](t594-s45-pc110-design.json)
archives owned observer/build scripts, the candidate patch, checksums and results.
No ROM bytes, disassembly, media or copied third-party implementation are included.

## Evidence

| No-PGO x64 real process | Baseline | Candidate |
| --- | ---: | ---: |
| Start to actual pen-location prompt | 95.350 s | 87.594 s |
| Native process CPU reading at checkpoint | 95.1875 s | 87.375 s |
| Native cycle reading at checkpoint | 190228090732 | 174628881881 |

The single sequential pair saves 7.756 seconds (8.13%). It is evidence of a
useful candidate, not a statistically established universal improvement.
Both runs use copied identical current INI, master/slave disks and DSTN/TFT
CMOS seeds; input hashes remain unchanged. Both reach the same full-client
CRC, then pass pause/resume/same-window/normal-exit checks. No PGO is used in
either CPU or Machine memory translation units; other product objects are
identical. The existing Ninja graph supplies the link, without deploying the
scratch executable or replacing cache objects. Do not compare this pair's
absolute times to the PGO release's earlier 77.707-second observation.

The published baseline first shows PC DOS at 57.921 seconds and the prompt
at 77.707 seconds. This is a complete boot-path issue, not merely pen rendering.
Bounded native sampling points to execution refresh, CPU dispatch and Machine
clock/device advancement. Inlining prevents treating symbol hits as exclusive
function cost. The sampler suspended for 0.685254 seconds in total and had
zero sampling failures; its timing is not a source-performance comparison.

An independent instrumented run counted 119,704,551 execution-refresh
boundaries, 119,787,942 scheduler calls and 69,750,311 deadline queries.
More than 93 million advancement slices were below eight guest ticks.
These are diagnostic totals, including a short post-checkpoint lifecycle tail,
not an exact retired-instruction or endpoint-work proof. CRT clock readings
in that diagnostic are not native process CPU measurements.
Firmware polling dominates several hot addresses; the inspected refresh-bit
poll has interrupts enabled. Original firmware is only inspected locally.
No polling bypass or reduced guest delay is proposed.

## Selected design

Owner: src/x86-core/cpu/cpu_instructions.c. The existing retirement path
saves, zeroes and restores a 96-byte access-timing record for every retired
486SX instruction, even when no asynchronous entry occurs. Retain the
architectural instruction checkpoint and ordinary instruction access reset.
Move asynchronous access isolation to ExecInt after its existing entry sources
have been admitted. Keep one interrupt-pending observation, consuming that
result once; do not add a second external query or persistent pending mirror.
Special-cycle handling retains its own access isolation when actually present.

Prototype diff: +29/-16, net +13 production lines in one file; no public API,
new type, persistent state, thread, cache, helper or product conditional.
The private ExecInt parameter indicates whether retirement's access record
must be preserved. Its single cleanup label restores that record on all entry
outcomes. Positive line count buys removal of per-instruction copying rather
than introducing an alternate executor. Data movement scales with actual
asynchronous/special-cycle work instead of every quiet retired instruction.

The earlier conservative prototype retained copying whenever IF was set;
it missed the main BIOS poll and did not demonstrate useful x64 improvement.
It is superseded, not a second production path. The current candidate admits
interrupts in the existing owner and avoids copying when its single query
returns false. Remove the redundant cached-pending OR in the HALT branch
when implementing: HALT cannot take that preflight and must retain its fresh
wake/delivery rechecks. This is a design cleanup, not a different measured build.

## Required semantic proof and receiving tests

- Quiet path: no flush, SMI, debug trap, NMI or HALT. Preserve shadow/IF gating;
  no event means no access-record mutation. Query INTR once, never twice.
- Eventful path: retain flush, SMI, debug, NMI and INTR order; failed acknowledge
  and entry faults still finalize and restore the retired access record.
- HALT: preserve wake eligibility and fresh delivery checks, including V30's
  existing behavior. Do not infer eligibility from the earlier pending sample.
- Special cycles: isolate their accesses; preserve transfer allocation and
  subsequent event charging. No timing-result or bus-wait reduction.
- Stop/system-wait and debug pause: preserve their existing observable boundary.
- Other CPU profiles and both ExecInt callers: no new execution semantics.

Existing cpu_486_nominal_timing, cpu_bus_timing, cpu_smm and cpu_debug_state
executables pass against the prototype on both widths (eight test executions).
A four-million-instruction IN/AND/CMP/JZ probe with IF clear and set preserves
one million port reads, 19 million guest ticks and identical CPU/access digests.
x64 timings differ little; x86 improves in this observed pair. The receipt
retains raw results. Initial probe failure was an omitted required complete_port
fixture callback; it affected the baseline too and was corrected before the
reported comparisons. It was not a production regression.

Implementation receiver: next S46 under T594, subject to actual admission.
Integrate this one mechanism, add only missing assertions to existing event/
interrupt fixtures (single query, quiet preservation, event cleanup), and run
both-width CPU tests including legacy profiles. Inspect every event return and
the special-cycle-to-entry sequence, not only the no-event happy path.
Expected production +25 to +40/-15 to -25; existing-test assertions approximately
+20 to +60/-0 to -10, exact need decided by coverage inspection. Update manifest.
Then cached build/publish all sixteen required EXEs, run mandated full dual-width
qualification, verify input/artifact identities, and commit/push scoped P records.
Repeat the real endpoint receiving check for the released candidate; research
results do not qualify those future EXEs.

## Limits and remaining work

No source, permanent test, build configuration or asset has changed in S45.
No current full-suite run is claimed: S44 qualification remains the unchanged
published baseline. x86 real desktop candidate receiving, release-PGO comparison,
full legacy-profile regression and final implementation review remain S46 work.
Scheduler frequency is a measured remaining cost, not authorization to batch
across I/O, IRQ, DMA, MMIO or pause boundaries. No further scheduler optimization
is claimed. The overall T594 performance goal remains open.

## Research delivery review

The actual changed surface is NXVM task documentation and research evidence
only. No source/test/artifact delta exists against f6ee76add. The fixed 16-row
packet is retained for delivery review. Documentation governance and diff checks
pass; the repository line-ending gate is recorded in the receipt. This does
not substitute for S46 code review or full qualification.

All observer and compiler processes exited before cleanup. The existing cleanup
tool first previewed, then deleted only build/t594-s45: 819 files, 89,914,992
bytes. Copied INI/media ownership and hashes were reviewed; no global cache,
owner media or unrelated scratch was deleted. The complete scratch hash inventory
and reconstructable owned prototype sources are archived in the JSON receipt.
