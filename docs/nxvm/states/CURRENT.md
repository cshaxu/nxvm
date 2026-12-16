# NXVM M5 status

M5 T600 is paused after S13. No S is active. [Queue](QUEUE.md) retains the independent candidates.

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

## S brief

| Field | Required record |
| --- | --- |
| Identifier Mode | M5 T600 S13 closed through P5. Batch one delivered. Await owner review before admitting S14. |
| Admission And Approval | Owner delegated batch one through S13 on 2026-12-16. Stop there for review. |
| Objective | Review 488 production and test paths in x86-nxvm and reconcile vertical production, test, configuration, link and runtime ownership for batch one. |
| Non-goals | No new features, guest timing changes or edits under src or test for lib, emulator, x86-debug and x86-ibmpc. |
| Reference Baseline | S13 entry 93c93f19f and the original directory inventory at 242e3b256. |
| Candidate Proposal | [Batch one](../proposals/m5-component-quality.md) and [ledger](../history/M5-T600-component-quality.md). |
| Files And ABI Surface | Shared x86-nxvm and tests, My5170 test consumer and NXVM root checks and wiring. Refresh all Windows releases. |
| Applicable Rules | [Guide](../README.md), CONTRIBUTING, [Execution](../../rules/EXECUTION.md), [seven gates](../../rules/CODING.md#seven-review-gates), [architecture](../../rules/ARCHITECTURE.md), [documentation](../../rules/DOCUMENT.md), NXVM design ARCHITECTURE, CODING, ROADMAP and [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Large cached Windows release and regression. Verify 19 artifacts, both unit graphs and x64 integrations plus selected profiles, both arcade starts, native WHP and RunOS separately. Compare x64 pre-PGO chips, board and Machine with alternate pairs. Investigate over five percent outside spread. Check final graph for every provider and owner. |
| Expected Markers | Stable guest results, all required cases pass, manifests, links, package boundaries and frozen hashes match. |
| Asset Needs | Six PC pairs at 0600 or product naming, three WHP and two independent App pairs. Existing external media only, isolated probes. |
| Reporting Requirements | Seven gate decisions, affected functions and edges, owner inputs, actual diff, timing and results. Coordinator owns build/t600/s13, 8 GiB, two hours per suite, inspect after 300 seconds idle, one diagnosed rerun. Archive receipts then retire scratch. |
| Stop Conditions | Frozen edit, new contract, missing required input, changed guest behavior, unexplained regression or unbounded impact requires review before proceeding. |
| Exit Criteria | [Entry and exit measurements](../etc/evidence/t600-first-batch.md), [vertical graph and review](../etc/evidence/t600-s13.md) and [19 releases and tests](../etc/evidence/t600-s13.json) delivered through 5b6993eea. No S14 or later admission. |
| Original Owner Request | Govern every component outside the eight frozen trees by directory, then layer from outside in, then across the project. |
| Similar-Issue Sweep | Chip resets, device deadlines, interrupt delivery, rollback, disk and input semantics, test fixture ownership and consumer checks. Pause after S13. |
