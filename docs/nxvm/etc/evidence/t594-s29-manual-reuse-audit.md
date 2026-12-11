# T594 S29 - Intel mechanism and opcode reuse audit

Status: research delivered for coordinator review; not production qualification.
Baseline: `4b1e4b69110445d0a7bb0557f386d7dc5e9e36c4`.
S28 remains accepted; this research does not reopen its release qualification.

## Frozen research universe

The audit covers the production primary and 0F dispatch spaces, their grouped
forms, and Intel 8086/8088, 80186, 80286, 80386, 80486SX and AM386SXLV profile
guards. NEC and FPU routes are preservation consumers, not newly certified ISA
implementations. Opcode order is a coverage index, not an instruction to create
one implementation task or benchmark for every opcode.

The actual dispatch inventory contains 256 explicit primary cases (248 distinct
handlers) and 89 explicit 0F cases (82 distinct handlers). The remaining 0F slots
use the undefined-opcode default. These counts do not certify that every form is
admitted for every profile: ModRM, privilege, mode, prefixes and operand checks
remain separate.

The scratch lexical inventory exercises the real public lexeme scanner across
both host widths, seven profiles, applicable code widths, four 66/67 prefix
combinations, both opcode spaces and all 256 following bytes. It checks byte
layout only. In particular, standalone prefixes and primary 0F consume the
following byte, and a successful scan is not proof of execution admission or
correct instruction semantics.

The [512-slot mechanism map](t594-s29-opcode-mechanisms.csv) assigns every
dispatch slot to one of 19 families and names existing regression anchors.
Those anchors identify test ownership, not exhaustive opcode/form coverage.
The FPU escape family is explicitly a preservation consumer; unsupported 0F
slots remain mapped to the actual undefined handler.

| Mechanism | Opcode families to reconcile | Owner and research question |
| --- | --- | --- |
| Translation and access | Every fetch and memory operand | Existing CPU TLB, segment cache and per-access permission/limit checks; distinguish reuse from checks that remain mandatory. |
| Fetch and decode | All primary/0F/group entries, prefixes and ModRM | Existing prefetch proof and profile traits; check for duplicate interpretation within one instruction. |
| Segment loading | MOV/POP segment, LDS/LES/LSS/LFS/LGS | Descriptor read, validation, Accessed update and hidden-cache publication order. |
| Control transfer | Near/far CALL/JMP/RET/IRET, gates, tasks, interrupts | Repeated descriptor reads versus distinct selectors and mandatory transition boundaries. |
| Arithmetic and flags | ADD/ADC/SUB/SBB/CMP, logic, INC/DEC/NEG, decimal adjust | Previously rejected combined-flags draft must not be relabelled a new optimization; retain only genuinely different designs. |
| Bit operations | Shift/rotate, BT family, BSF/BSR | Existing constant-work shift formulas; inspect remaining input-dependent host loops separately from guest timing. |
| Multiply and divide | MUL/IMUL/DIV/IDIV | Host arithmetic, guest overflow/divide faults and timing observations. |
| Repetition | MOVS/STOS/LODS/CMPS/SCAS/INS/OUTS | Prior string-family work, interruptible iteration, overlap and bus ordering; no blind bulk copy. |
| Stack and conditions | PUSH/POP/PUSHA/POPA/ENTER/LEAVE, Jcc/SETcc/LOOP | Width specializations and precise partial-failure boundaries. |
| System instructions | Control/debug/test registers, descriptor queries, cache operations | Profile-specific invalidation and privilege semantics; no wholesale removal of apparently redundant work. |
| Retirement and timing | Every executed instruction | Exception restart, Debug consumers, next-instruction facts and mandatory timing evaluation; prior S25/S26 findings retained. |
| CPU/Core handoff | Memory/I/O/DMA/IRQ and device deadlines | Previously integrated batching and single clock ownership; do not claim a CPU-only probe certifies board order. |

## Primary sources and initial findings

Existing external originals are the 1979 8086 family manual, 1985 80286 PRM,
1986 80386 PRM, 1987 80386 system-software guide and 1992 486 family PRM.
Scratch extraction receipts record their SHA-256 values. No manual or external
implementation is imported into the source tree.

### Segment caching already exists

80386 PRM section 5.1.4 describes the hidden descriptor fields held in segment
registers. `t_cpu_data_sreg`, `_ksa_load_sreg()` and `_kma_linear_logical()`
already implement that separation: ordinary accesses do not reload GDT/LDT.
Sections 6.3.1.1 and 6.3.1.2 also require access-time type and limit enforcement.
Caching is not permission to remove those checks or to reuse an old descriptor
when software explicitly reloads a segment register.

