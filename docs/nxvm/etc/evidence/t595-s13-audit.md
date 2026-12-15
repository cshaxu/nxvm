# T595 S13 release and architecture audit

[Final measurements](t595-s13.md) and [machine-readable inventory](t595-s13.json).
The evidence covers the delivered binaries. Diagnostic links have separate
ownership and do not qualify a replacement binary.

## Contract and dependency review

Rechecked the change set since a5793a824. [S6](t595-s6.md) records the
original four-component inventory. Base now owns run admission and fault
result assembly in machine/runtime.c. The public header delta documents
the valid result boundary without changing declarations. Both providers
implement the same private execution hook. Only a mutable stopped or
paused Machine can start. Rejected calls respect the documented output
boundary. Preserve precise failure status, partial elapsed progress and
last available position. Callback failure, retry and reset coverage is
in [S8](t595-s8.md). Stop may request cancellation. Ownership still
requires joining before release. Timer drain belongs to WHP teardown.

Soft retains its instruction, processor, bus and retirement models. WHP
preserves guest effects through the existing port bus and device owners.
Interrupt-window state and the proved narrow translation case from
[S3](t595-s3.md) and timer reuse from [S10](t595-s10.md) are private.
No shadow CPU, fallback, new backend type check, cross-provider include
or App shim. X86-NXVM keeps Board identity, service requests and pacing.
The production X86-NXVM change is its version. Test-only model dependencies
were narrowed. Root CMake now derives WHP aggregate membership from
registered targets. Same public object and link convention do not imply
model fidelity. [S9](t595-s9.md) qualifies the seven policy dimensions.

## Release chain

| Owner | Commit | Files | Checked products |
| --- | --- | ---: | --- |
| Shared | c99b1e8ad | 0 | WHP source, private timer lifetime and regression |
| MyNES | 1502681ff | 2 | 0044 Soft x86 and x64 |
| MyRaidenII | 4b3f2b303 | 2 | 0007 Soft x86 and x64 |
| NXVM | 01864050d | 15 | Six PC Soft pairs at 0595 and three x64 WHP links |

No production, test, release, root CMake or cmake tree delta after
01864050d through final verification. Rechecked each path against the
owner commit, HEAD, local bytes and origin/master. Checked SHA-256, PE
signature, machine width, Console subsystem, native import presence on
the three expected files only, revision, product banner and adjacent INI
hashes. The inventory names each file and owner. The PC set includes
My5160, My5170 and MyDeskPro386 as Soft-only receivers in this matrix.
Only default NXVM, MyOB300 and MyPC110 DSTN receive WHP.

Both Release graphs used the cached core-pgo-s171-poll3 configuration
with two profile-use flags per width. Specialized gates include static,
negative and strict direct compilation, 544/519 and zero deferred.
Independent x64 Base/Soft/WHP/X86-NXVM 10/193/9/222, x86 Base/Soft/
X86-NXVM 10/193/222. The latter component uses its independent media
builds. Linked the same x64 consumer object on both providers and ran
the x86 Soft object, each width referencing 154 Core operations.
Complete repository units 736/730 and native x64 integration 62.
No disabled, skipped or failed suite cases. Recomputed 1061 hashes in
16 manifests. P57 0a3df3fc1 exact on src and test for lib, emulator,
x86-debug and x86-ibmpc. No duplicate implementation around these trees.

## Decision and residual limits

Accept the measured WHP improvements and the release audit. The old
timer and final verification commitments are discharged by S10 and S13.
The measured limits below constrain any future performance claim.

- The S11 scalar VP interval was 43.75 of 49.52 ms on observed D and
  MMIO 52.38 of 65.64 ms. Those include transitions. No proof of a
  minimum hardware time. Preserving genuine device transactions rules
  out replacing firmware loops. A different workload needs fresh evidence.
- The S10 additional expiry tests still overshot by about 14.8 ms at
  500 us. S12 found active prompt execution and dense deadlines under
  HLT. More precise wakeups and less idle CPU need separate trials with
  unchanged IRQ, DMA, PC110 and control observations.
- S12 first-pause queue observations and S5 pre-render tails remain
  directional evidence only. Row-zero differences recur on both WHP
  generations. The missing cause blocks claims of deterministic output
  on every attempt. Preserve the failure alongside the exact retry.
- No admission of a new App, wide physical address space, linear display,
  device queue or further performance policy. The independent MyOB300
  Soft first DIR criterion remains unmet. Follow the
  [residual register](../../states/TODO.md) for bounded follow-ups.
