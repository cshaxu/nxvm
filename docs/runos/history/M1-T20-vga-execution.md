# T20 VGA execution

[Proposal](M1-T20-vga-execution-proposal.md). Keep each operation ordered
and committed once. Use T13 evidence, no historical reruns.

| Batch | Required evidence | Status |
| --- | --- | --- |
| S1 | Automatic isolation, shared unit and release coverage, guest selection, receipt identity | Passed |
| S2 | Actual instruction distribution, VP handback, bounded software execution, paging, flags and bus order | Passed |
| S2 | Pending IRQ, NMI, DMA, deadline, cancellation, mapping and code changes, fault, reset and partial progress | Passed |
| Exit | Matched workload, exits and wall time, SP2 visual checkpoint, preview, seven gates | Passed |

Do not infer product performance from a synthetic trace or waive the
event at operand 19 to obtain the longer speculative run.

## S1 Windows admission

| Field | Required record |
| --- | --- |
| Identifier Mode | New M1 T20 S1 after T19 d65a0693f and Td S7 abc796e7b. |
| Admission And Approval | Owner at d0580feaf directs RunOS integration isolation, bounded software execution and continuous T20 delivery. Only integration exception is Td S7. |
| Objective | Establish the automated RunOS-only integration gate before VGA changes and freeze the real workload and correctness ledger. |
| Non-goals | No unrelated guest integrations, persistent CPU, device timing change, XP, LFB policy or public ABI change. |
| Reference Baseline | abc796e7b and T13 production measurements. |
| Candidate Proposal | [VGA execution](M1-T20-vga-execution-proposal.md) |
| Files And ABI Surface | Shared delivery, coverage, receipt selection, matching tests and instructions. NXVM six PC releases, MyNES and MyRaidenII release pairs, runos preview and evidence. No ABI changes. |
| Applicable Rules | RunOS guide, Execution integration boundary and tiers, Documentation, Contributing, Architecture, Coding, seven gates, source policy and performance plan. |
| Verification | Windows affected units and checks, only RunOS integrations, verify receiver identities, link parity and eight trees. Use no manual integration list. |
| Expected Markers | No foreign integration in selection or results. Keep all RunOS guests, negative fixture, retry and receipt isolation. |
| Asset Needs | Coordinator build/t20s1 up to 256 MiB plus delivery receipts, 45 min, 5 min idle. Inspect space, clear temporary files after exit. Overlay only. |
| Reporting Requirements | Report test scope, evidence, clocks, hashes and actual origin/master. |
| Stop Conditions | Foreign integration, incomplete units, stale proof, changed frozen input, unsupported correctness or source. |
| Exit Criteria | Verified scoped acceptance, preview and per-owner delivery. Hand [ledger](../history/M1-T20-vga-execution.md) to S2. |
| Original Owner Request | Automate RunOS-only integration and finish bounded VGA execution. |
| Similar-Issue Sweep | One-shot, staged, recovery, explicit App and component entries, mixed edits, unknown baseline and next non-RunOS task. |

P1 admission, Shared implementation and tests, owner releases, RunOS record.


Shared 0394f093e resolves the active numeric packet before selection.
Receipt depth remains scoped even when every receiver is refreshed.
Absence of this packet restores unrestricted acceptance. Synthetic
mixed owners, misleading names and later unrestricted use covered.

Windows build 04cc4cc5 (56.412 s), publish 2a1ec5b4 (7.932 s),
test 3d3833c5 (259.823 s). 142 batches, 2439 executed plus 134
equivalent, 2573 total. 21 RunOS integrations including SP2, 166
outside omitted, none counted as passed. Eight pins and all 20
published digests verified. Per-owner commits and checks against
origin/master below. Coordinator cleared temporary products and
publication staging after exit. Keep receipts and build caches.

- 0394f093e Shared M1 T20 S1 P2: Enforce automatic RunOS-only integration at the Windows entries
- fa4faf2e6 NXVM M1 T20 S1 P3: Publish NXVM receivers with RunOS task scope
- a015d8503 MyNES M1 T20 S1 P4: Publish MyNES receivers with RunOS task scope
- 111cbc00f MyRaidenII M1 T20 S1 P5: Publish MyRaidenII receivers with RunOS task scope
- 8c5c7a821 runos M1 T20 S1 P6: Publish runos receivers with RunOS task scope

## S2 acceptance

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M1 T20 S2 after S1. |
| Admission And Approval | Owner at d0580feaf directs RunOS integration isolation, bounded software execution and continuous T20 delivery. Only integration exception is Td S7. |
| Objective | Retire proven byte loops and adjacent stores with one ordered device operand per Machine return. |
| Non-goals | No unrelated guest integrations, persistent CPU, device timing change, XP, LFB policy or public ABI change. |
| Reference Baseline | abc796e7b and T13 production measurements. |
| Candidate Proposal | [VGA execution](M1-T20-vga-execution-proposal.md) |
| Files And ABI Surface | Shared private WHP store and unit fixture. Three NXVM WHP receivers and RunOS preview. ABI unchanged. |
| Applicable Rules | RunOS guide, Execution integration boundary and tiers, Documentation, Contributing, Architecture, Coding, seven gates, source policy and performance plan. |
| Verification | Windows affected units and checks, only RunOS integrations, verify receiver identities, link parity and eight trees. Use no manual integration list. |
| Expected Markers | Correct trace, state, pixels, invalidation and SP2. Compare T13 exits and wall time. |
| Asset Needs | Coordinator build/t20s2 up to 256 MiB plus delivery receipts, 45 min, 5 min idle. Inspect space, clear temporary files after exit. Overlay only. |
| Reporting Requirements | Report test scope, evidence, clocks, hashes and actual origin/master. |
| Stop Conditions | Foreign integration, incomplete units, stale proof, changed frozen input, unsupported correctness or source. |
| Exit Criteria | Close the [ledger](../history/M1-T20-vga-execution.md) after scoped acceptance and seven gates. |
| Original Owner Request | Automate RunOS-only integration and finish bounded VGA execution. |
| Similar-Issue Sweep | Indexed, fill, latch and adjacent stores, interrupt and mapping boundaries. |