### Protected far-transfer descriptor reuse needs resolution

Current direct protected far JMP and CALL paths read a descriptor to classify
it, read it again in the conforming/nonconforming validator, then load it again
while constructing CS. This is a concrete source-level duplication candidate.
A bounded probe through the existing protected-instruction fixture counts actual
GDT bus reads for JMP, CALL, MOV DS, RETF and IRET across four protected profiles.
Both x64 and x86 probes built and exited successfully, with identical results.
On 286/386/486, JMP and CALL each issue three 8-byte descriptor reads; RETF
issues two; MOV DS and IRET issue one. AM386SXLV splits each descriptor read into
four 2-byte bus callbacks, producing respectively 12/12/8/4/4 callbacks. This
confirms the repeated work through the production execution entry; it is not a
measurement of Windows frequency or speedup. The probe links the current release
libraries, so it is not the required no-PGO performance comparison.

[Initial receipt](t594-s29-initial-inventory.json) records the exact results and
probe hashes. The two lexical CSV inventories also match byte for byte (20,480
rows per host architecture); their semantic limitations above still apply.

The intended scope is reuse of a descriptor already read **within the same
instruction**, not a persistent descriptor cache or skipping explicit segment
reloads. The audit must resolve Accessed writes, table bounds, page faults,
stack checks, conforming CPL handling, gates and task transitions. Existing
`_ksa_prepare_code_sreg()` is not a drop-in replacement: it validates a later
write and stages cache data, whereas `_ksa_load_sreg()` currently performs the
write immediately. Changing that order without analysis would be incorrect.

### Bit-scan host loop is a separate candidate

`_a_bscc()` still scans one bit per host loop iteration and duplicates the loop
for 16/32-bit operands. 80386 PRM BSF/BSR entries specify result and guest timing;
they do not require the host to execute the pseudocode literally. A bounded
binary search or an existing approved primitive could reduce host work while
retaining the original operand for guest timing, zero-input destination policy
and ZF. The 386 secondary timing owner also independently scans `crm` again,
while the 486 owner already consumes `opr1` and `result`.

## Bounded candidate experiments

These are scratch equivalents compiled from the baseline, not edits to the
production tree or published binaries. Both baseline and candidate use O3,
no PGO and no LTO, the same existing CPU/FPU sources and the historical narrow
instruction-unit warning exceptions. All processes run hidden. Full release
qualification and real Windows receiving have not been repeated.

The [experiment receipt](t594-s29-experiments.json) preserves all run outputs,
exit codes, elapsed times, source/probe hashes and the initial runner error.

### B1: one bit-scan result, one timing consumer

The candidate masks the source once, retains zero handling and the existing
`opr1`/`result`, isolates the low set bit for BSF, and finds the highest bit with
five fixed 16/8/4/2/1 decisions. BSR uses the same search without isolation.
This removes up to 31 loop iterations and both width-specific loop bodies.
No new table, scalar facade, compiler intrinsic, public API or persistent state
is required. Unsigned `0u - value` is intentional modular arithmetic.

The 386 cost calculation then uses zero -> operand bits, forward -> result,
reverse -> operand bits minus one minus result. The existing 11/9 bases and
three-clock multiplier are unchanged. This is distinct from changing the
manual timing model. The zero-input destination remains the current preserved
destination; undefined non-ZF flags retain the project's existing behavior.

Exact draft diff: `cpu_instructions.c` and `cpu_timing_model.c`, aggregate
**+17/-71, net -54**. Formatting may alter the eventual implementation count.
The old timing scan has one production caller, in the completed secondary
cost path; no independent test-only caller requires fabricated operand data.

For each architecture and each version, a real execution-entry probe checks
786,432 cases: every 16-bit value, a bounded 32-bit low/high-half corpus, both
directions and 386/AMD/486 profiles. Destination, unrelated flags/register,
instruction length and independently calculated timing all match. Both emit
digest `14154ac9` and total ticks `22464534`. This is not an exhaustive 2^32
input enumeration. Existing `cpu_bit_scan_smoke` covers register/memory,
destination aliases, single bits and unsupported profiles;
`cpu_486_nominal_timing_smoke` also passes unchanged for both versions/widths.

One million register bit-scan instructions plus their 386 timing consumer emit
the same digest `56c2edc5` and `44500000` ticks. Ordered baseline/candidate/
candidate/baseline elapsed seconds were:

| Host | Baseline before | Candidate first | Candidate second | Baseline after |
| --- | ---: | ---: | ---: | ---: |
| x64 | 0.310 | 0.296 | 0.298 | 0.369 |
| x86 | 0.435 | 0.390 | 0.307 | 0.466 |

The short windows contain host variance and process startup; they support no
precise whole-machine speedup percentage. The full finite x64 run was slightly
slower (0.452 versus 0.434 seconds); x86 was 0.492 versus 0.501. Preserve this
negative observation. The structural reduction and bounded correctness are
the primary grounds for selecting B1 for the eventual implementation batch.

### D1: direct far-transfer descriptor capture

The first draft extracted code-descriptor loading and passed the already-read
descriptor through existing private direct-transfer operations. It was
**+82/-71, net +11**. The second draft additionally replaces four conforming/
nonconforming CALL/JMP validators with one owner, producing **+77/-145, net -68**
in `cpu_instructions.c`. It supersedes the first draft as the cleaner design.

The loader extraction keeps type/present checks, the existing descriptor write,
conforming-DPL behavior and cached CS population at their existing position.
CALL still preflights its stack before descriptor write and frame pushes; CS/IP
are published only after the existing checks. Real-mode operations use their
existing segment-load path. There is no persistent descriptor cache and no
reuse across separate segment-load instructions.

Both drafts build on x64/x86. Each version passes the unchanged protected far,
legacy far, outer-return, protected IRET, cross-width task and execution paging
regressions. The actual-entry read-count probe confirms direct JMP/CALL and
same-level RETF now each read one descriptor, including four bus lanes on AMD;
MOV DS and IRET remain one descriptor read. These tests do not prove every
possible callback failure or gate/outer-transition equivalence.

A million same-selector protected far JMPs preserve CS/base/IP, flags digest
`8c171705` and one million Accessed-write callbacks. The second draft's
baseline/candidate/candidate/baseline elapsed seconds were x64
0.529/0.470/0.388/0.465 and x86 0.704/0.636/0.547/0.719. Again these are short
fixed-work results, not a desktop speedup claim or a proof that far JMP is a
dominant application workload.

The second runner initially referenced a nonexistent renamed scratch workload
source and stopped at linking. This was a runner typo, not a CPU/test failure;
the successfully compiled unchanged objects were reused after correcting the
path. The failed attempt is retained in the experiment receipt.

### Remaining descriptor and decode audit

The extended gate draft now passes 44 baseline/candidate executions across
both host widths; the task-descriptor extension passes 52. These totals include
the fixed-work repeats and read-count probe, not 44 or 52 distinct unit tests.
The cumulative gate draft is +97/-180 (net -83); the cumulative task draft is
+121/-198 (net -77), each relative to the unchanged production file. These are
successive alternatives, not additive savings. Receipts are archived in the
experiment JSON. Neither draft has been integrated into production.

The gate draft passes the already classified gate to the private helper while
retaining the separate destination descriptor lookup. Outer RETF receives the
already read code descriptor while preserving the separate stack-segment read.
The task draft passes an optional, instruction-local descriptor through the
existing transition plan. Direct TSS transfers supply their captured value;
task gates and nested IRET retain their independent target lookup. In particular,
286 paths must not move the incoming TSS read ahead of the outgoing-TSS check;
386 classification already occurs before that check. The borrowed pointer does
not escape the synchronous instruction call.

The 486 cold task-gate timing path still reads its distinct target and records
the second miss bit. The only current consumer of that mask requires both gate
and target bits; direct TSS transfers have no gate bit. This source review does
not replace a focused cold-gate/partial-residency timing regression. Exact TSS
read counts and callback-failure boundaries remain to be completed before the
descriptor design is accepted for implementation.

Grouped decoding has a concrete counterexample to eager full decoding:
`INS_8F` checks the opcode extension, pops the stack, then computes the ModRM
effective address. `cpu_gpr_push_pop_smoke.c` already checks POP through ESP:
the destination uses the incremented ESP. Decoding that address before the pop
would change the architectural result. Any future byte handoff must keep address
calculation at its existing position. The current prefetch buffer can already
serve a second ModRM read, so duplicate helper calls alone do not establish a
second external fetch or justify a new cache.

CALL/JMP call-gate paths reread the already classified gate before reading the
distinct destination descriptor. Task switching also classifies a TSS before
the common transition plan reloads it; the plan additionally reads outgoing
TSS state, which is not the same ownership fact. Outer RETF repeats the target
code descriptor after staging the return stack. These are unresolved members
of the same research batch, not silently excluded successes.

