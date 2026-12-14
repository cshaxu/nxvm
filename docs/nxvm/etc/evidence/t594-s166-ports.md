# M5 T594 S166 - One port transaction contract

[Qualification receipts](t594-s166-ports.json). Baseline 7731db91b.
Shared change be1af23fe spans 34 files, +230/-349. The source packages
including build metadata and manifests account for +177/-306. Tests
including manifests account for +53/-43.

## Review

Base owns the pair of callbacks. Both executors pass the context supplied
by the same device owner, the port, byte width, direction and value.
No software CPU header enters WHP. Only the software CPU public interface
takes the new Base header. The software package gate admits that exact
edge and its declared link. An empty port bus is legal in an executor
plan. A half-installed pair is rejected at creation. The isolated V30
refusal fixture always fails before completion.

* Check permission and width before a partial transfer. A split SXLV
  input stages bytes until the operand succeeds. V30 odd-word reads
  expose accepted bytes in order. Preserve buffered 486 string output,
  drain and read preparation. Copy only the selected low-order bytes
  using the existing low-byte-first register representation. Initialize
  the output container so narrow reads cannot transmit stale upper bits.
* A device refusal cancels its own admission and stops the external
  cycle. No caller rolls back an accepted lane or retries. On software
  success, input writeback and SMM restart recording precede completion.
  The software CPU still owns bus waits and retirement. On WHP success
  the VP register update precedes completion. A terminal writeback error
  closes the accepted bus operation and refuses re-entry until reset.
* Byte-only firmware, debug and public Machine requests use the width
  entry with one byte. Wide transfers retain one transaction, including
  explicit byte-lane providers. Locked accesses keep their outer owner.
  Wired-OR and unclaimed port behavior remain at the route owner.
* Removed seven repeated null guards. The common mutable-operation
  predicate rejects null before inspecting firmware state. Preserve
  public argument, width, range, lifecycle and hold checks.
* Interrupt acknowledgement completes under its own transaction before
  consuming the PIC vector. Refresh hold must be resolved before port
  access or acknowledgement. MMIO has distinct address decoding and
  storage effects. Keep both separate from scalar port completion.

The first repository CPU/PIC check still rejected the new header.
Updated the outer gate for the same single declared edge. In a private
copy of its input tree the real checker rejected both the port header
in cpu.c and the executor header in cpu_interface.h. Resumed from the
failed build target without repeating publication.

## Structural verification

GCC 16.1.0 x64, C11, O3, NDEBUG, tracing disabled, no PGO. Recompile
the baseline instruction file with its matching CPU header and the new
file against its own header. Apply the S165 GCC CFG edge and node method.
The four helpers for input, input cycle, output and output cycle scored
14, 12, 11 and 14. Transfer and transfer cycle now score 14 and 12.
Their sum fell from 51 to 26 with the same peak of 14. Including the
unchanged INS and OUTS wrappers gives 90 to 65. The instruction file
lost 97 lines net. These counts do not establish a speedup.

The old GCC profile rejected the changed control flow with a coverage
mismatch. Trained the two architectures independently using the repository
workload in the existing Ninja trees and selected the new counters with
both profile warnings still fatal. No default or build policy change.

## Software equivalence

A temporary x64 GCC O2 harness compiled the two software cores without
PGO. Used 8086, 8088, 80186, 80286, 80386, 80486SX, V30 and Am386SXLV,
at 80h and 81h with native or byte-lane routes. Each guest executed
12288 loops of IN and OUT at byte and word width and additionally
dword width for the three 386/486 profiles. Reads folded address and
guest tick into the accumulator, writes folded width, address and data.
Compared all 32 rows including callback counts, ordered rolling digest,
EAX, stop reason, executed instructions and ticks. Both runs reached
HLT on every case and produced identical tables covering 2261056
instructions, 26345504 guest ticks and 2826240 callbacks per build.
The digest is a regression check, not an exhaustive bus trace. No host
timing comparison was attempted under concurrent publication.

## Native and failure probes

The hardware integration case checks completion order, direction, width,
partial register preservation, failed transfer, non-replay and cancellation.
The software executor fixture covers locked and unlocked transfers and
failure at each byte position. A separate hidden x64 test used a real
IN instruction at 80h. Only the register update inside the private copy
of whp_port returned E_FAIL. The device observed one read, then the
injected failure, then one completion. Run returned IO_ERROR and another
run returned INVALID_STATE with no device calls. No production test hook.

Reused the [S165 private boot method](t594-s165-executor.md) with the
release ROM, overlay DOS disk and provisional timing. Replaced its I/O
adapters with the actual Machine port bus and Machine context. Checked
transaction owner NONE after each successful port exit. The run reached
`A:\>` with 46392 port exits, 384 memory exits and 885 interrupt
injections. The 80 by 25 snapshot retained 16-row glyphs and all font
bytes matched. The observer intentionally stopped at the prompt. No
independent WHP product or performance comparison is claimed.

## Dependency handoff to S167

An include and symbol scan of production outside Core found a single
direct CPU function, profile_name in the NXVM factory. Four public
Machine headers import the CPU header, one imports the FPU header.
Their 20 referenced CPU/FPU data types close over 23 declarations.
A private syntax check hid both software headers, substituted the data
contracts, relevant constants and profile name declaration, and compiled
124 C units from X86 NXVM and App sources excluding MyNES and firmware.
The initial differential check against the unmodified headers isolated
one missing shutdown detail constant. With that value and App configuration
defines supplied, all 124 passed GCC syntax checking. This checks header
isolation only. It does not link any hardware product.

Keep shutdown distinct from HLT at the Machine boundary. The current
runner inspects VCPUINS_EXCEPT_SHUTDOWN. Preserve its value and semantics
when moving the public detail. Test consumers also reference the software
prefetch reservation and metadata and lexeme functions. Keep these tests
paired with their software owners. Do not force WHP to implement software
decoder or prefetch APIs to satisfy those tests.