P1 admission, P2 Shared code and tests, P3 NXVM receivers, P4 preview, P5 close.

### Decision and limits

T13 saw agreement through block 205 and a divergence at block 206 in the exploratory
study. A speculative batch delayed both IRQ and NMI from 19 to 48. It
could also hide the successful prefix on error. Do not apply that loop.
The old indexed-only grant of 15 skipped 1128 of 1744 exits. Reusing a
translation is valuable only inside the proven run. The old experiment
with wider translation reuse took 40.375 s client wall in the SP2 diagnostic.

A retired WHP MOV seeds at most 63 successors. No grant comes from the
exit window alone. Read back registers, recheck code and paging entries,
check access with WHP, require existing A/D, flat protected 32-bit CPL0,
no trap, shadow, pending interruption, active hardware breakpoints or
PAE. Stop within one 4 KiB page per operand stream, even on large pages.
Re-read RAM data every turn. No persistent CPU, second backend dependency,
guest patch or public ABI change. Sharing the Soft interpreter would
require its own fetch, CPU state and bus model for MOV, INC, ADD, DEC,
AND and JNZ. The bounded paths use the WHP register file directly.

Each transfer commits the VP before Machine arbitration. DEC preserves
carry from INC or the known non-wrapping ADD. AND clears undefined AF
here. Stack reload and spill require separate proof. An aligned spill
is ordinary writable RAM disjoint from code and all relevant page
tables. The pointer update precedes a real latch read. Between that
read and its store the VP can resume at AND or MOV. No cached device
read, no device replay on error. Unsupported instructions or stale
proofs go back to native execution with no speculative device effect.

### Verification and results

RunOS diagnostic on this host. Use existing T13 S6 matrix and focused
history only. No baseline reruns. Initial independent HLT oracle was
one byte early and the old diagnostic link list lacked ACPI and power.
Corrected the oracle to the retired HLT and linked the current objects.
No production exemption. Final helper used the published build's WHP
archive. All 160 cases checked operand order, counts, planes, latches,
307200 pixel indices per frame, seven final registers and page bits.
The unpaged 8240 operands still produced 8240 exits.

| Paged form | Operations | Grants attempted | Exits | Historical SDK ms | T13 ms | S2 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Adjacent displacement | 1744 | 72 | 568 | 49.032 | 49.500 | 24.414 |
| Scalar | 1744 | 88 | 568 | 60.031 | 63.200 | 22.434 |
| Read and write | 3008 | 104 | 672 | 95.222 | 93.032 | 26.427 |
| Indexed | 1744 | 88 | 568 | 60.350 | 30.758 | 22.866 |

8240 operations, 2376 exits and 96.140 ms in total. Indexed 2.64x,
read/write 3.60x vs historical SDK. Missed 5x. Times include the
first native access, page boundaries, real device work, register
commits, and 480 edge and inspection operations per form outside the
long spans. Even eliminating every indexed exit except the 480 would
reduce exits by only 3.63x. This is a count bound, not a speed bound.
Early direct-source diagnostic indexed 27.198 ms. No speed inference
from differences between instrumented and release builds.

39 real WHP fault and cut cases matched archived SDK counts, event
presence, final IP and CR2. IRQ and NMI injected on the handoff at
operation 19 both stopped at 19 (handler HLT IP 521h and 503h).
The helper discards the grant on injection like executor.c. Not a
host scheduling latency test. Unit uses wrapped register calls to
check the intermediate AND boundary, changed code and page tables,
permission failure and a slot modified between writes. Reset and
remap discard continuations. IRQ and NMI are checked before each
successor. Machine retains DMA, time and control arbitration. No
change to cancellation or service budget. Existing RunOS guest
and pause, reset and exit checks remain mandatory.

### Actual SP2 coverage

The four matrix forms alone hit **zero** of 13029 VGA exits in
installed.vhd. Inspecting WHP exit bytes and translated code exposed
an AND between the device read and write, ADD by 80, sometimes a
pointer spilled through EBP. An additional stack byte reload accounted
for 68308 exits on the graphical boot disk. Recognize operand roles,
not OS, RIP or hardcoded stride. Diagnostic builds only, counts from
start through login sampling and shutdown.

| Overlay | Native VGA exits | Indexed | Mask | Mask with spill | Reload | Login ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Installed | 8732 | 0 | 1960 | 2337 | 0 | 14875 |
| Graphical before reload | 203000 | 498981 | 4626 | 4985 | 0 | 23266 |
| Graphical with reload | 138258 | 501915 | 4626 | 4984 | 65169 | 21109 |

Software columns count committed successors. Graphical total 576694,
about 80.7% of combined operations. 138267 native memory exits overall,
641258 VP returns. Reload site 3139 exits left. Boot animation lengths
vary. Diagnostic clocks and prior T13 graphical 24063 ms are individual
observations, no controlled product speed claim. The uninstrumented
preview on installed.vhd reached 800x600 at 13375 ms, login at 14640 ms
and consumed 937500 us in the next 10016 ms, about 9.36% of one logical
CPU. Missed the 8 s and 2% challenges.

