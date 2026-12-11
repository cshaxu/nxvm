# T594 S33 - Operand and control routing review

Baseline `0445661a4`; production remains unchanged. This continues the existing
512-slot family map, not a second decoder or a claim of exhaustive ISA proof.
Manual references below are to the locally archived 80386 PRM identified in
[the source receipt](t594-s33-manual-sources.json); older-profile distinctions
remain explicit preservation obligations.

| Family and authority | Current owner and finding | Decision |
| --- | --- | --- |
| Data movement, sections 3.1.1/3.1.3 and 2.5.3 | MOV reads or writes the requested operand once through the existing ModRM/reference helpers. MOVZX/MOVSX retain source width separately from destination width. LEA uses `_d_modrm_ea` and publishes the offset without a data read. | Retain these responsibilities; a generic full-width load would add accesses or change faults. No per-opcode cache selected. |
| XCHG, instruction entry and section 3.1.1 | Memory XCHG deliberately uses `_m_read_rmw(..., LIB_TRUE)`; register/result publication still participates in existing instruction rollback. | Do not replace with two uncoordinated MOV operations or remove implicit locking. |
| Conditional transfers, section 3.5; SETcc, section 3.4.5 | Wrappers evaluate their specific condition once and call `_e_jcc` or `_m_setcc_rm`. Untaken Jcc does not validate/execute a taken transfer. SETcc writes a byte without reading the destination. | Retain direct conditions; no new condition table, mirrored branch result or indirect callback. Earlier rejected branch draft remains rejected on its recorded evidence. |
| LOOP, instruction entry | `_e_loopcc` selects CX/ECX using address size, computes the tentative decrement, performs a taken target check using operand size, then publishes the count. | Two width selections serve different publication positions. Do not move the decrement before a faultable taken transfer to save a switch. |
| Prefixes, section 2.4 and instruction entries | 66/67 set existing override facts relative to cached CS default size. REP selects the repeat kind. LOCK scans ahead for admission and later handlers enforce operand restrictions. | Preserve architectural distinctions and invalid-form ordering. Do not turn override flags into repeated toggles or remove LOCK admission wholesale. Nine identical profile branches are a separate source cleanup below. |
| Port I/O, sections 8.1-8.3.2 | `_p_input/_p_output` own permission admission; cycle helpers own device callbacks. AMD and NEC lane splitting represents selected bus semantics. The AMD input temporary defers register publication until all lanes succeed. | Retain lanes, waits and the temporary; one host callback is not equivalent to multiple guest port lanes. Investigate only repeated bitmap-byte reads within one permission decision. |
| Direct flags and halt/wait, instruction entries | Flag changes are bounded; HLT/WAIT carry privilege, wake and external-cycle semantics. `_kaf_calc_PF` already uses three XOR folds rather than a per-bit loop. | No new host sleep shortcut, parity table or lazy-flags state selected. Remove only proven identical profile branches. |

## Nine identical profile branches

`AAM`, `AAD`, `PREFIX_REPNZ`, `PREFIX_REPZ`, `CMC`, `CLC`, `STC`, `CLD` and
`STD` each test `cpu_profile_has_32bit_architecture` and execute token-identical
statements in both arms. The predicate is a pure profile query in `cpu.h`.
Flattening those arms therefore preserves the executed statements and order.
It does not remove AAM/AAD literal validation, divide-zero handling, flags or
NEC-specific behavior, which occur outside those identical arms.

The candidate changes only `cpu_instructions.c`; no helper, API, state, table
or runtime framework is added. Its value is reducing duplicated source and
misleading model distinctions. Compiler output must be checked before claiming
less runtime work: the optimizer may already have removed these branches.
Existing direct-flags, prefix-attributes, V30-decimal and V30-conditional-repeat
tests are the bounded regression owners, not a new set of tests per wrapper.

The [isolated patch](t594-s33-identical-branches-experiment.patch) is +18/-90,
net -72. All sixteen existing regression executions pass (four tests, two arms,
two host architectures); see [the receipt](t594-s33-identical-branches-screen.json).
Selected disposition: bounded source cleanup in the implementation receiver,
retaining all distinct profile policies and normal Shared qualification.

Do not claim binary identity or a runtime gain. Isolated disassembly changes
include the primary dispatcher and AAM/AAD, and the emitted function count
changes from 385 to 381 on x64 and 386 to 383 on x86. Some changed/missing symbols
are outside the nine edited wrappers. This is direct evidence that a local
source simplification can affect surrounding generated code; the precise
compiler decisions have not been diagnosed by this screen. No throughput
regression has been measured here, either. Preserve the evidence for combined
receiver measurement rather than asserting that untouched source necessarily
means untouched machine code.

## Permission bitmap lead still to resolve

`_kpa_test_iomap` reads the map base once, then reads a bitmap byte separately
for every covered port. A four-byte operation whose permission bits share one
bitmap byte therefore reaches the same `_s_read_tss` call four times. Section
8.3.2 requires checking every covered bit, not recomputing its byte for every bit.

