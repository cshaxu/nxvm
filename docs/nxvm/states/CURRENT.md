# M5 T594 - Shared x86 execution architecture and latency

S39 research delivery `6483f8b2b` is accepted and closed. S40 implementation is
active; T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md) |
[S39 evidence](../etc/evidence/t594-s39-windows-throughput.md)

## S40 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S40; one-session coordinator and executor. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's standing automatic acceptance and incremental optimization authorization. S39 closes first after pushed delivery, actual-change review, research gates and cleanup. |
| Objective | Integrate S39's checked prepared-TLB-way reuse, eliminating the second search on a surviving hit while preserving architectural behavior; deliver complete cached both-width qualification and all sixteen products. |
| Non-goals | No larger TLB, new persistent cache, permission or A/D shortcut, App-specific CPU branch, public API extension, guest timing downgrade, mouse sensitivity change or claim that this small change solves Windows throughput. |
| Reference Baseline | 6483f8b2b; S38 production and sixteen artifacts unchanged through S39. Exact candidate and original source hashes, twelve existing fixture runs, twelve crossing-page invalidation cases and eight equal-work screens are retained in S39 evidence. |
| Candidate Proposal | Replace the private translation's one-byte hit Boolean with the prepared way; validate its live valid/tag before reuse in existing fill, otherwise use the original search. Preserve all entry publication and tree replacement operations. Add only the necessary invalidation case to the existing TLB fixture. |
| Files And ABI Surface | Shared src/x86-core/cpu/cpu_instructions.c (+12/-8 design), test/x86-core/cpu/cpu_tlb_smoke.c (estimated +35-45/-1), and both manifests. No public ABI or persistent state growth. Shared consumers: NXVM PC family, MyNES and MyRaidenII; refresh the mandated sixteen artifacts without unrelated App source changes. NXVM governance records own this task. |
| Applicable Rules | NXVM guide and CONTRIBUTING; shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT; NXVM architecture, layout, UI and source policy; coding/architecture governance skills. CPU owns its TLB, one fill/search/replacement mechanism, no reverse dependencies or protected media imports. |
| Verification | Review exact diff and unchanged private-structure size. Existing TLB, execution paging and cache assertions plus minimal cross-page invalidation regression, both widths. Complete cached builds and registered unit/integration suites in stable Ninja trees, source-matched PGO training separately, sixteen publication identities/PE widths and unchanged owner inputs. Manifest/dependency/docs/LF/whitespace checks. |
| Expected Markers | CPU:TLB:OK and normal existing suite markers; original and candidate fixed-work results already agree. No failed/skipped test silently counted as passed; publication receipts match all sixteen delivered files. |
| Asset Needs | Existing BYOB assets and stable build/.ninja and build/.ccache only. Owned scratch build/t594-s40, cap 512 MiB, no new media copies unless needed by an existing test. Hidden background jobs; stage budgets 180 seconds for isolated checks, 900 seconds for build/train/full-suite stages with progress monitoring; existing integration-specific budgets retained. |
| Reporting Requirements | Actual production/test/manifest diff; structural reduction separately from measured throughput; full qualification and release identities, exact pushed commits, limitations and cleanup. A failed stage retains its evidence and receives targeted diagnosis rather than a blind full rerun. |
| Stop Conditions | No unexplained guest state/tick/exception difference, invalidated-slot reuse, original input mutation or unrelated edits. Do not broaden the contract or hide qualification failures. Preserve current source/fixtures as owners and existing fallbacks. |
| Exit Criteria | Exact design implemented and reviewed; necessary regressions and full mandated cached qualification pass; sixteen current artifacts deployed, owner inputs preserved; scoped commits immediately pushed, scratch cleaned and workspace clean. Standing acceptance may close S40; generic Windows performance work continues afterward. |
| Original Owner Request | Improve shared x86 execution throughput. Useful code/work reductions should be integrated absent material regression, even without a demonstrated DIR improvement. Latest Windows mouse/program-launch slowness remains a general execution-performance concern. |
| Similar-Issue Sweep | TLB hit/miss, both page preparations, second-page invalidation, preview/read-only path, clean-to-dirty transition, permissions, test-register access, 386/AM386SXLV/486 replacement and no-paging behavior. No retained hint may outlive its stack-local translation. |
