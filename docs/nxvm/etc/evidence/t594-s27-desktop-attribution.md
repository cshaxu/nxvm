# T594 S27 desktop attribution and translation-cache design

## Exact release and measurement boundary

The baseline is pushed 0d3eabdae and the S26 MyOB300 x64 artifact, SHA-256
07e2c8a042a5036fb6e099d28d90cfaa84155cb6a60fefb6cc6d2474c47ae7bc.
No production, test corpus, configuration or artifact is changed in this
research. The current receipt is [here](t594-s27-desktop-attribution.json).

The retained native checkpoint harness runs a copied release on an unswitched
desktop, with disposable authorized media and CMOS. The guest is pinned to
one processor and the observer to another. It reaches complete icon digest
a28eca09, pauses and resumes the same window, and exits successfully.
This is not physical RDP validation or a performance comparison.

The sampler suspends the most CPU-active target thread, captures its PC,
resumes it and maps addresses against the exact executable's text section
and symbols. There are 3,317 samples, zero reported sampling failures and
396,757 microseconds of cumulative suspension. Periodic PC sampling is not
inclusive call timing. Suspension, scheduling and phase-check latency affect
this run; its wall time cannot be compared directly with an unprofiled run.

| Phase | Process CPU ms | Dominant execution thread ms | Samples |
| --- | ---: | ---: | ---: |
| Running to first graphics | 20,844 | 20,640.625 | 1,167 |
| Graphics to Program Manager | 24,062 | 23,968.750 | 1,353 |
| Program Manager to complete icons | 14,156 | 14,046.875 | 797 |

Concurrent process/thread counter reads have skew. Some threads exit between
checkpoints with zero last-observed CPU, but their final CPU was not captured.
Process minus observed thread sums are +15.875, -16.125 and +31 ms. These
residuals are retained, not assigned to the execution thread. The icon-phase
execution share is approximately 99.23%, not an exact all-thread accounting.

Icon-phase samples include ExecIns 59, keyboard input adaptation 40, Machine
run 39, execution refresh 35, scheduler advance 29, linear translation 26,
CPU bus reads 26, routed memory reads 25 and primary source timing 24.
Ten samples are outside executable text. These observations prioritize the
execution chain; they do not establish that every named function is redundant.

## Important workload correction: paging is active

Twenty-two of the 26 linear-translation samples are in the paged branch of
the actual linked _kma_prepare_physical_linear. Its branch tests both CR0.PE
and CR0.PG before entering the page-table walk. The other four samples are
in shared entry/exit code and cannot establish the mode by themselves.
This proves that this desktop interval executes paged translations. It does
not identify a Windows launch mode by name or claim paging was active for
every instruction. Treating this load as wholly unpaged 286 standard mode
would misdirect the next optimization.

The current MyOB300 composition selects AM386SXLV. CPU translation lookup and
fill are guarded for 80486SX only. Other profiles use the two-level walk on
every access and publish the existing Accessed-bit updates. Historical
[80386 closure](80386-closure-map.md) explicitly excludes a persistent TLB;
this is an old model boundary, not a newly introduced S26 regression.

## Reproduction through the real CPU memory operation

A disposable probe reuses cpu_instruction_fixture and links the existing
qualified CPU/FPU archives. It installs a counting bus, enables paging,
pre-sets both Accessed bits, then reads the same mapped byte 100 times through
x86_core_cpu_execution_read_linear. Every read returns the expected 0x5a.
The counters observe actual bus callbacks, not a duplicated page walker.

| Profile | Page-table read callbacks | Page-table write callbacks | Data reads |
| --- | ---: | ---: | ---: |
| 80386 | 200 | 200 | 100 |
| AM386SXLV | 400 | 400 | 100 |
| 80486SX | 2 | 0 | 100 |

