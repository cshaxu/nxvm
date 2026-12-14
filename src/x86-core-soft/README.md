# Shared X86 Core Software Executor

Standalone CMake projects are `shared-x86-core-soft` (source) and `shared-test-x86-core-soft` (tests).

CPU, FPU and neutral execution mechanisms, with no PC motherboard, firmware
selection, media or host-product policy. `cpu` owns architectural state, decoding, execution, exceptions, bus
requests and timing selection; `fpu` owns its existing partial x87 implementation.
Base owns processor configuration, profile names and copied observations.
Machine consumers use these without software CPU or FPU execution headers.
The software CPU also consumes the FPU and the portable Base port contract.
Port transfer preserves the requested width. Successful reads write back
the operand before completion. Failed transfers are never replayed.
Selecting `X86_FPU_PROFILE_NONE` does not install a guest
coprocessor. The public Machine API lives in `x86-core-base/machine`.
CPU and FPU execution interfaces remain specific to this package.

The 486SX absent-FPU ESC path uses an explicit L2 compatibility model when
CR0.EM/TS are clear: register commands have no numeric effect, FNSTSW AX
reports ones, and valid memory forms retain protection checks with Intel-like
all-ones stores. Environment/save lengths follow operand size. This models
firmware detection without adding an FPU; undocumented bus values are not
claimed silicon-exact. EM/TS still cause #NM, WAIT retains its own predicate,
and earlier CPU/FPU personalities are unchanged.

80386, AM386SXLV and 486 paging use one CPU-owned, 32-entry translation
cache. Cached permissions and first-write Dirty publication use the ordinary
page walker; MOV CR3, paging transitions, reset and SMM retain explicit
invalidation. A 386 task switch retains translations only for the same CR3.
Preview borrows the live cache read-only. TR6/TR7 access that same owner, with
486-specific fields kept separate. GDT/IDT bases use linear translation.
AMD family applicability and unsourced replacement choices are L2, not a
new silicon-exact cycle or replacement claim.

This package depends on Lib Types and X86 Core Base. CPU may consume FPU's
public interface; FPU does not depend on CPU. Machine consumes their public
contracts and owns the single guest timeline, bus transactions,
map admission, cache invalidation, bounded execution, lifecycle and copied observation. CPU/FPU never
depend on Machine. All existing CPU families, timing
tables, grade restrictions and narrow instruction-file warning exceptions are
preserved. Extraction does not qualify a new CPU or open production admission.

PC wiring, device order, A20 policy and Boolean pin adaptation belong to the
consuming board. Machine receives explicit construction values, address decode
and bounded attachment callbacks; it has no PC default, second host worker or
compatibility Core path. Immutable ROM mapping is a byte/route mechanism, not
a BIOS implementation or a firmware selection policy.

The existing memory route resolver admits CPU-only physical overlays; DMA
retains ordinary memory decoding. A board-owned decode transition may invalidate
the affected CPU cache/prefetch view without advancing time. This is distinct
from a snooped memory write and does not honor the write-snoop disable bit.

Production targets are `x86-core-soft-cpu`, `x86-core-soft-fpu` and `x86-core-machine`.
`x86-core-machine-observable` is the same execution source built with existing
trace observation enabled for owner tests. `x86-core-soft-verify` checks
this source package only. The matching test package owns its direct CPU/FPU/Machine
tests, decoder programs and boundary checks. Repository qualification against
original timing ledgers remains an outer consumer, not a standalone dependency.