Some grouped opcode paths peek at ModRM before the common decoder consumes it.
This is not yet proof of duplicate external bus access: the existing prefetch
buffer can serve the second read, and the peek can protect early #UD ordering.
The remaining audit must separate redundant host calls from necessary
admission/side-effect boundaries before selecting any change.

### Follow-up task/cache evidence

The actual task-entry count probe passes for both host widths and four protected
profiles. For 286, direct JMP/CALL target reads fall from two to one; for
386/486, from three to one. GDT task-gate reads fall from two to one, while the
distinct target TSS and outgoing TSS remain read. AMD preserves four byte-lane
callbacks per descriptor (direct target: twelve to four). This probe covers
direct JMP/CALL and GDT task gates; the separate existing regression suite owns
IDT gates and nested returns. Two scratch-runner mistakes, a pointer-lifetime
warning and an incompletely assembled IDT recipe, are recorded in the receipt.

The unchanged `cpu_cache_smoke.c` passes for baseline and candidate on x64/x86.
Its `cache_task_timing()` includes paging, TSS16/TSS32/VM86/LDT, direct/indirect,
GDT/IDT gates, nested return, cache residency and injected failures. Reusing this
matrix is preferable to duplicating those cases in a new framework.

An important qualification remains: the simple fixture without cache residency
reports 486 extra memory penalty 40 before and 34 after descriptor reuse.
`_ksa_read_descriptor()` accumulates actual miss observations for every call;
removing repeated calls therefore changes these observations. The cache-enabled
matrix passes, but that does not establish identical ticks for all buses. The
1992 manual's Appendix E table and notes must be reconciled with this no-cache
case before integration: do not silently describe it as timing-neutral or add
fake reads merely to reproduce the old count. The 1986 PRM section 7.5, page 7-8,
also distinguishes checks in the outgoing task from failures after the incoming
task is loaded; the design must preserve those publication boundaries.

### Resolution of the no-cache task penalty

The follow-up probe records the counters used by the unchanged timing function.
For direct TSS16 JMP/CALL the baseline has eight descriptor misses and three
state misses; the candidate has six descriptor misses and the same three state
misses. Consequently the existing L2 role model changes from `16 + 3*8 = 40`
to `16 + 3*6 = 34`. The GDT-gated forms have one additional gate descriptor and
retain the existing shared gate/target deduction: `16 + 3*7 - 3 = 34`.
Both host widths produce these exact counters. No state transfer disappeared.

The 1992 PRM Appendix E direct TSS CALL/JMP rows (E-8/E-9) specify an extra miss
penalty of 3 plus the task-switch term; E-13 specifies 31 for incoming 286 TSS.
Thus the fully cold candidate total 34 agrees with that aggregate. The old 40
adds two redundant descriptor observations at 3 each. The exact internal role
split remains the existing L2 model; this audit does not promote that inferred
split to a silicon-exact formula. Do not restore fake reads or timing credits
to retain the old overcount. Existing cache-enabled partial/failure tests remain
unchanged and pass; no-cache callback counts intentionally change.

The semantic equivalence claim therefore covers resulting architectural state,
fault boundaries and required transfers, not identical old callback traffic or
identical erroneous cold-bus ticks. Instruction base timing is unchanged. A
performance comparison involving this task case must report both the corrected
guest ticks and host work, rather than attributing a guest-time correction to
host throughput.

### Mechanism disposition across the opcode families

The CSV identifies concrete handlers and regression owners for every dispatch
slot. This table records the reuse decision, not a new whole-ISA correctness
certification. Unless named otherwise, implementation owners are in
`src/x86-core/cpu/cpu_instructions.c`.

