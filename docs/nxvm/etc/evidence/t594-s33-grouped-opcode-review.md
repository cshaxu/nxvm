# T594 S33 - Grouped opcode responsibility review

Research baseline: `d1507c40f`, production unchanged from S32. This expands the
nineteen group owners in the dispatch reconciliation. It is a source review of
their execution responsibilities, not certification of every profile or fault.
Manual identity and hashes are in [the source receipt](t594-s33-manual-sources.json).

## Current group map

The slash number below is ModRM.reg, not a nested operand-width switch label.
Widths describe actual operands; sign-extension selectors 12/20 in arithmetic
helpers are implementation selectors, not CPU operand widths.

| Opcode owners | Suboperations | Distinctions that must survive consolidation | Disposition |
| --- | --- | --- | --- |
| 80, 81, 83 | /0 ADD, /1 OR, /2 ADC, /3 SBB, /4 AND, /5 SUB, /6 XOR, /7 CMP | 80 uses byte operands; 81 uses full-width immediate; 83 sign-extends imm8. CMP reads only; the other seven use RMW. ADC/SBB consume incoming CF. Older profiles retain fixed 16-bit paths. | Common arithmetic and flags owners already exist. Repeated case scaffolding is not repeated execution; do not replace direct operations with a function-pointer framework. Revisit only with an exact code-size or generated-code case. |
| C0, C1 | /0 ROL, /1 ROR, /2 RCL, /3 RCR, /4 SHL, /5 SHR, /7 SAR | Immediate count, 186-family admission, byte versus operand-size forms; /6 has an explicit 486 alias. Zero-count access/write behavior is profile-sensitive. | Arithmetic is already constant-work. Retain count and write policy owners; no per-bit loop to remove. |
| D0, D1 | Same rotate/shift group | Count is one; byte versus 16/32-bit operands. Carry/overflow and profile-specific /6 behavior remain distinct. | Keep compile-time/direct specialization. |
| D2, D3 | Same rotate/shift group | Count comes from CL; its masking differs by CPU profile. Register CL can also participate in an operand, so evaluation order matters. | Reuse existing arithmetic; no new count table or cache justified. |
| C6, C7 | /0 MOV immediate; remaining suboperations rejected | Byte/full-width immediate and destination; write-only operand, not RMW. Invalid forms must not acquire an operand read as a side effect of unification. | Existing single write owner retained. |
| F6, F7 | /0 TEST, /2 NOT, /3 NEG, /4 MUL, /5 IMUL, /6 DIV, /7 IDIV | 486 /1 aliases TEST; other profiles reject it. Only NOT/NEG use RMW. TEST consumes immediate; multiply/divide use implicit registers and have distinct exception/publication rules. | Do not merge into a generic ALU writeback path. Arithmetic helper internals remain part of the wider S33 audit. |
| FE | /0 INC, /1 DEC; others rejected | Byte RMW, preserve CF. Invalid-form access order is an existing behavior to review separately, not silently change in a performance patch. | Retain shared INC/DEC arithmetic. |
| FF | /0 INC, /1 DEC, /2 near CALL, /3 far CALL, /4 near JMP, /5 far JMP, /6 PUSH; /7 rejected | RMW only for INC/DEC; far pointers require memory and paired reads; stack and transfer fault boundaries differ. LOCK admission and legacy width paths are explicit. | Predecode inspection cannot simply be replaced by unconditional early full EA decoding. Keep transfer/stack owners. |
| 8F | /0 POP; others rejected | Current implementation pops before decoding the destination EA, allowing the destination to observe updated SP/ESP. LOCK and invalid suboperation admission precede that operation. | Retain ordering. Any removal of the initial ModRM peek must preserve delayed EA formation; not part of the BA simplification. |
| 0F 00 | /0 SLDT, /1 STR, /2 LLDT, /3 LTR, /4 VERR, /5 VERW; /6-/7 rejected | Protected-mode admission, selector-sized operands, CPL restrictions and descriptor effects are distinct. | Preserve mode/admission order; do not lift all decoding/reads above the switch. |
| 0F 01 | /0 SGDT, /1 SIDT, /2 LGDT, /3 LIDT, /4 SMSW, /6 LMSW, /7 INVLPG; /5 rejected | Six-byte pseudo-descriptors versus word operands; table-memory decoder, operand-size base truncation, CPL restrictions; INVLPG is gated to 486 and computes EA without reading data. | Retain specialized system paths. A common operand-read wrapper would be incorrect. |
| 0F BA | /4 BT, /5 BTS, /6 BTR, /7 BTC; /0-/3 rejected | 16/32-bit operands and imm8; BT reads only, modifying forms use RMW. Immediate index stays within the selected word/dword, unlike signed register-index bit strings. | Isolated candidate: decode once and classify from `cr`; remove the unused private `write` argument. Failure/fetch screen in progress. |

All nineteen inventory owners are represented above. This does not resolve
their full profile/prefix/fault matrix; the open questions remain explicit in
the [main audit](t594-s33-opcode-deep-audit.md).

## Manual versus host-work distinction

80386 PRM section 3.4.4 and its shift/rotate instruction entries describe count
masking and architectural results. Current `_a_shift`, `_a_rotate` and
`_a_rotate_carry` already compute those results with bounded shifts/masks rather
than iterating once per guest shift count. Guest timing still depends on the
selected instruction/model where required. A hardware timing formula does not
require a host loop and does not authorize reducing guest ticks.

80386 PRM pages 17-29 through 17-36 identify BA /4 through /7 and distinguish
read-only BT from modifying operations. Its bit-string note explicitly permits
word/dword memory accesses even when the selected bit fits within one byte.
Therefore a byte-only memory shortcut would change observable accesses. The
selected BA lead changes decode plumbing only, retaining operand width and
existing read/RMW owners.

The source's 486 aliases and older-profile exceptional behaviors are recorded
here as current implementation distinctions, not newly proved by the 386 manual.
Their existing evidence and profile tests must remain attached to any receiver.
