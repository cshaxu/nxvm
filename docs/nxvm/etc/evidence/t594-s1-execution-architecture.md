# T594 S1: Execution architecture and computational-cost ledger

## Baseline and proof level

Static inspection on 2026-12-04 at f08d8a031. Published production is through
50860418a. No new performance measurement or runtime qualification is claimed.
The T593 [closure](../../history/M5-T593-ob300-performance.md) and
[experiment record](t593-s6-decoded-execution.md) remain the historical evidence.
In particular, 8042/RTC and DMA experiments were not published. Their noisy or
opposing whole-guest results do not prove a universal regression or improvement.

The coverage unit is an architectural execution mechanism, not every source
line. Each row below records a current-source finding and its next receiver.
Disposition is candidate, retain, or defer; candidate does not mean approved
implementation or proven host speedup. The T cannot claim exhaustive performance
repair while unresolved candidates are silently omitted.

## First-principles cost model and ownership

For fixed guest work, host cost is the sum of decode/execute, memory and port
access, instruction timing, guest-time/device progress, observation/publication,
and host scheduling/pacing. A useful optimization eliminates work or moves
invariant work to construction; it does not merely move it to another layer.
Measure host CPU time separately from wall time when attribution is needed.

Current path:

1. `x86-nxvm/machine/runner.c` supplies bounded instruction/tick budgets, host
   control rendezvous, pacing and display publication.
2. `x86-core/machine/machine.c` runs the sole CPU and owns retirement, partial
   timing progress, bus waits and the sole guest timeline.
3. `x86-core/cpu/cpu_instructions.c` decodes/executes, checkpoints restart state,
   selects timing, preserves pre-interrupt observation and delivers interrupts.
4. Core `memory.c`, `port.c` and `cpu_bus.c` route physical accesses and bus work.
5. Core `machine_scheduler.c` orders timeline, arbitration, board-before,
   internal CPU/FPU readiness and board-after advancement.
6. NXVM `board_deadline.c` and `board_advance.c` compose device deadlines and
   clock domains; chips alone own device registers and progression.

These responsibilities are distinct. Removing the Machine/Board boundary would
couple CPU execution to PC devices without itself removing a computation.
The target is fewer repeated facts and queries across the same path, not fewer
directories or a bypass executor.

## Frozen research universe and dispositions

Here N is retired instructions, P is prefix bytes, R is memory routes, B is
bytes in a queried line, D is attached devices, E is events, and K is a port
bucket chain length. These dimensions have implementation bounds; O(N*P) to
O(N) describes removed per-prefix rescans, not an unbounded x86 instruction.

| ID / area | Current evidence and conclusion | Design and constraint | Receiver |
| --- | --- | --- | --- |
| A1 CPU decode/timing | `cpu_timing_model.c:14` walks prefixes already consumed by execution; timing selection, REP handling and prior-opcode bookkeeping call or reproduce scans. `cpu_timing.c:688` still tries several evaluators in priority order, although T593 already indexed primary rows and specialized several families. | Record reusable decoded facts in the existing CPU-owned instruction record; use an immutable classification only where evaluator precedence can be proven. Remove rescans rather than add a second decoder. O(N*P) repeated scanning becomes O(N) fact access; dynamic cost formulas remain dynamic. Cover NEC emulation, REP continuation, invalid prefixes and interrupt reuse. | Candidate S2 |
| A2 CPU checkpoint | `ExecBoundary` assigns `oldcpu = cpu_state`; exception, SMM, task and restart paths consume it. T593 already demonstrated why simply deleting the full checkpoint is wrong. | Retain unless a complete write/fault dependency analysis proves a smaller restart representation. A per-register undo log adds branches and a second recovery mechanism; do not assume it is simpler or faster. | Retain in S4 review |
| A3 CPU retirement observation | `_execution_refresh` builds `completed_observation` after each successful timing selection, before `ExecInt`. Core eligibility capture is conditional on physical timing or an observer, but CPU publication itself is unconditional. Debug and paused readers also consume it. | Separate mandatory pre-interrupt facts from optional presentation only if all consumers and late reads can be satisfied. Do not lazily read live CPU state after interrupt entry. Potential fixed-size per-instruction write reduction, not an asymptotic speedup. No new observer flag/API is approved by this finding. | Candidate investigation S4 |
| A4 Memory route lookup | `memory.c:87` preserves raw/reset, selected alias, decoded tiers and backing order. P43 already precomputes decoded tier order. `query_cpu_cache` first proves plain spans, then for mixed spans can resolve all 16 bytes and finally the complete line. | Prove a homogeneous span against range boundaries once, retaining provider claim/failure order, CPU-only overlays, A20 and narrow overlaps. Current mixed-line work is O(B*R); candidate range proof is O(R+B) or O(R) when the contract permits. Dynamic provider decisions must not be cached as immutable. | Candidate S3 |
| A5 Port lookup | `port.c` uses hashed buckets, not a whole-address-space linear search. Reads find the primary then scan the same bucket for wired-OR contributions. Registration and rollback own linked entries. | A frozen compact per-port route or bounded two-level index may reduce O(K) lookup to O(1+contributors). Keep primary-before-contributors order, access widths, conflict rejection and rollback. Compare footprint with existing sparse hash; do not allocate a million-byte direct table by default. | Candidate lower priority S3 |
| A6 Timeline | `timeline.c` already has heap next-event O(1), insert/remove O(log E); slot allocation scans only 32 slots. | Keep heap. A free-slot stack can reduce allocation scan but adds state for a bounded, not yet demonstrated hot operation. No new event framework or graph scheduler. | Retain |
| A7 Scheduler and clocks | `machine_scheduler.c` converts `provider_clock` even without `advance_time`; arbitration samples refresh before calling a helper which queries it again. A later post-DMA refresh sample has different meaning. T593 isolated candidates exist. | Move unused clock computation under its existing consumer only after checking future binding/reset semantics. Pass the already sampled pre-arbitration request to the private helper; preserve later samples across mutation. O(N) remains, with fewer calls/arithmetic operations and no public API. | Candidate first batch S2 |
| A8 Board deadlines/progression | Scheduler queries board deadlines for multi-tick advances; board scans fixed devices and converts clocks, then advances devices around the internal-readiness boundary. | Investigate owner-local next-event knowledge and inactive-device work. Reuse a deadline only with complete invalidators: register writes, input, DMA, IRQ, reset and profile callbacks. O(N*D) may reduce toward event-driven work only if intermediate register reads remain exact. No blind quantum-wide batching. | Candidate S4; broad deadline cache deferred pending invalidation proof |
| A9 Device loops | Prior 8042/RTC work reduced calls/phase work and passed focused contracts; whole-guest results did not establish benefit. DMA results reversed with run order. | Audit each candidate separately; classify arithmetic reduction versus moved work, inspect generated code/data layout when results conflict. Reuse existing differential fixtures. Do not re-run full DOS after every local edit. | Candidate S4 |
| A10 Adapter/host publication | `runner.c` already batches 256 standard / 4096 turbo instructions; `display.c` applies 16 ms cadence and generation checks. Host control callbacks before and after Core preserve control-before-pacing semantics. | Preserve rendezvous and responsive input; do not call them duplicate merely because signatures match. No evidence here that renderer work per instruction is the main CPU bottleneck. Timing and display checks are bounded outer costs, not a new CPU clock. | Retain; correlate only if later attribution points here |

