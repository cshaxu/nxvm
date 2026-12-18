# NXVM M5 status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T601 S4 after S3. |
| Admission And Approval | Owner requires structural separation for every App using applicable SoftPC conventions. Read-only design reference 53b0781e. No import. |
| Objective | Separate public and App build/test ownership end to end in one Windows graph change. |
| Non-goals | Diagnostic runs never publish. No dropped cases, product behavior or media changes. |
| Reference Baseline | 32455a03e, S3 and RunOS T12 S6 Windows graphs. |
| Candidate Proposal | [Study](../proposals/m5-verification-throughput.md). P1 admission, P2 isolation, P3 coordinated delivery plan. Shared graph and tools, product-owned wiring, separate receivers and evidence. S5 scheduling and S6 continuation remain separate. |
| Files And ABI Surface | Shared CMake and Windows entries, NXVM PC support and tests. NXVM, MyNES, MyRaidenII and runos receivers only through delivery. NXVM records. No ABI. |
| Applicable Rules | Guide reading set, execution, ownership, hygiene and seven gates. |
| Verification | Windows cached builds, exact CTest plans and outcomes, partition tests, compare with full inventory. Check P57 and remote. |
| Expected Markers | Public 60 s, each App inclusive 120 s, nine separate 1080 s, combined 600 s and four lanes 180 to 240 s. Report misses. |
| Asset Needs | Coordinator build/t601s4 and run evidence, 12 GiB of 298 GB free. Two hours per suite, existing case limits, 30 min stall, no automatic retry. Clean spent fixtures after exit. |
| Reporting Requirements | Report timings, missing coverage and bottlenecks. |
| Stop Conditions | Coverage mismatch, unsafe fixture sharing, changed deployed files or stale outputs. |
| Exit Criteria | Public graph, per-App build and test composition and complete matrix parity. Use one final Large on integrated inputs. |
| Original Owner Request | Build and test shared components once and layer each App over that baseline. |
| Similar-Issue Sweep | Review width, backend, legacy profiles, links, private desktops and common cases. |


## Status

T601 remains open after [S3](../history/M5-T601-verification-throughput.md#s3-p7-acceptance).

[Queue](QUEUE.md) lists the remaining candidates.

[T601 S1 acceptance](../history/M5-T601-verification-throughput.md#p14-through-p38-windows-delivery)
covers the unified Windows entries, RunOS isolation and complete published
matrix. The ten-minute goal remains unmet. Retain the intermittent ATA
observation and broader impact analysis for follow-up. RunOS T12 retains its own
[acceptance](../../runos/history/M1-T12-ide.md#p3-through-p8-acceptance).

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
| T601 S3 | [Test output hygiene](../history/M5-T601-verification-throughput.md#s3-p7-acceptance), Windows 2734 passed. |
| T601 S2 | [Cached PC linking](../history/M5-T601-verification-throughput.md#s2-p8-acceptance) through 44275b82b. Ten-minute target open. |

### M5 Td S200 governance

After S199 the owner required cleanup at every outcome. Reviewed packet
be561a6a3 and Shared acc4360a1 against actual clear_build preflight,
all Apps, source protection and cache ownership. [Build hygiene](../../rules/EXECUTION.md#build-tree-hygiene)
applies immediately. Four governance gates, links, LF and diff passed.
No change to product, ABI, numeric allocation or release. The cleanup
coordinator retains build/t601s2 (under 6 MiB at review) through residue
reconciliation for its manifests, counts and owner's media decision.
The existing tool rejects even proven test disks under .ninja. Keep
that safeguard until a separately tested selective operation exists.

### M5 Td S199 governance

P1 ffc7d79e8 and [P2](../../runos/states/CURRENT.md#m5-td-s199-closure) dece68989 closed both queues after DMA.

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

### M5 Td S198 review

Owner requested affected-consumer delivery at 6c3480d1f during T601 S1.
Standalone governance follows S197. Shared P1 updates scope and depth,
NXVM P2 reconciles the change in this packet. Review direct and indirect
consumers, private RunOS input, mixed changes, cumulative task baselines,
fallbacks and unchanged release protection. Apply four documentation gates,
RunOS governance, LF and diff. No runtime, version or artifact admission.
P1 a9efce176 and this P2 close governance. The documentation gates for
all four products, RunOS check, LF and diff passed. The [scope rule](../../rules/EXECUTION.md#verification-scope)
keeps complete affected variants and exempts unrelated Apps. Uncertain
dependencies expand to the whole repository. Resume T601 S1 at P32.
The in-flight pre-change build cannot be delivered after this baseline change.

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
