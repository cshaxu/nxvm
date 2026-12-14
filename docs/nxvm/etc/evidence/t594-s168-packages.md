# T594 S168 - Machine contract and software package split

Parent 9a45df81d. [Receipts](t594-s168-packages.json). The task requires
six independently linked Windows x64 WHP applications and a comparison per
machine. This package change qualifies software and does not count any
of those six rows.

## Boundaries and review

- Machine consumers now include the Base declarations. Base also owns
  rational clock arithmetic and the CPU memory access provenance values.
  No Base, WHP or X86-NXVM production C/H file includes a Soft header.
  The standalone X86-NXVM build still selects Soft as its Machine provider.
- Software CPU, FPU and Machine implementation and corresponding tests
  moved to Soft. The two clock-only checks use Base. Executor time checks
  still use the complete Machine. The PC110 VL82C420 and its tests moved
  to X86-NXVM chips. No new CPU dispatch, configuration switch or fallback.
- The first attempted route extraction exposed writable RAM, port and
  transaction layouts. The public borrow gate rejected it. Removed those
  declarations and kept ownership private. S169 must share the operations
  and storage together. A scratch link on both widths extracted the ROM
  record and read callbacks and linked memory, port, transaction and clock
  objects with an empty main. No software CPU/FPU references. This proves
  linkage only.
- Compared all 5 CPU, 1 FPU and 14 remaining Machine C units against the
  parent after substituting the include directory prefix. All 20 matched.
  No control-flow or algorithmic speedup is attributed to moving files.
  No instruction change, profile reinterpretation or historical timing claim.
- Checked Git membership and hashes of 21 Base, 35 Soft and 164 X86-NXVM
  production entries and 3, 207 and 307 corresponding test entries. Kept
  negative CPU and FPU includes at the new Base boundary, rejected WHP
  access to Soft layouts and corrected stale paths in the FDC negative test.
  Updated consumer include paths, build and test graphs, PGO, profile
  ledgers, documentation and owner checks together.

## Hardware experiment

A temporary x64 probe adapted the earlier default AT experiment to the
new paths. Real VP execution reached the DOS A prompt with 865 interrupt
deliveries and 46,080 probe rounds. It used an aligned allocator, a
temporary MMIO bridge, cancellation wakeups and a software Machine for
device hosting. This is neither an independent WHP App nor a timing run.
No changes to the shipped WHP executor. No other hardware profile result.

## Verification

Both standalone Release configurations passed six Base and six selected
Soft cases each. Four x64 boundary and route checks passed. Rebuilt both
GCC training sets at the new paths before publishing. Compiler names in
the receipts denote the width-specific GCC selection. SHA-256 values refer
to the original logs and JUnit files before removal of temporary outputs.

The first x64 suite was built before publication, so its launch target
still matched the DeskPro386 release byte for byte after switching
profiles. The default NXVM INI identity check rejected that combination
(48/49). Rebuilt the integration target in the final default configuration
and repeated all 49. Keep the order publish, build integration dependencies,
then test. No fixture, budget or user INI was changed to obtain a pass.

Passed 724 x64 unit, 49 x64 integration including WHP executor and
723 x86 unit cases without skips. Direct strict matrix 496/496 on both
widths. The retained per-file warning exceptions are unchanged. All
six PC pairs, MyNES and MyRaidenII match their deployment hashes and PE
widths. Non-EXE asset hashes and the DOS floppy hash matched. No x86
integration, performance measurements or manual desktop acceptance.

Shared P2 420 files +1238/-1209, PC P3 132 files +534/-512 and MyRaidenII
P4 six files +6/-6 using Git rename detection. P5 through P7 replace the
sixteen software binaries. P8 owns the NXVM design and verification record.