Both host widths give exactly this result. The AM386SXLV 16-bit bus splits
each four-byte page entry; the count is callbacks, not distinct page-table
entries or guest instructions. The 486 comparison demonstrates the existing
translation-reuse mechanism, not permission to replace an AMD profile with
486. This probe measures work, not no-PGO throughput or Windows speedup.

Intel's archived 80386 Programmer's Reference Manual (1986), section 5.2.5,
printed page 5-11 / PDF page 123, explicitly describes cached translations
and page-table references only when required information is absent. It names
MOV CR3 and a task switch to a different CR3 as invalidation mechanisms. The
page was visually checked against extraction. Section 10.6.1 describes the
four-way TLB/test mechanism. This establishes an Intel source boundary, not
an unreviewed claim about exact AMD replacement or timing behavior.

## Dispositions and remaining design

- Retain the 8042 ownership boundary. State can change between deadline,
  advance and IRQ callbacks. Reusing that snapshot across calls is unsafe;
  the observed aggregate-return adaptation alone does not justify a new API.
- Prioritize the missing 386-family translation reuse. This is potentially
  much broader than saving one arithmetic operation, because each avoided
  walk also removes downstream bus and routed-memory work.
- Do not simply remove Accessed/Dirty writes or enable the 486 branch for
  every profile. The admitted 386 no-cache contract must be explicitly
  replaced with a coherent translation-cache contract, including protection,
  first write, page faults, preview, CR3/task/reset/debug invalidation and
  CPU-owned state. A guest-visible cache is not a transparent host memo.
- Existing CR0/CR3 writers already invalidate the CPU TLB; reset, task,
  debugger and AMD SMM consumers still require a complete owner audit.
  Existing 486 geometry, replacement and test registers cannot be assumed
  valid for AMD merely because the same storage is available.
- At this first attribution checkpoint, model/source grading, implementation
  design and fixed-work checks remained open. The follow-up below supplies
  those results; no production candidate is implemented or qualified.

## Translation-reuse experiment and design follow-up

The subsequent [mechanism receipt](t594-s27-tlb-mechanism.json) records a
scratch-only replacement of the profile guard, supervisor-write protection
condition and successful-walk fill. It is deliberately not a complete
production patch: task-switch flushing and test-register integration are not
included in this first experiment. The existing CPU and FPU units are all
rebuilt with O3, no LTO and no PGO; both arms use identical other objects.

Two million reads of one mapped byte, reference/candidate/candidate/reference
order, give these mean thread cycles (two observations per arm):

| Profile | x64 reference / experiment | x86 reference / experiment |
| --- | ---: | ---: |
| 80386 | 334,479,100 / 105,774,726 | 367,396,332 / 126,636,521 |
| AM386SXLV | 555,559,158 / 117,460,414 | 632,711,932 / 141,506,123 |
| 80486SX | 179,924,927 / 177,673,744 | 217,688,154 / 199,975,846 |

AM386SXLV table traffic falls from eight million read callbacks and eight
million writes to four reads and four writes for the first fill; every data
read remains. This is a highly favorable one-page repeated workload, not a
desktop working-set prediction. Two samples do not establish a significant
486 improvement or eliminate code-placement variance. All raw results remain.

The same scratch code passes the existing CPU execution paging and 486 TLB
tests on both widths. A separate finite mechanism probe checks stale mapping
until an actual same-value MOV CR3, first-write rewalk/Dirty publication and
not-present failure followed by a present mapping. It passes for all three
profiles on both widths. The original source fails the expected stale-mapping
check for 386, demonstrating a deliberate architectural behavior change,
not merely an invisible arithmetic optimization. These tests do not cover
the not-yet-implemented task/test-register extensions.

### Source and model grading

Intel's 1987 System Software Writer's Guide, section 2.2.7, pages 2-22/2-23,
states that a write to a cached clean entry is a miss and describes the
PDE/PTE Accessed/Dirty publication and subsequent TLB fill. The existing cold
walk remains the execution owner. Its previously accepted bus behavior is
not silently replaced by a different page walker or claimed here as complete
physical bus-lock/timing emulation.