Remaining exits include text pointer updates through mutable RAM,
stack pops and mixed read/ALU stores and calls. These would require
several independent translations, stack, RAM and control-flow handling
to save a single exit. T13 S3 saw single-access replacement lose.
No unproven fast path there. Carry these sites and guest idle into
Windows performance. Direct framebuffer and host presentation remain
separate work, no XP claim.

### S2 and T20 exit review

Windows build effe9b3f 59.416 s including 48.467 s build, publish
8104c6e5 7.218 s, test c6e2a099 46.566 s. 26 batches, 36 executed,
no equivalence or historical reuse in this test selection. Both WHP
registrations exercised the new unit. All 21 RunOS integrations passed,
28 unrelated integrations excluded, depth runos. Verified all eight
frozen trees and only four WHP artifacts changed. Preview SHA256
357fb9899868b7d1ff49168a35f67c84dd526e80e91615d8428d5efdbdd0ac5a.

1. Only architectural and proof checks gate a device transfer. No retry
   on a failed VP commit.
2. One-way private WHP implementation, Machine arbitration, existing
   VGA owner and link contracts unchanged.
3. One VP state and common transfer path. No second interpreter.
4. Lexical decision estimate on changed bodies (including test and tool
   glue, counting boolean terms) 188 to 341 decisions, peak entry main
   64 to 67. Mask recognition 31 including exact operand and bounds
   checks. Added complexity is confined to explicit forms and tests.
5. Reviewable page proof, decode, retirement and commit boundaries.
6. Historical data, diagnostic counts and release timing separated above.
7. Matching store unit, guest integration and manual checks cover
   different behavior. No second qualification for archival.

Coordinator cleared release staging, probes, scratch firmware, configs
and raw frames after exit. Retain small CSV, counters, log and selected
PNG evidence under build/t20s2 through M1 review. Preserve Ninja,
ccache, receipts and original media. Delivery verified on origin/master.

- ac4b359bc Shared M1 T20 S2 P2: Retire bounded byte transfers and preserve per-operand VP handoff
- 333a2d080 NXVM M1 T20 S2 P3: Publish NXVM WHP with bounded byte execution
- 42b91602f runos M1 T20 S2 P4: Publish runos WHP with bounded byte execution

## S3 reuse review

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective M1 T20 S3 after 6aef38d9d. No successor or intervening admission. |
| Admission And Approval | Owner requests T20 reopened to correct the incomplete Soft reuse analysis in S2. |
| Objective | Audit pure CPU semantics for Base with Soft and WHP consumers and give a reviewable migration design. |
| Non-goals | No implementation, new backend, binary change, performance claim or next T. |
| Reference Baseline | 6aef38d9d and [S2](../history/M1-T20-vga-execution.md). |
| Candidate Proposal | [Bounded execution](../history/M1-T20-vga-execution-proposal.md) item 2. |
| Files And ABI Surface | RunOS states, design and history only. Model Base, Soft, WHP and all consumers without changing ABI. |
| Applicable Rules | RunOS guide and plans, shared Architecture, Coding, Execution, Document, Contributing and source policy. |
| Verification | Check actual call sites, dependency graph, compiler and test ownership, four documentation checks, RunOS check, preview SHA-256, frozen trees, diff and remote. |
| Expected Markers | Explicit extraction and exclusion decisions, flag and timing fidelity, design review handoff. |
| Asset Needs | Existing preview read only. Coordinator clears build/t20s3 scripts under 1 MiB after exit. |
| Reporting Requirements | Report alternatives, design, risks, evidence and proposed steps before implementation. |
| Stop Conditions | New dependency, changed runtime input, missing evidence or drift outside T20. |
| Exit Criteria | Audited plan submitted to owner. Reconfirm unchanged artifact. |
| Original Owner Request | Investigate a context-free instruction library in x86-core-base/cpu serving both backends. |
| Similar-Issue Sweep | Decode, flag readers, model differences, bus and retirement, existing helper ownership. |

P1 admission, P2 design and evidence. Implementation awaits review.

P1 a7cf6b8d0. [Proposed design](../design/CPU-SEMANTICS.md).
Correct S2's missing leaf-level analysis. No implementation approval
assumed. T20 awaits owner review.

Read-only formula check, not production test coverage. Pair low bytes
0 through 255 with upper parts 0, 100h, 7FFFFF00h, 80000000h and
FFFFFF00h. DEC incoming flags 2, 3, 202h, 8D7h. AND masks zero, FFh,
80000000h and FFFFFFFFh. Of 10240 comparisons, all 5116 in-domain
DEC and 5120 AND defined-result flag comparisons matched. The four
DEC zero cases outside the WHP shortcut need ZF in a general API.
No defect inferred in the current hardware handback.

Design only. No changed functions, new timing result, release or guest
execution. Rechecked eight pins and unchanged developer preview SHA256
357fb9899868b7d1ff49168a35f67c84dd526e80e91615d8428d5efdbdd0ac5a. Four documentation checks, RunOS check and diff review.

## T20 owner limit

Applies across T20 S4 through S9 and any successor split or consolidation. ALU mathematics only. No other instruction transfer, including conditions, and no new WHP execution forms. Any extension needs separate owner approval.