## Priority and estimated implementation size

Estimates are design ranges for source only, not measured diffs or commitments.
Existing tests should be extended; do not add one test executable per candidate.

| Batch | Source scope | Estimated added / removed / net | Test scope |
| --- | --- | --- | --- |
| S2 scheduler part | Core `machine_scheduler.c`; private declaration only if needed | +10-30 / -15-40 / -30 to +15 | Existing scheduler/provider-clock/refresh contracts, about +20-60 lines if assertions are missing. |
| S2 decode part | CPU instruction record, execution boundary and timing selector/model | +60-140 / -100-220 / -160 to +40 | Existing profile/prefix/REP/timing fixtures, about +30-90 lines; no new decoder fixture. |
| S3 | Core memory resolver/cache qualification; ports separately if worthwhile | Memory +60-160 / -70-190 / -130 to +90; ports not estimated until representation is selected | Existing memory overlap, alias, cache, width and rollback tests; preserve all paths. |
| S4 | CPU observation and NXVM board/chip mechanisms | No honest aggregate estimate before consumer/invalidation analysis; each admitted candidate must have its own estimate | Reuse old checkpoint, RTC, KBC and arbitration proof. |

Do not sum these as a promised final diff. A candidate can be retained unchanged
when the proposed simplification merely replaces cheap predictable work with
more guards, indirection, state or invalidation responsibility.

## Cache and lookup decisions

- Reuse decoder facts within one instruction before considering cross-instruction
  caching. The lifetime and invalidation are then already owned by the decoder.
- Guest architectural cache/TLB models are not host acceleration caches. Keep
  modeled hits, misses and bus timing unchanged when improving host lookup.
- Prefer small immutable indexes for frozen registration. A sorted interval
  search or two-level page index must preserve overlap precedence; a hash alone
  does not answer range containment. T593's filtered provider scans regressed,
  so a new index needs a different cost argument, not the same prototype again.
- Avoid a global decoded-block cache in this batch: self-modification, DMA,
  aliases, paging/privilege changes and instruction-fetch fault timing impose
  real invalidation obligations. It remains a separate design, not free speed.
- Static call/dependency graphs help find ownership and repeated routes; graph
  traversal is not automatically a better runtime device scheduler.

## Validation design

First use source-level operation counts and lifetime analysis. For a candidate
with a clear complexity reduction, numerical speedup is supporting evidence,
not a mandatory minimum percentage. Use fixed guest instruction counts/ticks
and outputs when measurements are needed; distinguish changed guest work,
host CPU work, wall-clock pacing, PGO/object layout and run-order noise.

Inspect both host widths' generated code only for an actual conflict, rather
than repeating full boot experiments. Preserve existing focused fixtures and
batch related changes. Complete per-S required suites and all sixteen receiver
builds/publications for Shared production changes as execution policy requires.
Final T qualification includes external integrations and a bounded actual guest
check, without using each slow boot as the inner development loop.

S1 itself is static design/documentation work: no new builds, benchmarks,
desktop/RDP tests, external ROM reads or artifact refresh. It does not certify
all C/H lines free of defects. The next implementation batch must first resolve
its named consumer, mutation and failure boundaries.
