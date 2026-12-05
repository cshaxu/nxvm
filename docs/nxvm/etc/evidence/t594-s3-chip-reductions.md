# T594 S3 chip-local repeated-work reductions

## Scope and design review

Baseline: aab2067dd, after owner acceptance of S2. S3 implements the A9
design fixed by [S1 research](t594-s1-research-design.md#selected-chip-designs).
Only the 8042 and RTC implementations and their existing contract fixtures
change, with the two X86 NXVM manifests. No public header, ABI, persistent
state, registration, clock, hardware model or product-specific path is added.

The 8042 deadline query now observes keyboard inputs once, and serial drain
reuses one observation for scanning and scan-set selection. The single-caller
native-byte forwarding helper is removed. One-byte admission, translation,
FIFO backpressure, delayed responses and IRQ delivery stay on the existing
paths. The local response-pending value preserves phase priority: completing
a delayed response does not admit BAT in that same advance phase.

Idle BAT consumption is skipped only when the keyboard explicitly reports
not-ready. Review of the sole production adapter in board-at/kbc.c and the
keyboard endpoint confirms that a not-ready take has no side effect. Inputs
are observed again after BAT enqueue/notification and after other mutating
operations; no observation survives between calls. Output-pulse callbacks
precede observation, and repeat emission still enters the existing drain.
No change to the Board's trace-visible clock conversion is selected.

RTC IRQ causes and enables have matching bit positions. Their masked
intersection replaces three duplicate conditions while retaining the old IRQF
for edge detection. Periodic frequency is calculated for deadline selection
only when PIE is enabled. Periodic flag generation in advance is unchanged,
including PF without PIE. Phase multiplication remains 64-bit; narrowing is
guarded by UINT32 range, with a full-width remainder fallback. Ceil division
uses a proven 32-bit remaining interval. Calendar, reset, rate transitions,
square wave, UIE and AIE retain their existing owners and paths.

## Durable verification design

The existing controller fixture owns its observation and BAT counters; no
global counter or new test target is introduced. It verifies one deadline
observation instead of three, two admission observations instead of three,
zero idle BAT attempts across 1,000 advances, and immediate ready-BAT delivery.
The delayed-response fixture also retains a ready BAT until the controller reply.
Existing transport, response-delay, translation, capacity and IRQ assertions
remain. The RTC fixture adds 24,576 divisor/rate/phase cases against the
full-width arithmetic formula, covering narrow and wide phases. Its existing
48-case cause/enable table, PF-without-PIE, divider, calendar and phase tests
remain rather than being duplicated.

Actual production: +69/-76, net -7 lines. Existing tests: +60/-2, net +58.
Manifest changes total +4/-4. There are no
new production helpers, state fields or public interfaces. Counts are evidence
of less repeated work, not a measured product-throughput percentage.
Both paths remain O(1) in time and space. The benefit is fewer endpoint calls
and unnecessary wide divisions, with no cache invalidation or memory growth.

## Qualification and delivery

Both stable Ninja trees, ccache and unchanged Core PGO profiles were reused.
The existing all-products entry built and published sixteen Release EXEs.
Six PC products retain 0594; MyNES retains 0044 and MyRaidenII retains 0007.
Final PE architecture, embedded version, absence of compiler-debug sections,
deployment identity and hashes were checked. Non-EXE assets remain unchanged.

| Architecture | Focused | Full unit | Full integration |
| --- | ---: | ---: | ---: |
| x64 | 16/16 | 717/717 | 48/48 |
| x86 | 16/16 | 717/717 | 48/48 |

No failed or skipped test remains. The focused runs preceded the final two
BAT/response-order assertions; the complete unit runs verify the final fixture.
The [verification inventory](t594-s3-verification.json) records command results,
log hashes and all sixteen final artifact hashes. Full configured suites include
the component manifest/dependency/Types and product qualification gates.
Documentation and actual-diff checks also passed before delivery.

A temporary PE-check script omitted its Python struct import after publication
had succeeded. The metadata check and full qualification resumed after fixing
the script, without repeating successful publication. This was not a product
or test failure. Integration's existing POST_BUILD deployment of the default
NXVM pair was reconciled with the tested build-tree binaries before recording
final hashes; no other artifact drift is accepted.

The executor reviewed the complete implementation and verification, then the
same session separately performed coordinator review of the actual diff,
callback boundaries, unchanged interfaces, retained tests and receiving matrix.
Shared code, MyNES artifacts, MyRaidenII artifacts and NXVM artifacts/evidence
are delivered in separate immediately-pushed P commits. S3 awaits owner
acceptance; T594 remains open. S4 retains the receiving throughput and real-guest
latency review. No new manual desktop/RDP acceptance or speedup is claimed.

After verifying S2/S3 background processes had exited, the repository cleanup
tool previewed and removed S2's 27 archived scratch files (541,506 bytes).
S3 review logs and the small transferred S1 replay inputs remain within the
active packet's budget. Persistent Ninja/ccache trees and older tasks are untouched.

P1 Shared 39c39047e, P2 MyNES 948dae71d and P3 MyRaidenII 03cf0e5d0 were
individually pushed before P4's NXVM artifact/evidence delivery. All sixteen
final artifact hashes were rechecked against the recorded production commit.
