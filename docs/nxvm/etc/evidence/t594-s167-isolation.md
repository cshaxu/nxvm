# M5 T594 S167 - Processor contracts and retirement

[Receipts](t594-s167-isolation.json). Baseline 42370a63a. Production
and test changes ae326c333, consumer wiring 7d7f03c44. Shared source and metadata
+528/-501, shared tests +15/-14, NXVM wiring +2/-1.

## Ownership

Four Machine headers included the software CPU interface and one also
included the FPU interface. Both dependencies are gone. Base defines the
copied data and the profile name query. The software package still owns
instruction decoding, execution contexts, timing selection and partial
x87 execution. No new per-instruction callback or second clock.

The existing verifier rejects either software interface in a public
Machine header. Both negative cases run through the same fixture. The
first exploratory build identified three implicit software consumers.
Two board tests call the lexeme or metadata API. DeskPro's reservation
test redirects one scheduler call and invokes the real software grant.
They include the CPU contract explicitly. No production App gained it.

With both software headers replaced on the include path by unconditional
errors, GCC accepted 124 production translation units per width. The set
covers x86-nxvm and App C files excluding MyNES and firmware. This checks
declaration isolation. It does not prove hardware product linkage.

## Control and timing

Both CPU HOLD and an external wait publish one tick through the same
path. HOLD or an unready bus freezes the retirement countdown. The
countdown advances before publication on a serviceable wait. A halt
can terminate the slice even on its last wait tick. Immediate and
delayed instructions share observation, qualification, instruction
accounting and retirement publication. The deferred event remains a
separate publication. Keep the original fault reporting on publication
failure. V30 POLL deadline selection and progression use one rule.

GCC 16.1.0 C11 O3, tracing disabled. Count edges plus the entry arc,
minus nodes including entry and exit, plus two on the tree CFG before
inlining. Arbitration fell from 37 to 23 and deadline selection from
20 to 12. The processor functions now account for 14 and 7 respectively.
Budget execution moved from 112 to 111. The two files grew from 73 to
77 measured functions and summed complexity from 512 to 516. Removing
one baseline per function leaves 439 decisions on each side. This
separates responsibilities and removes duplicate publication, without
a net decision count or measured throughput improvement.

A temporary x64 GCC O2 comparison without PGO recorded the public return
status, stop reason, instructions, ticks, elapsed ticks, linear PC and
detail for every run in the existing executor fixture. Compiled baseline
and current machine.c and machine_scheduler.c against the same unchanged
execution mechanisms with the extracted declarations. Both 1,218-call
streams including the fixture success marker had identical SHA-256.
The temporary build initially collided on two cpu_bus.c basenames.
Distinct object names corrected the comparison. No x86 performance run.

## Next boundary

A scan identified 418 source, test, build and design files referencing the
old package or its targets. S168 owns the coordinated source and test move
including PGO and dependency checks. Preserve the same six release gates.
A scratch link on both widths hid software processor headers, supplied the
access provenance enum to transaction.h and separated the existing ROM
record and callbacks from Machine registration. The memory, port, clock
and transaction objects then linked without a CPU or FPU implementation.
The scratch executable had an empty entry and establishes linkage only.

The isolated Windows x64 hardware experiment used page-aligned backing,
the live device bus and a temporary MMIO and interrupt bridge. It reached
the default DOS A prompt, 80 by 25 with 16-row glyphs and matching font
data. The observer stopped at that checkpoint. This was not a packaged
WHP executable. All six hardware releases and comparisons remain open.

## Qualification

The exploratory build was stopped after identifying the missing test
includes and changing the scheduler. The first relink encountered a
locked archive. After the old linker released it, the focused build
and four selected tests passed. The formal cached run then published
16 software EXEs. All PE widths and deployment hashes matched, and
non-EXE asset hashes were unchanged. The retained GCC profiles apply
to cpu_instructions.c and memory.c, both unchanged. Strict direct
compilation passed 497/497 on each width. Passed 719 x64 units,
49 x64 integrations including the WHP executor and 718 x86 units,
without skips. No x86 integration, user desktop or performance claim.
