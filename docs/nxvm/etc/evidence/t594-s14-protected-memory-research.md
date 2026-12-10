# T594 S14 protected-mode and desktop execution research

## Frozen receiving baseline

Research starts at governance fdac44703 and exact published S13 6ee8347e5.
The published x64 MyOB300 text section matches the unstripped symbol image byte
for byte. Native execution uses the existing private unswitched desktop probe,
original card/disk/CMOS identities and disposable copies. No production source,
asset or user configuration has changed. Research timings are not new release
qualification. The owner authorized automatic optimization review and closure.

## Actual released-code samples

The bounded sampler collected 5,896 instruction pointers with zero capture
failures and 2.417 seconds total thread suspension. Native receiving reached
Program Manager, the same icon digest, pause, resume and clean exit. Sampling
is intrusive and its wall time is not a performance comparison.

| Phase | Samples | Listed memory-chain samples | Lower-bound share |
| --- | ---: | ---: | ---: |
| Boot to first graphics | 1,705 | 116 | 6.8% |
| Graphics to Program Manager | 2,194 | 891 | 40.6% |
| First twenty desktop seconds | 1,233 | 305 | 24.7% |

The memory category is the listed CPU `_kma_*`, Machine memory and CPU-bus
symbols. These are mutually exclusive sampled instruction pointers, not
inclusive call-stack attribution. The table is a lower bound because the
printed top-symbol list omits smaller members and inlining obscures ownership.
It must not be read as a time percentage for every guest workload.

RTC next-IRQ samples fell from the S12 desktop observation's 236/1,289 (18.3%)
to 32/1,233 (2.6%). This supports S13's local work reduction. Page classification
accounts for 117/2,194 samples during graphics initialization and 39/1,233 on
the desktop. CPU dispatch, timing and scheduler costs also remain; this batch
does not assume memory is the only bottleneck or that protected instructions
are incorrectly implemented.

## Counting diagnosis

A separate scratch memory object counts calls and classifications. It preserves
the private layout and is not timed against the release: instrumentation and
removing memory-object PGO change its host cost. It completes the same native
semantic checkpoints and does not publish an EXE.

There are 706,566,588 page-route calls and 140,049,170 classifications. Pages
00048000, 00049000 and 0004b000 contribute respectively 42,633,003,
30,467,008 and 12,137,444 classifications: 60.9% of the total. These addresses
identify this workload; they are not production special cases. Source review
shows a two-entry page-proof cache shared by instruction/data reads and writes.
A third repeatedly touched page can evict the other two and repeatedly rerun
plain-span/provider geometry proof. The independent decoded-provider mask cache
has different semantics and is not combined merely because it also has two slots.

## Bounded algorithm experiments

The fixed-work probes use actual page classification and the original ROM
span predicate, compile with O3 without PGO, and require identical route results
and digests. Each case makes two million requests. In the existing two-entry
cache, one/two pages classify once/twice; a cyclic three-page set classifies on
every request. Four retained entries reduce the three-page case to three
classifications on both widths. Original first/second hit checks remain first.
Derived RAM state grows from 48 to 56 bytes; no new authoritative state is added.

A sixteen-slot direct-index candidate also removes small-working-set misses,
but hashing adds work to the simplest paths and collisions remain. It grows
state to 104 bytes and is not selected over the smaller four-entry design.
This is a design comparison, not a reason to abandon reusable page proofs.

The four-entry candidate retains the old read/write admission rule, frozen
mapping requirement, single-page constraint and live-provider callbacks. It
never caches guest bytes or a dynamic provider's acceptance. Warm hits do not
promote entries, matching the original replacement semantics. Large cyclic sets
still miss; do not claim an asymptotic improvement for arbitrary access streams.
Short CPU-clock measurements are supporting diagnostics, not release speedups.

## Concrete change boundary and regression obligations

The candidate belongs to X86 Core Machine:

- `machine/memory.h`: extend the existing private page-proof storage, no public ABI.
- `machine/memory.c`: retain the two existing hot checks, inspect the other two
  entries, update the same insertion path and clear the whole cache at its
  existing allocation/removal boundaries.
- `machine/memory_interface.c`: clear every slot on address-decode changes,
  notified memory changes and non-notifying live-range reindex. Reset/finalize
  already clear the complete memory data structure.

