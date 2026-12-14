# T594 S169 Machine contract audit after P74

Baseline f2073e7b1. P75 and P76 implement the Windows Machine and Board
boundary. P77 through P79 refresh the software pairs. P80 records the
[Windows receipts](t594-s169-contract.json). Product qualification and
complete publication remain open.

## Contract and ownership

Base checks the structural configuration before allocation. Eight concrete CPU
models cross four FPU selections. The Board resolves DEFAULT (80386 in the
generic Board constructor) before Core admission. Base rejects an unresolved
default for modeled execution. The matrix below describes input validity only. A legal pair does
not prove hardware equivalence or physical timing qualification.

| CPU | Structurally legal FPU | Physical axis allowed | WHP qualification |
| --- | --- | --- | --- |
| 8086, 8088, 80186, 80286, 80386 | None, 8087, 80287, 80387 | Yes | Pending for each |
| 80486SX | None | Yes | Pending |
| V30 | None | No | Pending including non-x86 extensions |
| Am386SXLV | None, 8087, 80287, 80387 | No | Pending |

A physical retirement contract requires a verified physical time axis.
Qualification entries must be present and fit the fixed capacity. The Machine
construction record adds a trailing required-capabilities mask. Rebuild every
consumer. Existing designated initializers request no additional capabilities.
Soft advertises instruction budgets and retirement observation. WHP advertises
host service accounting. These flags describe implementation mechanisms only.
Both implementations reject unsupported requirements with a cleared output.
The native path requires an explicit HOST_SERVICE time contract, its capability
bit and a nominal time axis. Both unused model fields must be zero. This
requests the host ISA and FPU. It cannot select a historical model or an
absent FPU. No production App requests this contract. Model queries, instruction
budgets, retirement observation, historical CPU diagnostics, register patching
and unimplemented power inputs reject with LIB_STATUS_UNSUPPORTED. A request
for an exact historical processor still fails on WHP before VP acquisition.

Base owns the private Machine layout, attachment lifetime, mapped memory,
ports, transaction phases, scheduler, trace and debug validation. The
selected runtime compiles the shared sources under its own trace policy.
The opaque processor context has one definition per implementation. Soft
keeps its CPU, FPU, WAIT, bus and prefetch operations. WHP dispatches through
the same map and preserves port transaction ownership until writeback.
Service intervals use an independent host kick of at most 1 ms. The elapsed
guest ticks come from measured VP service at the selected nominal rate.
Scheduling and completion can overrun a kick. No instruction count or
physical timing qualification follows from this measurement.

Only the owner enters or releases the VP. A concurrent stop sets an atomic
flag. The service timer requests a VP exit, and the owner checks the flag
between entries. Join the run owner before destruction. Cold reset releases
the old partition before reusing backing. A failed destroy retains the
owner for retry. Device finalization runs once after processor quiescence.
Reset and finalization callbacks reject recursive reset and destruction.
Both runtimes reject stop requests inside firmware callbacks. The native
test waits for guest progress before stopping a compute loop from another
thread, joins the owner, checks the stopped state and restarts. On a failed
VP run, state, register and code base queries reject stale values. Soft can
still report fault state from its processor.

Base now owns firmware phases, scoped memory and port access, first reset
error and ROM rollback. The Machine supplies byte port operations and borrows
its own map throughout binding. Keep one allocation per Machine that attempts
binding, even after failed configuration, so expired callbacks can reject calls.
The owner detaches its binding before device finalization and releases it
after the last finalizer. The callback receives a different opaque type.

## Link inventory

Generate one C11 consumer from the public declarations under
`src/x86-core-base/machine`. Take typed volatile function addresses and check
them at run time. The consumer references low-level map and clock operations
as well as the Board-facing API. Count distinct names in that object against
external text symbols from the standalone x64 archives with GNU nm.
The WHP-only executor operations live outside this Machine header set.

| Header group | Operations | Initially absent | Still absent |
| --- | ---: | ---: | ---: |
| Clock, memory map, port map | 49 | 0 | 0 |
| Firmware bus and firmware | 12 | 1 | 0 |
| Machine | 39 | 37 | 0 |
| Memory | 19 | 18 | 0 |
| Port and ROM | 10 | 10 | 0 |
| Attachment and entry plan | 2 | 2 | 0 |
| Debug, retirement observation and trace | 23 | 23 | 0 |
| Total | 154 | 91 | 0 |

Base supplies 62 operations. The two selected libraries each supply the
same remaining 92 public operations.
Public behavior must be demonstrated for supported requests. Unsupported
requests must reject before guest side effects.

Production C source references include X86-NXVM, DeskPro386, MyOB300, MyPC110
and MyRaidenII. Other PC consumers inherit the boundary through X86-NXVM.
The direct destruction audit finds 15 sites in Board construction, one in
Machine plan, one in Machine session, two in MyRaidenII, two Soft failure
paths and one WHP allocation failure path. Core destroy now returns status.
Machine storage, PC session and
product composition propagate a failed release before dropping provider
contexts. Retrying a session destruction skips stop signaling. Configuration
save is not repeated after a successful save. Construction failure paths
require infallible pre-run teardown. Defer fallible VP acquisition until
execution. MyRaidenII hardware teardown remains open.
The software tests reject destruction during an active firmware
callback and verify that Board, media and profile survive until final release.

## Similar-issue sweep

The original WHP link missed 91 operations. A void destroy could also let
callers discard backing still mapped by a retained VP. Search from the
repository root with ripgrep, including new worktree files.