A possible bounded design reuses a byte within this one permission check and
reads the next byte only when the port crosses an eight-bit boundary. It must
preserve early deny, TSS limits, port overflow, paging faults and no device
transfer before complete permission approval. It must not cache permissions
across instructions, since the guest can update its TSS. Source repetition alone
does not certify externally visible access changes; count/ordering and the
existing port tests must be inspected before accepting this design. This remains
an explicit S33 research item, not an unreviewed production optimization.

## Bitmap experiment and manual correction

The [isolated candidate](t594-s33-iomap-experiment.patch) adds 3 and removes 2
lines. It reuses the existing local bitmap byte until the covered port crosses
an eight-bit boundary. No new persistent state or public interface is involved.
The [receipt](t594-s33-iomap-screen.json) preserves twelve passing existing
regression executions and 672 probe cases per executable, for reference and
candidate on both host widths. Probe groups cover 386/486, IN/OUT, byte/word/
dword, all eight starting bits, first/last-bit denial, TSS limits and injected
first/second-byte read errors. Recorded architectural summaries match; every
failure case asserts that no device I/O occurs. These are stable-memory bus
failure experiments, not paging-boundary or concurrent-memory proofs.

Within each 56-case group, word accesses reduce bitmap reads from 65 to 44;
dword accesses reduce them from 115 to 52. Byte accesses remain at 40. The
corresponding 386 tick totals agree. Some 486 totals decrease: `_s_read_tss`
records miss/field counts consumed by the existing timing model. Thus fewer
calls are not merely invisible host work. Short probe runtimes are not useful
whole-machine throughput evidence. The first probe compile failed on an unused
fixture helper; the corrected probe uses that helper rather than suppressing
warnings. All four corrected runs complete successfully.

**Disposition: reject this exact patch as the final implementation design.**
Further manual reading changes the premise. The archived 486 PRM section 8.3.2,
printed pages 8-7/8-8, explicitly describes a two-byte bitmap read for every I/O
permission lookup and the required trailing byte within the TSS limit. The
current per-port byte loop and the experimental read-only-covered-bytes loop
both fail to encode that complete access contract. Passing existing fixtures
cannot settle the missing trailing-byte and page-boundary behavior.

The replacement design must use the existing TSS read owner for the documented
permission window, check all requested permission bits, and finish admission
before any port transfer. It must retain instruction-local lifetime and the
existing fault propagation; no permission cache or new memory path is justified.
Before implementation, resolve the corresponding 386 rule separately, then
cover trailing-byte TSS bounds, a window crossing a page, first/second-page
faults, and the existing 486 permission timing consumer. Do not compensate
removed reads with invented timing or claim that fewer callbacks automatically
mean equivalent observable behavior. This is a concrete S33 research gap, not
permission to silently change production semantics.

The archived 1986 386 PRM section 8.3.2 (printed 8-6) specifies the covered-bit
checks and gives the example map-base + 31 mapping the first 256 ports; it does
not state the 486 edition's unconditional two-byte read in that passage. Do not
label a blanket two-byte policy across profiles as proven by both manuals.
The 486 rule is explicit; the 386 physical-read policy needs a separate sourced
model decision while preserving its documented bit/limit behavior. This is a
hardware-profile distinction, not an App-specific workaround.

### Documented 486 window screen

A second [isolated patch](t594-s33-iomap-word-experiment.patch) reads a word
through `_s_read_tss` for 486, after validating the second byte against the TSS
limit, then masks the covered permission bits. The 386 path is unchanged.
This is +14/-0: a bounded profile experiment, not the final source simplification.
Twelve existing regression executions pass. The updated probe passes 672 cases
on each host width, now expecting the second-byte read failure even when all
requested permission bits fit in the first byte. Its failure injection checks
whether the failing address is within the full callback span, rather than only
comparing the callback start. See [the receipt](t594-s33-iomap-word-screen.json).

The probe confirms the new access-window assertions, not equivalence to the old
incorrect one-byte policy. Final-state digests and ticks can intentionally differ
on trailing-byte failures. The old stable-memory equivalence probe is retained
as negative design evidence, not reused to waive this contract change. Remaining
qualification is a page-split window and actual translation faults; the admitted
implementation must reuse the existing logical memory owner for those cases.
No new production helper, state or interface is warranted by this experiment.

### Page-split permission window and implementation disposition

The [page screen](t594-s33-iomap-page-screen.json) supplies 36 cases per host
architecture: IN/OUT, byte/word/dword, starting permission bit 0/7, and both pages
present or either page absent. The permission word spans linear 0x6FFF/0x7000.
Actual missing PTEs deliver #PF with CR2 0x6FFF or 0x7000 respectively and zero
port transfers. Successful cases transfer once. This uses the existing CPU
port fixture and logical-memory translator, not a fabricated page-fault return.
It does not prove concurrent page-table behavior or every exception frame field.

Select the documented 486 branch (+14/-0) for the implementation receiver;
retain the 386 policy unchanged, whose manual passage has a different documented
boundary example. This is a profile-owned hardware rule, not a product branch.
The first instruction-local byte-reuse patch is superseded and must not be
installed. Reuse the existing port/paging fixtures for a small durable
trailing-byte/page-split regression. This selection corrects the permission
access contract while reducing repeated reads for wide operations; it is not a
claim of reduced work for every byte operation or a measured Windows gain.
