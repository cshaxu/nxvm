# T594 S1: Research proof and fixed implementation design

Research date: 2026-12-04. S1 accepted by the owner after P2. This corrects rejected P1 research
without changing production, permanent tests, manifests or assets.
The [ledger](t594-s1-execution-architecture.md) and
[execution record](t594-s1-research-results.json) are companion evidence.

## Research standard and execution model

The comparison unit is the work required to execute the same guest instructions,
faults, memory effects and events. Time between DOS screenshots also contains
different retired work, pacing, host scheduling and publication. A removed
operation is useful even when elapsed-time noise masks its gain, provided
ownership, failure behavior and observable ordering remain correct.

S1 determines each mechanism's owner, inputs, lifetime, invalidators, consumers,
transformation and rejection cases. Later S tasks implement these decisions;
they are not asked to discover whether a cache is safe or who invalidates it.
Contradictory implementation evidence requires a design correction, not weaker
assertions. This is mechanism-level research, not a claim to have proved every
source line optimal or covered all possible workloads.

Research uses current source, existing cached dual-width libraries, existing
fixtures and isolated substitutions under `build/t594-s1`. No production tree
or artifact is replaced. Instrumented operation counts establish removed work;
JSON subprocess times record execution, not benchmark results. Cached Core
archives include PGO/LTO while isolated objects use ordinary O3: these links
prove semantics, not comparable host throughput. RTC/KBC stock and candidate
objects use the same ordinary O3 options; their historical DOS differences still
do not identify a causal slowdown from one run per width/variant.

`x86-nxvm/machine/runner.c` brackets a Core quantum with control and Debug
handling. Standard mode bounds instructions and ticks; turbo increases the
instruction budget. Display is cadence/generation based, not a full frame per
instruction. Core scheduling orders timeline, arbitration, board-before,
internal CPU/FPU readiness and board-after. Callbacks can change later inputs.
Queries on opposite sides of a mutating callback are not duplicates.

CPU decoding, timing and asynchronous entry share an instruction record. The
completed instruction is copied before entry overwrites that record. Memory
routing preserves raw providers, address decoding, aliases, decoded priority
and backing RAM. A device query can depend on address, width and direction
despite unchanged registered geometry. These facts rule out broad address-only
result caches and live-state substitutes for completed instructions.

## Selected Core designs

### A1: Reuse the existing timing prefix boundary

Owner: `src/x86-core/cpu/cpu_timing.c`.

`timing_select()` already obtains `prefixes` from the profile-aware classifier.
Its final `capture_formula_inputs()` nevertheless starts at zero with another
eleven-opcode prefix classifier. Pass the already computed boundary into this
private helper. Iterate only over those bytes for the existing segment/LOCK
provenance flags; use the boundary for subsequent group/branch inspection.

```c
const lib_u32 prefixes = instruction_prefix_count(context, data);
/* Existing ordered timing evaluators. */
result.formula_inputs |= capture_formula_inputs(context, prefixes);

/* Private helper: preserve lexical flags, omit repeated classification. */
for (index = 0; index < prefixes; ++index) {
    /* Accumulate the same flags from data->opcodes[index]. */
}
/* Existing dynamic operand/mode/branch logic uses index == prefixes. */
```

Even a prefix-free instruction no longer classifies its first opcode twice.
Lexical flag accumulation remains O(P); this is not O(P) to O(1) for the whole
decoder. V30 returns through its separate existing timing path before this
helper. No instruction field, reset rule or metadata-valid bit is added.

Reject a broad eager decode cache: prefetched bytes, partial faults, previous
instruction bookkeeping and NEC's full prefix count have different lifetimes
from the 15-byte captured record. Keep evaluator priority, exception prefix
inspection and dynamic timing formulas. The selected change does not replace
the timing chain with another opcode table.

