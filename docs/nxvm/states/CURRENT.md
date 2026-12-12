# M5 T594 - Shared x86 execution architecture and latency

S64 closed. S65 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S65. One session coordinator and executor. |
| Admission And Approval | Standing owner authorization for x86 execution performance improvements and automatic acceptance following S64. No exceptions. |
| Objective | Implement the S64 initial opcode short circuit in the one execution path. |
| Non-goals | No guest timing, device, prefetch policy, ABI, profile or other product behavior changes. |
| Reference Baseline | S64 receipt and experiment against d96d6197a, published S62. |
| Candidate Proposal | Apply the measured first-iteration guard, retaining all subsequent reads and original fallback. |
| Files And ABI Surface | Shared X86 Core cpu_instructions.c and manifest. Receive across NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII. No public surface delta. |
| Applicable Rules | Guide, CONTRIBUTING, execution, documentation, architecture and coding rules, layout, roadmap, queue and source policy. |
| Verification | Match scratch source, verify manifest and focused tests, retrain from uncached-profile graph, cached all-product dual Release publication, specialized gates, both unit and integration suites, identity, LF, documentation, diff and push checks. |
| Expected Markers | S64 fixed outcomes and deployed hashes, all registered cases pass with no skips. |
| Asset Needs | Existing external build inputs and integration copies only. Preserve original owner data. |
| Reporting Requirements | Record pre-PGO limits separately from deployment, tests, exact files, artifact hashes and commits. |
| Stop Conditions | Own build/t594-s65 only, 256 MiB logs, 20 minutes per training or test stage and 40 minutes publish. Stop on failure, mismatched deployment or ownership. |
| Exit Criteria | Verified Shared delta and all sixteen releases, tests passed, scoped commits pushed, scratch cleaned and reviewed. |
| Original Owner Request | Reduce redundant execution work for PC110 startup and general x86 while preserving existing products. |
| Similar-Issue Sweep | Initial byte, prefix continuation, diagnostic invalidation, V30 wrap, NEC emulation, page and exception behavior per S64. |