Registration is construction-only, before frozen route proofs are available;
rollback and teardown retain their current owners. Existing reset, alias,
partial-provider, parity, dynamic range and per-Machine isolation tests remain
necessary. Extend the existing memory-device fixture to warm all four slots
before invalidation, so an incomplete two-slot clear is actually rejected.
The four-entry scratch production delta is +16/-10 across three files;
existing test extension +20 to 35/-0, plus manifest hashes. No new helper,
thread, execution path, CPU-clock policy or App branch is needed.

The isolated full-Machine candidate rebuilds all private-layout consumers,
including matching test headers. Both reference and candidate Machine archives
are compiled without PGO. Their CPU and other release archives remain identical;
this native comparison is secondary receiving evidence, while the standalone
operation-count experiment above is the PGO-free primary algorithm proof.
Both widths passed all three existing memory registration/reconfigure/inspection
cases in both arms (12 executions). The four-entry native arm reached Program
Manager at 54.407 seconds and the final icon checkpoint at 71.063 seconds. The
reference initially received external console termination (0xc000013a); that
run is not a pass. Its isolated rerun completed with stage zero, reaching the
same checkpoints at 54.328 and 70.516 seconds. Desktop process CPU intervals
were 16.063 and 15.562 seconds respectively. There is no demonstrated native
speedup from four entries; the fixed three-page result does not prove that
four entries fit the real instruction/data working set.

## Bounded real access sequence

A separate scratch diagnostic captures page identifiers for read/classify
requests, not guest contents. It completed Program Manager, pause/resume and
clean exit. The trace contains 47 full blocks of 4,096 identifiers. Because
the first block starts after incrementing the sample counter, only the first
4,095 contiguous identifiers of every block are used; each final identifier
is excluded. Each block starts a fresh simulated FIFO cache. Thus this is
192,465 sampled reads, not a replay of every access or exact live misses:
write admission, invalidation and unsampled intervals are absent.

| Retained page proofs | Simulated misses |
| --- | ---: |
| 2 | 48,487 |
| 4 | 17,094 |
| 8 | 1,275 |
| 16 | 550 |
| 32 | 457 |

This supports testing eight entries before selecting the implementation.
It adds 24 bytes over the original private storage, retains the first two
checks and all original admission rules, and uses the same insertion and
invalidation owners. It does not justify a large associative cache or new
mapping authority. The eight-entry scratch build passed the same three tests on each width.
Native x64 receiving reached Program Manager at 74.313 seconds/68.078 process
CPU seconds, and the identical final icon at 97.688/89.468, then paused,
resumed and exited successfully. Against the reference 54.328/51.328 and
70.516/66.890, this is a substantial regression, not acceptable release
qualification. Reduced simulated classifications alone do not establish less
host work: every lookup can now inspect six additional entries and every
insertion moves more slots. The specific host cost still needs a comparator,
not an assertion that the working-set idea itself is invalid.

A single-index comparator extends the existing proof storage to sixteen slots selected by the
low four page bits. It removes replacement shifts and sequential lookup; it
keeps one full-key check, the same proof classifier and invalidation owners.
A read-only trace simulation gives 2,628 misses versus the two-entry FIFO's
48,487. Collisions still fall through to the original classifier and cannot
change the guest result. No dynamic provider acceptance is cached. Write
insertion conservatively preserves an existing device proof in its selected
slot; this differs in cache retention, not guest memory semantics.

The direct-index no-PGO fixed-work probe passes both widths and retains up to
sixteen adjacent cyclic pages, with 104-byte private state (+56 bytes). Larger
colliding sets still miss. Both widths passed the three existing Machine regressions. Native x64
reached Program Manager at 75.937 seconds/66.234 process CPU seconds and the
same final icon at 96.937/85.125, with pause/resume/exit successful.
An immediate post-candidate run reused the original reference EXE without
rebuilding: 66.079/59.687 and 83.547/76.140 respectively, also successful.
This reference is slower than the earlier one, proving host/time drift exists;
it does not explain the entire candidate regression. For the desktop interval,
direct indexing takes 21.000 wall/18.891 CPU seconds versus 17.468/16.453.
The larger cache is therefore not selected for production yet. A claim that
linear scanning alone caused the slowdown would be too strong: the single-index
comparator still regresses. Investigate actual lookup work/code generation and
layout before choosing a retained-proof design. At that point no production design had been selected.