Candidate evidence on both widths: existing prefix-attributes, 486 repeat-timing,
Machine instruction-timing and CPU fault/event fixtures pass unchanged.
They cover profile-dependent legality, segments, repeated operand/address
prefixes, LOCK, REP edges and faulted/interrupted strings. Production-equivalent
delta: +3/-6, net -3. Later permanent assertions should check formula-input flags
at this same boundary, not duplicate the CPU executor.

### A4: Reuse a proven plain RAM page for writes

Owner: `src/x86-core/machine/memory.c`.

The existing two-entry read-populated cache stores geometry, not guest bytes.
A positive entry proves the entire page is installed backing RAM with no
overlapping mapping/provider or active address-line transformation. The same
proof permits a write's physical offset. A miss retains original routing and
must not evict read entries.

Give the existing private page-proof helper a `populate` parameter. Reads keep
population; writes use hit-only mode. Keep the old boolean-argument rejection.
Jump to the existing backing-write tail, never an early success return.

```c
if (valid_bool(cpu_access) && page_is_plain(ram, physical, bytes, LIB_FALSE)) {
    offset = physical;
    goto copy_backing;
}
/* Existing route, split, provider and read-only-alias handling. */
copy_backing:
/* Existing copy, CPU snoop, parity writes and write observers. */
```

No new cache/field. `read_page_keys` remains the read-populated proof store;
do not mechanically rename all callers merely because a write consumes it.

| Mutation or boundary | Existing protection retained |
| --- | --- |
| Configuration before freeze | No cache use or population |
| Backing allocation/reconfiguration | Allocation clears both keys |
| Provider owner removal | Removal reorders providers and clears keys |
| Address-clear mask changes | `signal_address_clear_mask` clears keys on change |
| Dynamic decoding | `signal_memory_decode_change` clears keys and invalidates CPU view |
| Reset | Memory data reset clears the proof store |
| Page crossing/absent backing | Helper declines the fast path |

All providers overlapping the page are excluded geometrically, including ones
whose current query declines. No dynamic disposition is cached. Failure,
read-only alias, CPU-only and cross-page paths remain the original implementation.

The initial candidate missed a real edge: the resolver rejects `cpu_access=2/3`,
but a cached write bypassed it. Extending the differential to those values failed
on x64. The final candidate preserves validity before using the proof. This is
an S1 finding and fixed design requirement, not investigation left for S2.

The differential uses 16,000 configurations and eight accesses each, seed
`0x2729198b`, up to twelve providers, aliases, raw/CPU-only/replacement/partial/
fallback routes, widths 1-8, parity, snoop and failure callbacks. It rebuilds
current decoded order after fabricating each table. The older scratch probe
omitted that step; its historical result was not substituted for fresh evidence.

Final stock/candidate traces match 865,552 records per width. Provider queries
remain 121,477; route resolutions fall 375,709 to 373,401, exactly 2,308 positive
write hits. A prior valid-boolean-only pass matched 937,688 records with 4,565
hits; the stronger final matrix is authoritative. Counts describe this synthetic
mix, not MyOB300 hit frequency. Existing memory reconfiguration, registration
and RAM/port fixtures additionally test actual configuration/ownership entry
points against the candidate. Production-equivalent delta +11/-3, net +8.

Reject collapsing mixed cache lines into one range query: a one-byte route and
the whole 16-byte route may differ, and provider acceptance is width-dependent.
`query_cpu_cache` must retain bytewise/whole-line agreement. Its existing plain
span shortcut already covers the safe trivial case.

### A7a: Skip a provider clock without a consumer

Owner: `src/x86-core/machine/machine_scheduler.c`.

The final provider-clock conversion runs even without an `advance_time` callback.
Its private phase has no other runtime consumer. Binding requires INITIALIZED,
unfrozen configuration and no firmware operation; running cannot late-bind a
provider expecting prior phase. Reset resets this clock.

