# T623 S47 through S56 Windows performance

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S46 P2. S47 through S56 in order with parallel preparation. |
| Admission And Approval | Owner approved standalone Windows throughput work following App migration. |
| Objective | S47 identity, S48 timings, S49 isolation, S50 portable leases, S51 Window overlap, S52 prerequisites, S53 build, S54 profile isolation, S55 I/O, S56 three full runs. |
| Non-goals | No Linux, timeout relaxation, missing tests or previous-run credit. |
| Reference Baseline | fa8914c034. |
| Candidate Proposal | Direct owner approval after S46. |
| Files And ABI Surface | Shared scheduling and owner tests, NXVM desktop probe and evidence. No ABI change. |
| Applicable Rules | Product reading sets, architecture, coding, execution and documentation. |
| Verification | Windows delivery full all three times, all original proofs, hashes, remote. |
| Expected Markers | 1626 obligations including 163 L3, seven desktop checkpoints. |
| Asset Needs | Existing approved Windows fixtures. |
| Reporting Requirements | Eight quality checks, timing and platform limits. |
| Stop Conditions | Missing proof or unsafe publication. |
| Exit Criteria | Windows acceptance and clean pushed tree. |
| Original Owner Request | Restore Windows full qualification below 200 seconds. |
| Similar-Issue Sweep | Selectors, manifests, gates, tests, ownership and delivery. |

## Scope and execution

S47 admission 4e2d23279b. Compared the S46 run 10575b7b inventory
with every final selection.json byte for byte. All matched SHA-256
d53ba0c518755a616cad69f789f2449cca225e093213bea16c14d159b38beb0e.
The S46 incomplete attempt held the portable lease for OB300 103.690 s
and PC110 57.719 s before post_102. Its PC110 recovery took 139.363 s.
Use S41's uninterrupted 388.072 s as historical context only.

S48 25d3f782f5 measures command to monitor acknowledgement including
the next prompt. CTest truncates passing XML output at 1024 bytes.
No distribution of command latencies or root cause for post_102 claimed.

S49 reviewed per-process CreateDesktop, child PID and HWND targeting,
private slots, independent disk and card copies, CMOS input and final
hashes. PC110 fresh supplies the CMOS for cycle. Keep both sequential.
S50 and S51 use per-owner lifecycle leases for these two consumers.
Other modal probes overlap the portable sessions but still serialize
with one another. No cross-desktop keystrokes or global focus injection.
Seven desktop checkpoints remain mandatory at standard speed with original
deadlines, process supervision, pixels, pause, resume, reset, stop,
start, exit, prompt and input integrity assertions.

S52 d22bcaceb9. Only repository.handoff and repository.impact use
disposable Git roots independent of product setup. They still block
acceptance. Keep selected supplier units and every other prerequisite.
Exercise overlap, rejection and scheduling with a single slot. The pilot
185bda11 passed in 228.841 s. Coverage needed two slots but started
near second 74. Give it an early lease and rebalance CPU batches.
Portable starts moved from about 76 s to about 39 s on the first final run.

S53 d05a6d3fa0. A live matching coordinator accounts for its whole
workspace on entry and exit. Nested build processes check cache and
scratch ownership without rescanning the archive. Keep standalone and
slot checks, temp.ini limit, tool digest, stamp refresh and release checks.
The initial post-commit build took 23.785 s. Timings below include
cached builds. Configuration and cache state differ across the pilot
and final runs, so no isolated savings attribution.

S54 retained separate profile locks for 5160 and 5170 and existing PC110
firmware and CMOS exclusions. No proof of safe within-profile overlap.
S55 retained guest-specific DOS and NES staging, immutable input checks
and desktop unchanged-frame and full capture PNG reuse. Shared mutable
copies or region-only keys would lose isolation or evidence.

## S56 acceptance and quality

Three consecutive tools/delivery.cmd full all runs. Eight slots,
private desktops, 300 L0, 890 L1, 255 L2, 163 L3 across 88 batches
and 18 gates per run. No resume or past-run credit. Seconds exclude Git.

| Run | Build | Tests | L3 active | Total |
| --- | ---: | ---: | ---: | ---: |
| run-e76b5fb3-d628-4807-a53f-46decabb27bf | 13.789 | 154.316 | 138.537 | 184.824 |
| run-63681cc3-b1ef-4e27-bfd6-9f8493ddd0bc | 13.980 | 155.995 | 140.080 | 187.477 |
| run-e4af6abb-628f-43e5-9828-ac57f25b61f7 | 13.477 | 154.337 | 138.611 | 185.203 |

1. Performance. Median 185.203 s, range 2.653 s. No guarantee on cold builds.
2. Complexity. Use existing queue, finite ordering and lock release.
3. Boundaries. The coordinator owns budget accounting and the probe owns timing.
4. Economy. Eliminate nested full scans. No second scheduler.
5. Dependencies. Preserve actual suppliers, profile locks and failure propagation.
6. Correspondence. Owner tests exercise scheduling and isolation.
7. Verification. All three passed. Third run release fa1e5183a4 matched
   16 compiled, candidate and installed images. No Linux products.
8. Consistency. Same command, scopes and evidence. No deadline changes.

Archived all eight pilot and final receipts. Cleanup reported the
pre-existing unrelated rc232-m0 after processing. Preserved it. T623 open.