AMD's 1992 Am386 Microprocessors for Personal Computers, SX/SXL data sheet
page 175, describes the four-way, 32-entry translation cache and page-table
accesses on a miss. The public original was archived outside this repository;
its URL and hash are in the receipt. Applying that family behavior to SXLV,
and the existing tree replacement policy where exact silicon selection is not
specified, must be described as L2. Neither source establishes a new complete
SXLV cycle formula. This research does not downgrade any existing timing grade.

### Bounded implementation design

One CPU-owned translation cache serves the existing 386-family and 486
execution paths. Reuse the current 32 entries and four-way lookup; add no
host-pointer cache, state mirror, public getter, callback or interface field.

| Boundary | Required implementation |
| --- | --- |
| Lookup and permission | Admit 80386/AM386SXLV through the existing lookup. Check cached U/S and R/W on every access. Only 486 interprets CR0.WP; a supervisor write on 386 retains its existing permission semantics. |
| Miss and first write | Keep the existing validated cold walk and A/D effects. A cached clean entry on write re-enters that walk; fill only after successful commit. Do not cache a failed/non-present walk. |
| Fill/replacement | Reuse existing entry layout and replacement state. For the newly admitted family, prefer an invalid way before replacement. Keep the existing 486 selection unchanged. Classify unsourced replacement details as L2. |
| MOV CR3 and paging changes | Existing helpers already flush on every MOV CR3 and CR0.PG transition. Preserve same-value MOV behavior and the existing prefetch invalidation. |
| Task switch | Current non-486 task commit assigns CR3 directly. Invalidate before incoming-context descriptor reads when incoming CR3 differs; preserve same-CR3 retention and the current checkpoint/fault ownership. Do not route task validation through a helper that changes exception semantics. |
| Reset, Debug, preview, SMM | Retain existing CPU reset clearing, Debug candidate/live separation, read-only preview borrow and SMM invalidation. Prove these for the newly cached family through existing tests. Memory writes alone must not invent a TLB flush. |
| Test registers | Route 386 TR6/TR7 through the same cache owner. Preserve the Intel 386 HT/REP and attribute fields; keep 486-only cacheability/replacement-report bits profile-scoped. No second test-only TLB. |
| Timing | Keep existing instruction timing owners. Remove only page-table bus operations that a cache hit no longer performs; do not fake them for trace identity or apply 486 miss penalties to 386. Any resulting wait difference must be explained by actual removed bus work. |

The proposed production scope is cpu_instructions.c, estimated +70-110/-25-45
lines, with cpu.c changed only if its existing lifecycle audit proves a gap.
No layout/API growth is planned. Extend cpu_tlb_smoke.c and the existing
32-bit task-switch fixture, estimated +120-180/-15-35, by parameterizing useful
existing scenarios and adding only missing assertions. No new test framework
or one-test-per-case files. Update the two X86 Core manifests and narrow CPU
capability documentation; Lib, Emulator, Board and App source remain unchanged.

Receiving must include warm/cold reads, user/supervisor permission changes,
clean-to-dirty writes, stale mappings and flush, same/different-CR3 tasks,
cross-page faults, preview/nonmutation, Debug rollback, reset and AMD SMM.
Retain 486 and earlier-profile regressions. Then compare no-PGO fixed guest
work with equivalent data/state and documented cache traffic, perform native
Windows complete-icon receiving, and qualify/publish all sixteen EXEs under
the normal Shared-change rule. No desktop speedup is claimed before that.

The experiment must not be deployed as the implementation. Research receiving
and cleanup are recorded below; production qualification belongs to its
implementation receiver.

### Final source-boundary review

The task-switch change belongs at the existing commit of incoming32.cr3,
after outgoing TSS/backlink/descriptor writes and before incoming LDT/segment
validation. Compare the old and incoming value there, invalidate on a change,
then assign. A failure before that commit must not flush the old task merely
because an incoming TSS was inspected. A failure after the committed switch
uses the existing incoming-context exception/checkpoint contract. Same-value
MOV CR3 remains distinct: its explicit instruction always flushes.