## S4 acceptance

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M1 T20 S4 after S3. |
| Admission And Approval | Owner at 71f46ebce approves integer ALU math only, excluding all other instruction migration, through T20 closure. |
| Objective | Migrate complete ALU math families together, retain historical models and timing. |
| Non-goals | Applies across T20 S4 through S9 and any successor split or consolidation. ALU mathematics only. No other instruction transfer, including conditions, and no new WHP execution forms. Any extension needs separate owner approval. No unrelated guest integrations, persistent CPU, device timing change, XP, LFB policy or public ABI change. |
| Reference Baseline | 71f46ebce and T13 production measurements. |
| Candidate Proposal | [VGA execution](../design/CPU-SEMANTICS.md) |
| Files And ABI Surface | Shared Base CPU, Soft, WHP, matching tests and DAG. All affected NXVM, MyNES, MyRaidenII and RunOS releases. Stable Machine ABI. |
| Applicable Rules | RunOS guide, Execution integration boundary and tiers, Documentation, Contributing, Architecture, Coding, seven gates, source policy and performance plan. |
| Verification | Windows affected units and checks, only RunOS integrations, verify receiver identities, link parity and eight trees. Use no manual integration list. |
| Expected Markers | Correct trace, state, pixels, invalidation and SP2. Compare T13 exits and wall time. |
| Asset Needs | Coordinator build/t20s4 up to 256 MiB plus delivery receipts, 45 min, 5 min idle. Inspect space, clear temporary files after exit. Overlay only. |
| Reporting Requirements | Report test scope, evidence, clocks, hashes and actual origin/master. |
| Stop Conditions | Foreign integration, incomplete units, stale proof, changed frozen input, unsupported correctness or source. |
| Exit Criteria | Close the [ledger](../history/M1-T20-vga-execution.md) after scoped acceptance and seven gates. |
| Original Owner Request | Complete all integer families without duplicate implementations. |
| Similar-Issue Sweep | Indexed, fill, latch and adjacent stores, interrupt and mapping boundaries. |

Planned P2 implementation moved to P4 after two scope clarifications.

### S4 implementation and acceptance

