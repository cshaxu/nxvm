# T594 S51 - Integrated PC110 startup attribution

Research baseline: clean pushed 09c2c7388, S50 production/publication.
Status: research delivered; expanded PGO candidate rejected. No permanent
source, test, stable profile or publication changed. T594 remains open.
[Archived receipts and probes](t594-s51-integrated-startup.json).

## Current native observation

The actual released x64 PC110 reaches the 640x475 pen-location checkpoint
68a22286 in 76.015s. First observed DOS checkpoint f6f9c88f is 56.800s;
DOS-to-pen is 19.215s. Process CPU time is 74.78125s (includes startup), so
this observation is dominated by execution rather than waiting for presentation.
The probe records 6,205 instruction-pointer samples, zero sampling failures and
0.707731s accumulated thread suspension. Normal pause/resume/exit and original
input hashes pass. Native private desktop does not constitute manual RDP or
completed pen calibration. Sampling affects execution; no exact speedup is
inferred by comparing 76.015s to S50's uninstrumented 81.218s.

Symbols are resolved from this exact PE's COFF symbols and preferred image base.
The same hot families occur before DOS and afterward: instruction execution,
CPU refresh, Core run/advance, memory/cache routing, and Board device observations.
Counts are statistical and include inlined functions; they are not exclusive
function timings. Small device reductions have not removed the larger execution
cost. Do not add their local speedups together as an end-to-end claim.

## Owner review and dispositions

- Keep complete CPU entry checkpoints and nested event timing restoration.
  Removing them requires fault/interrupt equivalence, not just evidence that
  copies consume time. Current t_cpu copy is 228 bytes; historical 380-byte
  estimates do not describe this current type.
- Existing debug disabled, diagnostic observation disabled, clock identity and
  narrow conversion gates already avoid their respective slow paths. They are
  not new optimization candidates.
- KBC status reads cross BAT consumption, response publication and repeat
  callbacks. No lifetime justifies a Board cache across deadline/advance; reject
  guessed idle state or a second keyboard truth owner.
- DMA observer includes active service even after secondary master clear; keep
  S48's paired Board/Core contract. FDC S50 preserves time and pending causes.
- Core pending-retirement re-entry checks stop/reset/debug/READY and refresh.
  Simply skipping that loop edge would change observable cancellation/time
  ordering. No shortcut without a complete boundary proof.

## Code-generation hypothesis and isolated proof

Published ExecIns sampling clusters near REP copying/clearing of the entry CPU
and 486 access timing records. In particular 129 samples resolve immediately
following one REP MOVSL and 64 following one REP STOS; this is a lead, not an
exclusive cost measurement. Current access timing record is 96 bytes.

A disposable dual-width compiler probe compares ordinary structure assignment
against existing Lib memory copy/set vocabulary. With ordinary O3 both forms
produce identical vectorized copies/clears. Therefore no source rewrite or new
helper is justified by that spelling change.

The formal training workload currently instantiates only AM386SXLV across three
memory mappings. PC110 uses 80486SX. This is confirmed training coverage bias,
but its performance consequence must be measured: adding uncached 486 alone
retains some REP sequences in the linked executable, so an assertion that all
REP cost is caused by untrained code would be unsupported.

An unchanged-source, no-PGO six-case workload preserves 1,549,105 instructions
and final EDX 15,552 per case. AM386SXLV ticks are 6,668,907; 80486SX with reset
cache state uses 7,811,305. Current trained and expanded-trained versions match
these results exactly. Initial aggregate timings are near 4.04s for both trained
versions versus 5.16s plain; these separate build-stage runs are not controlled
speedup estimates. The subsequent nine-case screen includes cache-enabled 486.

All counter experiments live in owned scratch. The first two exploratory
absolute-output commands failed to produce GCC profiles on Windows; these are
retained as failed research, not passing tests. Using the existing trainer's
relative output layout produced exactly the two expected counters. Stable
production profiles, Ninja trees, all source/test files and assets stay unchanged.

## Completed cache-enabled screen and actual receiving

The nine-case workload adds 80486SX with CR0 cache enabled through the existing
public debug-register setup. All plain, current-trained and expanded-trained
outputs agree: 1,549,105 instructions and final EDX 15,552 for each case.
AMD ticks remain 6,668,907; reset-cache SX ticks remain 7,811,305. Cache-enabled
SX uses 3,691,193 ticks with direct code RAM and 6,309,896 with either ROM
mapping. This is controlled harness setup, not a guest firmware shortcut.

Sequential workload observations are 7.392s plain, 5.563s current-trained and
5.960s expanded-trained. The instrumented training run is not a performance
candidate. These one-pass stages prove semantic agreement, not a stable percent
speedup; the expanded candidate is not faster even in this screen.

The unchanged published x64 EXE and scratch candidate then run once each on
the same host, copied original inputs and native private-desktop fixture:

| Build | Actual pen prompt | Process CPU | Endpoint and lifecycle |
| --- | --- | --- | --- |
| Current published | 67.671s | 67.500s | 640x475, CRC 68a22286; pause/resume/exit pass |
| Expanded training | 71.454s | 70.625s | Same endpoint; pause/resume/exit pass |

Both preserve original inputs. Reject this expanded training candidate; do not
publish it or modify the stable profiles. Training coverage bias exists, but
it is not established as the cause or remedy for slow PC110 startup. The
sampled 76.015s and earlier S50 81.218s also demonstrate why separate native
runs cannot be treated as precise source-level speedup measurements.

## Bounded next receiver

The next research boundary is `x86-core/machine/machine.c` execution to pending
retirement. With the current unbounded-instruction-timing profile, execution
records a pending retirement and re-enters the outer control loop. That edge
rechecks control state before time publication. This is a concrete recurring
path, not proof that its entire cost is redundant.

Before an implementation, enumerate entry, post-execution and resumed-wait
states against stop/reset/debug, fault/shutdown, READY/refresh, external wait,
tick/instruction budgets and event timing. A unified service boundary may
remove duplicate dispatch only if it preserves those observations and all
partially consumed budgets. Reuse the existing Machine boundary fixtures;
compare fixed guest work, ticks and callback order without PGO, then one
actual PC110 endpoint comparison. Do not add a PC110 fast path, second clock,
new persistent mirror or skip a live control boundary. This receiver is
research, not an already-qualified implementation or a promised speedup.

## Verification, scope and review

All 1,513 baseline tracked source/test/asset hashes remain identical. Permanent
production/test changes are +0/-0; no manifest, API or EXE changes. Dual-width
compiler probes reject the spelling-only copy rewrite. Fixed-work and actual
candidate receiving are x64 only; no x86 candidate boot, manual RDP, pen
calibration or full suite rerun is claimed. S50's full dual-width qualification
remains the unchanged production baseline.

Actual review includes the scratch harness, exact candidate link inputs,
failed profile-path experiments and final receipts. Only two CPU/Memory
objects are replaced in the candidate link; source and all other product
inputs remain current. The research archive contains scripts, receipts,
compiler probe assembly and SHA-256 inventory, not firmware, media, EXEs or
full linked-product disassembly. All owned jobs exited before preview-first
[cleanup](t594-s51-cleanup.json); persistent caches are retained. Documentation,
LF and diff gates are required before the scoped research delivery.
