# NXVM M5 status

M5 T600 S1 is active. [Queue](QUEUE.md) retains the independent candidates.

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
| Identifier Mode | New M5 T600 S1. Coordinator owns admission, review and delivery. Three agents may prepare isolated candidates. Only the admitted S may enter the checkout. |
| Admission And Approval | Owner request on 2026-12-16 after T599 and Td S193, including autonomous execution and parallel preparation. S1 covers My5160 and the common PC revision transition. No release exception. |
| Objective | Review and correct the 12 tracked My5160 production and test files against all seven gates. Prove XT binding, configuration, ROM, DMA and test ownership. |
| Non-goals | No other implementation changes, new hardware, firmware changes, timing downgrade or behavior change. Freeze the eight src and test trees named in the proposal. |
| Reference Baseline | 242e3b25656c87b87b6e39046f6c680d083a4416. Retain PC 0598 until a qualifying implementation change. |
| Candidate Proposal | [Three batches](../proposals/m5-component-quality.md) and [S1 ledger](../history/M5-T600-component-quality.md). |
| Files And ABI Surface | NXVM owns src/app-my5160, test/app-my5160 and its registration. Update x86-nxvm/product/version.h and manifest, Shared root preset references and release files for 0600. All six PCs consume the version. MyNES and MyRaidenII retain their revisions. No RunOS dependency or public ABI change. |
| Applicable Rules | [Guide](../README.md), CONTRIBUTING, [Execution](../../rules/EXECUTION.md), [seven gates](../../rules/CODING.md#seven-review-gates), [architecture](../../rules/ARCHITECTURE.md), [documentation](../../rules/DOCUMENT.md), NXVM design ARCHITECTURE, CODING, ROADMAP and [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Compare XT construction and release against baseline at x64 O3 without App PGO, two ROM sets, 128 warmups and one discarded pair, five alternating pairs of 50000. Check memory, disk and topology on every iteration. Investigate median wall regression above 10% and 1 ms, report CPU and spread. Check documentation, LF, baseline inventory and frozen trees. Cached Windows Large and 19-file release for the shared version transition. Build both widths, expand CTest with -N -V, reconcile both unit sets and x64 integration including XT profile, DMA deadline, real 360K INI boot and session status. Check strict compilation, manifests, product and backend identity, lifecycle and WHP receivers. |
| Expected Markers | Profile and deadline assertions, original XT boot predicate and session status pass. No skipped required cases, reversed edges, duplicate routes or unresolved gate failures. |
| Asset Needs | Existing owner ROMs, INI and media with isolated writes. No assets for admission. Follow release rules for runnable changes. |
| Reporting Requirements | Record all 12 files, edges, seven verdicts, complexity, measurements, diff and verification. Coordinator owns build/t600/s1, 8 GiB, two hours per suite, registered case limits, inspect at 300 s idle, one diagnosed rerun. Preserve hashes and results then clear owned scratch. Agent previews for S2 through S13 stay in their own build/t600 subdirectories until admission. |
| Stop Conditions | Frozen edit, new contract, missing required input, changed guest behavior, unexplained regression or unbounded impact requires review before proceeding. |
| Exit Criteria | Resolve S1 ledger with direct proof, review actual diff and applicable Large evidence, reconcile assets, push and verify clean state. Admit S2 only after S1 closes. Stop after batch one for owner review. |
| Original Owner Request | Govern every component outside the eight frozen trees by directory, then layer from outside in, then across the project. |
| Similar-Issue Sweep | Compare XT construction, firmware and test harness responsibilities with AT and shared PC code. Record common extraction candidates for S14 and S15. |