## Scope of the remaining protected-mode work

The sampled AM386SXLV path still uses its 16-bit external bus for both real
and protected mode. `_kma_read_physical()` splits accesses into aligned word
lanes; `_kma_read_bus()` then publishes the existing begin/commit cycle and
calls the same Machine memory owner. Those callbacks are required for device
transaction and timing observers. They cannot simply be replaced by a wide
host read. The prior prefetch-span optimization explicitly applies only to
instruction prefetch, with capability and observation checks; ordinary Windows
data accesses continue down the scalar path. This is a concrete reason DOS
fetch gains need not reproduce on desktop drawing/data workloads.

`_kma_prepare_physical_linear()` already has a no-paging return. Standard-mode
Windows does not imply a slow page-table walk on every access, and this audit
has not established a broken 286 instruction implementation. Preserve segment
rights, exception order, A20, parity, MMIO and live-provider queries. After the
page-proof batch, the next bounded investigation should count the remaining
scalar bus callbacks and observer work for identical guest instructions before
considering any batching capability. No second executor or App-specific path
is selected here.

Eight-entry no-PGO fixed-work probes pass both widths with identical route
results and digest. One/two/three/eight cyclic pages require respectively
1/2/3/8 classifications instead of repeated misses for sets above two.
Private RAM data grows from 48 to 72 bytes. Sixteen/thirty-two-page cyclic
streams still miss every request. The measured short CPU intervals include
clock quantization and concurrent compilation; only operation counts and
semantic results are treated as proof in this experiment.


The direct-index scratch production diff is +13/-19 (net -6): memory.c
+6/-12, memory_interface.c +6/-6, memory.h +1/-1. This is a replacement of
the existing lookup/insertion algorithm, not a second cache or fast path.
Final implementation should give the private slot count one owner and derive
the index mask from it; never duplicate a public dimension or expose cache
state through the Machine interface.

For implementation qualification, retain existing provider registration,
reconfigure, inspection, parity, decode, alias and prefetch regressions.
Extend the existing route fixture only where necessary to exercise colliding
page keys and invalidation of slots beyond zero/one. An old two-slot clear
must fail the regression. Runtime provider query acceptance, scalar fallback,
partial-span handling, ROM reads and native input remain unchanged.


## Owner receiving priority

The owner clarified that the desktop icon drawing stage is currently the
worst perceived delay. Receiving comparisons therefore prioritize the interval
from the Program Manager signature to the final identical icon-region digest,
with process CPU and wall time reported separately. This is an existing
semantic interval, not a substitute startup-time metric. Sampled desktop work
still points primarily at guest execution and memory routing; sampling only
the execution thread cannot exclude presentation cost on another thread.
Do not claim host rendering has been ruled out without that distinction.


## Actual work reduction versus receiving variance

The direct-index counter diagnostic completes the same Windows semantic
checkpoints with 686,363,381 route calls and 9,132,224 classifications, compared
with the original diagnostic's 706,566,588 and 140,049,170. These are not equal
retirement counts: the native observer stops after a wall-clock desktop window.
Still, the classification fraction falls from 19.82% to 1.33%; the cache reuse
is real, not merely an artifact of the read-only trace simulation. Instrumented
runs are not latency comparisons. In fact the instrumented direct build reaches
the icon checkpoint earlier than the uninstrumented one, reinforcing the need
to separate work counts from host/layout and scheduling effects.

Generated symbol ranges retain the same 10,592-byte ExecIns and 1,728-byte
physical-read bodies across reference/eight/direct. Eight entries cause an
out-of-line 432-byte page-route helper; reference and direct have no such
separate symbol. The direct routed-read body is 1,472 bytes versus 1,456 in the
reference. These include alignment to the next symbol and are code-shape
evidence, not a cycle attribution. No blanket noinline/always_inline policy is
selected from these observations.

