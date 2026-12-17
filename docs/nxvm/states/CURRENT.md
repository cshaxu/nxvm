# NXVM M5 status

## Active packet

| Field | Contract |
| --- | --- |
| Identifier Mode | Corrective M5 T600 S21 after S20 and Td S196. |
| Admission And Approval | Owner 2026-12-17 requests the latest T, clean RunOS handoff, exact refresh and repository-wide header compliance. Replace the eight frozen trees once and pin the result. Windows only. |
| Objective | Repair cross-owner imports and the verification gap across Shared and every consumer. |
| Non-goals | No new features, version bump, guest changes, firmware edits, Linux builds or SoftPC writes. |
| Reference Baseline | Clean RunOS handoff ebcf79ba2. SoftPC 0ff23afa1cc0d792d08094c6a888ef5c457e2de2 versus 68afe399. |
| Candidate Proposal | [Component quality](../history/M5-T600-component-quality-proposal.md) with approved baseline replacement and RunOS coverage. |
| Files And ABI Surface | Shared src and test trees, checks and setup. NXVM six PC Apps, MyNES, MyRaidenII and runos, their builds, tests, tools, records and releases. Preserve product ABI. Main session sole writer, serial target deliveries. |
| Applicable Rules | Four product guides, architecture, coding and source policies, [execution](../../rules/EXECUTION.md), [coding](../../rules/CODING.md), architecture and documentation rules. |
| Verification | Repository Large. Windows Release x86 and x64 with x64 WHP. Baseline 709 and 715 unit plus new gates, 65 default integration plus AT 5, XT 3, Model 40 6 and RunOS x64 suite. Serial integration. 19 published variants plus RunOS. Investigate every count change. |
| Expected Markers | Eight exact Git trees, closed include graph, static negatives, no failed or skipped tests, WHP guest endpoints, PE identities and SHA-256. |
| Asset Needs | Existing approved media and caches. Isolate writes in build/t600-s21, 8 GiB scratch, 7200 s per command, inspect after 300 s idle. |
| Reporting Requirements | Preserve failures, retries, counts, release evidence and exclusions. Report pushed parts and clean handback. |
| Stop Conditions | Competing writes, source drift, unexplained difference, missing media, failed gate or push blocks acceptance. |
| Exit Criteria | Review actual diff against this packet, record evidence and restore T closure before returning RunOS. |
| Original Owner Request | Coordinate pause, import latest eight verbatim, standardize all interfaces, run Large, push and resume RunOS without Linux. |
| Similar-Issue Sweep | Inspect source, test, tool and template edges, fixtures, umbrella imports, renamed paths and static checks across all owners. |

[Queue](QUEUE.md) lists the ordered product candidates.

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
| T600 | [Component quality](../history/M5-T600-component-quality.md) closed through S20. [Windows qualification](../etc/evidence/t600-s19.md) accepted for 19 releases. Eight frozen trees unchanged. |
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

### M5 Td S196 review

Governance after S195. The owner requested SoftPC's header convention
on 2026-12-17 across all products. Reviewed both coding standards,
four guides and the T600 closure. P1 sets the [cross-owner rule](../../rules/CODING.md#component-header-contracts)
for Shared and all Apps. P2 records review. Four documentation gates,
RunOS governance and LF passed. No numeric allocation or build input
changed in Td. Implementation follows separately.
