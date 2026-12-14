# M5 T594 S169 shared port routing

P7 through P12 extend the [native exit checkpoint](t594-s169-hardware.md).
S169 stays open. [Receipts](t594-s169-ports.json) include commands, log and
JUnit digests, PE identities, the checked source revision, diagnostic
hashes and per-function control-flow counts.

## Routing review

Base owns the opaque port table, provider chains, wired-OR reads and
explicit byte-lane banks. Both registration forms save the bucket heads
once and use the same rollback on error. Failed batches preserve earlier
owners. The former sticky registration result had no production reader.
The only allocation added on the normal path is one map at Machine creation.
Reset clears the transfer latch without disconnecting devices.

Soft owns the latch, transaction admission, trace and elapsed tick.
Stopped control, firmware and Debug share byte access and failed-write
restoration. Preserve the CPU's distinct transaction order and operand
width. The hardware integration test connects the real native port
callbacks to the same Base map. No Base or WHP dependency on Soft.

Moved allocation failure, collision, width, zero-tick and wired-OR
coverage next to the map. Soft retains Machine lifecycle, registration
and RAM ownership checks. Updated the aggregate target and controller
gates to follow the production and test owners.

Compared to 24c34dcde, GCC 16.1.0 C11 -O3 with runtime trace off,
counting CFG edges minus nodes plus two per source function including
entry and exit, across cpu_bus, debug, port_interface, machine_firmware,
machine and port (now port_map), gives 146 functions / 839 summed
complexity before and 147 / 820 after. Port read falls from 20 to 15.
A lexical count excluding comments and strings (if, case, for, while,
ternary and short-circuit operators) falls from 767 to 737 across those
same units, with 332 to 321 return statements. The two port units alone
go from 119 to 93 decision sites and 58 to 47 returns.
This measures control flow only. The large software execution loop
remains outside this change.

## Hardware experiments

These are disposable native CPU prototypes using real board callbacks,
private build-only adapters, simplified clocks and external overlay
media. They do not qualify a product or provide comparable elapsed times.
No firmware edits, guest IP changes or software instruction fallback.

- MyOB300 stopped on an attempted stack write at FE146h. Populating
  F0000h through F7FFFh once from the board changed the failure to FE150h.
  Resampling this range between the first 100 exits saw five changes
  following indexed card writes. Following the changes advanced POST
  from 00h through 05h into A0000h accesses, with 55,000 exits observed.
  A second diagnostic marked only old and new card banks on changed
  register writes and refreshed the affected boot pages. It reproduced
  the same five deltas, reached POST 06h, then entered E000 video firmware
  and PIT accesses within 180,000 exits. The existing card register write
  only reindexes ranges on enabled/page changes. A bank can change bytes
  without a range change. No App source in the repository was modified.
- MyPC110 initially repeated PIC reads at F000:EB27. Intercepting
  invalid opcode, general protection and debug exceptions exposed #UD
  at C000:0003 on exit 925. Sampling C0000h through C7FFFh on exits
  1 and 900 showed FF FF FF FF then 55 AA 60 EB at the start. With
  the refreshed bytes it ran video firmware through PIT I/O at C000:5E1B
  and nearby addresses. The two sample points are diagnostic only.
- MyDeskPro386 advanced past three descriptor writes into read-only
  memory using a disposable single-step page. Direct upper RAM alone
  produced 203 errors at 030000h and FA0000h. Including the selected
  FA0000h alias still produced errors at 020000h and FA0000h.
  Neither the alias alone nor the experimental step establishes correct
  parity, debug semantics or address decoding.

The next memory work must invalidate affected mappings at their real
ownership changes, respect side effects, write observers, parity and
address masks, and keep devices on the existing timeline. Do not ship
per-exit rescans, fixed exit counts or a writable ROM. Default DOS,
the XT and AT results remain as recorded at the previous checkpoint.
None of the six WHP release or comparison gates is closed by these probes.

## Deadline investigation

A second scratch trial charged measured native run intervals with
fractional carry instead of a fixed cost per I/O exit. It still used a
diagnostic kick and simplified HLT time. This is neither a deterministic
clock nor a release speed result. MyOB300 reached POST 0Eh and disabled
A20 again. Removing the upper RAM mapping on that transition and
aliasing the ROM while leaving device accesses trapped advanced to
POST 1Ah and repeated 64h reads at F000:B969. It stopped at the
1,800-kick budget, without a Windows acceptance result.

MyPC110 issued an asserted SMI after video initialization. The probe
explicitly stopped there (74) instead of dropping it. Microsoft's
[interrupt request types](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvrequestinterrupt)
do not include SMI. Preserve the board's SMRAM selection, save image
and return semantics when designing this boundary. Do not inject NMI
as a substitute. This finding does not establish that SMM is impossible.

## Verification

Standalone Base builds ran all seven cases per width and standalone Soft
ran seven selected cases per width. Focused aggregate coverage passed
14 x64 (including native WHP) and 13 x86. Cached build and specialized
gates passed. The strict compile matrix retained 495 of 495 rows per width. Full unit suites passed 725 x64 and 724 x86. The x64
integration run passed 49, including real WHP. No skipped cases.
The focused and standalone cases overlap the aggregate suites.
No x86 integration or performance comparison. All 16 software PE
architectures and deployed SHA-256 values match the publisher. The
non-EXE asset inventory and reference DOS floppy hash stayed unchanged.

Compared to 24c34dcde, counting moves as deletion and addition and
including manifests, excluding binaries and evidence records:

- Shared production and root build, 16 paths, +410 / -544, net -134.
- Shared tests, 13 paths, +466 / -412, net +54.
- NXVM build checks, 3 paths, +3 / -3, net +0.
