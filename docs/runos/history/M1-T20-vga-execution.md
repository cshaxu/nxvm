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