[Delivered contract](../design/CPU-SEMANTICS.md#delivered-contract).
Consolidated S4 through S9 under the owner's ALU-only restriction.
P1 078fe55f1, P2 4b5f840ab, P3 2c5ccf815. Original design approved
with family-wide completion, no further instruction approval.

Fresh x64 and x86 Core profile training for changed Soft control flow.
First build a23fbab0 and publication 12773d89 took 1111.759 and 7.654 s.
Multiple LTO links took over 30 s each. Test 94d7c18c stopped in
x64-checks after 34.098 s. CPU/PIC ownership had its own include list.
Narrowed the additional allowance to the instruction file and three
math headers. The standalone negative command initially lacked WORK.
With a private directory all 8 bus, 5 observation and 4 board controls
passed. This checker is outside the allowed receipt repair set.
Kept failure evidence. No additional training or control runs.

Windows receipts under build/run- with these prefixes:

| Stage | Prefix | Seconds | Result |
| --- | --- | ---: | --- |
| Build | f0c8bb45 | 48.460 | All 24 configurations reused, 22 executable links |
| Publish | 7019ad72 | 7.700 | Verified 19 releases and RunOS preview by hash |
| Full scoped test | 7306a528 | 325.422 | 142 batches, 2445 executed and 134 equivalent, 2579 total |

537 direct strict rows, no deferred row. Both ABIs, aggregate and
standalone Core, link contract, model, FPU, timing, fault, Machine,
WHP and RunOS checks. All 21 RunOS integrations, 166 other integrations
excluded. No historical verifier passes claimed. Checked all eight
trees against tools/nxvm/shared_baseline.json. Released preview SHA256
4c88021485268887d0306039ce6da7000dfe6bd30c94effc96bfd7e7ab26fb9b.

### Matched observations

160 production-library WHP cases including unpaged controls. Paged
sums below, 20 cases per form. All operand order, register, page and
display checks retained. Matched S2 historical measurements only.

| Form | Operands | Grants | Exits | S2 ms | S4 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Adjacent displacement | 1744 | 72 | 568 | 24.414 | 20.161 |
| Scalar | 1744 | 88 | 568 | 22.434 | 21.405 |
| Read and write | 3008 | 104 | 672 | 26.427 | 24.484 |
| Indexed | 1744 | 88 | 568 | 22.866 | 19.378 |

All 39 cut cases matched historical observations. IRQ and NMI at 19
both saw 19 transfers. Actual installed SP2 Overlay at 800x600 login
in 14.297 s. Idle 0.750 CPU s in 10 s. Neither a fivefold improvement
nor the 2 percent idle challenge is established. No new grants.

CTest default Soft matched names against S1 3d3833c5. x64 195 cases
79.458 to 138.301 cumulative seconds, x86 183 cases 84.905 to 94.081.
On x64 legacy ALU 0.758 to 0.729 and V30 ALU 2.201 to 2.089.
Lifecycle, contract and transaction smoke each changed from roughly
0.05 to 1.2 s. This is an observed increase across unrelated processes.
Concurrent test durations include startup and contention. They cannot
establish an isolated Soft instruction rate or exclude regression.
No production CPU throughput gain claimed.

### Seven-gate review

- One value contract. No defensive CPU, alternate interpreter, new
  validation on the VM fast path or Machine ABI change. No model
  fallback. Invalid quotients and a zero divisor still require a real
  fault decision by Soft, including the V30 negative limit.
- The Base CPU headers depend on Lib Types and one another only.
  DAG and corpus checks constrain production includes. No board,
  App, Machine or FPU access to CPU internals. No frozen tree edit.
- Removed the old Soft arithmetic flag pipeline and WHP decrement
  formula. Kept mask selection, undefined-bit policy, model-specific
  effective counts, traces and writeback local. CMPS and SCAS only
  consume subtraction. Decimal callers only consume SZP. No other
  instruction family transferred.
- Lexical branch review against 2c5ccf815 across 96 changed regions
  (including CMake scripts and tests). Total decisions 297 to 267.
  Peak including governance 37 to 39 in the CPU/PIC script after a
  file and header allow rule. In 90 C regions decisions fell from
  218 to 177 and peak score from 32 to 12. The shift helper in
  Soft went from 21 to 8. The new division adapter scores 11.
  These are source indicators, not dynamic edge counts.
- Fixed-width inputs and explicit results keep state effects visible.
  The 486SX register timing helper ORs destination masks. Both halves
  of a wide product are still marked. GCC -O3 constant 32-bit DEC and
  AND leaves for both Windows ABIs had no calls, jumps, hidden result
  pointer or local spills. x86 saved EBX. This is leaf inspection only.
- Use actual measurements below. Arithmetic reuse earns no additional
  guest instructions, MMIO grants or assumed speedup.
- Paired Base cpu/alu test uses independent byte range, carry,
  parity and repeated-shift oracles. All 262144 byte arithmetic inputs
  and both logic and wide boundary checks ran. A separate direct
  check of S3 upper patterns passed 5120 DEC and 5120 AND, including
  the four zero results. Existing model and device tests remain with
  their owners. No repeated baseline, synthetic CPU state or extra
  App integration.

### Technical deliveries

- 68b7a1495 Shared M1 T20 S4 P4: Centralize integer ALU math and migrate Soft and WHP arithmetic
- 63f7916e9 NXVM M1 T20 S4 P5: Enforce CPU dependencies and publish affected PC receivers
- 792c9d740 MyNES M1 T20 S4 P6: Publish MyNES with shared ALU math
- fe3423a34 MyRaidenII M1 T20 S4 P7: Publish MyRaidenII with shared ALU math
- 373c3968d runos M1 T20 S4 P8: Publish runos with shared ALU math

After task exit the repository cleaner removed 193 temporary files
(443826108 bytes). Keep receipts, compact logs, CSV, login PNG and
active build caches for follow-up by RunOS until evidence retirement.
T20 closed. Direct framebuffer performance stays queued.

## S5 computation review

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M1 T20 S5. S4 P9 closed its work but retained the T20 S4 row. No successor. |
| Admission And Approval | Owner reopens T20 for an inventory after ALU delivery. No migration authorization. |
| Objective | Identify remaining value computations, existing users, effects and approval units. |
| Non-goals | No implementation, other instruction migration, new WHP forms, performance claims or next T. |
| Reference Baseline | 5c4f117d4 and [S4](../history/M1-T20-vga-execution.md#s4-acceptance). |
| Candidate Proposal | [CPU reuse](../design/CPU-SEMANTICS.md). |
| Files And ABI Surface | RunOS states, design and history only. No ABI or artifact change. |
| Applicable Rules | RunOS guide, queue, roadmap, source policy, Execution, Contributing, Document, Architecture and Coding. |
| Verification | Trace Base, Soft and WHP consumers. Four documentation gates, RunOS check, preview hash, eight pins, diff and remote. |
| Expected Markers | Distinguish current overlap from conditional reuse and local policy. |
| Asset Needs | Preview read only. Coordinator clears build/t20s5 scripts below 1 MiB after exit. |
| Reporting Requirements | Present ranked families, risks and validation before separate decisions. |
| Stop Conditions | Scope expansion, changed binary or frozen files. |
| Exit Criteria | Audited inventory delivered to owner for separate decisions. |
| Original Owner Request | Reopen T20 and list all other computation cores suitable for Base. |
| Similar-Issue Sweep | Integer, flags, addressing, control, strings, model extensions, protection and FPU. |

P1 admission, P2 design handoff. No implementation in S5.

P1 81bddffad. P2 [inventory](../design/CPU-SEMANTICS.md#s5-post-alu-inventory).
Reviewed actual Soft, WHP, Base and FPU owners. No new functions,
effect transfers, source changes, guest runs or performance claims.
Verified the eight pins and all 20 installed hashes against S4.
Unchanged preview SHA256
4c88021485268887d0306039ce6da7000dfe6bd30c94effc96bfd7e7ab26fb9b.
Four documentation gates, RunOS check, diff and remote verification.
S5 delivered. T20 stays open for owner decisions.

## S6 acceptance

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M1 T20 S6 after S5. |
| Admission And Approval | Owner approves Data, Address, Control and String only, as whole groups through T20 closure. |
| Objective | Owner consolidates Data, Address, Control, String and final review in S6. Complete code before one RunOS Large pass. |
| Non-goals | No decimal, NEC, 8080, x87, SX, descriptors, new VP forms, decoder or timing changes. |
| Reference Baseline | 80ecc1618 and [S5](../history/M1-T20-vga-execution.md#s5-computation-review). |
| Candidate Proposal | [CPU reuse](../design/CPU-SEMANTICS.md). |
| Files And ABI Surface | Base CPU, Soft, applicable WHP sites, tests, boundaries, manifests and affected releases. Stable Machine ABI. |
| Applicable Rules | RunOS guide, queue, roadmap, source policy, Execution, Contributing, Document, Architecture, Coding and performance plan. |
| Verification | Owner narrows delivery to RunOS only. Direct value tests and Soft consumer checks, full RunOS build, publication, units and integration, preview hash, eight pins and remote. No other App release or acceptance claim. |
| Expected Markers | Independent vectors, retained instruction and timing tests, single formula owner. |
| Asset Needs | Coordinator clears temporary scripts under build/t20s6 after exit. Keep receipts and build caches. Overlay only. |
| Reporting Requirements | Report coverage, performance, limitations and commits. |
| Stop Conditions | Semantic drift, unapproved domain, frozen changes, missing checks or foreign integration. |
| Exit Criteria | All four groups together with RunOS evidence. |
| Original Owner Request | Complete four approved groups and close T20. |
| Similar-Issue Sweep | Immediate, operand and register sizes, partial writes, flag preservation and faults. |

P1 admission, P2 updated scope, Shared migration and tests, receiver deliveries, evidence.

Owner consolidated the remaining implementation and closure in S6.
No S7 through S10 allocated. [Design](../design/CPU-SEMANTICS.md#s6-delivered-groups).

### Scope and evidence

The superseded Data-only build a8150b62 spent 1200.322 s building.
Its input check rejected the changed admission baseline. No publication
or test from that run. Its profiles predate the combined code. Retrain
before the next profiled PC release. The first scoped compile detected
a remaining page macro in the 486SX dirty update. Corrected before
publication. Keep both failures separately.

Owner-directed Windows RunOS Large only. Used BuildProducts with
PRODUCT=runos and the repository matrix, publication and qualification
modules in build/t20s6/runos. No global acceptance or unrelated release.
app-result.json and app.log show 71.004 s through final input and
binary verification including 25.887 s build, published at 37.793 s.
28 passed including all 21 RunOS integrations. SP2 25.556 s is a test
duration, not boot time. Separate direct.xml from the same graph
records 5 Base, 24 Soft and 1 WHP passes in 11.32 s of CTest time.
No other App integration or Linux build. No claim of exhaustive model
equivalence, final x86 host verification or CPU speedup. Preview SHA256
5fea1d42442f99d80f82619ac87e1007e786c9ea64d73d991004a27d46c24ee1.

### Seven gates

No redundant guards or backend branches. Base owns calculations and
retains one-way dependencies. Removed local formulas and duplicated
string loops. Explicit width and effect ordering. S4 lexical method
on 91 production regions: 934 to 866 decisions, peak 297 to 291 in
the 486 timing function. Cost evidence above. Matching tests include
byte pairs, negative offsets, predicates, direction and wrap, plus
real model timing, paging, V30, strings and WHP Store. CPU/PIC and
DAG checks, eight tree pins, preview digest and owner remotes verified.
Cleaner removed 60 files (321531904 bytes). Keep compact receipts and
logs with RunOS through evidence retirement. T20 closed.

- 1db27ff65 runos M1 T20 S6 P1: Admit complete Data migration and bound the four approved groups
- 280cc85a3 runos M1 T20 S6 P2: Combine all four groups before one owner-scoped RunOS delivery
- 9d65aa5d8 Shared M1 T20 S6 P3: Share Data Address Control and String calculations without transferring effects
- 94d0a3126 NXVM M1 T20 S6 P4: Allow only the shared condition header for the Soft timing consumer
- 322f91328 runos M1 T20 S6 P5: Publish the scoped x64 preview with shared CPU computations

## S7 acceptance

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective M1 T20 S7 after S6 at 048046ebb. No successor. |
| Admission And Approval | Owner reopens the missing general execution path. One combined implementation and RunOS Large after code complete. |
| Objective | Shared bounded decode, WHP scalar, string and port continuation using Base math, real exits and SP2 measurements. |
| Non-goals | No full software CPU, new Machine ABI, speculative device access, historical timing or frozen edits. |
| Reference Baseline | [S6](../history/M1-T20-vga-execution.md#s6-acceptance), S2/S4 traces and S6 preview. |
| Candidate Proposal | [CPU reuse](../design/CPU-SEMANTICS.md). |
| Files And ABI Surface | Base CPU, Soft decode, WHP executor, matching tests, manifests, dependency gates and RunOS preview. |
| Applicable Rules | RunOS guide, plans, source policy, Execution, Contributing, Document, Architecture, Coding and performance. |
| Verification | Direct tests, one RunOS Windows Large, live WHP trace, SP2 overlay, pins, digest, remote. |
| Expected Markers | Bounded execution, ordered effects, hardware handback, unchanged checkpoints and honest measurements. |
| Asset Needs | Coordinator clears build/t20s7 probes and frames after exit. Keep logs and compact data. No disk copies. |
| Reporting Requirements | Coverage, limits, exits, boot, costs, failures and commits. |
| Stop Conditions | Replay, late interrupt, lost state, missing proof, unrelated publication. |
| Exit Criteria | Combined scoped release, seven gates, real evidence and reviewed handoff. |
| Original Owner Request | Complete shared decode and bounded WHP execution before unified RunOS delivery. |
| Similar-Issue Sweep | Faults, cancellation, code and translation invalidation, control, page and register edges. |

P1 admission, Shared group, dependency gates as needed, preview, evidence.

S7 supersedes the S6 stop on shared decoding under fresh owner
approval. See [design](../design/CPU-SEMANTICS.md#s7-bounded-instruction-execution).

### Verification and correction

Windows x64 RunOS Large once after code complete. Local receipt under
build/t20s7/runos via the repository build, qualification and publication
modules, PRODUCT=runos. 64.916 s including 16.471 s build, 28 passes
including all 21 integrations. First candidate passed functionally but
lost wall time. It attempted 2112 continuations for 2112 paged memory
exits. SP2 recorded only six continued port transfers and the general
read path displaced the faster specialized masked loops.

Admit appropriate exit shapes before fetching VP state. Split read and
write translation reuse. Incremental correction in delta took 48.241 s,
7.707 s build. WHP link and all 21 integrations on the changed binary
passed. The Soft link binary also relinked, so softlink.xml supersedes
that entry in unaffected.json. Only governance, runvid, resources,
scanout and VHD unit retained from the first pass. No other App
integration, publication, Linux build or global acceptance.

Direct tests in the same graph cover Base 6, Soft 24, WHP 1. First
30/31, corrected contradictory byte expectation 92 to 94. A quoted
CTest selector selected nothing and failed. Single exact store rerun
passed, including after the filter correction. XML and initial logs
retained. The mixed guest oracle initially assumed fixed CF from copy.
Corrected it to the last shifted bit before comparing all registers.
39 fault records match the historical checkpoints. IRQ and NMI at 19
both observed 19. Both 160-row matrices check ordered bytes, paging
effects, latch, planes, pixels and registers.

### Hardware measurements

Actual WHP memory exits only. Port exits separate. Same paged portion
of the old matrix with 8240 accesses and 2080 port exits.

| Version | Memory exits | Grants attempted | Total ms |
| --- | ---: | ---: | ---: |
| S4 historical | 2376 | 352 | 85.427 |
| S7 first | 2112 | 2112 | 111.931 |
| S7 final | 2376 | 688 | 96.447 |

The final general path preserves the old 71.2% reduction in exits per
operand with 12.9% higher observed wall time than S4. The new mixed
indexed RAM load, XOR immediate, SHL, VGA store and loop had 720
operands, 120 memory exits and 120 port exits in six paged samples.
83.3% of accesses avoided an exit. First 14.512 ms, final 4.616 ms.
The six nonpaged samples retained 720 exits. No timing claim against
an unmeasured older version of that guest.

Uninstrumented installed.vhd Overlay SP2 800x600 login. S4 historical
14.297 s and 7.50% of a core idle. S7 first 16.625 s and 9.20%.
Final 14.687 s, 0.96875 CPU s in 10 s idle (9.69%). The final integrated
guest-sp2 test took 23.416 s including harness overhead. No demonstrated
Win2K speedup or fivefold VGA wall gain. The single samples do not
establish statistical significance. No retiming or repeated baseline.

Diagnostic only, from boot through login sampling and shutdown.
317487 VP returns, 8748 memory exits, 8739 in VGA. Mask 1957,
spill 2333, general scalar **zero**, port zero. Historic S2 installed
VGA 8732. First S7 had 9583 VGA exits, 28 mask, 36 spill, 3382
general memory and 6 general port commits. Restored specialization
wins for this guest. Do not claim mixed-guest gains here. Two MOV
then RAM INC sites account for 5420 exits, segment override word
stores for 2000 and REP MOVSB for 512. Carry to Windows performance.
Arbitrary RAM writes, stack effects and other execution modes need
their own validation. Avoid forcing a worse general path for hits.

### Seven gates and delivery

No consumer dispatch or duplicate CPU. Base computes without effects.
Soft loses duplicate addressing cases. Guards enforce actual page,
mode and retirement boundaries. Lexical S4 method across 60 changed
regions including tests and gates, decisions 511 to 633, maximum
97 to 79. New top scalar step 29. Complexity increased for execution
coverage. Keep bounded decode, access and commit separate. Matching
unit and integration ownership and measured costs above. Scope does
not certify all host ABIs or other products. Rebuild profiles before
future profiled releases. All eight pinned trees unchanged.
Preview SHA256 15ceba56a55c13f5d35efaf3817fe5d1700aa8150ccde3afb3bfd0788f63dedf.

P1 19f76c383 admission, P2 72ba05947 Shared, P3 f191512dc NXVM
gates, P4 2212864bc RunOS preview. Ordinary master pushes verified.
Coordinator removed temporary disks, probes, frame dumps and release
staging after owned processes exited, 151 files and 666609930 bytes.
Exception at audit time, delta/release/0.old (704114 bytes, first
candidate) returned EPERM twice. RunOS PID 28600 present outside
this verification. Do not interrupt. Coordinator to retry that single
journal-verified file after manual session exits at next maintenance.
Keep compact logs, trace, CSV, XML, login PNG and receipts through
M1 review. Preserve Ninja and ccache.

## S8 acceptance

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective M1 T20 S8 after S7 at 350393e0d. No successor. |
| Admission And Approval | Owner reopens the missing general execution path. One combined implementation and RunOS Large after code complete. |
| Objective | Common opcode and operand descriptors, all Base computations in WHP, real SP2 VGA continuation including mutable RAM and segment addressing. |
| Non-goals | No full software CPU, new Machine ABI, speculative device access, historical timing or frozen edits. |
| Reference Baseline | [S7](../history/M1-T20-vga-execution.md#s7-acceptance), S2/S4 traces and S7 preview. |
| Candidate Proposal | [CPU reuse](../design/CPU-SEMANTICS.md). |
| Files And ABI Surface | Base CPU, Soft decode, WHP executor, matching tests, manifests, dependency gates and RunOS preview. |
| Applicable Rules | RunOS guide, plans, source policy, Execution, Contributing, Document, Architecture, Coding and performance. |
| Verification | Direct tests, one RunOS Windows Large, live WHP trace, SP2 overlay, pins, digest, remote. |
| Expected Markers | Bounded execution, ordered effects, hardware handback, unchanged checkpoints and honest measurements. |
| Asset Needs | Coordinator clears build/t20s8 probes and frames after exit. Keep logs and compact data. No disk copies. |
| Reporting Requirements | Coverage, limits, exits, boot, costs, failures and commits. |
| Stop Conditions | Replay, late interrupt, lost state, missing proof, unrelated publication. |
| Exit Criteria | Combined scoped release, seven gates, demonstrated real Win2K work reduction and measured cost and reviewed handoff. |
| Original Owner Request | All three S7 gaps. Do not close without a real Win2K benefit. |
| Similar-Issue Sweep | Faults, cancellation, code and translation invalidation, control, page and register edges. |

P1 admission, Shared group, dependency gates as needed, preview, evidence.

S8 carries fresh approval for shared opcode layout, integration of all
Base computation groups and real VGA workloads. See [design](../design/CPU-SEMANTICS.md#s8-common-instruction-layout-and-execution).

### Real Win2K delivery gate

Windows 2000 Professional SP2 OEM on installed.vhd via Overlay. The
diagnostic interval includes boot, login, idle sampling and shutdown.
The matched comparison uses the S7 final trace and S8 counts/trace.txt.
No synthetic guest or historical performance rerun substitutes for this.

| Count | S7 final | S8 final |
| --- | ---: | ---: |
| Native VGA exits | 8739 | 4143 |
| Mask / spill commits | 1957 / 2333 | 1956 / 2336 |
| General commits | 0 | 4594 |
| Total VGA operations | 13029 | 13029 |
| First / second text store exits | 2710 / 2710 | 2710 / 84 |
| Real mode text loop exits | 2000 | 32 |
| BIOS REP site exits | 512 | 512 |
| All memory exits | 8748 | 4152 |
| All VP returns | 317487 | 309972 |

52.6% fewer VGA exits on equal work. 2626 protected and 1968
real-mode transfers on the general path. No general port commits in
this guest. VP totals include variable scheduler events. The first
diagnostic found 2363 general transfers, all protected. Instruction
diagnosis found a second mutable RAM word and immediate arithmetic
in the real-mode loop. Two disjoint updates alone still gave zero
real-mode hits. Handling the ALU memory operand closed that gap.
The BIOS site reaches a segment load after native emulation and
stays on the VP. No product, IP or guest detection in production.

Uninstrumented preview at 800x600 login 14.407 s versus S7 14.687 s,
idle 0.84375 CPU s / 10.015 s (8.42% of one core versus 9.69%).
Full client wall 24.532 s and CPU 9.1875 s. A single sample cannot
establish repeatable wall or idle savings. The delivery gain is fewer
VGA exits on the real OS, not a fivefold speedup. The 8 s login and
2% idle challenges remain unmet. The separate diagnostic at 16.000 s
includes counters. No storage copies or raw disk publication.

### Verification and seven gates

- Base has no Machine effects or backend references. All 50 inline
  CPU functions reachable by static call inspection in each production
  backend. Soft 46 direct, WHP 42 direct, remainder indirect. This
  measures reuse, not every instruction encoding or live site.
- Shared prefix and structural rules replace Soft-only tables and
  independent WHP byte consumption. No duplicate CPU image. Pending
  RAM, translation, alias and arithmetic checks protect actual effects.
- Separate register, address, RAM and commit duties. Corrected a stale
  target reference in general device reads. The operand supplies its
  own resolved GPA. Base decode and WHP tests cover truncated input,
  length ceiling, wide math, shifts, bit operations, comparisons,
  overlapping updates, segment base and rollback.
- Lexical method from S4 across 62 changed regions including tests and
  gates. Decisions 528 to 682, peak 79 to 66. New functionality adds
  complexity, particularly scalar transfer (37). Keep extension bounded.
- Windows x64 direct 31/31 in 10.90 s plus seven Soft decode cases
  including 80186/286/386 inventories in 1.96 s. WHP store alone rerun
  on each of two RAM changes. CPU/PIC and DAG passed.
- All 160 matrix and 12 mixed cases passed. 39 fault comparisons
  match, IRQ and NMI at transfer 19. Paged matrix 8240 operations
  and 2376 memory exits. Mixed 720 and 120. Timings 114.193 and
  11.028 ms versus S7 96.447 and 4.616 ms, both slower in these
  samples. Preserve this cost alongside the actual Win2K reduction.
  No fivefold wall-time claim or statistical inference.
- One scoped Windows RunOS Large after code complete. Reused inventory,
  all 28 executed, including all 21 RunOS integrations. No other App
  release or integration, Linux build, or claim for all host ABIs.
  Rebuild profiles before future profiled product releases.

build/t20s8/app.log and runos/app-result.json record 61.436 s including
9.94 s build and publication at 27.113 s. guest-sp2 CTest 25.36 s
includes fixture lifecycle. Verified all eight baseline trees unchanged
and preview SHA256 834adeb875fca0ca3ca4263ee46581b043733062a73df3153fa22af283bee54f.
P1 a5b00cf32 admission, P2 1e86fc5d0 Shared, P3 4bd3afbec NXVM
gates and P4 cd05b8ac1 RunOS preview verified on origin/master.

Coordinator cleared 111 temporary files (357749045 bytes) after
process exit including guest scratch disks, raw frames, EXEs and
publication staging. Keep receipts, CSV, XML, traces, diagnostic logs
and one login PNG through M1 review, plus Ninja and ccache. The S7
journal file is still deferred while RunOS PID 28600 remains active.
