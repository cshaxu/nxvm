# Shared CPU value operations

RunOS M1 T20 S3 design for review at 6aef38d9d.
[Decision record](../history/M1-T20-vga-execution.md#s3-reuse-review).
Owner approved S4 after S3. All locations below are repository relative.

## Owner boundary

Applies across T20 S4 through S9 and any successor split or consolidation. ALU mathematics only. No other instruction transfer, including conditions, and no new WHP execution forms. Any extension needs separate owner approval.

Only integer ALU mathematics is approved. No condition evaluation, MOV, string instruction, decimal adjustment, control flow, address calculation, decoding, floating point or device implementation migration. Existing consumers may call shared arithmetic for their existing flag or subtraction calculation only. Separate owner decision before any other instruction family.

## Decision

Extract the common integer value operations into the existing Base
package under src/x86-core-base/cpu. Cover all supported widths, arithmetic, logic, shifts, rotations, bit operations, products and quotients together. One C11 source of truth, two real users.
Keep the authoritative CPU state and all effects in each executor.
A function may take operands and produce bits. It may not fetch data,
interpret a guest pointer, retire an instruction, raise an exception,
mutate CPU state, or choose a model.

A complete instruction includes effects. For example MOV read, AND,
MOV write has two separately observable device operations. Only the
middle calculation is pure. After the read the VP must be resumable at
AND with the actual byte. A pending interrupt can end the grant there.
After an accepted write no fallback may replay it. Pure arithmetic
does not authorize crossing either boundary.

## Dependency and source audit

- src/x86-core-base/CMakeLists.txt builds Base against types. The same
  source list feeds the untrained variant when WHP and PGO coexist.
  X86_CORE_RUNTIME_SOURCES is for stateful Machine compilation in
  each backend. Keep CPU value code out of that list.
- src/x86-core-soft/CMakeLists.txt links the CPU to Base, types and
  privately to Soft FPU. src/x86-core-whp/CMakeLists.txt selects Base
  or Base-untrained and privately links the Windows hypervisor APIs.
  Neither backend needs a new library target, alternate Machine, shared
  register layout, host callback or runtime selection branch.
- Initial candidate is a narrow static inline contract in
  src/x86-core-base/cpu/alu_interface.h using Lib Types only. This
  follows the small value-operation precedent in Base Machine headers.
  No umbrella include, platform types, global state, CPU handle or new
  exported symbols. Keep constant folding visible in non-LTO builds.
  Inspect emitted code before claiming zero call or result-copy cost.
  If substantial shared cold functions become necessary, use cpu/alu.c
  in Base once, with the same contract and training split. Never build
  parallel inline and external algorithms.
- src/x86-core-soft/verify_corpus.cmake lines 18-25 currently reject
  this include. Admit exactly cpu/cpu_instructions.c to this interface.
  Keep other Soft owners out. The repository DAG checker in
  cmake/nxvm/verify_dependency_dag.cmake classifies Base subdirectories
  except machine as Base root and skips general App to component edges.
  Give Base CPU explicit ownership before the root match. Permit only
  Lib Types below it and only Soft CPU and WHP above it. Check this
  restriction before the App exemption, including indirect exposure
  through public headers. Exercise wrong-direction, App, Machine,
  private header and FPU edges as negatives. No broad Base wildcard.
- test/x86-core-soft/cpu/verify_host_arithmetic.cmake reads the Soft
  instruction file alone. Keep that guard and its negative tests.
  Cover moved arithmetic at the new owner with strict C11 builds and
  independent oracles. Extend relevant source checks for the new file
  where applicable, no copied verifier. Update changed src/test package
  manifests and register cpu/alu in test/x86-core-base/CMakeLists.txt.
  Confirm actual registered target names, standalone builds and impact
  propagation. No edits to any of the eight frozen trees.

## Call paths and semantic hazards

Soft locations refer to src/x86-core-soft/cpu/cpu_instructions.c.

| Point | Observed behavior | Boundary |
| --- | --- | --- |
| 9416-9429, 6469, 6292-6319 | DEC dispatch picks operand width. _a_dec stages source one, _kac_arith1 masks operands, records type and result, then calls _kaf_set_flags. GPR writeback is separate. | Keep staging, width legality, partial registers, trace and writeback in Soft. |
| 6321-6366, 6386-6396 | Binary tags 12 and 20 mean a sign-extended byte for 16 and 32 bits. AND clears OF/CF and adds AF to udf. | Normalize before arithmetic. No 12- or 20-bit ALU. Never erase unrelated undefined markers. |
| 6110-6247 | Carry or borrow may need incoming CF. PF uses only the low byte. AF uses operand/result XOR. SF depends on actual width. | Pure calculations accept explicit values. Do not mutate CF before reading carry-in. |
| 7027, 7310, 7359, 8826, 8957, 12649, 12666, 13898, 13965 | Shift, string compare and decimal operations also use the flag machinery. | Do not replace the generic setter globally. Audit remaining callers before deletion. |
| 16058-16165 | V30 emulation DCR inverts AF. 8080 AND derives AF from operand bit 3 and _nec_commit_flags applies its own mask. | Keep these effects in Soft. V30 conditions are not a general x86 condition decoder. |
| 6248 onward and 7494-7814 | Index movement records 486 timing information. Lexeme scanning depends on profile, prefixes, NEC formats and 386 options. | Preserve timing and model checks. Lexeme scan is not a ready-to-use neutral decoder. |
| src/x86-core-whp/store.c 302-359 | decrement_flags is called only on a nonzero count. apply_mask borrows its sign and parity calculation and clears AF. | Replace both calculations. Keep the loop termination test, register synchronization and undefined-bit choice outside Base. |
| src/x86-core-whp/executor.c 819-854 | Mapping refresh and interrupt service precede continuation. Machine receives one transfer at a time. | No hoisting of memory or event checks across turns. No change to deadline, reset, cancellation or DMA. |

## S3 illustrative contract

Illustrative declarations, not a committed ABI.

```c
typedef struct x86_core_alu_result32 {
    lib_u32 value;
    lib_u32 flags;
} x86_core_alu_result32;

static inline x86_core_alu_result32 x86_core_alu_dec32(lib_u32 operand);
static inline x86_core_alu_result32 x86_core_alu_and32(lib_u32 lhs, lib_u32 rhs);
```

Inputs are already evaluated unsigned 32-bit values. Total functions,
no error branch, no CPU pointer and no hidden EFLAGS input. Value is
modulo 2^32. Flags contain **only defined outputs**, all other bits
zero. Contract masks are named constants per operation, not fields
copied per call. Use Base-owned architectural bit positions, with
compile-time agreement against the affected Soft definitions. No
second mutable flags register. Share the low-byte parity and 32-bit
sign/zero calculation once. Use unsigned shifts and unsigned arithmetic.
Do not assume signed overflow or arithmetic right shift.

| Operation | Defined mask | Undefined | Backend merge |
| --- | --- | --- | --- |
| DEC32 | 0x8D4 OF SF ZF AF PF | none | Preserve CF and every bit outside the mask. OF on input 0x80000000. AF on low-nibble borrow. |
| AND32 | 0x8C5 OF SF ZF PF CF | AF 0x10 | CF and OF defined zero. Soft records AF undefined, preserving stored value until its policy acts. WHP clears AF as today. |

Merge defined bits as (old & ~defined) OR flags. Apply undefined
policy separately. A function that returns only a final EFLAGS value
would hide this distinction. For a zero AND result both receive 0x44
in flags. With old AF set Soft keeps that bit and marks it undefined,
while WHP clears it. DEC32(1) yields zero and 0x44. With incoming
CF set, merged arithmetic bits are 0x45. DEC32(0) yields 0xffffffff
and 0x94. DEC32(0x80000000) yields 0x7fffffff and 0x814.
Never generalize WHP's nonzero-only shortcut to Soft.

### Migration rules

1. Keep Soft's single width decision. Replace the selected 32-bit
   operation inside its existing path, including AND with sign-extended
   immediate. Preserve type, bit, opr1, opr2, result, udf, fault and
   writeback order. Do not dispatch twice, recompute flags through
   _kaf_set_flags or leave the old 32-bit expression active. Prefer
   typed code over extending macro argument lists. Share leaf flag
   calculations with remaining callers where they are identical.
   No partial family at exit.
2. In WHP replace decrement_flags and the arithmetic portion of
   apply_mask, not their handoff rules. Preserve the zero-count
   hardware exit. INC preserves CF. The bounded positive ADD currently
   cannot wrap within the proven page and sets carry to zero before
   DEC. Do not compute overwritten flags just to call a shared helper.
   Preserve transient read data, stack writes, RIP, low-byte merge and
   translation checks. A changed page or code snapshot discards the
   grant before effects. Keep a failed post-effect commit terminal.
3. MOV is primarily addressing and effects. JNZ here uses a proven
   nonzero count. No standalone MOV, JNZ, generic opcode dispatcher,
   vtable or decoder for these two clients. No new CPU model or
   capability. Implement all applicable widths including explicit carry, borrow and count inputs.
   Keep exception priority, stack, MMU, prefetch, timing, interrupt
   state, REP, device transactions and x87 outside this contract.
4. If later traces justify common decode, assess a separate bounded
   byte reader for shared fields only. Preserve short-input versus
   unsupported outcomes without speculative fetch. Soft owns model
   legality. WHP owns proof against translated bytes. Establish
   equivalence and a profitable workload first. No decoder now.

## S4 delivery

Single delivery for shared flags, scalar operations, shifts and bits, multiply and divide and backend migration. Keep widths explicit. Results include values and flag effects or explicit range status. Model count normalization, undefined flags, faults and retirement remain local. Cover all retained profiles and real consumers before closure. P order
is provisional. Preserve separate owner deliveries even if that exceeds
the usual P budget. No re-opening S1 or S2.

| Step | Change and owner | Required evidence |
| --- | --- | --- |
| Admission | RunOS scope and actual affected products | Record baseline, forms, all impacted packages and tool changes. No unrelated integrations. |
| Shared contract and consumers | Base unit, Soft and WHP call sites, include and checker changes, manifests | Both consumers land with the common definition. No duplicate path. Pure tests below and existing owner tests. |
| Receiver deliveries | Separate commits by actual product owner | Verify emitted variants, exact hashes, same consumer object link parity and runnable RunOS preview. |
| Exit | RunOS evidence and eight-gate review | Record graph selection, coverage, complexity, timing, failures, release and remote. Stop on regressions. |

### Verification matrix

- Base unit test/x86-core-base/cpu/alu_smoke.c. Independent low-byte
  parity oracle, all byte pairs for AND with upper-bit partitions,
  zero, signed boundaries, carry preservation at the consumer, nibble
  transitions and unrelated flags. Check mask exclusions explicitly.
  Test value operations without a Machine or Windows. Do not reuse
  production formulas as expected values or duplicate complete guests.
- Soft existing cpu_legacy_alu, cpu_direct_flags, cpu_eflags_local,
  cpu_v30_alu and cpu_v30_flags plus relevant 386/486, timing and
  exception coverage. Preserve existing vectors. Add only missing
  real instruction cases for sign-extended immediates, partial register
  writes, incoming CF, undefined AF, 8080 adjustments, memory failure
  and retirement. Keep all accepted model and x87 behavior.
- WHP store unit and RunOS guest. Verify count one, changed flags,
  cut between read and AND, spill and reload, stale code and page,
  post-effect failure and handoff. Reuse the T20 evidence method for
  ordered bus and pixels, faults, IRQ/NMI at operand 19 and actual
  SP2 overlay login. No other App integrations during RunOS tasks.
- Use automated affected scope. Assume broad propagation for Base and
  repository checker edits until proven narrower. Preserve standalone
  and aggregate contracts, Windows x86/x64 where supported, WHP x64,
  strict warnings, PGO and untrained variants, pin checks and all
  required release owners. No blanket unverified receipt reuse.
- Before merging, count changed functions and helpers with the S2
  decision method. Report path total and peak, not just local scores.
  Inspect x86 and x64 generated code for an extra width switch, call,
  hidden struct return, spills or duplicate flag work. Compare matched
  S2 clocks and exits (indexed 22.866 ms for 1744 operands, 568 exits),
  Soft throughput and timing, and actual boot separately. Reject any
  semantic mismatch, new reverse edge or unexplained slowdown. Do not
  promise fewer exits from factoring arithmetic. Reuse historical
  results only for identical work, no independent warmup or old build.

## Delivered contract

S4 combines all proposed ALU steps in one migration. S3 file offsets
and candidate signatures above describe the pre-migration audit.
Within src/x86-core-base/cpu, alu_interface.h owns the width mask,
SZP, arithmetic with carry or borrow, steps and logic. shift_interface.h
owns effective-count shifts, rotates, double shifts, scans and selected
bit math. wide_interface.h owns signed and unsigned multiply and
divide. Inputs are narrowed raw bits. A value and defined flag bits
travel together in x86_alu_result. The caller selects the affected
mask and handles undefined bits. Products carry overflow. Division
reports validity before the caller commits either result.

Only Soft cpu_instructions.c and WHP store.c consume these headers
outside Base in production. Soft keeps operand tags, model count
rules, exceptions, trace and retirement. Existing string comparisons
consume subtraction math and decimal adjustments consume SZP only.
Neither instruction family moved. WHP uses the same 32-bit DEC and
AND math at existing handoff points. No new execution forms, condition
evaluation, decoder or Machine surface. These limits bind the entire
T20 continuation. Other instruction families require separate owner
approval. See [acceptance](../history/M1-T20-vga-execution.md#s4-acceptance).

## S5 post-ALU inventory

Design review at 5c4f117d4. Each row below is a separate owner
decision. None is approved for implementation. S4 delivered integer
ALU math. Its approval does not cover a decoder, a new VP execution
form or another instruction family. The table enumerates reusable
computations in the current corpus, not unimplemented ISA extensions.

### Cross-backend opportunities

Production paths below are relative to src. Soft refers to
x86-core-soft/cpu/cpu_instructions.c, Store to x86-core-whp/store.c.
Use Base CPU for arithmetic on architectural values. Reuse an existing
format owner where one exists. Require two concrete consumers with the
same semantics and a measurable benefit or a demonstrated consistency
risk. Replace the old expressions together. Keep constant operands
visible to the compiler. Do not create an API for every expression.

| Decision | Pure part and evidence | Boundary and acceptance |
| --- | --- | --- |
| A. Effective offsets | Soft _d_modrm_ea and XLAT. Store prove_spill and begin_store repeat signed displacement and indexed offset arithmetic. Combine already selected base, index, scale and displacement modulo address size. | First practical candidate. Keep ModRM/SIB fetch, default segment, register choice, segment checks, LEA writeback, VGA eligibility and page proof local. Test disp8 extremes, missing terms, 16/32 wrap, SIB scales and both sides of a page. |
| B. Legacy page geometry | Soft cpu.h _GetLinear_Dir and companion fields, Store prove. Compute only non-PAE directory and table entry offsets and 4 KiB frame/offset composition. | Keep CR3 legality, PSE support, A/D, access rights, TLB, faults, WHvTranslateGva and invalidation local. Test first and last entries, neighboring pages, changed mappings. Never equate hardware proof with a Soft walk. |
| C. SX image fields | Soft _smm_save_segment and _smm_restore_segment and x86-core-whp/sx.c both encode attributes, base and limit at offsets 0, -4 and -8. | Extend existing x86-core-base/sx_image_interface.h only for identical fields. This is format reuse outside CPU math. Preserve VP-only bits, table registers, Soft descriptor representation, SMI transfer order and restart. Test byte equality, hidden bits and interrupted transfer. |

### Candidates requiring a real second caller

| Decision | Pure calculation | Why conditional and what to prove |
| --- | --- | --- |
| D. Value conversion | MOVSX, MOVZX, CBW/CWDE, CWD/CDQ, immediate extension and BSWAP. Reuse existing x86_alu_signed where its input contract fits. | Store uses native narrow registers, not general MOV emulation. Test sign edges, high halves and upper-bit preservation. Avoid wrappers for casts. |
| E. Register slices | Extract or merge AL/AH/AX/EAX value lanes for MOV, XCHG and wider transformations. | Soft _WriteGPR tracks 486SX writes. Store transfer writes Reg8 directly. Only share if actual bit manipulation replaces duplicate code. Test aliases and untouched lanes. |
| F. Conditions | Evaluate the 16 x86 predicates on OF, CF, ZF, SF, PF. | Soft X86_CORE_CPU_CONDITIONS already covers short and near Jcc and SETcc. Store advance_loop tests count directly. Require a second genuine condition user. Test all 512 combinations and inspect constant folding. |
| G. Relative control | Relative target truncation and LOOP variants, JCXZ/JECXZ predicates with independent counter and IP sizes. | Soft _e_jcc and _e_loopcc, Store only known IP positions. Separate wrap from CS limits, prefetch, fault and taken timing. Test counter zero, wrap and mixed sizes. |
| H. String progression | DF-selected SI/DI deltas, count and REPE/REPNE continuation for MOVS, STOS, LODS, CMPS, SCAS, INS and OUTS. | Soft _kas_move_index and string retirement. Store stride is a proven loop, not REP. Test both directions, zero count, address wrap, fault between operands and interrupt after each committed element. |
| I. Bit-string addressing | Soft _d_bit_rmimm and BT/BTS/BTR/BTC forms. Split signed memory bit index into element displacement and in-word position. | ALU bit operations already shared. Keep immediate and register semantics distinct. Test negative indices, word edges, wrap and fault order. |
| J. Stack offsets | SP/ESP adjustment and frame offsets for PUSH/POP, CALL/RET, ENTER/LEAVE. | No general stack engine in Store. A spill is not PUSH. Exercise mixed operand/stack sizes, pre/post update, alias and failed access. |
| K. Status images | LAHF/SAHF packing, SALC carry expansion and defined arithmetic flag selection. | Single-bit changes rarely justify a helper. Keep PUSHF/POPF, IRET privilege and VM86 rules local. Exhaust masks and preserved flags. |

### Soft-only inventory

Keep the following under the present owner. Reconsider each separately
only with new consumers and separate approval. These calculations have
no current WHP acceleration requirement.

| Decision | Candidate | Local constraints |
| --- | --- | --- |
| L. Decimal adjustment | DAA/DAS, AAA/AAS, AAM/AAD value and flag equations. | Check every AL, AF/CF, AX carries, arbitrary bases and zero-base fault. Preserve undefined bits and model writes. |
| M. Range and selection | BOUND signed limits, ARPL RPL adjustment and equality choice in CMPXCHG. | Test equality, signed endpoints, unchanged destination and failed writes. XADD and CMPXCHG already consume ALU math. No shared atomic or lock path. |
| N. Descriptor fields | Selector splitting, descriptor bit packing, base and expanded limit extraction, LAR/LSL fields. | Keep gate legality, privilege, accessed/busy writes, table access and fault priority local. Check expand-down and granularity edges. |
| O. NEC extensions | NEC_BIT_NIBBLE, NEC_BIT_FIELD and NEC_PACKED_BCD digit and field math. | Test odd lengths, invalid digits, spans and aliases. No generic x86 rule for unspecified NEC results. |
| P. 8080 emulation | NEC_EMULATION flag conversion, nibble carry, pair arithmetic and predicates. | x86_core_cpu_emulation_condition already serves execution and cpu_timing.c. Distinct flag encoding. Preserve V30 mode and cycle rules. |
| Q. x87 | x86-core-soft/fpu/fpu.c m32 conversion, significand operations and rounding where implemented. | Separate numerical domain. Keep stack, precision, status, exceptional values and timing in FPU. A future second numerical user requires its own design. |

### Exclusions and delivery rule

No common interpreter, state mirror, decoder or general dispatch.
ModRM/SIB and prefix field extraction would be a separate decode review.
Neither executor should fetch bytes for the other. Do not move MOV or
branch execution, timing, prefetch, debug traps, interrupt delivery,
I/O, DMA, exception arbitration, model identity, control registers,
management transitions or page walks. No generic function for trivial
assignment, a single mask, NOP or exchanges without a calculation.

For each approved unit require an actual second caller, independent
value vectors, consumer equivalence including side effects, historical
timing, generated code and a matched workload. Reject an extra branch
or copy without measured benefit. The S4 exit count did not change.
Sharing more expressions alone does not reduce VM exits.

## S6 delivered groups

The owner superseded the S5 decision hold for Data, Address, Control
and String only. S6 consolidated the four groups before one RunOS
delivery. Earlier audit descriptions refer to the code at that time.

- Data covers signed and unsigned fields, high sign, byte reversal
  and SAHF, LAHF and SALC values. Wide multiply shares the conversion.
  Native register aliases already preserve lanes. Keep them and the
  486SX destination observer local.
- Address computes offsets, scaled indices, stack wrap, bit-string
  location and legacy page geometry. WHP and Soft use the same page
  calculations. Validation, A/D, translation, faults, access order
  and writes remain local.
- Control evaluates the 16 x86 predicates, relative targets and LOOP
  family including zero-count branches. Execution and timing now use
  one definition with distinct current and saved inputs. Target checks
  precede count commit. WHP's existing proven DEC branch stays bounded.
- String shares DF index math, remaining count and repeat predicates.
  Memory and port strings use direct transfers with one retirement rule.
  Check transfer completion before decrement. NEC carry predicates
  remain in Soft. No new instruction support or VP grants.

All are inline value functions in x86-core-base/cpu. Only control
is also directly admitted for Soft cpu_timing_model.c. S5 C and
L through Q remain outside the migration. No timing tables, decoder,
new execution mode or Machine ABI changes.
See [S6 delivery](../history/M1-T20-vga-execution.md#s6-acceptance).

## S7 bounded instruction execution

Separate owner approval extends S6 to shared decode and the WHP
continuation only. No migration of decimal, NEC, 8080, system or FPU
instructions. The CPU image, fetch, exception and timing paths stay local.

- Base cpu/decode_interface.h decodes register fields, addressing headers,
  SIB, base/index/scale, displacement size and effective offset. Soft
  preview and WHP consume bounded headers. Soft execution fetches each
  component through the original CS path and reuses address decoding,
  including the 486SX timing inputs. The 386 register-only quirk stays
  with the caller. No shared opcode policy or global context.
- WHP store.c treats native exit bytes as hints. Restrict entry to a
  protected flat 32-bit supervisor VP with proven ordinary paging,
  established access bits, no active debug or interrupt barrier and
  a stable memory map. Give specialized byte loops priority. Admit
  port strings with REP and adjacent DX transfers only where repeated
  input timing observation is disabled. Do not speculate on port reads.
- scalar.c interprets live bytes within a single proven code page using
  Base Data, Address, ALU, Shift, Control and String. It handles scalar
  MOV, LEA, register integer operations, shifts by one, INC/DEC, short
  branches, LOOP, selected MOVS/STOS/LODS, DX I/O and INS/OUTS.
  This is a bounded subset. Other modes, memory arithmetic, segment
  overrides and unproven effects return to the VP.
- Up to 16 instructions per attempt, at most one device operand and
  63 additional transfers per native grant. Tentative GPRs and plain
  RAM reads can be discarded until the first effect. No RAM destination
  except a proven INS buffer or the existing specialized stack spill.
  Re-read code and data, check saved walks, retain separate read/write
  translations, commit RIP, count, indices and flags at each transfer.
  End port ownership once even on terminal writeback failure.
  Machine regains control between transfers for arbitration.

See [S7 delivery](../history/M1-T20-vga-execution.md#s7-acceptance).

## S8 common instruction layout and execution

S8 supersedes S7's decode and RAM limits. The common CPU header now
owns the primary and 0F structural map for the supported legacy x86
instruction set. Both Soft instruction preview and WHP consume the
same instruction head and operand body. The head accounts for prefix
order, register sizes, escape, repetition, segment and locking. The
body accounts for ModR/M, SIB, displacement, immediate offsets and
component count within 15 bytes. Live Soft fetch uses the same prefix
and effective address rules. It retains model validity, NEC extension
formats, the 386 CR exception, fault order, data references and timing.
No speculative buffer fetch added to Soft.

WHP uses the shared descriptor with a bounded execution policy. It
consumes the complete Base computation library. Division overflow and
zero divide return to hardware. The VP keeps responsibility for mode
changes, exceptions, stack control, unsupported forms and undefined
encodings. Private register work may precede at most one device operand.
An accepted device operation is never replayed. Read and write paths
deliver the address of the actual operand. Comparison strings apply
their flags and repetition condition after reading the value.

In protected flat paging only one plain RAM update may precede the
device operand. Require established paging A/D, a verified translation,
writable original backing, no parity, code alias or conflicting page
walk. Real mode uses conventional segments within the low MiB and
bounded offsets, with up to two disjoint RAM updates. A read of the
same word observes the pending value. Partial overlaps, unsupported
instructions and failed translations discard all tentative work.
Commit pending RAM in order immediately before the device transfer.
At T20 S8 the previous 16 instruction and 63 transfer ceilings remained.
See [T21 S2](#t21-s2-transfer-boundary) and the [T24 revision](#t24-s11-continuation-cost).

See [evidence](../history/M1-T20-vga-execution.md#s8-acceptance).

## T21 S2 transfer boundary

At T21 a protected flat supervisor scalar grant could follow up to 1023
transfers with at most 96 decoded steps per device operand. Real mode
retains 16 steps and both real and specialized loops retain 63 transfers.
Each successful transfer returns to Machine. No decoding across STI,
IRET or a change of control state. An armed interrupt window with IF
clear can seed from a protected memory exit only. IRQ delivery stays
armed. NMI, APIC requests and hardware entry synchronize completed state.
Management-mode input excludes admission. Repeated-input observation
excludes port continuation.

Only the last completed register image is observable, including capture
between calls. Discard speculative instructions on refusal. Near calls,
returns and flat stack operations require ordinary mapped stack RAM.
A grant checks at most two executable and twelve access-specific data
translations. WHP validates permissions and physical addresses. Recheck
the walk on use. New walks invalidate the writable-page proof. A mapping
revision ends the grant. Stage at most 24 disjoint writes per protected
operand, forward contained reads and compose exact-width updates.
Partial overlaps, code and translation aliases end speculative work.
The existing Base shift helper determines undefined flag bits for wide
counts. No model or timing change to Soft, ABI change or product lookup.

## T24 S11 continuation cost

Supersedes the journal, page and instruction limits above. Each grant
still ends at VP entry, mapping changes or a required event. Each
transfer returns to Machine. Protected scalar grants use up to 1023
transfers and 96 steps per operand. Real mode uses 63 transfers and
48 steps. The bounded scalar path can hold eight additional code pages
and sixteen operand proofs. Validate permissions with WHP and compare
the exact walk before reuse. A read never implies write permission.
A combined read/write proof requires an already dirty writable mapping
and explicit WHP success. A rejected request proves neither permission.

Forward 24 ordered ordinary writes, including partial overlaps.
Only fold into the newest overlapping write if it contains the
new operand. Preserve code, translation, alias and interrupt boundaries.
Unlocked XADD uses Base arithmetic. Only the speculative image sees
the exchange before commit. Locked XADD remains native. REP input
can use the existing word service on proven contiguous real-mode
destinations. A declined batch leaves the REP instruction restartable.

Hint identity includes instruction and port. When a protected helper
crosses code pages and discards more secondary proofs than completed
transfers, defer the next 31 matching probes. This includes anticipated
and actual stops. No hint authorizes an access, caches a device value
or changes a guest instruction. See [results](../history/M1-T24-execution.md#s11-diagnostic-accounting).

## T24 S12 port budgets

A protected scalar port origin can decode up to 144 steps per transfer.
A real DX origin can decode 64. Other protected and real origins keep
96 and 48 respectively. Transfer, journal and page limits are unchanged.
Only a successful operation publishes staged work. Machine still
arbitrates after every transfer, including firmware word input.

Supersede S11 origin-wide backoff for productive prefixes. Tag a learned
terminal IP with the committed accumulator. A productive origin tolerates
a first cold miss. For protected PAE port chains, after at least four
completed transfers, remember a step that needed nine or more additional
code and data pages. On the next 31 matching visits, return at the last
committed cursor before that step. Match the origin, port, remaining
budget and cursor. Re-probe after expiry. No product addresses or ports
are part of the policy. Hints never authorize a translation or a bus action.

Only 32-bit supervisor scalar ports without PAE or extended CR4 features
can retain WHP permissions across native execution. Re-read both levels
and match full CR0, CR3, CR4, linear page, access and both descriptors.
Recompute the physical address. No live pointer or bytes persist in the
permission table. Clear it on reset and map change. A PAE walk remains
local to a single grant. Continue with a pending interrupt window only
while IF remains clear under the existing admission checks. Leave POPFD
and interrupt enabling to hardware.

## T24 S13 adaptive admission

Within a grant, real mode resolves each current RAM page through the map.
A decode hit requires the same mode and eight identical bytes. Truncated
fetches decode afresh. Registers, operand addresses and bus effects stay live.

For PAE scalar port grants, estimate initial execute, extra code and data
pages plus one walk equivalent per 64 committed steps. The observed S12
XP costs were about 8.24 us per proof and 122 ns per attempted step.
Allow two units per avoided native round trip including failed probes.
A losing productive grant delays the next speculation at that IP and port
by 1, 3, 7, up to 127 observations. A profitable grant clears the penalty.
Short accumulator pairs keep their separate prediction. Collisions clear
origin state. No hint authorizes a translation or changes retirement.

The RunOS outer service slice follows the device wake deadline up to
4 ms with a live timer. Motion and polling retain 1 ms. The inner VP cap
remains 1 ms and existing control and DMA yields still interrupt service.

## T48 S3 real-mode scalar transfers

Use the 1023-transfer scalar grant for real-mode MMIO and DX.
Keep 48 instruction steps for real MMIO and 64 for DX. The
immediate port and specialized loop bounds remain unchanged.
Interruptible real DX polling continues through scalar reads only.
Read the device anew and retire at most one transaction per Machine
grant. Keep committed GPRs, flags and IP separate from speculation.
Synchronize on interrupt delivery and before native entry. Never
use the exit byte hint as authority to access a device.