Move the conversion/local variable inside the existing callback guard. Keep all
guest timeline and Board clocks. A reset-only provider retains reset semantics.
Both widths pass scheduler and rational-clock fixtures with the substitution.
No new flag or timing model; production equivalent +2/-3, net -1.

### A7b: Sample pre-arbitration refresh once

Owners: `src/x86-core/machine/machine_scheduler.c` and its private `machine.h`.

Arbitration samples refresh, then the hold helper samples again without a
mutator between them. Actual query owners read pending row state or return
constant false; `refresh_complete` consumes requests. Make the hold helper
return its sampled pre-progress pending fact. Arbitration uses it for bus-use
accounting. Preserve occupied-cycle countdown, completion, hold and DMA order.
The zero-tick pre-drain still avoids querying an already occupied refresh.

Keep the later prefetch-eligibility query: DMA may raise refresh in between.
The enhanced existing prefetch fixture injects exactly that case. Stock and
candidate pass both widths; removing the later query fails both widths. Valid
query counts fall 46 to 30; the invalid mutant makes only 16 and wrongly grants
prefetch. Reduced work alone is not correctness.

Scheduler and rational-clock fixtures also pass. Private helper return change,
not a new public interface/state. Deltas: scheduler +14/-13, header +1/-1.
This and the unused-provider conversion occupy independent blocks in one file.

## Selected chip designs

### A9a: 8042 local observations

Owner: `src/x86-nxvm/chips/kbc8042/controller.c`.

Reuse one endpoint observation within deadline selection and one within serial
drain. Inline the thin native-byte forwarding helper into its only caller's
translation/enqueue branch. Preserve one-byte admission and backpressure.

Advance uses its typematic endpoint observation to avoid `take_bat` when BAT is
not ready. Preserve whether a delayed response was pending on entry to that
phase: completing it must not newly admit BAT in the same phase. Reobserve after
actual BAT publication. Do not share observations across mutating endpoint/IRQ
callbacks. No snapshot persists across calls.

The existing controller fixture, extended only with counts, passes both widths:

| Work | Stock | Candidate |
| --- | ---: | ---: |
| Queued-stream/delayed-response deadline endpoint reads | 3 | 1 |
| Immediate scan admission and drain endpoint reads | 3 | 2 |
| BAT take attempts over 1000 quiet advances | 1000 | 0 |
| Ready BAT publication on zero-tick advance | Yes | Yes |

Transport, translation, response priority and IRQ assertions still execute.
Actual keyboard observation is distinct from BAT consumption/advance; do not
assume arbitrary undocumented callback side effects. Source +48/-51, net -3.

### A9b: RTC arithmetic

Owner: `src/x86-nxvm/chips/rtc146818/rtc.c`.

Calculate periodic frequency for IRQ deadline selection only with PIE enabled.
Do not stop periodic flag generation without PIE: `x86_rtc_advance` is unchanged.
Form the phase product in 64 bits; narrow remainder only after proving it fits
32 bits, otherwise retain the full-width branch. Preserve ceil-to-period math.

Register B enables and Register C causes occupy matching bit positions. Use
their masked intersection for IRQF, preserving the old IRQF for edge detection
and the existing output callback. No cached flags/calendar model change.

Stock/candidate calendar and contract fixtures pass both widths. A reference
matrix checks 6 divisors x 16 rates x 256 phases = 24,576 cases per variant/width.
Divisors are 101, 32768, 65521, 65536, `0x80000007`, `LIB_UINT32_MAX`; the oracle
uses full-width arithmetic. It covers both width branches and rate zero.
Source +20/-24, net -4. This reduces operation cost, not big-O.

Historical combined DOS observations are not reclassified as successes: the
candidate was slower in some runs, with only one sample per width/variant and
different retired counts at the observed prompt boundary. That does not isolate
either chip or prove a stable regression. Selection now rests on proven removed
work and preserved semantics. S3 still checks receiving behavior; a reproducible
material slowdown needs explanation, not dismissal as noise or proof by big-O.

## Negative research and mechanisms retained

