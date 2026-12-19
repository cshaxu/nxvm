# M1 T15 short access and device I/O

## S1 acceptance

P1 b4950bf47. R5. Verified five local bundles against the [recorded
hashes](../etc/m1-vga-access.md#refresh-wiring-and-evidence-inventory).
For joint-research.zip used the original report.cjs byte interval
(190000,740000), zero-based rows [4508,11148) and address, length,
64-bit write accumulator as strings. Against c1, c0/c3/c15 and
s1/s3/s7/s15/s71 match those 6640 records. c7 still fails 200.
No reordered result counts toward equivalence.

First differing record 10828 at 688709, ten bytes, accumulator
4263163191743461347 versus 7553647162128087443. The jump in total
observed bytes from the preceding record is 109 vs 2045. All 716
remaining c7 rows from 10826 through 11541 match c1 80 rows later.
This is consistent with different drawing progress, not proof of cause.
combo21.c logs only closed contiguous writes of at least four bytes.
It cannot identify the first differing single read, register or latch.
Do not relabel this failed stream or admit c7 without a per-operation
trace and deterministic replay.

The archived single helper tests only low address bits, segment
base/limit/presence and selected VP flags. Equal page offsets cannot
prove a mapping. Current store.c independently proves executable code,
writable destination and readable source, A/D and translated page entries,
flat segments and revision. Keep those checks, fresh data, page stops
and the T13 miss filter. No lease across VP re-entry. Other short forms
and all byte loads stay on the SDK before effects.

Private Windows WHP executor fixture under build/t15s1 used 32-bit
paging, virtual 7000h to device 2000h, 256 successive MOV DL,[EBX]
and MOV [EBX],DL pairs with a changing device value. All 512 ordered
transfers matched individually. HLT, EDX CAFEBE1Eh, CF and ZF matched.
This is a deterministic reference for this form only.

c3 and s3 each served 13278 short stores. Explicit translations fell
37288 to 22457 and 36221 to 22728. Window wall 3.779 to 3.364 s but
2.671 to 2.872 s in the second set. c7 served 15822 reads and as
many writes, s7 13838 each. No reliable end-to-end benefit justifies
adding the missing guards and dispatch. Keep the original exclusion.
No production input changed. Use [T14 release](M1-T14-timing.md#s5-acceptance)
c3fac1388. Diagnostic executable retired, keep source for S2.
