# T594 S27 desktop attribution (research in progress)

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
- S27 remains open: exact model/source grading, minimal file/diff design,
  fixed-work checks and receiving criteria are not yet complete. No new
  production candidate has been declared implemented or qualified.