| Family | Current mechanism and decision |
| --- | --- |
| arithmetic-flags | `_a_add` through `_a_neg` already share width-aware arithmetic and flag helpers. Retain current implementation; the earlier combined-flags draft has adverse generated-code evidence and is not revived under a new name. |
| segment-load | `_ksa_load_sreg` owns descriptor validation and hidden-register publication; explicit reloads must read current descriptors. Already cached for ordinary accesses. Reuse only a descriptor captured by the same transfer, as D1. |
| escape | Primary 0F owns the profile-specific escape. Preserve existing admission and NEC distinctions; no second decoder. |
| prefix | Existing prepared primary opcode traits and prefetch cover repeat classification/fetch. Preserve prefix length, LOCK admission and profile differences. |
| stack | Width-specific ordered reads/writes and preflight remain. ENTER's lexical-level loop represents guest memory operations; POP through ESP proves address calculation cannot simply move before side effects. |
| system-descriptor | Descriptor queries and CR/DR/TR operations have explicit privilege and invalidation responsibilities. Preserve reload/flush boundaries; no persistent query-result cache is justified. |
| arithmetic-multiply-divide | `_a_mul`, `_a_imul`, `_a_div`, `_a_idiv` already use host arithmetic, not a bit-serial software multiplier/divider. Preserve zero/overflow handling and timing operands; no lookup table selected. |
| repetition | Existing MOVS/STOS/LODS consolidation and comparison helpers retain interruptible progress. Memory overlap, faults and I/O observation exclude unconditional bulk memcpy. Already integrated work is not a new candidate. |
| conditional-control | Existing condition calculation is bounded. The prior branch-decision candidate remains rejected as documented; do not add mirrored branch state. |
| data-transfer | Direct register operands, table-based register offsets and existing memory span paths already avoid searches. Keep faultable bus paths and width specialization. |
| flags-halt-wait | Bounded flag operations; HLT/WAIT semantics own externally observable wait behavior. No opcode-specific host sleep shortcut. |
| control-transfer | Select D1-D3 instruction-local descriptor handoff and shared direct-code validation. Preserve distinct target/stack/TSS lookups, publication order and cache invalidation. |
| shift-rotate | `_a_rotate`, `_a_rotate_carry`, `_a_shift` already calculate with bounded formulas. Keep 8086/V30 count behavior distinct from later count masking; no per-bit loop to replace. |
| fpu-preservation | Escape dispatch is an explicit preservation consumer. A full FPU audit is outside this Intel integer reuse batch; no FPU implementation change selected. |
| port-io | Existing port width/lane protocol is observable to devices. Do not combine accesses merely because adjacent ports share a callback. |
| group-control-stack-arithmetic | Group FF remains one shared decoding route with operation-specific side effects. Raw ModRM admission peeks are not evidence of redundant external fetch; preserve current prefetch and fault order. |
| undefined | Default rejection and profile-admission paths remain. A lexical scan succeeding does not make an unsupported opcode executable. |
| bit-test | `_a_bt/_a_btc/_a_btr/_a_bts` already use masks and direct bit operations. Preserve signed memory bit-address adjustment and LOCK semantics. |
| bit-scan | Select B1 bounded index calculation and timing reuse; preserve zero-input flags, destination and profile admission. |

No group is left as an unclassified optimization bucket. This bounded review
does not prove that no future instruction optimization exists, nor does it
replace full regression and real-machine receiving for the implementation.

### Previously optimized mechanisms are not new candidates

Shift/rotate count handling and arithmetic are already constant-work formulas;
the CPU already caches primary opcode profile traits. S28 supplies 386/AMD TLB
reuse. S25/S26 retain necessary restart checkpoints and remove identified timing
duplication. The earlier combined-result-flags and branch-decision drafts have
negative generated-code/performance evidence in the candidate disposition log.
Those outcomes remain part of this audit rather than being silently discarded.

## Completion boundary

The selected implementation design is archived as
[the two-file research patch](t594-s29-reuse-design.patch), +138/-269, net -131.
It combines B1 with D1-D3; intermediate far/gate drafts are superseded, not a
parallel candidate backlog. `git apply --check --unidiff-zero` accepts it against the frozen
production baseline. Individual constituent experiments passed; the combined
production implementation still requires its own qualification. The patch is
research evidence, not an installed production change.

Implementation scope is `cpu_instructions.c`, `cpu_timing_model.c`, their
existing bit-scan/far/task/cache tests as necessary, and affected manifests.
No public API, persistent state, second decoder, device route or new cache is
required. Keep private descriptor handoff synchronous and preserve staged
segment/task publication. Extend the existing tests with a small read-count
assertion and the cold-bus 34-tick regression; do not copy the cache matrix.
Research-only probes and comparison variants must not become production paths.

Final research review finds the selected designs within the admitted scope.
Documentation governance, repository LF and diff checks pass; all sixteen S28
artifact hashes remain unchanged. After CIM confirmed no owned process, formal
preview/apply removed 493 scratch files / 101,383,542 bytes. The
[cleanup receipt](t594-s29-cleanup.json) retains every scratch hash and the
unchanged release hashes. Coordinator acceptance follows the pushed delivery. No production, manifest, test corpus or release binary has been changed
by S29. The bounded audit is not complete ISA correctness or desktop speedup
qualification. The receiving S must measure matched guest work without PGO,
report the deliberate cold-bus tick correction separately, then perform the
required cached dual-width release qualification and sixteen-EXE publication.