### A2/A3: Checkpoints and pre-interrupt observation

Bypassing the saved completed observation and reading live fields fails both
the existing CPU fault/event and Machine retirement fixtures, on both widths.
Stock passes. Failures include NMI `old=1 next=100` and changed branch/next-lexeme
context. Interrupt entry reuses the decoder; preserve pre-entry capture.
Debug's current-state getter reads a separate view, so it is not evidence that
the completed buffer can be lazily reconstructed.

Keep `oldcpu` too: exceptions, task/SMM transitions and partial strings consume
it. An undo log adds per-write bookkeeping and another recovery representation.
No optional flag to turn correctness off, partial snapshot or recovery redesign
is selected. These are concluded keep decisions, not later S investigations.

### A11: Transaction callback relocation is rejected

The old T593 candidate removes the Release trace binding and puts DMA hardware
effects after helper calls. Fresh replay passes eight existing tests: normal
prefetch/DMA, observable trace, transaction and lifecycle on both widths.
Those assertions do not prove the timing of state seen inside a trace callback.

`trace_record` invokes its provider synchronously. A minimal observer sets
`bus_invalidation_seen=true`, issues DMA write and reads that latch in BEGIN.
Stock reports `stale-at-BEGIN=0`; the candidate reports `stale-at-BEGIN=1` on both
widths. Its reset is after the notifying `transaction_begin` returns. Similarly,
its HOLD-ack effect is after a notifying call. Later completion being correct
does not preserve this boundary.

Reject that candidate in T594 and retain the original transition hook. Do not
rescue it with a second callback, container-of shortcut, suppressed observer,
duplicated success precheck or different hardware path under tracing. Replacing
transaction ownership would be another architectural change; no unfinished
research for it is assigned to S2-S4. Its known callback cost remains explicit.

### A5/A6/A8/A10: Retained infrastructure

Ports already use 256 sparse buckets. Primary reads precede wired-OR contributors;
registration prepends entries, so naive one-pass iteration can reverse that
semantic order. Two full 65,536-entry pointer tables cost 512 KiB/1 MiB on x86/x64
before contributors and add index rollback/removal ownership. Retain sparse
routing; no demonstrated collision bottleneck justifies the expansion.

Timeline already has O(1) next-event and O(log E) insertion/removal with 32 slots.
Its free-slot scan happens on allocation, not every retirement. Retain it.

Board deadlines may change at register writes, input, DMA, callbacks and reset;
before/after-internal phases have different meanings. Unlike the unused Core
provider clock, RTC/KBC Board conversions also supply observable trace values
for inactive configurations. Do not omit them with device-present guards or
introduce a broad deadline cache and invalidation graph. Optimize local chip
work instead. Runner's control checks bracket guest work/pacing; display already
uses cadence/generation. No adapter or host UX change is selected.

## Verification and fixed receiving plan

Baseline: 36 existing tests per width, 28 X86 Core plus 8 X86 NXVM. CTest reports
36/36 on each (18.48 s x64, 9.51 s x86). Relevant cached targets were explicitly
built, with Ninja reporting no work for unchanged source. This is not the full
repository test suite. The JSON lists exact names, results and hashes.

| Research batch | Executions, both widths | Result criterion |
| --- | ---: | --- |
| Provider/refresh scheduler and rational contracts | 8 | Pass |
| Enhanced memory differential, stock/candidate | 4 | Identical behavioral traces |
| Memory candidate lifecycle/registration/RAM fixtures | 6 | Pass |
| KBC counts and RTC calendar/contract/matrix, stock/candidate | 16 | Pass |
| Completed observation stock/mutant, two fixtures | 8 | 4 pass; 4 mutants rejected |
| Refresh stock/candidate/mutant with DMA-created request | 6 | 4 pass; 2 mutants rejected |
| Transaction relocation, existing fixtures | 8 | Pass, insufficient alone |
| Synchronous transaction BEGIN counterexample | 4 | 2 stock pass; 2 candidates rejected |
| Narrow timing candidate, four fixtures | 8 | Pass |