A bounded actual-read replay uses the production physical-read entry, separate
translation units, O3 without PGO/LTO, and the captured page sequence. Every
block is reset equally and repeated forty times (7,698,600 reads), with identical
zero-data checksum and statuses. The fixture uses ordinary RAM and twelve
nonoverlapping device ranges: it is an algorithm receiver, not a reproduction
of the entire OB300 map or of writes. QueryThreadCycleTime measures the working
thread, avoiding Windows boot waits. Dual-width results are recorded before
selecting the final cache design.


| Actual-read replay | Reference cycles | Direct-index cycles | Difference |
| --- | ---: | ---: | ---: |
| x64 O3, no PGO/LTO | 370,831,255 | 303,690,798 | -18.1% |
| x86 O3, no PGO/LTO | 506,065,053 | 328,528,421 | -35.1% |
| x64 O3/LTO, no PGO | 266,971,789 | 224,775,941 | -15.8% |
| x86 O3/LTO, no PGO | 389,089,258 | 239,819,994 | -38.4% |

All four pairs execute 7,698,600 reads with checksum zero. These are single
fixed-work runs, not a statistical guarantee or Windows speedup. They establish
that the ordinary-RAM read algorithm itself has a useful receiver even with
LTO; a general claim that lookup overhead erased all reuse is contradicted.
The unchanged EXE pair is now receiving a process-cycle measurement at the
Program Manager and icon checkpoints to separate cycle cost from elapsed
CPU-time/frequency drift. This adds measurement only to the external probe.


## Adjacent cycle receiving and disposition

The original, unchanged reference and direct-index EXEs were run serially with
an external process-cycle probe. Both reached the same final icon digest
`a28eca09`, paused/resumed in the same Window and exited with stage zero.
The captured Program Manager frame is an empty group area; the final frame
contains the complete Main group. Thus the selected interval really includes
the icon population reported by the owner, not only the Windows splash.

| Checkpoint | Reference wall / CPU seconds / cycles | Direct wall / CPU seconds / cycles |
| --- | --- | --- |
| Program Manager | 62.265 / 57.687 / 115,094,429,069 | 56.672 / 53.078 / 105,926,037,654 |
| Complete icon digest | 80.062 / 74.437 / 148,769,278,362 | 73.844 / 69.343 / 138,487,529,527 |
| Icon interval | 17.797 / 16.750 / 33,674,849,293 | 17.172 / 16.265 / 32,561,491,873 |

The icon interval uses 3.3% fewer process cycles in this pair. The earlier
negative comparisons remain part of this record: native timing is not stable
enough to claim a guaranteed improvement or assign all variance to a particular
cause. The fixed-work actual-read gains, actual classification reduction,
smaller implementation and successful native receiving justify selecting the
direct-index algorithm for formal implementation under the owner's incremental
optimization policy. They do not establish that Windows responsiveness is solved.

Disposition: reject the larger sequential FIFO implementation (extra search,
shifts and observed out-of-line lookup); supersede the hashed sixteen-slot
experiment with the simpler direct index; carry only the direct-index design
into S15. Do not retain production switches for any rejected experiment.
The complete existing classifiers, dynamic callbacks and fallback routes stay
because they have different semantics. S15 must qualify collision/invalidation,
all affected consumers and sixteen current EXEs before its own closure.

Coordinator reviewed the actual documentation-only diff, scratch source
boundaries, code-shape evidence, failures, positive and negative receiving
results, and ownership. No source, test, public API, INI, media or asset changed
in S14. Documentation governance and diff whitespace checks pass. Research-only
closure requires no new EXEs. The bounded S14 scripts/reference images are
explicitly transferred to S15 solely for qualification comparison and cleanup;
they are not another permanent cache. No outstanding research process remains
at closure. T594 and the general desktop-latency target remain open.


Native image identities (SHA-256, scratch artifacts only):

- Reference: cda89dcdb637216673d7a05f5f49a316fd0da2025eb4959163175172d62d80cd
- Direct x64: c245b02fc8f28b1ff6da4f4827ebda6ebf4a377417eb2b440fbead3d7edebf53
- Direct x86: 66168007585fcc9b24377a102707fbf1f6facc0fb8c7c7d636c16d148167e205

The x86 image has focused regression coverage, not native Windows receiving.
Neither scratch image is a published product artifact.
