# T594 S1: Execution architecture and computational-cost ledger

The owner rejected P1's preliminary inventory on 2026-12-04. This revision
supersedes its speculative receivers; the owner accepted execution after P2 and S1 is closed.
Production is unchanged from 50860418a; research starts at governance commit
6765715991b56b6f64cb27beaa03dd8743904b56.

The [detailed research](t594-s1-research-design.md) owns source arguments,
counterexamples, selected designs, file estimates and the test plan.
The [execution record](t594-s1-research-results.json) records test names,
return codes, source/log hashes, operation counts and isolated source deltas.
Neither claims a product speedup. T593 measurements remain historical.

## Architecture and final research decisions

CPU owns execution, restart state and instruction timing. Neutral Machine owns
routing, retirement, arbitration and guest time. Board owns peripheral
composition and clock conversion. The adapter owns bounded host control, pacing
and publication. Merging these owners does not remove their necessary work.

P denotes captured prefix bytes (at most 15), R memory routes, B bytes per cache
line (16), K a port bucket chain, D board devices and E timeline events (at most
32). Removing a division or callback is a constant-factor improvement, not an
asymptotic improvement to the whole simulator.

| ID | Final S1 disposition | Evidence and consequence |
| --- | --- | --- |
| A1 Decode/timing | Change only formula-input prefix classification | Reuse the boundary already calculated by timing selection. Remove the second classifier; keep lexical flag accumulation. No metadata cache or CPU layout change; evaluator precedence and NEC path remain. |
| A2 Checkpoint | Retain | Exceptions, restart, task/SMM and partial strings consume old state. No proof permits removing it; an undo log adds a recovery representation. Fault tests were rerun. |
| A3 Retirement observation | Retain completed pre-interrupt facts | Both widths reject a live-read mutant in exception/retirement tests. Debug's current-state getter is a different API, not a justification for deleting this buffer. |
| A4 Memory | Reuse read-populated plain-page proof for writes | Both widths match 865,552 behavioral records, including invalid booleans, failures, data, snoops and parity. Resolutions fall 375,709 to 373,401; dynamic queries stay 121,477. Keep mixed-line bytewise proof. |
| A5 Ports | Retain sparse hash and primary-first ordering | 256 buckets already avoid whole-space scanning. Two direct pointer tables cost 512 KiB/1 MiB on x86/x64 before contributors. No demonstrated collision bottleneck justifies new index/rollback state. |
| A6 Timeline | Retain heap | Next event O(1), insert/remove O(log E); only allocation scans 32 slots. A free-list cache does not remove per-instruction work. |
| A7 Scheduler | Skip unused provider conversion; reuse pre-arbitration refresh sample | Binding freezes before running; reset resets clock phase. Refresh queries fall 46 to 30. DMA-induced-refresh mutant proves the later query is necessary. |
| A8 Board deadlines | Retain phase/deadline boundaries | Register/input/DMA/profile callbacks can change deadlines. Board trace consumes otherwise inactive clock observations. No quantum-wide cache or blanket clock omission. |
| A9 Devices | Local 8042 observation reuse and RTC arithmetic | Contracts and count/phase probes pass both widths. Deadline reads 3 to 1; admission reads 3 to 2; quiet BAT attempts 1000 to 0; 24,576 RTC phase cases per variant/width agree. No persistent state. |
| A10 Adapter | Retain control/pacing/display structure | Runner already batches 256/4096 instructions; display uses cadence/generation. Checks bracketing guest work and pacing are not interchangeable. |
| A11 Expanded sweep: transaction trace | Reject old effect-after-call candidate; retain original hook in this T | Eight existing checks pass, but a synchronous BEGIN observer sees stale invalidation state on both widths. This is a concluded rejection, not investigation assigned to a later S. |

## Implementation receivers

S2 receives four proved Core changes: timing boundary reuse, plain RAM writes,
unused provider conversion and refresh sampling. S3 receives the two chip-local
changes. S4 reconciles qualification and fixed-work/guest results; it does not
reopen rejected designs without new evidence and a revised brief.
The [proposal](../../proposals/m5-x86-execution-latency.md) owns this sequence.

S2 implements A1/A4/A7 without widening their boundary. The
[implementation record](t594-s2-core-reductions.md) records the actual diff,
retained paths and complete dual-width qualification. A9 chip changes remain
assigned to S3; S4 still owns the fixed-work/guest throughput reconciliation.

No new public API, persistent state, thread, queue, lookup table or timing
downgrade is required. Isolated production equivalents total +99/-101, net -2,
over six files. Tests/manifests are additional. This does not promise large
whole-machine acceleration or complete source-tree correctness.