```text
rg -l 'x86_core_machine_destroy\(|x86_core_machine_run\(|x86_core_machine_request_stop\(|x86_core_machine_get_cpu_state\(' src test cmake docs
rg -l 'x86_core_machine_[a-z_]+\(' src -g '*.c'
rg -n 'x86_core_machine_destroy\(|x86_core_machine_run\(|x86_core_machine_request_stop\(' src -g '*.c'
rg -n 'x86_core_machine_get_cpu_state|debug_get_code_base|debug_read_register' src/x86-core-whp src/x86-core-base/machine -g '*.c'
```

The first search covers callers and regression checks. The production
inventory above excludes tests, build rules and historical records from
ownership counts. The two debug execution calls dispatch to the selected
runtime. The PC session runner and MyRaidenII driver retain their modeled
requirements. Both request cancellation before releasing the run owner.
DeskPro386, MyOB300 and MyPC110 have no direct destroy or run sites.
MyRaidenII construction cannot acquire a VP. Its normal software teardown
has no fallible native resource. S173 must propagate failed release before
enabling a hardware driver. The new symbol and PE checks cover both links.
The cleanup test verifies that a failed run cannot publish stale registers
and that a retained partition delays finalization until successful retry.

## Focused verification procedure

- Build the standalone Base and Soft tests at both widths and WHP on x64.
  Run the generated Machine consumer. Relink the same object with a copy of
  the Machine archive after renaming the run definition. Require a missing
  run symbol. Compile a copy of the implementation with a void run return
  type and require a declaration conflict. Pass a borrowed firmware callback
  context to binding destruction and require a type error.
- Exercise real-mode MMIO through the native VP including a ROM store,
  a split word, segment restoration and FS:FFFF at physical 10FFEFh.
- Build the standalone X86-NXVM tests. Inspect Ninja link commands for
  direct read-only media, frame and mouse conversion. They must omit Board
  and Core. The provider fixture dispatches through the Board registry and
  declares this dependency directly. The keyboard fixture exercises PIC.
- Verify ROM rollback, nested firmware rejection, expired access, retry and
  the two owner checks for firmware capabilities and controller authority.
- Recheck the P57 eight-tree diff before delivery. Retain all product gates
  and the six comparisons in the active task.

## Verification results

The initial x64 link failed on 91 operations. After extraction, GNU nm and
an actual relink of the same consumer object show no missing public operation.
The shared test covers admission, conflicting routes, attachment publication,
freeze, byte dispatch, A20, reset and finalization. Both native and modeled
configurations are tested in each binary, including the rejection path.

The cached x64 Release graph linked one copy of the Board object and the
same Board archive separately against each runtime. Both PC probes started
from the high reset alias, enabled A20 through port 92h and reached HLT at
F000:0002. GNU nm found CPU and FPU constructors only in the Soft binaries.
The WHP binaries contained the native executor and imported WinHvPlatform
and WinHvEmulation. The modeled binaries imported neither library.

A separate Machine probe executed one OUT per reset, halted with interrupts
masked and returned zero service on another run without a wake. Three REP
OUTSB callbacks preceded one DMA byte write. A masked IRQ left the VP halted.
NMI and IRQ handlers then changed 5Ah to 5Bh and 5Ch respectively. A first
test assumed IRQ recognition during the same VP entry as NMI. Recognition
is checked again on entry. The final test withdraws the masked IRQ until
the next HLT to make the order independent of host timer exits. The GNU
link-time cleanup test acquired a real VP, injected a failed creation return
with retained ownership and failed the first destruction attempt. The second
attempt released the real partition before device finalization. These are
injected ABI failures. They do not establish every native API failure path.

| Standalone Windows suite | x86 passed | x64 passed |
| --- | ---: | ---: |
| Base | 10 | 10 |
| Soft | 193 | 193 |
| X86-NXVM including Board probe | 222 | 222 |
| WHP including contract and cleanup | n/a | 5 |

Both widths rejected a missing run symbol, a conflicting definition and
destruction through the borrowed firmware type. The three isolated link
commands excluded Board and Core. The first provider fixture link exposed a
registry dependency, corrected at the fixture. Static checks passed for A20,
ROM, HDC ports, D4, DMA Core cycles, FDC DMA, video memory, firmware and
controller authority. The A20 and controller checks now locate validation
in Base. LF, documentation governance and the frozen tree comparison passed.

## Batch review

Against f2073e7b1, counting moved lines on both sides, 106 implementation,
build and test paths gained 4,016 lines and lost 2,458. Soft machine.c fell
from 1,272 to 743 lines and its scheduler from 342 to 82. Base supplies
310 lines of runtime and 348 of scheduling. The native Machine adds 371.
This increases total code and avoids two independently maintained device
timelines. Per service, one owner bounds the VP entry and processes actual
exits. Soft retains instruction and bus work. No speedup is inferred.

Rebuilt both Core PGO profiles with tools/shared/train_core_pgo.cmake.
Ran the cached all-product Windows Release workflow, both build-unit-tests
and verify-current-specialized-gates targets and x64 build-integration-tests.
Updated the registration inventory after the first build rejected new tests.
Both strict matrices passed 494/494. CTest unit passed 735/735 x64 and
730/730 x86. Serial x64 integration passed 52/52. No skips. Both MyRaidenII
startup probes reached 2,000,000 instructions with digest db1f73fa40511ae0
and passed the isolated console lifecycle. All 16 manifests matched 1,051
files. No Linux build, x86 integration or performance comparison.

PE widths, native imports and hashes matched 16 software publications.
The 40 other inputs and P71 MyOB300 preview were unchanged. The preview
does not exercise this revision. None of seven WHP products qualifies yet.
S169 remains open. Preserve the complete 23-file requirement.