Initial harness errors do not count as qualification: CTest's regex engine
rejected a noncapturing group and selected zero tests. The final command uses a
supported group, `--no-tests=error`, and asserts the count. A combined compile/link
command applied source `-Werror` to existing archive LTO diagnostics. Corrected
probes separate strict compilation from linking, matching project policy. The
legacy CPU file's existing warning exceptions remain; no warning cleanup is claimed.

S2 extends existing fixtures for timing flags, absent/fractional provider clocks,
DMA-created refresh and occupied/zero-tick cases, warm-read/write with
snoop/parity/observers, invalid booleans and decode invalidation. Estimate
+45-85/-0-10 across about four Core test files. Do not add the generated trace
as a permanent fixture or create a framework.

S3 merges compact observation-count/BAT/response tests into the controller
fixture and boundary-divisor/PIE/IRQF cases into the RTC fixture. Estimate
+35-65/-0-10 across two files. Exhaustive research scripts need not become an
additional permanent suite. Both S batches update their two package manifests.

A final combined Core experiment links the four selected Core changes together
against the cached libraries: nine existing fixtures pass per width, eighteen
executions total. This covers prefix/repeat/fault timing, Machine timing,
scheduler/rational clocks and memory reconfiguration/registration/RAM routes.
It is a combined Core candidate, not a full production build with both chips. Integration of the selected changes and the
required product receiving tests remain S2/S3 implementation work; that is
distinct from deferring unresolved architecture or invalidation research.

After focused checks, each implementation batch must follow current delivery
rules: cached dual-width component and required full unit/integration tests,
Types/dependency/manifests, sixteen coherent EXEs, actual review, commit/push.
Changed trained PGO sources require proper training/coverage checks, not missing-
profile suppression. Reuse the existing Ninja trees/ccache. Do not boot DOS after
every local edit or repeatedly requalify unchanged binaries while investigating.

S4 reconciles fixed-work instructions/ticks/checksums before elapsed-time
interpretation, then real-guest acceptance. If slower repeatably, distinguish
different guest work, pacing, compilation/code generation and host scheduling.
None is presumed to be the cause. Counts do not establish a percent speedup or
the one-second DIR budget.

## Diff envelope and limits

| Isolated production equivalent | Added | Deleted | Net |
| --- | ---: | ---: | ---: |
| x86-core/cpu/cpu_timing.c | 3 | 6 | -3 |
| x86-core/machine/memory.c | 11 | 3 | +8 |
| x86-core/machine/machine_scheduler.c, provider block | 2 | 3 | -1 |
| x86-core/machine/machine_scheduler.c, refresh block | 14 | 13 | +1 |
| x86-core/machine/machine.h | 1 | 1 | 0 |
| x86-nxvm/chips/kbc8042/controller.c | 48 | 51 | -3 |
| x86-nxvm/chips/rtc146818/rtc.c | 20 | 24 | -4 |
| Total, six distinct source files | 99 | 101 | -2 |

These are measured scratch deltas, not production changes. Core subtotal
+31/-26, net +5; NXVM chips +68/-75, net -7. Final integration, tests, four
manifests and governance add separate diffs. No Lib, Emulator, X86 Debug,
X86 IBM PC, App behavior, public ABI or saved-state change is designed here.

The Current packet owns scratch budgets and cleanup. Summarized results and
hashes are archived in JSON. Large traces/binaries can be discarded; small
replay sources/results remain under the open S for review, then are removed
at accepted closure. No older-task media or logs are deleted by this S.

No desktop/RDP, firmware boot, external-ROM validation, full sixteen-product
qualification or new product-speed measurement occurred in S1. No release EXE
was replaced. Six small implementation designs are established and unsafe
shortcuts rejected; these alone are not a guarantee of emulator usability.
