# M5 T594 S11 - Qualified Core and Board reductions

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after the accepted S10 closure at ba54ebbbc. T594 remains open. |
| Admission And Approval | Owner accepted S10 and previously authorized sequential performance work and incremental integration of proved structural reductions. Admit the next proposal batch. Coordinator and executor share one session. |
| Objective | Deliver the frozen Board PIT deadline, observed prefetch, CPU segment and linear access, FPU BUSY and Board predicate reductions as one release. |
| Non-goals | Preserve observable timing, device and bus order and fault/Debug behavior. Exclude provider-opted-in live fetch, RAM parity fold, and retirement flag deletion. Do not change external media, INI, App source, Lib, Emulator or SoftPC. |
| Reference Baseline | Published S9 2353981d3, S10 review 816680aa9 and closure ba54ebbbc. Frozen patch SHA-256 9b9ad4f2b3d1689e541df1354b6c39cd143743ac2ba4c88a937cb39dffe25449. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md) and [S10 review](../etc/evidence/t594-s10-execution-latency-review.md). |
| Files And ABI Surface | Shared X86 Core and X86 NXVM production and their tests/manifests. Expected +129/-126 production, +92/-12 tests and +17/-17 manifests. Existing bounded CPU prefetch callback and Board PIT marker change; no App interface change or second path. Deployment targets are NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII, x64 and x86. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared execution, architecture, coding and documentation rules, NXVM roadmap, architecture, layout and source policy. Read MyNES and MyRaidenII receiver requirements before refreshing their artifacts. |
| Verification | Review actual diff and four manifests. Reconcile existing no-PGO exact fixed-work and cross-profile witnesses for this patch. Reuse the stable Ninja/ccache graphs and refresh PGO for the selected release. Build all products, run both full unit and integration inventories, verify sixteen EXEs and receive both exact MyOB300 release binaries. |
| Expected Markers | Fixed 2,000,000 retirements, 12,429,020 ticks, PC E4FD5 and digest 4b81a34b5fd72b2a in the established pre-PGO workload. Existing ROM/RAM negative witness, bus/lock/DMA and PIT/FPU tests remain applicable. Track DOS boot, first DIR, echo and pause without lowering the inherited targets. |
| Asset Needs | Existing cached x64/x86 Release graphs, explicit repository ccache, read-only BYOB fixtures and build/t594-s11 scratch. Hidden jobs, eight build workers, 900 seconds per qualification phase, 1500 seconds publication, 4 GiB scratch. |
| Reporting Requirements | Actual diff by component, exact-source focused and full gates, receiving and all artifact identities, plus unverified environments and remaining latency limits. |
| Stop Conditions | Source freeze drift, guest or timing mismatch, failed qualification or manifest, release inconsistency, or material regression requiring isolation. |
| Exit Criteria | Actual diff and all evidence reviewed, both full inventories complete, sixteen artifact identities verified, receiving evidence recorded and delivery pushed with clean worktree and verified remote. Close after acceptance. |
| Original Owner Request | Progressively land correct work reductions, investigate regressions, and publish all sixteen EXEs coherently. |
| Similar-Issue Sweep | Review PIT mutation/reset/unbind, mixed ROM/RAM, MMIO and alias routing, cache and transaction exclusions, 486SX FPU timing and NEC prefixes. |

## Verified Core and Board release

The frozen PIT deadline, observed prefetch, CPU access and FPU BUSY
batch passed all four manifests and dual-width release qualification.
Each width passed 716 unit and 48 integration tests. All sixteen
release artifact identities are verified.
[Release receipt](../etc/evidence/t594-s11-core-board-release.json)

| Host | DOS prompt | First DIR | Largest key echo | Pause |
| --- | ---: | ---: | ---: | ---: |
| x64 | 23.047 s | 1.844 s | 406 ms | 47 ms |
| x86 | 34.344 s | 2.640 s | 78 ms | 47 ms |

The first x64 key-echo run exceeded 250 ms. A targeted pass with the same
release executable reached 219 ms, compared with 78 ms for the S9 executable
on the same probe. This retest met the absolute budget and still shows slower
x64 echo than the paired S9 reference. Both widths remain above the one-second
first-DIR target.
