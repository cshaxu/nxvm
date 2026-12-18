# NXVM M5 status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New NXVM M5 T601 S1 after T600 S22 closure. |
| Admission And Approval | Owner request on 2026-12-17 promotes the verification throughput candidate ahead of x87. No exceptions. RunOS T9 S4 paused at P1. |
| Objective | Reduce Windows repository Large elapsed time in measured return order. Aim for repeatable warm runs under 600 s with full coverage. |
| Non-goals | No Linux builds, guest changes, eight-tree edits, lowered gates, machine-wide tool changes, sibling writes or RunOS product development. |
| Reference Baseline | f25839838. [S1 observations](../history/M5-T601-verification-throughput.md) distinguish the S22 shared rebuild from a matched warm baseline. |
| Candidate Proposal | [Verification throughput](../proposals/m5-verification-throughput.md) defines clocks, ordered trials and proof. |
| Files And ABI Surface | Owner requires 4.4.1 at every Windows entry. Shared owns the pair selector, repository gates, presets and standalone configuration. MyNES owns independent checks and measurement, MyRaidenII startup, runos firmware tooling, NXVM PC configuration, runner and evidence. Verify rejection and matching tools for all consumers. No product code, public API, firmware, binary contract or release identity change. |
| Applicable Rules | [Execution](../../rules/EXECUTION.md), [documentation](../../rules/DOCUMENT.md), [seven gates](../../rules/CODING.md#seven-review-gates), [architecture](../../rules/ARCHITECTURE.md). Apply each affected guide and its build and source policies before changing that surface. |
| Verification | Freeze verbose plans and nested commands. Measure matched serial and candidate runs under [pilot controls](QUEUE.md#verification-throughput-study). Verify fail propagation, missing cases, stale inputs, collisions and fallback. Final Windows Large includes both Release widths, complete units, x64 integration, independent builds and applicable release checks. |
| Expected Markers | 713/719 units plus receipt and registration controls give 715/721. Keep 65 default plus 6/5/3 profile integrations and 17 RunOS cases. Zero failed or skipped final cases. Verify 19 receivers, three WHP guest checkpoints, RunOS, owner media, hashes and lifecycle evidence. |
| Asset Needs | Existing approved local tools and media with isolated copies. Preserve stable caches and RunOS scratch. Reserve build/t601-s1 for owned evidence. Check space before cache experiments. |
| Reporting Requirements | Per-stage and end-to-end wall and CPU, peak memory, matched inputs and coverage, failures and retries, artifact hashes, measured return and separate warm, incremental, rebuild and delivery results. |
| Stop Conditions | Stop on drift, contention, missing proof, failed controls or budget exhaustion. Two hours per command maximum, inspect after 300 s idle, retain shorter case limits. Ambiguous comparisons keep serial scheduling. |
| Exit Criteria | Reconcile the final diff, seven gates, paired proof, actual Large and publication obligations, clean handoff and remote commits. Record misses for owner disposition. No inferred speedup or closure on partial coverage. |
| Original Owner Request | Admit one dedicated S, prioritize test performance improvements by return and aim to bring Large below ten minutes without lowering acceptance. |
| Similar-Issue Sweep | Trace duplicate wrappers, CTest registrations, source gates, link dependencies, profile reconfiguration, stale caches, fixture writers and native resource conflicts across every consumer. |

[Queue](QUEUE.md) lists the remaining candidates.

T601 S1 paused at [P13 handoff](../history/M5-T601-verification-throughput.md#p13-handoff).
P12 passed in 1189.870 s. The ten-minute objective remains unmet.
Release the main tree to RunOS T9 S4 P2.

| Task | Disposition |
| --- | --- |
| M5 Td S187 | Governance. On 2026-12-14 the owner limited WHP to default NXVM, MyOB300 and MyPC110. The [release matrix](../../rules/EXECUTION.md#required-release-variants) supersedes all older 23-file and six-pair targets. Keep eight Soft pairs with prescribed timing, three WHP builds and three comparisons. No numeric task, code, ABI or release change. Reviewed allocation after Td S186, all eight products and the 18-file baseline at 0bf1e7d46. Scope changed during S171. |
| T594 | Stage closed by owner on 2026-12-15 through [S173](../history/M5-T594-x86-execution-latency.md#s173---release-and-stage-closure). [Three WHP pairs](../etc/evidence/t594-s172-review.md) and [19 releases](../etc/evidence/t594-s173-audit.md) accepted. The [MyOB300 Soft budget](QUEUE.md#myob300-soft-first-dir) remains unmet on both widths. |
| Delivery | Owner grants permanent authorization for scoped NXVM commits and fast-forward pushes to origin/master, including atomic cross-target batches. Verify remote and clean worktree. |
| M5 Td S188 | Governance complete. Reviewed Shared 647d9cd3c, [tool order](../../rules/EXECUTION.md#command-and-automation-tools) and matching examples after S187. Zero tracked Python or PowerShell scripts, 66 local matches under T595 at inventory. Kept prior evidence and in-flight verification. Migrated remaining checks and receipts to CMD and Node. Checked both Release graphs, three governance gates, LF and P57. No numeric T, artifact or validation change. [Throughput study](QUEUE.md#verification-throughput-study) separate. |
| T595 | Closed through [S13](../history/M5-T595-whp-performance.md#s13-final-reconciliation). [Three Standard comparisons](../etc/evidence/t595-s13.md) and [19-file audit](../etc/evidence/t595-s13-audit.md) verified. Retain the [execution and presentation limits](TODO.md), original Soft timing and P57. No RunOS admission. |
| T596 | Closed through [S5](../history/M5-T596-memory-mapping.md#s5-final-qualification). PC 0596 delivered. [Local GPA transitions](../etc/evidence/t596-s4.md) and [19-file qualification](../etc/evidence/t596-s5.md) accepted. Retain routed historical video, Soft timing, P57 and [remaining limits](TODO.md). |
| M5 Td S190 | Owner withdrew [former product entries 1, 2, 3 and 5](QUEUE.md#withdrawn-product-candidates) on 2026-12-15. At that point only x87 remained pending. Reviewed the list at 16a337fe1, proposal links, roadmap and historical budget. Governance, LF and P57 passed. No numeric admission or release change. |
| M5 Td S191 | Owner queued [three Shared candidates](QUEUE.md#pending-m5-product-work) ahead of independent x87 on 2026-12-15. Reviewed S190, transferred scoped debt and checked proposal links, governance, LF and P57. No numeric admission or release change. |
| T597 | Closed through [S2](../history/M5-T597-memory-routing.md#s2-common-transaction-qualification). PC 0597 and [19 releases](../etc/evidence/t597-s2.md) verified. Shared routing and DMA preflight accepted. Preserve Soft timing, P57 and the [queued performance controls](QUEUE.md#pending-m5-product-work). |
| T598 | [WHP exits and scheduling](../history/M5-T598-whp-io.md) closed through S2. PC 0598 [qualification](../etc/evidence/t598-s2.md) complete. Preserve scalar and idle limitations. |
| T599 | [Linear display qualification](../history/M5-T599-linear-display.md) closed through S1. [Diagnostic prototype](../etc/evidence/t599-s1.md) accepted. Keep PC 0598. |
| T600 | [Component quality](../history/M5-T600-component-quality.md#s22-softpc-refresh) closed through S22. [Windows qualification](../etc/evidence/t600-s22.json) covers 19 releases and RunOS. Eight trees pinned to SoftPC 05ced949. Retain MyPC110 lifecycle variability. |
| M5 Td S192 | Owner extended the [seven gates](../../rules/CODING.md#seven-review-gates) and [verification tiers](../../rules/EXECUTION.md#verification-tiers) to every App and Shared work after 267593e6f. Reviewed S191 allocation, four guides, nine Apps, RunOS Td S6–S7 and the former unit-only S minimum. P1 Shared rules, P2 RunOS references, P3 NXVM closure. No numeric T, artifact or matrix change. |

### Td S192 review

Large documentation scope. The two builds, two unit suites and x64
integration do not apply to governance text alone. No runtime claims.

| Gate | Verdict and evidence |
| --- | --- |
| 1 | Inapplicable to executable guards. Shared Coding preserves real failure boundaries and required negative tests. |
| 2 | Pass. Four guides consume shared Execution. RunOS links upstream. No source or link graph change. |
| 3 | Pass. Removed local policy copies. Product layout and workload details stay local. |
| 4 | Inapplicable. No functions or builds changed. |
| 5 | Pass. Reviewed the tier table, S and T obligations, test layouts and documentation exception together. |
| 6 | Governance timings only. See delivery report for measured times across the four products. |
| 7 | Four unique product checks. RunOS includes the nested shared check. Link, LF and P57 checks cover separate properties. |

### M5 Td S193 review

Owner approved independent [scope](../../rules/EXECUTION.md#verification-scope)
and [depth](../../rules/EXECUTION.md#verification-depth) after S192 at
7e4e3cd3e. P1 Shared execution, P2 NXVM closure. Large covers the entire
S impact, the cumulative T union and the whole repository for full releases.
Reviewed all four guides and nine Apps. No numeric admission or release change.

| Gate | Verdict and evidence |
| --- | --- |
| 1 | No executable guards changed. Governance text only. |
| 2 | Shared execution remains upstream of all App guides. Verified the distinction between PC ownership and App scope. |
| 3 | One tier matrix. Common checks deduplicated by evidence set. |
| 4 | No functions changed. Complexity comparison inapplicable. |
| 5 | Reviewed RunOS, MyPC110, multiple Apps, WHP, Core Base, unknown reach, cumulative closure and full release cases. Retained the 19-file requirement. |
| 6 | Governance timing in delivery report. Both build and unit widths and x64 integration inapplicable to standalone text. |
| 7 | One governance invocation per product, RunOS via CTest. Separate LF, P57 and diff checks. |

### M5 Td S194 review

Owner approved [single-tree collaboration](../../rules/EXECUTION.md#parallel-work-inside-one-s)
at 4cbffa929. P1 Shared execution, P2 NXVM status. Reviewed S193, the four
guides and every App. One active S, one integrated writer for Git and up
to three helpers. No numeric admission or release change.

| Gate | Large documentation review |
| --- | --- |
| 1 | No executable guards changed. |
| 2 | Main session owns integration and state. Each helper owns disjoint writes. |
| 3 | One packet and existing P sequence. No parallel governance system. |
| 4 | No functions changed. |
| 5 | Traced assignment, timeout, reassignment, verification and independent review. |
| 6 | Governance elapsed time in delivery. Runtime lanes inapplicable to text. |
| 7 | Four product checks once each, plus LF, P57 and diff checks. |

### M5 Td S195 review

After b5a1a12a4 the owner placed formal quality and performance review
at numbered T closure for all Apps and Shared. Reviewed S194, four guides,
helper duties and the RunOS queue and proposals. P1 shared cadence,
P2 product references, P3 status. [Delivery cadence](../../rules/EXECUTION.md#delivery-cadence)
preserves immediate fixes, scoped Large functional checks at S closure,
combined final coverage, individual acceptance and release requirements.
No product input or numeric task changed. RunOS T2 resumes in its own packet.

### M5 Td S197 review

Owner authorized governance and implementation at b523c5564. Shared P1
ce1aaaab5 sets [scope](../../rules/EXECUTION.md#verification-tiers),
[entry ownership](../../rules/ARCHITECTURE.md#windows-entry-ownership)
and [coverage](../../rules/CODING.md#windows-qualification). NXVM P2
records review and the [implementation plan](../proposals/m5-delivery.md).
Checked S196 allocation, links, all four guides, RunOS T9 S5, the 19
formal receivers and separate preview. All four governance checks,
RunOS governance, LF and diff passed. No runtime or version change in Td.
T601 S1 resumes at P14. RunOS retains its own packet and active builds.

### M5 Td S196 review

Governance after S195. The owner requested SoftPC's header convention
on 2026-12-17 across all products. Reviewed both coding standards,
four guides and the T600 closure. P1 sets the [cross-owner rule](../../rules/CODING.md#component-header-contracts)
for Shared and all Apps. P2 records review. Four documentation gates,
RunOS governance and LF passed. No numeric allocation or build input
changed in Td. Implementation follows separately.