The 386 TR7 defined field mask is 0xfffff01c: physical page, HT and REP.
The 486 mask additionally permits its PCD/PWT fields (0xfffffc1c); its
lookup result also reports replacement state. Keep those latter fields on
the existing 486 branch. Intel PRM 10.6.2/10.6.3 requires HT=1 for a test
write and defines D/U/W complementary pairs 01 or 10; 00/11 and duplicate
tags are undefined. New 386 assertions must use defined pairs, rather than
reuse the 486 tests' wildcard-like 11 inputs as a new 386 guarantee. Existing
486 tests and behavior are retained. No undefined form needs a new exception
or a second lookup implementation.

The following receiving matrix pins the existing test owners. It is a plan,
not a claim that these cases have already passed on the incomplete experiment.

| Existing owner | Added or parameterized proof |
| --- | --- |
| cpu_tlb_smoke.c | Run applicable paging scenarios for 386 and AM386SXLV as well as 486: first fill versus hit, stale mapping, clean-entry first write, failed walk, user permission and supervisor WP distinction. Keep 486 cacheability/replacement-only cases scoped to 486. |
| cpu_tlb_smoke.c | Execute real MOV TR instructions with defined 386 field pairs; verify installed translations are consumed by ordinary reads and that explicit same-value MOV CR3 invalidates them. Check capacity/conflict behavior without asserting an undocumented AMD replacement order. |
| Existing 32-bit task-switch tests | Warm a mapping, switch to different CR3 and prove incoming descriptor/data translation; same-CR3 task switch retains translation. Preserve failures before and after the existing commit boundary. |
| Existing paging/Debug/reset/SMM tests | Exercise newly cached profiles for cross-page faults, preview nonmutation, failed Debug candidate isolation, successful control-register patch, reset and AMD SMM entry/restore. Reuse fixtures and assertions rather than introducing parallel translation helpers. |

Code review confirms Debug preflight copies the execution context, CPU and
instruction state; control-register edits invalidate that private candidate.
Commit uses the live owner and the existing final invalidation. This needs
profile coverage, not a new Debug cache or public interface. CR0.PG changes
and explicit CR3 writes already invalidate TLB and prefetch together. Ordinary
physical-memory writes invalidate neither translation ownership nor guest
page-table coherence by themselves.

The research selects this one generic mechanism. The sampled keyboard adapter
remains unchanged for the side-effect reasons above; earlier clock, RTC and
memory candidates retain their prior dispositions. Release/no-PGO discrepancy
is not declared solved by a one-page experiment: real desktop working-set
miss rates, generated code and native phase times remain implementation
receiving requirements. Production adoption remains conditional on that full
correctness/qualification gate, not a promised 78 percent desktop speedup.

## Research delivery review

Source and finite-probe review selects the complete translation-cache design
above, rather than the three-change experiment. The archived AMD manual was
acquired on 2026-12-10; original manuals remain external. No external source,
protected media or new runtime dependency enters the repository.

Actual tracked changes are NXVM evidence and task records only. Production
and test-corpus diff is +0/-0; all sixteen release hashes still match S26.
Documentation governance and whitespace checks pass. S26 full qualification
is reused for the unchanged release, not described as new S27 dynamic testing.
The new tests are only the explicitly listed dual-width scratch probes and
existing paging/TLB tests linked to the experimental CPU.

An elevated native process inventory found no S27 process still using its
scratch. The formal cleanup tool previewed, hash-checked and removed 106 files,
60,135,253 bytes, under the single owned S27 directory. The
[cleanup receipt](t594-s27-cleanup.json) retains the file hash inventory.
Original media, manuals, stable build/cache trees and earlier probe inputs
remain. Physical RDP interaction, x86 native Windows and production adoption
have not been verified by this research.
