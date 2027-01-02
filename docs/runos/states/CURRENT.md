# RunOS status

## M1 Td S6 governance

Identifier Mode: Governance after S5 at owner direction.
Insert bounded MMIO, linear display and Windows 2000 power qualification before XP. Suspend XP staging at T19 S1 P2.
Review the queue, proposal boundaries and execution rules against f6fb5f4e6.
Documentation only. No code, ABI, media or artifact change. P1 admission,
P2 plan and review. Require four documentation gates, RunOS check,
diff and remote verification. Stop on lost scope or conflicting ownership.

Closed after 3bd3fbdb1. Reviewed T13, T16, T18, retained media scope,
[queue](QUEUE.md) and roadmap. Four documentation gates, RunOS check and
diff required for delivery. No numeric admission or preview change.

## M1 Td S7 governance

Identifier Mode: Governance after S6. At d0580feaf the owner required
RunOS-only integration during every RunOS task including Shared changes.
P1 admit, Shared P2 execution rule, runos P3 queue and review. Scope:
documentation only. Keep all affected builds, units, checks and releases,
frozen trees and RunOS guest coverage. No ABI or release change. Review
execution tiers, delivery receipts and queue. Require four documentation
gates, RunOS check, diff and remote. Stop on lost scope. Implementation
belongs to the first technical delivery.

Closed after 9c7c8d697. Reviewed affected builds, integration selection and
receipt separation. Four product checks, RunOS governance and diff passed.

## M1 Td S8 governance

Identifier Mode: Governance after Td S7. Suspend T23 S9 at 10363a488
after development diagnostics. Owner approved the mouse and frame
pacing amendment and two queued device studies. P1 admit. P2 review
and deliver RunOS CURRENT, QUEUE, ROADMAP, PERFORMANCE and proposal
index, XP, WHP I/O and VGA, and native device proposals. No technical
inputs, ABI, media, release or baseline changes. No new technical T.
Keep the existing S9, both ten-second requirements, all four WHP
workstreams and stock-driver evidence. Check numbering, order,
cross-links and scope with four document gates, RunOS check, diff
and remote. Stop on lost scope or mixed ownership. Resume T23 S9
after delivery with all implementation and validation work preserved.

Closed with P2 after P1 a64e3b0fd. Reviewed all eight documents.
One XP S9 includes mouse response and pacing. After T23, keep WHP
execution before native devices, then paired performance and M1 exit.
No numbers reserved or delivery credit transferred. Resume T23 S9.

## M1 Td S9 planning review

| Field | Required record |
| --- | --- |
| Identifier Mode | Governance following Td S8. Correct scope after T608 S8 P10 06e36772c. |
| Admission And Approval | Owner at 77dfb902b directs T25, M1 and later milestone planning. P1 separates the draft from P9 e26e6b037. P2 delivers the reviewed plan. |
| Objective | Reconcile S8 with S9–S16, plan full VBE, reliability, NT5 device recognition and later graphics. |
| Non-goals | No runtime, media, publication, shared edit, timing waiver or T608 selector change. |
| Reference Baseline | [S16](../history/M1-T25-native.md#s16-mouse-capture), S8 timing hold and T608 S8 handoff. |
| Candidate Proposal | [Display and native devices](../history/M1-T25-native-proposal.md#t25-remaining-sequence). |
| Files And ABI Surface | RunOS CURRENT, QUEUE, proposal and index, ROADMAP, ARCHITECTURE and PERFORMANCE. No ABI. |
| Applicable Rules | Product reading set, shared execution, documentation, architecture, coding and source policy. |
| Verification | Four document gates, RunOS check, link and diff review. Verify scoped delivery and remote separately. |
| Expected Markers | One pending S8 gate, ordered follow-up, independent device and GPU exits. |
| Asset Needs | Documentation only. No guest, new disk or release. |
| Reporting Requirements | Record timing attribution limits, ownership, unresolved evidence and handoff. |
| Stop Conditions | Concurrent edits to these paths, mixed delivery or loss of an existing requirement. |
| Exit Criteria | Review sequence, dependencies and evidence against owner annotations. Leave T25 suspended until handback. |
| Original Owner Request | 按照我的审计意见，修改本T的S任务序列、本M的T任务序列，以及后续M任务的对应T任务安排。 |
| Parallel ownership | Coordinator owns guest sessions, integration, gates and Git. share43 owns glass.c and shared_process.h. present43 reviews packet and clip handling. dwm43 reviews activation. No independent builds. |
| Similar-Issue Sweep | Check stale ATI, BAR2, Adaptive toggle, old timing claims, NT6 and legacy placement. |

Closed after P1 d25ef384d. T608 S8 P9 inadvertently included seven
drafts during owner grouping. P1 isolated them without rewriting master.
P2 independently delivers the reviewed sequence. T25 retains its S8
timing hold, S17 reliability through S21 delivery and RunOS-only
integration. Device recognition and paired performance remain separate.
Compare shutdown at matching dwell times. No technical credit here.
T608 S8 handback verified at 06e36772c. Four product gates, RunOS
structure, links and whitespace required before push.

## M1 Td S10 closed packet marker

Governance after Td S9. Owner directed T25 closure, then NXVM T608 S10.
P1 corrects the obsolete active heading left at 281e035d9. The shared
selector matched the heading alone during build a45d2726. Reviewed
the RunOS guide, shared execution, documentation and baseline selector.
Only this status file changes. Require four documentation gates, RunOS
check, diff, remote and unrestricted NXVM selection on the next build.
No scope change to active RunOS tasks. Closed by this correction.

## M2 Td S1 guest architecture scope

Identifier Mode: Governance. Owner excludes x64 guests after T30 S2.
P1 aligns the product goal, queue, roadmap and hardware and display
qualification notes. Reviewed the RunOS guide, M2 scope and shared
execution and documentation rules. Preserve DOS, 32-bit x86 guests,
the x64 WHP host and shared ABI checks. Stop on conflicting guest
requirements. Four documentation gates, RunOS check, diff and remote
verification required. Closed by this documentation change only.

## Status

M1 closed. M2 T30 S2 [synchronized window close](../history/M2-T30-close.md) closed. [T31 host optical](../history/M2-T31-optical.md) closed after 5e99b81ac6. [T32 SVGA](../history/M2-T32-svga.md) closed after [S6](../history/M2-T32-svga.md#s6-acceptance-and-eight-area-review) at technical baseline 0d39a3833f.
[T33 shared optical controllers](../history/M2-T33-storage.md) closed after 9aec230184.

[T34 optical boot](../history/M2-T34-boot.md) closed after d5da57c696.

[T35 optical throughput](../history/M2-T35-throughput.md) first closed after 59310d1e73.
Reopened at 65fa79ff7a. S11 delivered through 664ed30e32. Vista loader reads 0.882 s in diagnostics,
WinPE command 0.703 s on release. T35 closed at S22 after acd0fd32aa. Vista loader 644.19 ms.
500 MiB/s challenge missed. See T35 for release command timings.

T35 reopened at S23. Delivered after 49edbd5cbf and paused for NXVM handoff.
See T35 for remaining attribution limits and throughput gap.

T36 [Vista RTM](../history/M2-T36-vista.md#t36-closure) closed after 0dee73d9b2 by owner acceptance. T37 closed after S10. See [Queue](QUEUE.md).

## M2 Td S2 network queue

Identifier Mode: Governance after M2 Td S1. At c1d9645cdf the owner
requests a separate [network task](../proposals/m2-network.md) first
after T36, then Windows 7. P1 reviews queue, index, proposal and roadmap.
No technical admission, product change or external connectivity. Require
document checks, diff and verified push. Resume T36 performance.
Closed on this planning delivery. No technical number reserved.

## M2 Td S3 installed guest performance baseline

Identifier Mode: Governance after M2 Td S2. At cad5f1ce4e the owner
selected no mounted DVD and one NAT adapter for subsequent benchmarks.
P1 records the [performance rule](../design/PERFORMANCE.md) and observed
cold timings. Keep optical and network functionality checks independent.
Review T36, T37, reading set, media policy, execution, scope and evidence.
No implementation, ABI, default configuration, preview or queue change.
Stop on ambiguous media or ownership. Require documentation gates, RunOS
check, diff and actual remote verification.
Reviewed the network delivery, performance evidence, links and unchanged
queue. Closed with this documentation delivery.

## M2 Td S4 GPU qualification planning

Governance after Td S3 at 79d9b7c4ae. Owner requested one GPU task
after T43. P1 reconciles the proposals, WDDM design, roadmap, queue,
debt and status. Preserve all guest and host coverage. Check references,
four documentation gates, actual paths, whitespace and remote.
No technical admission, media, build or release changes.
Closed on this planning delivery. T44 remains a candidate.

## M2 Td S5 single VP handoff

Governance after Td S4 at 116d750af2. Owner approved separate
graphics and single-VP delivery. P1 reviews the queue, roadmap,
WDDM contract and proposals. Preserve graphics gates, S28 evidence
and all measured limits. Check four documentation gates, RunOS check,
links, diff and remote. No code, media or release changes.
Closed with this planning delivery. T44 remains active.

## Active packet

### M2 T48 S8 Integrated qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S7](../history/M2-T48-performance.md#s7-disposition) 24d5324649. |
| Admission And Approval | T48 owner approval including fixes and normal delivery. |
| Original Owner Request | Close known performance gaps without losing existing advantages. |
| Objective | Deliver the integrated candidate once, prove affected execution and report each comparison separately. |
| Non-goals | No old builds, unrelated republishing, forced DPI, dual VP, physical disk access or installed guest edits. |
| Reference Baseline | [Comparison](../history/M2-T47-comparison.md), [admission ledger](../history/M2-T48-performance.md#s1-admission-ledger) and S2 through S7 records. |
| Candidate Proposal | [Acceptance](../proposals/m2-performance-gaps.md#verification-and-handoff). |
| Files And ABI Surface | Affected release images, RunOS evidence, temporary probes. Repair only demonstrated failures in their owning paths. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [performance](../design/PERFORMANCE.md), [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Full affected delivery on private desktops, fresh identities, reviewed Git handoff. S3 VGA payload and T47 checks, independent guest add-on evidence, no control build. |
| Expected Markers | Preserve checksums and coverage. Per guest compare useful work, disk, optical, 100 echoes and 4 MiB receive. Keep S2 idle, S4 motion, S5 input and redraw, S6 lifecycle and S7 control budgets. Count failures separately. |
| Asset Needs | Hashed Overlay parents on Z, one VP, NAT, ambient DPI. Owned temporary media when needed. |
| Reporting Requirements | Eight checks, deployed hashes, actual remote, elapsed and count ledger. No speed claim for unsupported cells. |
| Stop Conditions | Stop affected action on media ambiguity, conflicting writer, unexplained regression or integrity failure. Preserve failed receipts and resume only affected work. |
| Exit Criteria | All mandatory proofs, no unexplained regression, explicit disposition of residuals. |
| Similar-Issue Sweep | Every affected layer, old guests, repeat strings, idle, resources, lifecycle, shared consumers and stale receipts. |

[S8 disposition](../history/M2-T48-performance.md#s8-disposition).
Functional delivery published through f92f3b1f45. Performance acceptance
held for XP reads and Vista TCP attribution after REP repair. Preserve the remaining
peer and display gaps. No historical control or successor admitted.

### S8 focused repair

Resume only the explained REP path within S8. One optional population
hint delayed per incomplete page transfer in Class C x86-core-whp.
No change to REP retirement, demand mapping, guest time or the public
ABI. Check one-shot deferral, reset and independent deadlines. Keep
[the released sample](../history/M2-T48-performance.md#s8-publication)
and prior failures. One revised T47 synthetic workload on the resulting
release, eight passes of 32000 words, same private desktop, checksums,
zero read and fill errors, 60 second limit. Preserve scalar advantages,
beat 103.90 ns per word and compare to 79.86 and 80.72 without claiming
sustained parity from one timing. Keep per-page diagnostic attribution
separate. Requalify the affected union once after corrections. Other
unexplained samples stay open. No historical binaries.

[REP correction](../history/M2-T48-performance.md#s8-correction-qualification)
qualified through 4790b74f10. Continue current-version diagnostic
attribution of [read gaps](../history/M2-T48-performance.md#s8-read-gap-attribution)
and Vista TCP under the original S8 scope. No additional release or
historical control for diagnosis. Preserve the failed PC110 and DOS
attempts. No change to the PC observer or other product behavior.

## Completed M2 packets

### M2 T48 S7 Clock accuracy and recovery

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S6](../history/M2-T48-performance.md#s6-disposition). |
| Admission And Approval | T48 owner approval. No guest policy, direct media, dual VP or DPI changes. |
| Original Owner Request | Close gaps and protect faster paths. |
| Objective | Bound guest QPC against host elapsed time and verify active, halt, pause and resume semantics. Assess wake deadlines against the storage and idle evidence. |
| Non-goals | No clock scaling, spin, timer policy change without proof, frozen code or rerun of historical binaries. |
| Reference Baseline | [T45 clocks](../history/M2-T45-single-vp.md#s4-p10-partition-and-board-clocks), [S2](../history/M2-T48-performance.md#nt6-attribution-pass), [S3](../history/M2-T48-performance.md#s3-p4-deadlines-and-pcscsi). |
| Candidate Proposal | [Clock checks](../proposals/m2-performance-gaps.md#admission-and-ranking). |
| Files And ABI Surface | RunOS Machine, local diagnostics, corresponding checks and records. Retain public ABI and device rates. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [performance](../design/PERFORMANCE.md), [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Reuse S6 clock pairs, T45 device traces and pic tests, focused Machine control audit on the current graph. Refine only inconclusive time bounds with the compact stamp reader. Joint verification in S8. |
| Expected Markers | QPC absolute rate error at most 0.1 percent over 80 seconds. Report uncertainty. Pause and resume p95 at most 20 ms each on busy and halted workloads. No paused progress or lost delivery. |
| Asset Needs | Same single VP, private desktop, Overlay and parent checks as S6 if needed. |
| Reporting Requirements | Keep guest QPC, actual time and interrupt delivery distinct. State idle and clock gaps. |
| Stop Conditions | Stop on clock reversal outside reset, guest corruption, stuck control or parent change. |
| Exit Criteria | Correct proven regressions and transfer remaining evidence requirements explicitly to S8. |
| Similar-Issue Sweep | PIT, PM, RTC, APIC, PIC, HLT, write slice, idle cancellation and control reset. |

Closed with [S7 disposition](../history/M2-T48-performance.md#s7-disposition) after 24d5324649. Retain calibration and idle limits.

### M2 T48 S6 Startup reset and shutdown

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S5](../history/M2-T48-performance.md#s5-disposition) 44db654e8d. |
| Admission And Approval | Owner approved T48 and production fixes. |
| Original Owner Request | Close measured gaps while preserving faster paths. |
| Objective | Attribute slow starts and Vista shutdown. Check normal restart, recovery and intermittent launch failure. |
| Non-goals | No changes to service policy, installed disks, shared frozen components, VP count or DPI. No Windows 2000 early exit change or speed claim. |
| Reference Baseline | [Published observations](../history/M2-T45-single-vp.md#s8-p3-published-lifecycle-observations) and [comparison](../history/M2-T47-comparison.md). |
| Candidate Proposal | [Lifecycle](../proposals/m2-performance-gaps.md#admission-and-ranking). |
| Files And ABI Surface | RunOS board, Machine, product and matching tests only for proved defects. Local diagnostics and records. No ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [performance](../design/PERFORMANCE.md), [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Reuse matching records. One serial private desktop Overlay per missing profile. One VP, 2 GiB, NAT, no optical, ambient DPI. Check installed parent hashes. Joint release in S8. |
| Expected Markers | Process creation to taskbar and visible interactive Start separately. Normal restart to responsive session. Window close 20 seconds after taskbar to process exit. Investigate any regression against comparable T47 samples. |
| Asset Needs | Windows 2000, XP, Vista SP2 and Win7 SP1 installed parents read only. |
| Reporting Requirements | Per guest elapsed, CPU, guest and host wait evidence, uncertainty and disposition. |
| Stop Conditions | Stop affected measurements for parent mismatch, unexpected media, ambiguous interaction or failure to shut down normally. |
| Exit Criteria | Reconcile measured gaps, retain demonstrated fixes only and flag unresolved or unmatched observations for joint qualification. |
| Similar-Issue Sweep | Check shutdown versus reboot, control and power transitions, timeout, reset and previous startup failures. |

Closed with [S6 disposition](../history/M2-T48-performance.md#s6-disposition) after 3ae5b5c6e0. Retain both WHP failure classes.

### M2 T48 S5 Input and complete redraw

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S4](../history/M2-T48-performance.md#s4-disposition) 96af6ba0a4. |
| Admission And Approval | Owner approved T48, direct production fixes and reusable evidence. |
| Original Owner Request | Close gaps while protecting current advantages. |
| Objective | Locate avoidable latency from geometry to guest resize and from input to visible paint. Keep exact sizing and display compatibility. |
| Non-goals | No frozen code, permanent guest changes, guest policy, DPI override or dual VP. No old build rerun. |
| Reference Baseline | [T45 mode cost](../history/M2-T45-single-vp.md#runguest-timing) and [P8](../history/M2-T45-single-vp.md#s8-p8-installed-graphics-pair). |
| Candidate Proposal | [S5](../proposals/m2-performance-gaps.md#admission-and-ranking). |
| Files And ABI Surface | RunOS Machine display and input, WDDM and RunGuest implementation and matching checks if justified. Local diagnostics and RunOS records. Keep public contracts. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [performance](../design/PERFORMANCE.md), [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Reconcile existing samples. Test candidates in isolated Win7 SP1 and Vista SP2 Overlays. Joint delivery after code completion. |
| Expected Markers | Per profile 20 alternating maximize/restore requests including first, exact guest dimensions and all four marks, complete p95 at most 200 ms. Keyboard and pointer p95 to visible response at most 30 ms separately. Report misses and sampling limits. |
| Asset Needs | Installed parents read only. Temporary kit when required, one VP, 2 GiB, NAT, no DVD, ambient DPI, private desktop. |
| Reporting Requirements | Separate host size, guest notification, apply, first new mode and complete redraw. Keep success counts, CPU and latency tradeoffs. |
| Stop Conditions | Stop affected path on media conflict, stale display, lost input or ambiguous completion. |
| Exit Criteria | Retain only justified changes without missed transitions. Record unresolved costs and recheck in S8. |
| Similar-Issue Sweep | Check drag completion, first and later transitions, restore, full screen, bootstrap and older driver fallback. |

Closed with [S5 disposition](../history/M2-T48-performance.md#s5-disposition) after 44db654e8d. S8 retains visible latency checks.

### M2 T48 S4 Runnable threads and long frames

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S3](../history/M2-T48-performance.md#s3-residual-work) 00294d43e1. |
| Admission And Approval | T48 owner approval. Keep single VP and ambient host DPI. |
| Original Owner Request | Close measured gaps while preserving faster paths. |
| Objective | Separate missing movement, guest dispatch, compositor phase, submission, scan and client observation. Identify avoidable waits and protect input. |
| Non-goals | No guest policy, display clock, frozen code, priority or workload changes. No old binary comparisons. |
| Reference Baseline | [T45 movement](../history/M2-T45-single-vp.md#s8-p24-long-scans-and-guest-position-delivery) and [S2](../history/M2-T48-performance.md#nt6-attribution-pass). |
| Candidate Proposal | [S4](../proposals/m2-performance-gaps.md#admission-and-ranking). |
| Files And ABI Surface | RunOS Machine internal scheduling and matching tests if justified, local probes and RunOS records. No ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [performance](../design/PERFORMANCE.md), [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Reuse event records first. Validate changes on Win7 SP1 and Vista SP2 in separate installed Overlays. Joint acceptance after code completion. |
| Expected Markers | Account long frames by stage. Preserve 60 Hz and hardware composition. Report absolute interval tails, observation gaps and input. |
| Asset Needs | Private desktop. Installed parents read only. One VP, 2 GiB, NAT for product measurements. No optical media or personal VM. |
| Reporting Requirements | Distinguish guest, VP, host and sampling. No CPU attribution from wall alone. Preserve failures. |
| Stop Conditions | Stop the affected path on uncertain ownership, altered digest or lost event ordering. |
| Exit Criteria | Document supported remedies and measured limits. Retain only proven changes. Revisit gaps at S8. |
| Similar-Issue Sweep | Inspect deadline, wake, IRQ, scan and overlap on both NT6 profiles. |

Closed with [S4 disposition](../history/M2-T48-performance.md#s4-disposition) after b871a07185. Visible tails remain open.

### M2 T48 S3 Storage and residual comparison costs

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S2](../history/M2-T48-performance.md#decision). |
| Admission And Approval | Owner approved T48 and evidence-backed production fixes. Promote storage within T48. No Class A or B changes. |
| Original Owner Request | Close known gaps while preserving advantages. |
| Objective | Attribute NT6 temporary disk deficits to request count, guest waits, service and controller work. Eliminate proved unnecessary transfers. Account remaining T47 CPU, optical, legacy VGA and network gaps separately. |
| Non-goals | No disk policy change, timing shortcuts, dropped IRQ, weakened error handling, historical reruns or unrelated product change. |
| Reference Baseline | [T47 comparison](../history/M2-T47-comparison.md#b-through-d-guest-screening) 32 MiB per direction, [S2](../history/M2-T48-performance.md#nt6-attribution-pass) port traffic. |
| Candidate Proposal | [Performance gaps](../proposals/m2-performance-gaps.md#t47-measurement-handoff). |
| Files And ABI Surface | Shared Class D ibmpc-hardware HDC and Board media transfer, PCscsi DMA service readiness, Class C x86-core-whp internal bounded real-mode port and display memory execution, unit tests and manifests. No public ABI change. RunOS private Board and Storage, tests and records. Keep other HDC consumers NXVM, 5160, 5170, MyPC110 and MyOB300 on their existing record semantics. No change to KVM or other Apps. Separate Shared and runos commits. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [performance](../design/PERFORMANCE.md), [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Shared HDC and media checks, RunOS VHD direct and Overlay, targeted private desktop NT6 measurements and XP/2000 PCscsi with the T47 generated disc. Check WHP interrupt boundaries, operand flags and the T47 real-mode device fixture. Keep Setup write slice, PRD bounds and IRQ14. Joint verification by affected consumer union after code completion, other products isolated. |
| Expected Markers | Exact data and task file state, reads and writes per MiB, cumulative service and wall, NT6 goal 119.49 / 479.53 and 164.83 / 394.66 MiB/s respectively, preserve NT5 gains. No equivalence claim across unlike controllers. |
| Asset Needs | Verified installed Overlay, 2 GiB, one VP, NAT, ambient DPI. Disposable fixtures only for media tests. No personal machines. Permit the temporary T47 read-only optical fixture on NT5. |
| Reporting Requirements | Distinguish guest, host, controller and backing. Record retained changes, rejections, remaining uncertainty, measured cost and limitations. |
| Stop Conditions | Stop affected path on data mismatch, ambiguous partial completion, lost isolation or altered parent. |
| Exit Criteria | Retain measured and tested improvements only. Reconcile residuals by workload. No parity credit for missing paths. |
| Similar-Issue Sweep | Check LBA28/48, CHS, PIO, optical, record metadata, partial failures, reset, cancel, read-only and footer bounds. |

Closed with [S3 residual work](../history/M2-T48-performance.md#s3-residual-work) after f9f36095ef. Joint release pending S8.

### M2 T48 S2 Idle CPU and wake attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S1](../history/M2-T48-performance.md#s1-disposition) 2177be9c25. |
| Admission And Approval | Owner approved T48 and directed closing known performance gaps while retaining advantages. No new exception. |
| Original Owner Request | Close the performance gaps to other emulators and keep the faster paths. |
| Objective | Separate active guest work, PM reads, internal halt, wake callbacks, scan cost and host overhead. Remove proven redundant work and verify the retained path. |
| Non-goals | No guest service changes, masked interrupt shortcuts, suppressed reads, time scaling, dual VP, frozen edits or unrelated desktop changes. |
| Reference Baseline | S1, T45 S6 diagnostic, T46 and T47 installed guest measurements. Keep isolated and NAT samples separate. |
| Candidate Proposal | [Performance gaps](../proposals/m2-performance-gaps.md#starting-evidence-and-targets). |
| Files And ABI Surface | RunOS private Machine, Board and matching tests if indicated, task records and disposable probes. No public ABI change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [coding](../design/CODING.md), [architecture](../design/ARCHITECTURE.md), [performance](../design/PERFORMANCE.md) and [disks](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Select private desktop. Measure 60 s with no input from 20 s after taskbar and a second settled minute on the same boot. Group callbacks, VP time, exits, PM and actual display work. Reuse valid earlier traces. Exercise relevant focused checks before joint delivery. Run four documentation gates and RunOS check. |
| Expected Markers | CPU seconds per minute, single-core percent versus 2%, wake counts and costs, PM and actual frame counts. Exclude setup, failed desktop detection and unverified login. Separate real changes from duplicate transfers. |
| Asset Needs | Protected installed Overlay, one VP, 2 GiB, NAT, no optical media, ambient DPI, Vista SP2 and Win7 SP1 first. No personal machines. |
| Reporting Requirements | Report diagnosis before changes, cost, outcome, open limits and any regression. Separate diagnostic from deployed numbers. |
| Stop Conditions | Stop affected runs on lost isolation, unverified backing, time or IRQ inconsistency, broken input, reset or resource lifetime. |
| Exit Criteria | Account measured causes and unresolved share. Retain only justified fixes. Carry misses into joint acceptance without parity claims. |
| Similar-Issue Sweep | Check GPU and routed-link waits, early returns, device deadlines, HLT and PM source across all four profiles. Preserve T47 wake delivery, direct writes and reset. |

Closed with [S2 attribution](../history/M2-T48-performance.md#s2-idle-cpu-and-wake-attribution) at 7e4c8575f2. All four idle goals remain open.

### M2 T48 S1 Single-VP cost attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | New M2 T48 S1 after [T47 closure](../history/M2-T47-comparison.md#t47-closure). |
| Admission And Approval | Owner approved admission in conversation at 4fb2320881 for the queue head. No exceptions. |
| Original Owner Request | Close known RunOS performance gaps to other emulators while retaining existing advantages. Include the five comparison follow-ups. |
| Objective | Reconcile [T45 through T47 results](../history/M2-T48-performance.md#s1-admission-ledger), identify missing minimal WHP ratios and rank recoverable costs by benefit, confidence, effort and risk. |
| Non-goals | No new product behavior in S1, dual VP, frozen presentation work, guest policy changes, forced native 1080p or historical build reruns. |
| Reference Baseline | 4fb2320881, release 965cf28506. Preserve T46 preparation and T47 receive changes and failures. |
| Candidate Proposal | [Single-VP performance gaps](../proposals/m2-performance-gaps.md). |
| Files And ABI Surface | RunOS task records and bounded temporary measurement fixtures only. No ABI or receiver changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), [execution](../../rules/EXECUTION.md), [documentation](../../rules/DOCUMENT.md), [quality gates](../../rules/CODING.md#eight-review-gates), [performance](../design/PERFORMANCE.md), [disk policy](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Check four documentation gates, RunOS check, links and diff. Reuse matched rows. For missing ratios compare identical checked integer and RAM work to minimal WHP on one VP, separating first touch, exits, continuation, HLT and scheduling. |
| Expected Markers | Checked work and elapsed time per path, 98% integer and 95% sequential, random and paged memory targets. Mark unsupported or unmeasured rows explicitly. |
| Asset Needs | Existing records first. Only if needed, serial protected Overlay guests with one NAT adapter, no optical media for lifecycle, host DPI. No personal VMs. |
| Reporting Requirements | Report initial evidence, comparability limits, measured losses and recommended order before implementation. |
| Stop Conditions | Stop affected measurement on unsafe disk access, mismatched work, clock inconsistency or loss of isolation. No ranking on invalid pairs. |
| Exit Criteria | Reconciled ledger with uncertainty, confirmed or explicitly blocked ratios, ranked owners and measurable next steps. S8 retains joint qualification. |
| Similar-Issue Sweep | Check all four systems for shared mechanisms, avoid double counting waits, retain [T45 risks](TODO.md#t45-residual-risks) and the accepted Windows 2000 exit exclusion. |

Closed with [S1 evidence](../history/M2-T48-performance.md#s1-minimal-whp-and-release).

### M2 T47 S3 Attribution and active network wake

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S2 screening](../history/M2-T47-comparison.md#s2-screening) 63186d839c. |
| Admission And Approval | Owner approved T47 after T46 and delegated parallel preparation and staged execution. |
| Original Owner Request | Measure RunOS, QEMU and VirtualBox on installed Windows 2000, XP, Vista SP2 and Windows 7 SP1. Explain gaps and improvement opportunities. |
| Objective | Resolve verified network wake cost and classify remaining gaps, device repeatability and accelerated display support. |
| Non-goals | No installed disk changes, host driver changes, multi-VP, full disk copies or benchmark-specific product behavior. |
| Reference Baseline | T46 0e7735caf8 and installed drivers, ambient DPI. |
| Candidate Proposal | [VM comparison](../history/M2-T47-comparison-proposal.md). |
| Files And ABI Surface | RunOS private Machine wake selection and Board receive backlog, tests, release and records. No product ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, document, architecture, coding, media policy, UI and performance. |
| Verification | One full affected delivery, release network and lifecycle checks, private desktops, serial workloads, protected parents and disposal. |
| Expected Markers | Actual accelerator, guest identity, usable desktop, timing source, independent shutdown and digest. |
| Asset Needs | Seven protected disks, disposable writes, existing Windows installation and authorized reference tools. |
| Reporting Requirements | [Ledger](../history/M2-T47-comparison.md), workload, confidence, unsupported modes, cost and recovery. |
| Stop Conditions | Unsafe media access, persistent host change, competing benchmark or invalid reference. Isolate the blocked case. |
| Exit Criteria | Validate the retained change, classify unavailable comparisons, audit eight gates and hand off residuals. |
| Similar-Issue Sweep | HAL, storage, firmware, chipset, PnP, drivers, NIC, clock, cache, visibility and shutdown semantics. |

Closed with the [T47 handoff](../history/M2-T47-comparison.md#t47-closure).

### M2 T47 S2 Matched platform measurements

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S1 fixtures](../history/M2-T47-comparison.md#s1-fixtures) b54fcfdd8f. |
| Admission And Approval | Owner approved T47 after T46 and delegated parallel preparation and staged execution. |
| Original Owner Request | Measure RunOS, QEMU and VirtualBox on installed Windows 2000, XP, Vista SP2 and Windows 7 SP1. Explain gaps and improvement opportunities. |
| Objective | Measure the three platforms on the same four installed systems and isolate incomparable workloads. |
| Non-goals | No installed disk changes, host driver changes, multi-VP, full disk copies or benchmark-specific product behavior. |
| Reference Baseline | T46 0e7735caf8 and installed drivers, ambient DPI. |
| Candidate Proposal | [VM comparison](../history/M2-T47-comparison-proposal.md). |
| Files And ABI Surface | RunOS records, temporary comparison fixtures only. No product ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, document, architecture, coding, media policy, UI and performance. |
| Verification | Check identities and launch paths, private desktops, serial workloads, protected parents and disposal. |
| Expected Markers | Actual accelerator, guest identity, usable desktop, timing source, independent shutdown and digest. |
| Asset Needs | Seven protected disks, disposable writes, existing Windows installation and authorized reference tools. |
| Reporting Requirements | [Ledger](../history/M2-T47-comparison.md), workload, confidence, unsupported modes, cost and recovery. |
| Stop Conditions | Unsafe media access, persistent host change, competing benchmark or invalid reference. Isolate the blocked case. |
| Exit Criteria | Account for every combination and classify deficits, compatibility blocks and controls for S3. |
| Similar-Issue Sweep | HAL, storage, firmware, chipset, PnP, drivers, NIC, clock, cache, visibility and shutdown semantics. |

Closed with [S2 screening](../history/M2-T47-comparison.md#s2-screening).

### M2 T47 S1 Single-VP comparison fixtures

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [T46 closure](../history/M2-T46-nested.md#t46-closure) e9b277ed61. |
| Admission And Approval | Owner approved T47 after T46 and delegated parallel preparation and staged execution. |
| Original Owner Request | Measure RunOS, QEMU and VirtualBox on installed Windows 2000, XP, Vista SP2 and Windows 7 SP1. Explain gaps and improvement opportunities. |
| Objective | Establish protected serial execution, actual backends and consistent workload boundaries. |
| Non-goals | No installed disk changes, host driver changes, multi-VP, full disk copies or benchmark-specific product behavior. |
| Reference Baseline | T46 0e7735caf8 and installed drivers, ambient DPI. |
| Candidate Proposal | [VM comparison](../history/M2-T47-comparison-proposal.md). |
| Files And ABI Surface | RunOS records, temporary comparison fixtures only. No product ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, document, architecture, coding, media policy, UI and performance. |
| Verification | Check identities and launch paths, private desktops, serial smoke, protected parents and disposal. |
| Expected Markers | Actual accelerator, guest identity, usable desktop, timing source, independent shutdown and digest. |
| Asset Needs | Seven protected disks, disposable writes, existing Windows installation and authorized reference tools. |
| Reporting Requirements | [Ledger](../history/M2-T47-comparison.md), workload, confidence, unsupported modes, cost and recovery. |
| Stop Conditions | Unsafe media access, persistent host change, competing benchmark or invalid reference. Isolate the blocked case. |
| Exit Criteria | Establish runnable fixtures or documented platform blocks before matched measurements. |
| Similar-Issue Sweep | HAL, storage, firmware, chipset, PnP, drivers, NIC, clock, cache, visibility and shutdown semantics. |

Closed with the [platform checks](../history/M2-T47-comparison.md#s1-fixtures).

### M2 T46 S2 Bounded preparation and joint qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S1 disposition](../history/M2-T46-nested.md#s1-disposition). |
| Admission And Approval | Owner delegated T46 execution and parallel work at c2bd768434. Combine implementation and verification for one release. |
| Original Owner Request | Execute the queue head WHP nested fault reduction plan. |
| Objective | Bound GPA advice, preserve demand paging, verify four installed systems and qualify affected consumers. |
| Non-goals | No guest identification, fixed guest addresses, guest edits, new ABI, frozen changes, new thread or Soft timing changes. |
| Reference Baseline | T45 P28, S1 ledger, T35 first-touch evidence. No old runs. |
| Candidate Proposal | [Nested faults](../proposals/m2-whp-nested-faults.md) stages 2 through 4. |
| Files And ABI Surface | Shared x86-core-whp private executor and tests, manifests and applicable gates. NXVM, MyPC110, MyOB300 and RunOS plus all proven consumers. No public ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, architecture, coding, documents, source policy, UI, WDDM and performance. |
| Verification | Focused correctness and Windows diagnostics. One affected delivery after code completion. Reconcile failures and remote per owner. |
| Expected Markers | RAM unchanged, ordinary mappings only, pressure and cost evidence, bounded slices, cancellation and reset, lifecycle, idle and Glass. |
| Asset Needs | Protected serial Overlay, ambient DPI, one VP, 2 GiB, installed Win2000 SP2, XP SP3, Vista SP2 and Win7 SP1. temp.ini only. |
| Reporting Requirements | Per-guest measurement boundaries, tails, costs, missing references and regressions. Eight gates and deployment identity. |
| Stop Conditions | Unsafe mapping, guest interference, lost evidence, unbounded work, unexplained regression or no proven benefit. |
| Exit Criteria | Qualify the retained solution against proposal targets and hand evidence to VM comparison. |
| Similar-Issue Sweep | Dirty observation, identity, parity, management, aliases, high RAM, remaps, deadline accounting and reset. |

Closed at [S2 P4](../history/M2-T46-nested.md#t46-closure).

### M2 T46 S1 First-write cost and mapping audit

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [T45 closure](../history/M2-T45-single-vp.md#t45-closure) c2bd768434. |
| Admission And Approval | Owner approved the queue head after T45 and delegated parallel implementation and sequencing. |
| Original Owner Request | Admit and execute the WHP nested fault plan with parallel work where useful. |
| Objective | Identify avoidable preparation and first-write costs. Establish a bounded policy, evidence limits and per-guest ledger before implementation. |
| Non-goals | No bulk stalls, guest identification, VHD changes, Soft timing changes, new ABI, frozen edits or old build runs. |
| Reference Baseline | T45 P28 ead3699f3d release and the private 5ec41c7b90 diagnostic recorded in the proposal. |
| Candidate Proposal | [Nested faults](../proposals/m2-whp-nested-faults.md). S1 accounting, S2 bounded advice, S3 lifecycle and tests, S4 joint delivery. |
| Files And ABI Surface | S1 RunOS planning, history and temporary diagnostics. Review Core WHP and its NXVM, MyOB300, MyPC110 and RunOS consumers before Shared work. No public ABI changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, architecture, coding, documents, source policy, UI, WDDM and performance. |
| Verification | Audit saved samples, initial maps, remaps, exclusions and timing ownership. Check documentation and remote. One affected Windows qualification after code completion. |
| Expected Markers | Distinct host, guest and nested faults, VP runtime, exits, preparation time and scope, deadline budget and uncertainty. |
| Asset Needs | temp.ini workspace, protected installed x86 Windows 2000 SP2, XP SP3, Vista SP2 and Win7 SP1 in serial Overlay. |
| Reporting Requirements | Name assumptions, evidence, throughput and tail limits, failures, measured gains and neutral cases separately. |
| Stop Conditions | Unproven mapping safety, asset interference, invalid evidence, unbounded latency or unexplained regression. |
| Exit Criteria | Account for existing evidence and specify testable eligibility, scheduling and rejection criteria for S2. |
| Similar-Issue Sweep | Initial population, repeated mappings, aliases, dirty tracking, ROM, MMIO, framebuffer, parity, cancellation, reset and teardown. |

The owner accepted
[T45 S8 closure](../history/M2-T45-single-vp.md#t45-closure)
using existing measurements and explicit handoffs. P28 ead3699f3d
published the remaining RunOS changes. P29 reconciles the ledger,
planning drafts and [known limits](TODO.md#t45-residual-risks).
The [queue](QUEUE.md) starts with WHP nested page faults.
No next task was admitted at that closure.

### M2 T45 S8 Single VP qualification and recovery

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S7 disposition](../history/M2-T45-single-vp.md#s7-p7-timer-dispatch-and-disposition) c3a8406584. |
| Admission And Approval | Owner approved single VP work with ambient DPI on every path and removed native 1080p qualification at S8 P2. |
| Original Owner Request | Stable 60 Hz overlapping hardware Glass on Win7 SP1 and Vista SP2 at the actual client resolution. |
| Objective | Verify four installed lifecycles, clocks, idle and input. Resolve outstanding startup and reset errors. Verify motion and redraw on both NT6 systems. |
| Non-goals | Owner approved only RunWDM and RunUMD 7.14.1.18 on Vista SP2 and Win7 SP1 in Direct without backups after Overlay verification. Require cold checks. No other disk, policy, priority, DPI, clock, frozen component or VP count changes. No historical runs. |
| Reference Baseline | T44 and the [T45 ledger](../history/M2-T45-single-vp.md#s1-measurement-ledger). |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | RunOS Machine, board, acceptance fixtures, tests and records. No ABI change. Review ownership before wider fixes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, documentation, architecture, coding, UI, hardware, performance, WDDM and source policy. |
| Verification | Use existing evidence and current published images. One affected qualification after code completion. Check actual remote. |
| Expected Markers | Interactive Start, normal exit, real mode reset, clock progress, idle CPU, input, full redraw, unique changes and interval tails. |
| Asset Needs | One installed disk Overlay at a time. No optical media, one NAT adapter for lifecycle. Interactive desktop for visible samples. Private checks and temp.ini. |
| Reporting Requirements | P1 admission, per-guest records and disposition. Preserve failed runs. Separate technical work by owner. |
| Stop Conditions | Uncertain guest or process identity, interference, lost evidence, unsupported timing or unapproved scope. Record guest size, visible area and host scale. |
| Exit Criteria | Reconcile all eight ledger rows and original targets. No silent waiver or extrapolation from smaller desktops. |
| Similar-Issue Sweep | Pause, CF9 reset, resume, alert and normal power down. Distinguish host callback delay from guest work. |

### M2 T45 S7 Guest stalls and composition deadlines

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S6 disposition](../history/M2-T45-single-vp.md#s6-p3-desktop-wake-work-and-disposition) c5d5615e5e. |
| Admission And Approval | Owner approved single VP work with ambient scaling. |
| Original Owner Request | Stable 60 Hz overlapping hardware Glass on Win7 SP1 and Vista SP2 at native 1080p. |
| Objective | Attribute application stalls, background CPU, waits, storage and lost composition opportunities. Correct proven virtualization overhead. |
| Non-goals | No workload or guest tuning, altered clocks, dual CPU, frozen changes, DPI overrides or benchmark prioritization. |
| Reference Baseline | T44 and T45 S1 through S6. No historical runs. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | RunOS Machine, board, diagnostic fixtures and tests. No ABI change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, documentation, architecture, coding, UI, performance, WDDM and source policy. |
| Verification | Reuse traces, collect missing guest scheduling evidence, verify changes using one affected Windows qualification. Label actual dimensions. |
| Expected Markers | Guest thread state, wait ownership, uptime, VP activity, frame and input gaps, CPU and recovery. |
| Asset Needs | Single installed disk Overlay at a time, private fixtures and temp.ini. |
| Reporting Requirements | P1 admission, attribution and disposition. Separate technical work by owner. |
| Stop Conditions | Unsafe timing or interrupt semantics, interference or lost evidence provenance. |
| Exit Criteria | Explain long gaps and bound unresolved causes. S8 retains native motion, idle and four guest lifecycle validation. |
| Similar-Issue Sweep | Ready versus blocked time, CPU and storage, application and DWM, static and motion, startup and steady state. |

### M2 T45 S6 Waits and wakeup work

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S5 disposition](../history/M2-T45-single-vp.md#s5-disposition) d6ffb4f876. |
| Admission And Approval | Owner approved single VP scheduling work and ambient desktop scaling for every launch and probe. |
| Original Owner Request | Stable 60 Hz overlapping hardware Glass at native 1080p on Win7 SP1 and Vista SP2. |
| Objective | Separate internal WHP halt, masked requests, deadline expiry, cancellation, device and display work. Reduce demonstrated redundant work. |
| Non-goals | No guest tuning, altered clocks, lost wakeups, dual CPU, frozen changes, DPI override or new policy gates. |
| Reference Baseline | T44 and T45 S1 to S5 records. No historical runs. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | RunOS Machine, board, diagnostics and tests. Shared WHP implementation and tests where justified. Preserve ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, documentation, architecture, coding, UI, performance, WDDM and source policy. |
| Verification | Targeted wake and latency measurements, separate guest and physical dimensions, one affected Windows qualification for retained changes. |
| Expected Markers | Wait source, marks per useful wake, VP residency versus CPU, IRQ delivery, frame gaps, input, stop and reset. |
| Asset Needs | Serial installed disk Overlay, standard private fixtures and temp.ini. |
| Reporting Requirements | P1 admission, causal evidence and disposition. Separate product changes by owner. |
| Stop Conditions | Unsafe interrupt delivery, timing or lifecycle semantics, interference or lost sample provenance. |
| Exit Criteria | Account for wake work and test justified reductions. Preserve the S7 stall investigation and S8 lifecycle and native motion requirements. |
| Similar-Issue Sweep | APIC and PIC, IF and interrupt shadow, SMI, NMI, DMA, GPU events, keyboard, VSync and session changes. |

### M2 T45 S5 Interrupt delivery and reset

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S4 disposition](../history/M2-T45-single-vp.md#s4-disposition) b8f3fae743. |
| Admission And Approval | Owner approved the single VP clock and scheduling investigation in T45 and requires all launches and probes to inherit desktop scaling. |
| Original Owner Request | Stable native 1080p overlapping hardware Glass at 60 Hz on Win7 SP1 and Vista SP2. |
| Objective | Trace IRQ assertion, wake, acceptance, acknowledgement and service. Identify avoidable missed opportunities. Diagnose the distinct S3 PCI failure and S4 late reset. |
| Non-goals | No synthetic ticks or replay, policy or workload changes, SMP, frozen edits or weakened gates. |
| Reference Baseline | S4 P2/P10, S3 and S4 failure records, T44 S28 timing. No old build reruns. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | RunOS board, Machine and diagnostics, Shared WHP, Core Base and IBM PC hardware plus matching tests if justified. Preserve ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, documentation, architecture, coding, UI, performance, WDDM and source policy. |
| Verification | Targeted deterministic checks and guest diagnostics including the Glass probe. One affected Windows qualification for retained code. Report the actual guest mode separately from the physical output. Only a native 1080p run qualifies for the 1080p target. |
| Expected Markers | Pending time, merges, wakes and acknowledgement, reset site and status, movement and display gaps. |
| Asset Needs | Serial Overlay on existing media and temp.ini only. |
| Reporting Requirements | P1 admission, measurements and disposition, changes by owner. |
| Stop Conditions | Lost measurement provenance, unsafe timing or lifecycle semantics, overlapping ownership. |
| Exit Criteria | Bound delivery cost and loss, protect reset, pending and masking semantics, retain explicit unresolved evidence for S8. |
| Similar-Issue Sweep | RTC, PIT, SCI, GPU, DMA, PIC/APIC, masked HLT, cancellation, reset and stop. |

### M2 T45 S4 Clock sources and calibration

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S3 disposition](../history/M2-T45-single-vp.md#s3-disposition) 45b1e75803. |
| Admission And Approval | Owner authorized single-VP clock and scheduling work in T45. |
| Original Owner Request | Stable native 1080p overlapping hardware Glass on Win7 SP1 and Vista SP2. |
| Objective | Consume ledger stage 4. Distinguish calibration, sustained guest clock error, movement scheduling and missed deadlines. |
| Non-goals | No SMP, other frozen edits, clock compensation, guest policy changes or graphic workload shortcuts. |
| Reference Baseline | S3 diagnostics and T44 clock, pause and motion traces. No control runs. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | RunOS heartbeat and board, Shared WHP timing if justified for NXVM, MyPC110, MyOB300 and RunOS, matching tests. Owner amendment after P2 permits removing the process DPI change from the frozen exe-nxvm workspace query, updating its manifest and pin and aligning RunOS native window tests. No ABI change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, architecture, coding, source policy, performance, WDDM and UI. |
| Verification | Align archived host and guest records, targeted real guest probes for gaps. One affected qualification for retained changes. Keep desktop scaling separate from native 1080p performance evidence. |
| Expected Markers | QPF, rate against host, phase error, delivery delays, unchanged samples, intervals and visible tails. |
| Asset Needs | temp.ini diagnostics and serial Overlay, existing media only. |
| Reporting Requirements | P1 admission, P2 clock evidence, P3 scope amendment, Shared host, NXVM pin and RunOS consumer delivery, evidence and disposition by owner. |
| Stop Conditions | Lost measurement provenance, guest failure, interference or unsafe timing semantics. |
| Exit Criteria | Attribute clock contribution or bound uncertainty by workload. Document unresolved timing and interrupt ownership. |
| Similar-Issue Sweep | RTC, PIT, PM, TSC, pause, resume, idle, boot, busy and both PIC and APIC configurations. |

### M2 T45 S3 Software continuation economics

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S2 disposition](../history/M2-T45-single-vp.md#s2-disposition) 325c498a27. |
| Admission And Approval | Owner approved one-VP execution and continuation work in T45. |
| Original Owner Request | Stable 60 Hz native 1080p hardware Glass on Win7 and Vista. |
| Objective | Distinguish useful transfers from costly unproductive attempts by origin, look for repeated failed work and retain only safe savings. |
| Non-goals | No guest assumptions, service changes, SMP, new emulator, frozen edits or time manipulation. |
| Reference Baseline | S2 P2-P4, T36 S24-S26 and the T44 S29 release. No historical rerun. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | WHP continuation and executor, matching tests, temporary probes. Keep public ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, coding, execution, performance, WDDM, UI and source policy. |
| Verification | Real guest performance by cause, targeted transfer tests for implementation, one affected qualification after code completion. |
| Expected Markers | Native returns, useful and failed probes, nested costs, frame intervals, missing issues and limitations. |
| Asset Needs | Single VP serial Overlay on existing media, temp.ini staging. |
| Reporting Requirements | P1 admission, evidence, changes by owner if justified, performance and disposition. |
| Stop Conditions | Lost evidence, unsafe synchronization, guest or media interference. |
| Exit Criteria | Price dominant origins and explain admission decisions. Preserve faults, IRQ, DMA and retirement order. |
| Similar-Issue Sweep | Scalar, string, MMIO and PIO, both paging paths, aliases, state invalidation, debugging and reset. |

### M2 T45 S2 Exit handling and VP re-entry

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S1 disposition](../history/M2-T45-single-vp.md#s1-disposition) d804e48323. |
| Admission And Approval | Owner approved one-VP execution efficiency within T45. |
| Original Owner Request | Stable 60 Hz hardware Glass with overlapping windows on Win7 and Vista. |
| Objective | Price scalar retirement, device work, register traffic, cancellation and native re-entry. Remove only measured redundant work. |
| Non-goals | No SMP, clock changes, guest service policy, firmware edits, private guest assumptions or frozen changes. |
| Reference Baseline | S1 P5 and P6. Keep the S29 release and previous failures. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | WHP executor, Machine, RunOS board, existing fixtures and temporary instrumentation. Preserve public ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Measure real workloads by operation, use targeted Windows checks. One affected-scope qualification after implementation. |
| Expected Markers | Exit counts, per-operation time, counter overlap, errors, true device effects, cadence and tails. |
| Asset Needs | Approved Overlay disks, one VP and temp.ini staging. |
| Reporting Requirements | P1 admission, diagnosis, justified changes by owner, timing and disposition. |
| Stop Conditions | Lost ownership, unresolved semantics or invalid measurements. |
| Exit Criteria | Quantify controllable cost and verify retained changes or document rejection. Preserve S3 continuation study. |
| Similar-Issue Sweep | Scalar and string transfers, IRQ, DMA, debug, reset, cancellation, fault and both paging paths. |

### M2 T45 S1 Single-VP time attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [T44 S29](../history/M2-T44-glass.md#s29-disposition) d292996e3d. |
| Admission And Approval | Owner approved single-VP investigation immediately after graphics delivery. |
| Original Owner Request | Smooth native 1080p60 overlapping Glass on one VP. Preserve existing gains. |
| Objective | Separate guest work and waits, VP calls, host scheduling, device service and presentation. Find the first missing deadline with matching timestamps. |
| Non-goals | No SMP, frozen changes, guest policy edits, new baseline reruns or artificial timing. |
| Reference Baseline | T44 S28 P68-P71 and S29 diagnostic and release samples. |
| Candidate Proposal | [Single VP](../proposals/m2-single-vp-performance.md) and [measurement ledger](../history/M2-T45-single-vp.md). |
| Files And ABI Surface | RunOS history, diagnostics and temporary probes. No production ABI change in S1. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Reconcile saved samples before targeted serial Windows Overlay measurements. Qualify affected Windows products once after implementation. |
| Expected Markers | Per-guest CPU, wait, presentation and late interval counts with uncertainty. |
| Asset Needs | Authorized installed disks and temp.ini staging. Keep measurements separate by OS and release. |
| Reporting Requirements | P1 admission, P2 attribution and subsequent evidence as needed. Record misses and owner before advancing. |
| Stop Conditions | Lost ownership, conflicting VM access, lost timing evidence or guest failure. |
| Exit Criteria | Reconciled intervals with unknowns bounded and follow-up selected from measured costs. |
| Similar-Issue Sweep | Both HAL paths, startup, idle, motion, input, mode change and resume. |

### M2 T44 S29 Graphics audit and joint qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S28 P71](../history/M2-T44-glass.md#s28-p71---listener-drain-and-single-vp-handoff) and Td S5 fd39d31307. S28 diagnostics complete. |
| Admission And Approval | Owner approved graphics qualification and T45 handoff. Keep S26 frozen presentation deferred. |
| Original Owner Request | Smooth single-VP 1080p60 Glass on Win7 SP1 and Vista SP2, one joint delivery. |
| Objective | Audit residency, ownership, invalidation, upload and readback bytes per flip, concurrent depth, CPU waits and fence timing. Remove proven redundancy and explain necessary synchronization. |
| Non-goals | No general scheduler changes, dual VP, frozen edits, altered workloads or historic reruns. |
| Reference Baseline | S17 release, S25 Shared changes and S28 through P71 including build handoff P25/P26 and rejected P70. |
| Candidate Proposal | [Graphics qualification](../proposals/m2-glass.md) and [single VP](../proposals/m2-single-vp-performance.md). |
| Files And ABI Surface | RunOS GPU, display, Machine, addon, diagnostics, tests and evidence. No new public ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial installed disk Overlays. Owner approved one Windows qualification after code completion by actual impact. Include every selected integration. Isolate other Apps and Shared checks on private desktops. Publish, verify, commit and check remote. |
| Expected Markers | Hardware composition, pixels, cadence, input, complete redraw, idle, recovery, resource and fence ledger. |
| Asset Needs | Authorized Win7 SP1 and Vista SP2 media, temp.ini and hardware GPU. Report untested adapters separately. |
| Reporting Requirements | Per guest, build, driver and adapter timings, misses, limits, eight gates, code size and handoff. |
| Stop Conditions | Lost ownership, temporary limit, guest error or five minutes without progress. |
| Exit Criteria | Complete graphics and mandatory evidence. Keep single VP misses explicit for T45 correction and T46 review. |
| Similar-Issue Sweep | CPU and DMA aliases, locks, depth, shutdown, faults, resets and ordered visibility. |

### M2 T44 S28 Composition cadence and long gaps

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S27 P2 bbce5e4f6b. S26 remains deferred. S17 evidence retained with open gates. |
| Admission And Approval | Owner extended T44 through S29 with GPU timing and half-rate diagnosis, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Identify half-rate entry, persistence and recovery. Separate missed application updates, VP scheduling, RTC and PM activity, GPU completion, refresh and capture. Improve proven delays. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, display, WDDM, timing probes and tests. Include the optional private BAR3 interrupt snapshot and matching guest miniport. Separate Shared review of the private WHP scheduled-entry yield check and regression tests. Owner added the RunOS WHP-only build and qualification handoff. Retire the private Soft test and update Shared provider selection, dependency checks and publication scope together. No public ABI or frozen presentation change. Retain S25 Shared coverage for S29. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Win7 SP1 and Vista SP2 Overlay native 1080p overlapping motion. Delayed timestamps and host engine counters. One joint delivery at S29. |
| Expected Markers | DWM refresh and frame counts, application phase, ACK, board submission to Flip, scan and visible intervals. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, temp.ini limit (owner withdrew the O volume minimum), guest error or five minutes without progress. |
| Exit Criteria | Explain cadence transitions and validate improvements. Target median issue to Flip at most 10 ms and p95 at most 13 ms plus existing pacing and response gates. No acceptance by average. |
| Similar-Issue Sweep | CPU maps, aliasing, eviction, DMA, locks, depth, reset and ordered completion. |

### M2 T44 S27 GPU execution and scheduling

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S25 P53 703ca38738. S26 remains deferred. S17 evidence retained with open gates. |
| Admission And Approval | Owner extended T44 through S29 with GPU timing and half-rate diagnosis, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Measure GPU command intervals, engine activity and gaps against host submission and collection. Account for unnecessary work without weakening visibility. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS GPU, Machine, WDDM and timing probes. No new public ABI or frozen changes. Retain S25 Shared coverage for S29. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Win7 SP1 and Vista SP2 Overlay native 1080p overlapping motion. Delayed timestamps and host engine counters. One joint delivery at S29. |
| Expected Markers | Disjoint status, GPU spans, process engine activity, VP time, issue to Flip, intervals and tails. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, temp.ini limit (owner withdrew the O volume minimum), guest error or five minutes without progress. |
| Exit Criteria | Quantify per-stage hardware and host times, separate actual activity from queued waits, retain unresolved work for S28 and S29. |
| Similar-Issue Sweep | CPU maps, aliasing, eviction, DMA, locks, depth, reset and ordered completion. |

### M2 T44 S25 Ordered asynchronous completion

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S24 P3 e890c01733. S17 evidence retained with open gates. |
| Admission And Approval | Owner extended T44 through S29 with GPU timing and half-rate diagnosis, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Attribute ordered issue, GPU collection, completion and wake delays. Preserve asynchronous overlap. Preserve pending pacing, input and redraw work. Owner added POSITIONT and Win7 Solitaire before joint acceptance. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS WDDM including vertex declarations and runtime tests, board, GPU and probes. P39 to P41 reproduce host-time backlog on floppy DMA. Extend to a Shared nxvm-hardware Board and 8272 query for isolated DMA deadlines. RunOS heartbeat alone opts in. Rebuild and unit-check affected NXVM, My5160, My5170, MyOB300, MyPC110 and RunOS consumers at joint delivery. Retain Soft timing and RunOS-only integration. Owner defers frozen presentation changes. S26 remains open. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. Verify Win7 Solitaire deal, F2 and turn with the candidate. S29 joint delivery. |
| Expected Markers | Pass counts, transfer bytes, content owner and invalidation boundaries. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, temp.ini limit (owner withdrew the O volume minimum), guest error or five minutes without progress. |
| Exit Criteria | Measure outstanding depth and wait intervals, preserve recovery, order and pixel checks. |
| Similar-Issue Sweep | CPU maps, aliasing, eviction, DMA, locks, depth, reset and ordered completion. |

### M2 T44 S24 Readback visibility

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S23 P3 8efd2e6375. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Remove posted list splits where each sampler has valid content. Keep publication at real visibility boundaries. Preserve pending pacing, input and redraw work. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS WDDM, board, GPU, probes and tests. Owner defers frozen presentation changes. S26 remains open. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | Pass counts, transfer bytes, content owner and invalidation boundaries. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Measure readbacks and verify partial dependencies, ordering and pixels. |
| Similar-Issue Sweep | CPU maps, aliasing, eviction, DMA, locks, depth, reset and ordered completion. |

### M2 T44 S23 GPU content reuse

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S22 P2 1ee0242dcb. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Reuse valid GPU content and trim verified unchanged texture margins. Preserve pending pacing, input and redraw work. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS WDDM, board, GPU, probes and tests. Owner defers frozen presentation changes. S26 remains open. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | Pass counts, transfer bytes, content owner and invalidation boundaries. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Measure transfer reductions and verify both reuse and fallback pixels. |
| Similar-Issue Sweep | CPU maps, aliasing, eviction, DMA, locks, depth, reset and ordered completion. |

### M2 T44 S22 Resource ownership and pass attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S21 P5 002ee36e52. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Trace allocation identity, writes and pass dependencies through DMA and flip. Preserve pending pacing, input and redraw work. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS WDDM, board, GPU, probes and tests. Owner defers frozen presentation changes. S26 remains open. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | Pass counts, transfer bytes, content owner and invalidation boundaries. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Explain overlap cost and prove where GPU content can be reused without stale reads. |
| Similar-Issue Sweep | CPU maps, aliasing, eviction, DMA, locks, depth, reset and ordered completion. |

### M2 T44 S21 Idle CPU and display scheduling

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S20 P3 88901bbae8. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Attribute idle CPU by wake source, host processing and guest runtime. Preserve pending pacing, input and redraw work. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Product, display, Machine, probes and tests. Review any shared change separately. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | Idle CPU, VP and wake attribution, active display tails and direct-write visibility. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Measure against 2 percent of one core, maintain genuine frame and input deadlines. |
| Similar-Issue Sweep | RTC, PIT, PM, VP stops, input, DMA and display wakes. |

### M2 T44 S20 Visible input and resize latency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S19 P3 24226ac718. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Identify input-to-visible delays and isolate resize from first complete redraw. Carry forward S19 motion tracing. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Product, display, Machine, probes and tests. Review any shared change separately. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | First and steady input p95/p99, scan and paint, four corners, guest mode and viewport changes. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Measure against input 30/50 ms and redraw 200 ms, preserve content and event order. |
| Similar-Issue Sweep | RTC, PIT, PM, VP stops, input, DMA and display wakes. |

### M2 T44 S19 Native display and frame pacing

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S18 P4 70e7340a42. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Deliver native display geometry and attribute uneven updates across the presentation path. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Product, display, Machine, probes and tests. Review any shared change separately. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | Physical geometry, content changes, p95/p99, producer, flip, scan and paint timestamps. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Trace late or missing frames and validate pacing fixes without weakening ordered completion. |
| Similar-Issue Sweep | RTC, PIT, PM, VP stops, input, DMA and display wakes. |

### M2 T44 S18 VP scheduling and clock calibration

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S17 P7 04ac16f744. S17 evidence retained with open gates. |
| Admission And Approval | Owner resumed T44 and extended S18 through S27, parallel research and one joint delivery. |
| Original Owner Request | Smooth native 1080p 60 Hz hardware Glass on both guests. Measure each S. |
| Objective | Separate calibrated frequency, real VP service, host waits, delayed device edges and guest work. Correct proven scheduling defects. |
| Non-goals | No rate overrides, fake interrupts, altered workloads for acceptance or old builds. |
| Reference Baseline | [S17 release](../history/M2-T44-glass.md#s17-joint-release-qualification). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, timing probes and tests. Review any shared change separately. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, coding, architecture, performance, UI, WDDM and source policy. |
| Verification | Serial Vista SP2 and Win7 SP1 Overlay. Correlate QPC, VP, DWM and timer events with host time. S27 joint delivery. |
| Expected Markers | QPF, clock slope, wake sources, latency tails, device deadlines and pause semantics. |
| Asset Needs | Installed guest disks, temp.ini staging and archived T44 evidence. |
| Reporting Requirements | Per-stage measurements, attribution, quality and code size. Preserve missing evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Account for timing drift and long gaps, validate fixes without compromising single-core scheduling. |
| Similar-Issue Sweep | RTC, PIT, PM, VP stops, input, DMA and display wakes. |

### M2 T44 S17 Joint release qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S16 P2 1bfbf46625. |
| Admission And Approval | Owner requested continuous joint delivery and actual hardware Glass. |
| Original Owner Request | 60 distinct frames/s with Glass on both guests. |
| Objective | Qualify the integrated S8 through S16 changes on the released host and guest drivers. |
| Non-goals | No substituted GPU, artificial motion, accelerated clock or hidden failure. |
| Reference Baseline | [S16 idle](../history/M2-T44-glass.md#s16-idle-wake-cost) and S7 release. |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS, shared Core Base and WHP, affected receivers. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | One affected Windows delivery, RunOS integrations only. Serial Win7 SP1 and Vista SP2. |
| Expected Markers | Actual GPU composition, motion and idle, key and resize tails, lifecycle and pixel checks. |
| Asset Needs | Installed disks, Overlay and approved guest updates, S8 staging under temp.ini. |
| Reporting Requirements | Report release, coverage, quality, timing, code size and unmet gates separately. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Apply the proposal gates. Keep gaps including missing host and guest coverage open. |
| Similar-Issue Sweep | Basic, Classic, NT5, power, input, recovery and resource visibility. |

### M2 T44 S16 Idle wake cost

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S15 P2 62758c8d61. Joint review in S17. |
| Admission And Approval | Owner requested idle CPU, clock and scheduling root causes. |
| Original Owner Request | Hardware Aero Glass at 60 FPS, no needless idle work. |
| Objective | Attribute cancellations, PM reads, host work and VP runtime. Reduce proven redundant work. |
| Non-goals | No ignored DMA, missed IRQs, changed frequencies or suppression of real desktop updates. |
| Reference Baseline | [S15 deadlines](../history/M2-T44-glass.md#s15-frame-deadlines). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, display and tests. No frozen changes. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Serial Overlay and existing traces, stable idle and active input on both guests. |
| Expected Markers | VP runtime, HLT, PM and wake counts, thread CPU, actual changes and tail latencies. |
| Asset Needs | Installed guest Overlay and S8 staging under temp.ini. |
| Reporting Requirements | Explain overlaps, costs and unproven sources. Keep unresolved S14 and S15 evidence visible. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Eliminate proven unnecessary work and verify responsiveness before qualification. |
| Similar-Issue Sweep | Display, input, GPU completion, device timers, stopped VP and recovery. |

### M2 T44 S15 Frame deadlines

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S14 P4 d9f07eb290. S14 candidate and clock gaps remain under joint review. |
| Admission And Approval | Owner requested attribution of the remaining missed updates on each system. |
| Original Owner Request | Hardware Aero Glass at 60 distinct frames per second. |
| Objective | Align actual window moves, composition progress, GPU, notifications, flip, scan and paint. |
| Non-goals | No duplicate frames, time manipulation, guest policy edits or claimed physical output from clipped captures. |
| Reference Baseline | [S14 clocks](../history/M2-T44-glass.md#s14-host-aligned-clocks). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, display, add-on and corresponding tests. No frozen edits. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Host-aligned motion on Vista SP2 and Win7 SP1, distinguish native 1080p from visible coverage. |
| Expected Markers | Per-cycle classifications, frame intervals, p95/p99, actual GPU completions and CPU. |
| Asset Needs | Serial Overlay, S8 staging within temp.ini. |
| Reporting Requirements | Identify first observed delay, unknowns and perturbation separately for each guest. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Account for missing changes, retain proven gains only, hold outstanding gates through S17. |
| Similar-Issue Sweep | Sampling phase, DPI, clipping, display transitions, IRQ, wake and synchronization. |

### M2 T44 S14 Clock consistency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S13 P3 363d110dad. S17 joint verification. |
| Admission And Approval | Owner requested clock, deadline and wake analysis. |
| Original Owner Request | 60 FPS hardware Glass with correct device time. |
| Objective | Distinguish HAL frequency calibration from tick loss, runtime drift and pause time. |
| Non-goals | No rate compensation, guest-specific production paths or suppression of real interrupts. |
| Reference Baseline | [S9 clocks](../history/M2-T44-glass.md#s9-refresh-attribution). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine and matching checks, Core time under existing Shared scope. No frozen edits. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Host-aligned measurements in both guests, pause and recovery, preserve legacy deadlines. |
| Expected Markers | Raw QPC, frequency, tick, DWM, VP time and retrace differences. |
| Asset Needs | Serial Overlay and S8 staging within temp.ini. |
| Reporting Requirements | Report per-clock errors and attribution limits separately. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Explain and address avoidable drift. Preserve S13 gaps through S17. |
| Similar-Issue Sweep | Calibration, halted VP, device priorities, pause, resume and soft backend. |

### M2 T44 S13 Interaction

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S12 P2 b073ab1306. Owner extended the clock, deadline and wake audit through S16. Joint qualification in S17. |
| Admission And Approval | Owner requested key and settled resize responsiveness on both guests. |
| Original Owner Request | Hardware Glass at 60 FPS with complete repaints. |
| Objective | Separate delivery, guest mode change, render and visible response. Reduce proven delays. |
| Non-goals | No fake resizes, polling shortcut, hidden frames or driver policy changes. |
| Reference Baseline | [S7 joint preview](../history/M2-T44-glass.md#s4-s7-joint-release). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, board, add-on and corresponding tests. Retain NT5. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Overlay on Vista SP2 and Win7 SP1 with visible key and four-corner probes. |
| Expected Markers | 20 keys and 20 transitions each, p95 budgets 30 and 200 ms. |
| Asset Needs | Serial installed guests, S8 staging within temp.ini. |
| Reporting Requirements | Record latency distribution, first bottleneck, paint completeness and CPU. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Address measured stalls and carry missing evidence into joint qualification. |
| Similar-Issue Sweep | Maximize, restore, repeat, startup, unsupported modes and input focus. |

### M2 T44 S12 Idle work

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S11 P2 d4249c7c3f. Joint qualification through S14. |
| Admission And Approval | Owner requested attribution and reduction of idle CPU on both NT6 guests. |
| Original Owner Request | 60 FPS hardware Glass with responsive input and correct static display. |
| Objective | Account for VP runtime, waits, timers, scans and actual desktop changes. |
| Non-goals | No skipped guest writes, delayed input, altered refresh or disabled services. |
| Reference Baseline | [S11 transfers](../history/M2-T44-glass.md#s11-native-desktop-transfers). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, board, matching tests and evidence. Preserve ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Correlate 60 s guest traces with thread time, cancellations and display work. |
| Expected Markers | Separate changed frames from unchanged checks and VP wall from runtime. |
| Asset Needs | Existing Win7 SP1 and Vista SP2 Overlay evidence and S8 staging within temp.ini. |
| Reporting Requirements | State attribution limits, wall and CPU time, visible changes and wake rates. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Account for static costs and remove proven waste without losing changes. Joint review in S14. |
| Similar-Issue Sweep | Check gamma, aliases, direct CPU writes, DMA, viewport and input. |

### M2 T44 S11 Native 1080p

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S10 P2 98eafb84e2. Joint qualification through S14. |
| Admission And Approval | Owner requested native 1080p coverage on both NT6 guests. |
| Original Owner Request | 60 FPS hardware Glass with visibility-safe residency and ordered fences. |
| Objective | Verify guest dimensions and isolate transfer and presentation costs per distinct frame. |
| Non-goals | No host scaling as native evidence, fake frames or early completion. |
| Reference Baseline | [S10 Vista](../history/M2-T44-glass.md#s10-vista-composition). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS board, Machine, WDDM, shader and matching tests. Retain older protocols. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Native guest mode query and actual scan geometry, transfer and queue trace, real pixels and resource lifetime. |
| Expected Markers | Real 1920 by 1080, DWM on, GPU work and distinct updates with interval tails. |
| Asset Needs | Serial Overlay on Vista SP2 and Win7 SP1, S8 staging within temp.ini. |
| Reporting Requirements | Report sampled visibility limits, upload, readback, in-flight work and CPU. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without progress. |
| Exit Criteria | Account for native motion cost and apply demonstrated fixes. Joint review in S14. |
| Similar-Issue Sweep | Retain small modes, alias and CPU writes, DMA, lock, depth, reset and error semantics. |

### M2 T44 S10 Vista composition

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S9 P4 42904495c5 with joint verification through S14. |
| Admission And Approval | Owner requested separate Vista optimization. |
| Original Owner Request | Hardware Glass at 60 FPS on Vista and Win7. |
| Objective | Separate submission preparation, GPU completion and guest delays on Vista and remove measured costs. |
| Non-goals | No synthetic frames, clock rate changes, guest policy edits or frozen changes. |
| Reference Baseline | [S9 traces](../history/M2-T44-glass.md#s9-refresh-attribution). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, shader, WDDM, board and matching tests. Keep negotiated protocol and fallback. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Reuse S9 traces. Test changed workloads on NT6 Overlay. Separate Vista SP2 from RTM. |
| Expected Markers | Actual GPU work, correct Glass pixels, stable ordered completion and lower missed refresh cost. |
| Asset Needs | Reuse S8 staging within temp.ini, installed disks by serial Overlay only. |
| Reporting Requirements | CPU, visible changes and tails, latency by stage, code size and residual risks. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without probe progress. |
| Exit Criteria | Attribute late stages and qualify changes. Carry remaining performance gates to S14. |
| Similar-Issue Sweep | Preserve Win7 rendering, alias, reset, error and readback semantics. |

### M2 T44 S9 Refresh attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S8 P8 49d53d43f7. Joint qualification planned through S14. |
| Admission And Approval | Owner requested additional T44 work before closure. |
| Original Owner Request | Real 60 FPS hardware Glass on both guests. |
| Objective | Identify the first late stage per interval and reduce avoidable waits. |
| Non-goals | No synthetic frames, clock rate changes, inflated queue claims or frozen edits. |
| Reference Baseline | [S8 packed lists](../history/M2-T44-glass.md#s8-packed-list-validation). |
| Candidate Proposal | [Execution sequence](../proposals/m2-glass.md#execution-sequence). |
| Files And ABI Surface | RunOS Machine, board, WDDM, probes and corresponding tests. Include shared Core Base and WHP for opt-in continuous partition time between budgets within the same running session. Preserve caller pauses, other consumers, negotiated display ABI and one queued flip. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Align guest moves, submissions, host GPU, fence, retrace, scan and visible changes. Shared Core Base and WHP require affected Windows builds, unit coverage and publication through RunOS and the five NXVM PC Apps (My5160, My5170, MyPC110, MyOB300, NXVM). Only RunOS enables continuous sessions. Check default budgets and APIC pause/resume. RunOS-only App integration. Reuse unchanged S8 evidence. |
| Expected Markers | Composition on, actual pixels, accounted intervals and explicit unobservable boundaries. |
| Asset Needs | Serial NT6 x86 Overlay on installed disks, isolated network. Retain S8 scratch for the shared trial. |
| Reporting Requirements | Separate guest and host counters, tails and CPU from sampled visibility. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without probe progress. |
| Exit Criteria | Attribute missed frames and verify fixes. Carry unresolved gates to S14. |
| Similar-Issue Sweep | Check idle and active wakeups, scheduler delays, repeated frames and sampling aliasing. |

### M2 T44 S8 Glass pacing and host qualification

Implementation through P8. Host qualification remains open through S14.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S7 P4 a44d9f4855. |
| Admission And Approval | Owner directs continuous hardware Glass work toward 60 FPS. |
| Original Owner Request | Reach 60 FPS and retain the real desktop and hardware path. |
| Objective | Locate missed refreshes, reduce measured rendering work and qualify hosts. |
| Non-goals | No synthetic frames, policy changes, frozen edits, guest clock changes or software fallback. |
| Reference Baseline | S7 preview 598b0e05b7, Win7 25.72 and Vista SP2 27.95 changes/s. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS renderer, display, WDDM pair and tests. Preserve board protocol and timing. P2 admits negotiated UMD/KMD rectangle batching after S8 traces showed nine blits per typical Win7 frame. Keep ABI 33 fallback, scope trials to Overlay until verified. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, WDDM, coding, performance, source policy and execution. |
| Verification | Correlate motion and retrace, pixels, input, resize, CPU and idle. RunOS Large after implementation. |
| Expected Markers | Composition on, correct updates, hardware execution, second host evidence for closure. |
| Asset Needs | Serial installed NT6 x86 Overlay, isolated network, current/t44s8. |
| Reporting Requirements | Distinguish submission, visibility, sampling and hardware. Preserve missing RTM and hardware evidence. |
| Stop Conditions | Lost ownership, O below 275 GiB, temp.ini limit, guest error or five minutes without probe progress. Clean owned outputs after exit. |
| Exit Criteria | Meet proposal gates including real 60 Hz evidence and recovery. |
| Similar-Issue Sweep | Audit presentation cadence, dependencies, waits, USB absence and regressions. |

### M2 T44 S7 USB serial exposure

Closed. [Joint preview](../history/M2-T44-glass.md#s4-s7-joint-release) published at 598b0e05b7. T44 performance and recovery remain open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S6 implementation d5847ab5e6. Joint release with S4-S6. |
| Admission And Approval | Owner requested withdrawal until real host communication works. |
| Original Owner Request | Do not expose the placeholder USB serial function. |
| Objective | Stop automatic enumeration at host port selection. |
| Non-goals | No RunCOM installation, PnP changes, host device changes or board removal. |
| Reference Baseline | T38 port snapshot and S6 diagnostic candidate. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md) with owner hardware correction. |
| Files And ABI Surface | Private RunOS product selection, tests and docs. Preserve board ABI. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), execution, architecture, coding, performance and source policy. |
| Verification | Test USB exclusion and ISA retention. RunOS Large with S4-S6. Verify present devices on both NT6 desktops. |
| Expected Markers | Zero present USB 5255:0007, no related wizard. Separate non-present history. |
| Asset Needs | Same serial Overlay disks and workspace as S6. |
| Reporting Requirements | Record host ports, guest presence, optical coverage and restoration conditions. |
| Stop Conditions | Shared ownership conflict, O below 275 GiB, temp.ini limit or probe stall over five minutes. Remove owned scratch after exit. |
| Exit Criteria | No automatic serial connection. Re-enable only after verified bidirectional host data. |
| Similar-Issue Sweep | Keep OHCI, optical attach/detach, ISA COM1 and LPT1. |

### M2 T44 S6 Asynchronous GPU fences (joint preview delivered)

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S5 P2 at 242c186a03. |
| Admission And Approval | Owner requires cross-Draw content reuse, visibility-driven readback and asynchronous fences before closure. |
| Original Owner Request | Smooth hardware Glass on Vista and Windows 7. |
| Objective | Issue multiple independent GPU jobs before completion, enforce ordered fence visibility and recovery. |
| Non-goals | No frozen changes, software substitution or change to guest policy. |
| Reference Baseline | S3 installed 7.14.1.7, 23.98 and 25.00 changes/s. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS renderer, scanout, board, WDDM and corresponding tests. Keep protocol compatibility. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), WDDM, performance, execution, coding and source policy. |
| Verification | Diagnostic motion trace, targeted pixels, both installed systems, RunOS Large after implementation. |
| Expected Markers | DWM on, distinct motion, measured stall distribution and correct pixels. |
| Asset Needs | Vista SP2 and Win7 SP1 x86 serial Overlay, isolated Ethernet. |
| Reporting Requirements | Separate measured output from driver counters and disclose misses. |
| Stop Conditions | Ownership conflict, O below 275 GiB, temp.ini limit, failed guest or no progress within five minutes per probe. RunOS owns joint current/t44s4 and removes scratch after exit. |
| Exit Criteria | Demonstrate depth above one and measure remaining waits. Joint S4-S6 release once code complete. |
| Similar-Issue Sweep | Check CPU, DMA, locks, aliases, recreation, scanout and error paths. |

### M2 T44 S5 Visibility-driven readback (joint preview delivered)

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S4 P2 at 59751b3d3d. |
| Admission And Approval | Owner requires cross-Draw content reuse, visibility-driven readback and asynchronous fences before closure. |
| Original Owner Request | Smooth hardware Glass on Vista and Windows 7. |
| Objective | Eliminate intermediate transfers on varying clips and retain true visibility boundaries. |
| Non-goals | No frozen changes, software substitution or change to guest policy. |
| Reference Baseline | S3 installed 7.14.1.7, 23.98 and 25.00 changes/s. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS renderer, scanout, board, WDDM and corresponding tests. Keep protocol compatibility. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), WDDM, performance, execution, coding and source policy. |
| Verification | Diagnostic motion trace, targeted pixels, both installed systems, RunOS Large after implementation. |
| Expected Markers | DWM on, distinct motion, measured stall distribution and correct pixels. |
| Asset Needs | Vista SP2 and Win7 SP1 x86 serial Overlay, isolated Ethernet. |
| Reporting Requirements | Separate measured output from driver counters and disclose misses. |
| Stop Conditions | Ownership conflict, O below 275 GiB, temp.ini limit, failed guest or no progress within five minutes per probe. RunOS owns joint current/t44s4 and removes scratch after exit. |
| Exit Criteria | Measure readback causes, bytes and pixel correctness. Joint S4-S6 release once code complete. |
| Similar-Issue Sweep | Check CPU, DMA, locks, aliases, recreation, scanout and error paths. |

### M2 T44 S4 Resident GPU contents (joint preview delivered)

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S3 at d7f4c3990d. |
| Admission And Approval | Owner requires cross-Draw content reuse, visibility-driven readback and asynchronous fences before closure. |
| Original Owner Request | Smooth hardware Glass on Vista and Windows 7. |
| Objective | Establish ownership and reuse valid render and sampler data across draws without full comparisons. |
| Non-goals | No frozen changes, software substitution or change to guest policy. |
| Reference Baseline | S3 installed 7.14.1.7, 23.98 and 25.00 changes/s. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS renderer, scanout, board, WDDM and corresponding tests. Keep protocol compatibility. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), WDDM, performance, execution, coding and source policy. |
| Verification | Diagnostic motion trace, targeted pixels, both installed systems, RunOS Large after implementation. |
| Expected Markers | DWM on, distinct motion, measured stall distribution and correct pixels. |
| Asset Needs | Vista SP2 and Win7 SP1 x86 serial Overlay, isolated Ethernet. |
| Reporting Requirements | Separate measured output from driver counters and disclose misses. |
| Stop Conditions | Ownership conflict, O below 275 GiB, temp.ini limit, failed guest or no progress within five minutes per probe. RunOS owns current/t44s4 and removes scratch after exit. |
| Exit Criteria | Prove actual avoided transfers and correct coherence. Joint S4-S6 release once code complete. |
| Similar-Issue Sweep | Check CPU, DMA, locks, aliases, recreation, scanout and error paths. |

### M2 T44 S3 Glass pacing and interaction (closed)

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S2](../history/M2-T44-glass.md#s2-batch-delivery) at 36fc1e8aef. |
| Admission And Approval | Owner requested continuous execution toward 60 FPS Glass. |
| Original Owner Request | Smooth hardware Glass on Vista and Windows 7. |
| Objective | Attribute post-batch frame gaps, remove measured stalls and check input, resize and recovery. |
| Non-goals | No frozen changes, software substitution or change to guest policy. |
| Reference Baseline | S2 installed 7.14.1.6, 5.42 and 11.97 changes/s. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS renderer, scanout, board, WDDM and corresponding tests. Keep protocol compatibility. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), WDDM, performance, execution, coding and source policy. |
| Verification | Diagnostic motion trace, targeted pixels, both installed systems, RunOS Large after implementation. |
| Expected Markers | DWM on, distinct motion, measured stall distribution and correct pixels. |
| Asset Needs | Vista SP2 and Win7 SP1 x86 serial Overlay, isolated Ethernet. |
| Reporting Requirements | Separate measured output from driver counters and disclose misses. |
| Stop Conditions | Ownership conflict, O below 275 GiB, temp.ini limit, failed guest or no progress within five minutes per probe. RunOS owns current/t44s3 and removes scratch after exit. |
| Exit Criteria | Verify measured gains and lifecycle, retain unmet gates in T44. |
| Similar-Issue Sweep | Review long frames across both systems, submission and display boundaries. |

[S3 release evidence](../history/M2-T44-glass.md#s3-release-evidence) after P2 712abe4a9e. P3 closes S3.

### M2 T44 S2 Batched rendering (closed)

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S1 P2 at 8477b2000b. |
| Admission And Approval | Owner approved continued implementation. |
| Original Owner Request | Identify display stalls and propose fixes. |
| Objective | Reduce serialized jobs or clipped transfers in real DWM workloads. |
| Non-goals | No frozen edits or final multi-host claims. |
| Reference Baseline | T43 installed WDDM pair and released preview. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS renderer, board, WDDM and matching tests as needed. Preserve installed compatibility. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), WDDM, architecture, source policy, performance, coding, documentation, execution. |
| Verification | Review all three paths, measure both installed guests serially, run RunOS Large and publish. |
| Expected Markers | Distinct paints, stalls and limits of evidence. |
| Asset Needs | Vista SP2 and Windows 7 SP1 x86 Overlay first. Owner approved updating these installed drivers after validation, without backups. |
| Reporting Requirements | Separate observations, hypotheses and falsifiable fixes. |
| Stop Conditions | Unclear ownership, unsafe media or O below 275 GiB. |
| Exit Criteria | Demonstrate measured improvement with correct pixels and synchronization. |
| Similar-Issue Sweep | Contrast active motion and idle, Basic fallback and resize paths. |

[S2 transfer checkpoint](../history/M2-T44-glass.md#s2-motion-checkpoint) after 87bb38b9d7. P8 0e3d297d0e and P9 close S2.

### M2 T44 S1 Glass frame attribution (closed)

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T43 S4 and Td S4 at b7d8037b18. |
| Admission And Approval | Owner approved parallel diagnosis and repair design. |
| Original Owner Request | Identify display stalls and propose fixes. |
| Objective | Separate guest composition, renderer, synchronization and presentation costs. |
| Non-goals | No driver deployment, production changes or final qualification. |
| Reference Baseline | T43 installed WDDM pair and released preview. |
| Candidate Proposal | [Glass qualification](../proposals/m2-glass.md). |
| Files And ABI Surface | RunOS documentation and disposable probes. No ABI change. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), WDDM, architecture, source policy, performance, coding, documentation, execution. |
| Verification | Review all three paths, measure both installed guests serially, run documentation checks. |
| Expected Markers | Distinct paints, stalls and limits of evidence. |
| Asset Needs | Vista SP2 and Windows 7 SP1 x86 Overlay only. |
| Reporting Requirements | Separate observations, hypotheses and falsifiable fixes. |
| Stop Conditions | Unclear ownership, unsafe media or O below 275 GiB. |
| Exit Criteria | Record measurements and prioritize implementation with regression checks. |
| Similar-Issue Sweep | Contrast active motion and idle, Basic fallback and resize paths. |

## Earlier deliveries

| Task | Disposition |
| --- | --- |
| T43 S4 | [Joint rendering review](../history/M2-T43-composition.md#s4-disposition) after 143a90b75c. |
| T43 S3 | [Rendering and recovery](../history/M2-T43-composition.md#s3-disposition) after 91f51e186e. |
| T43 S2 | [S2 disposition](../history/M2-T43-composition.md#s2-disposition) after c0a1900744. |
| T42 S6 | [Joint qualification](../history/M2-T42-9ex.md#s6-disposition) after 8d8f70a85c. |
| T42 S5 | [S5 evidence](../history/M2-T42-9ex.md#s5-disposition) closed after 64421bc3a9. |
| T42 S4 | [S4 evidence](../history/M2-T42-9ex.md#s4-disposition) closed after 85687a98d8. |
| T42 S3 | [S3 evidence](../history/M2-T42-9ex.md#s3-disposition) closed after 430bdf149b. |
| T42 S2 | [Resource contracts](../history/M2-T42-9ex.md#s2-disposition) closed after 9cc2794484. |
| T42 S1 | [HAL diagnosis](../history/M2-T42-9ex.md#s1-disposition) closed after 6b17df79f4. |
| T41 | [Display quality correction](../history/M2-T41-wddm.md#s15-disposition) closed after 8652298a0e. Basic display. Keep T44 exceptions. |
| T41 S4 through S9 | [T41 acceptance](../history/M2-T41-wddm.md#s9-disposition) after e0ba6c8c1d. Owner accepts the first WDDM baseline with Vista latency and resize follow-up in T44. No Glass claim. |
| T41 S2 and S3 | [Host prototype and memory](../history/M2-T41-wddm.md#s3-disposition). Preview 0.1.0018. |
| T41 S1 | [Design complete](../history/M2-T41-wddm.md#s1-disposition). Toolchain and guest proof outstanding. |
| T40 | [Closed at S11 P2](../history/M2-T40-performance.md#t40-closure) with startup debt after S10 P3 4b2b705827. |
| T39 | [Closed at S4 P3](../history/M2-T39-win7.md#t39-closure) after P2 aba454ce27. Windows 7 RTM x86. |
| T38 | [Closed at S8 P2](../history/M2-T38-startup.md#s8-final-disposition) after P1 d2d5ead94a. Retain single-VP timing gaps. |
| T38 S5 | [Reopened after S5 P2 8d75ea1267](../history/M2-T38-startup.md#t38-closure). Startup targets remain open. |
| T37 | [Closed after S10 P2 1ba947df50](../history/M2-T37-network.md#s10-closure). Intel and opt-in NAT. No active S. |
| T36 | [Closed on S49 P5](../history/M2-T36-vista.md#t36-closure). S3–S5 and S49 accepted with debt. |
| T36 S49 | [XP Welcome and published measurements](../history/M2-T36-vista.md#s49-release-and-outstanding-startup-budget) through 0dee73d9b2. |
| T36 S48 | [XP device persistence](../history/M2-T36-vista.md#s48-xp-device-persistence) after f14e994618. |
| T36 S47 | [Shell visibility and XP latency](../history/M2-T36-vista.md#s47-shell-visibility-and-xp-latency) after 25cd7ae02b. |
| T36 S46 | [Vista login waits and VP residual](../history/M2-T36-vista.md#s46-vista-login-waits-and-vp-residual) after 2cb9ea0eb7. |
| T36 S45 | [Vista startup attribution](../history/M2-T36-vista.md#s45-vista-startup-gap-attribution) after bce156eb45. |
| T36 S44 | [Vista shutdown attribution](../history/M2-T36-vista.md#s44-vista-shutdown-wait-attribution) after 39c4557903. |
| T36 S43 | [Power handoff](../history/M2-T36-vista.md#s43-power-handoff-attribution) after 997775e52a. |
| T36 S42 | [Periodic edge latency](../history/M2-T36-vista.md#s42-rtc-delivery-latency) after 7a251fd82f. |
| T36 S41 | [Login waits and RTC](../history/M2-T36-vista.md#s41-vista-login-waits-and-clock-delivery) after 57ceae13ce. |
| T36 S40 | [Memory preparation](../history/M2-T36-vista.md#s40-vista-startup-memory) after 48149e9ece. |
| T36 S39 | [VP residency](../history/M2-T36-vista.md#s39-vista-vp-residency) after a3736c0bbc. |
| T36 S38 | [VHD demand](../history/M2-T36-vista.md#s38-vista-storage-demand) after 4d26971c33. |
| T36 S37 | [Startup attribution](../history/M2-T36-vista.md#s37-post-readyboot-startup-attribution) after 1caabe2fb5. |
| T36 S36 | [Display recovery](../history/M2-T36-vista.md#s36-vista-display-recovery) after 0d91cdd45f. |
| T36 S35 | [ReadyBoot cold start](../history/M2-T36-vista.md#s35-vista-readyboot-cold-start) after d048d25d63. |
| T36 S34 | [ReadyBoot](../history/M2-T36-vista.md#s34-vista-boot-prefetch-attribution) after 51fbfff13f. |
| T36 S33 | [Reentry](../history/M2-T36-vista.md#s33-vp-reentry-cost) after 1b7f80aa54. |
| T36 S32 | [Cache execution](../history/M2-T36-vista.md#s32-vista-cache-driver-execution) after 60298bd28f. Guest page compression and host overhead separated. |
| T36 S31 | [ReadyBoost](../history/M2-T36-vista.md#s31-readyboost-attribution) after cbf5f8840d. Keep service settings. |
| T36 S30 | [Scheduling and desktop](../history/M2-T36-vista.md#s30-scheduling-and-desktop-measurements) after aa43822521. Includes S29 supplemental attribution. |
| T36 S29 | [Timer and IDE cost](../history/M2-T36-vista.md#s29-vista-timer-and-ide-cost-decision) after f3c2ec27e4. Retain existing policy. Vista RTM selected. |
| T36 S28 | [Vista startup attribution](../history/M2-T36-vista.md#s28-vista-startup-attribution) closed after 04f4236ca4. S3 through S5 remain open. |
| T36 S27 | [Isolated Ethernet](../history/M2-T36-vista.md#s27-isolated-ethernet) closed after 33b70b786d. Vista early shutdown improved. S3-S5 remain open. |
| T36 S24-S26 | [S24 through S26](../history/M2-T36-vista.md#s24-through-s26-whp-decisions) closed after f5f15c975a. Independent diagnostic results, joint Windows gate and timing holds recorded. |
| T36 S23 | [Storage and Monitor](../history/M2-T36-vista.md#s23-storage-and-monitor-verification) closed after f36004667e. Earlier holds remain open. |
| T36 S22 | [Shared services](../history/M2-T36-vista.md#s22-shared-services) passed Windows delivery. Earlier holds remain open. |
| T36 S21 | [S21 display and controls](../history/M2-T36-vista.md#s21-standard-pc-hotkeys-and-display) passed Windows RunOS acceptance. Prior T36 holds remain open. |
| T36 S2 | [Vista adaptive display](../history/M2-T36-vista.md#s2-vista-rtm-runvbe-and-runguest) delivered through c8a6730c38. T36 open, no active S. |
| T36 S1 | [Vista Ultimate RTM](../history/M2-T36-vista.md) installed and booted from disk alone. S29 selected RTM. Default resolution remains open. |
| T35 | [M2 optical throughput](../history/M2-T35-throughput.md) closed on S23 b2f34bbf7f after T612 S3 handback by owner direction. Historical spike not uniquely attributable, 500 MiB/s missed. |
| M1 T29 | [Milestone acceptance](../history/M1-T29-acceptance.md) S1 closed after c4737b8659. |
| M1 T28 | [S2 input synchronization](../history/M1-T28-performance.md#s2-closure) closed after c90b9dde9a. [Paired NT5 performance](../history/M1-T28-performance.md#t28-disposition) S1 closed after ca966cea5b. |
| M1 T27 | [Interactive console](../history/M1-T27-console.md) S5 closed after T612 b86b0593ff. |
| M1 T26 | [RunVBE S6](../history/M1-T26-devices.md#s6-runvbe-identity) closed after 140a6ce90. [S5 inbox display](../history/M1-T26-devices.md#s5-inbox-display) closed after admission 58469ed92. [Installed devices](../history/M1-T26-devices.md#s4-release-evidence) closed after a470a49bb. |
| M1 T25 | [Closed](../history/M1-T25-native.md#t25-closure) by owner decision at S28. Technical evidence through 5adc921e8. [Residuals](TODO.md#t25-display-follow-up). |

## Historical packets

Earlier holds below describe their original checkpoints. The S28
closure supersedes outstanding S8 and S26 decisions.

### M1 T25 S28 installed performance

[Timing complete](../history/M1-T25-native.md#s28-installed-release-timing). Owner accepted the remaining evidence limits at [closure](../history/M1-T25-native.md#t25-closure).

Identifier Mode: Continuing after S27 7cf238f84. P1 admit, P2 record
XP and SP2 installed Overlay Start, early and settled S5, timeouts
and S8 disposition on the S27 preview. Follow S24 authorities and S25
method, S17 slot limits, 275 GiB free, five disks, Windows RunOS only.
No controls, persistent changes or repeat full suite on identical
inputs. Retain S26 holds where attribution or evidence is missing.

### M1 T25 S27 notification delivery

[Closed](../history/M1-T25-native.md#s27-notification-delivery) after P3 3e6ae3fe0.

Identifier Mode: Continuing after cb0f0c84c. Owner resumes S27 and S28.
P1 admit, instrument delivery in installed Overlay, repair proven causes,
verify both guests and publish affected artifacts, record decision.
Follow S24 authorities and S25 timings. Isolate queue, registry and
desktop work. No polling, unsafe lifetime, frozen changes, control,
Linux or unrelated integration. Use S17 slot limits, five disks and
275 GiB free minimum. After both Overlay passes the owner authorized
updating both installed kits in place without backups, refreshing the
SP2 identity and checking both cold. No persistent diagnostics.
Retain S26 holds. S28 handles boot failures and historical targets.

### M1 T25 S26 release decision

[Decision](../history/M1-T25-native.md#s26-release-decision) HOLD. S8 XP Start, first failure attribution, notification latency and display evidence still open. T25 remains active.

Identifier Mode: Continuing after 8f1fa84fd. P1 admission, P2 reconcile
[performance](../design/PERFORMANCE.md#t25-release-measurements),
[S8 and remaining obligations](../history/M1-T25-native-proposal.md#t25-remaining-sequence)
and S24-S25 delivery. Follow S24 authorities. Check hashes, cumulative
scope, seven gates, failures, cleanup and remote. Reuse valid Windows
evidence only. No other integration, media writes, control or rerun
for a best sample. Keep T25 open on missing proof, unresolved mandatory
faults or misses without an explicit change of acceptance.

[S25 measurements](../history/M1-T25-native.md#s25-installed-viewport-timing) delivered with holds for S26.

### M1 T25 S25 display and performance

Identifier Mode: Continuing after 8d9f57016. Follow S24 authorities,
S17 slot and disk limits, [release protocol](../design/PERFORMANCE.md#t25-release-measurements).
P1 admission, P2 investigate frame latency on both installed guests,
repair proved causes and publish if changed. Use one sequence per OS,
six operations including one three-size burst. Locate changed pixels
against final image. No controls. Keep failed cases. Use published
release for 8/30 s lifecycle timing and reuse it at S26 if valid.
Keep S8 limits and all holds. No invented tail statistics, timing
waiver, driver deployment, guest edits or other App integration.

[S24 delivery](../history/M1-T25-native.md#s24-repeated-transitions) closed for repeated transition tests. Preserve T25 holds.

### M1 T25 S24 display reliability and interoperability

Identifier Mode: Continuing after 038513b7e. Owner approves S24 to S26.
P1 resume, P2 trace fault and display ownership, regressions and
preview if implementation changes, then evidence. Follow S17 authorities,
limits and [acceptance obligations](../history/M1-T25-native-proposal.md#s17-reliability-and-retirement).
Audit actual fault exits, viewport fit, shutdown and VBE handoff.
Preserve firmware, drivers, five disks, Overlay, 275 GiB floor and
frozen trees. Windows only, RunOS integrations only. Reuse equivalent
proof, no historical controls. No claim from non-reproduction. S25
addresses measured latency and boot costs. S26 reconciles S8 on the
published build. Stop closure on unresolved required faults or missing
evidence. No next T.

### M1 T25 S23 VBE completeness and interoperability

Identifier Mode: Continuing after S22 owner closure and T608 S9 f1e2666f5.
Owner requests VBE acceptance next. P1 resume, P2 firmware and matching
caller coverage, P3 affected preview, P4 service matrix and disposition.
Read S17-S21 authorities and [service scope](../history/M1-T25-native-proposal.md#s19-complete-core-services).
Inspect protected entries, selectors, state, bank, pitch, palette,
timing and fallback. Preserve the existing NT5 bridge, VBE and direct
BAR0. Windows RunOS full with RunOS integrations only. Use the five
existing media in Overlay, S17 limits and 275 GiB floor. No driver
deployment, frozen edits, Linux or control runs. Report actual effects,
gaps, timing, size, cleanup and remote. Block unsupported claims,
failures and lost coverage. S8 and S17 reliability holds remain distinct.

S23 closed after 31f5d6f6c. See [S23 VBE caller acceptance](../history/M1-T25-native.md#s23-vbe-caller-acceptance).
T25 remains open. No next S admitted.

### Prior disposition

Owner closed S22 after f0d01fdac. Resumed after NXVM peer synchronization.
Retain S8 and display holds.

### M1 T25 S22 release path audit

Identifier Mode: Continuing at af080fc5b by owner direction. S21 implementation
delivered, retain S8/S17/S21 holds. Compare S10 165e1f8c4 through S21
production inputs, follow actual consumers, separate guest, display,
execution and host costs. Keep VBE, RunVid, RunGuest, adaptive input,
all hardware, release and reliability obligations. No rebuild of prior
versions, control, service removal, timing bypass, other App integration,
Linux, frozen edits or new T. Read S21 authorities, [release protocol](../design/PERFORMANCE.md#t25-release-measurements)
and [scope](../history/M1-T25-native-proposal.md#s21-performance-and-s8-disposition).
P1 admission, P2 measured correction and matching tests by owner,
P3 preview, P4 evidence and disposition. Concentrate work before one
affected Windows full delivery. Include P18 linear coverage. Serial
installed Overlay with 8/30 s dwell each, visible Start and S5, one
display sequence each, separate CPU/load, count and tail limitations.
Keep P16 measurement and S10 6.015/8.050 historical observations
distinct from comparable thresholds. Review seven gates, sizes, receipts
and remote. Keep S17 slot limits and five disks. Block on failures,
unproven gains, incomplete coverage or O free below 275 GiB.

[S22 measurements](../history/M1-T25-native.md#s22-release-path-audit)
through d708c52e4. P3 NXVM consumers, P4 preview, P5 evidence.
Retain S8 and S17-S21 holds. No successor admission.

### M1 T25 S21 joint release and performance

[P18 checks](../history/M1-T25-native.md#full-image-and-descriptor-checks)
on P16. Keep performance and display holds, including exclusive host
availability and final cumulative coverage. No successor.

[Raster handoff](../history/M1-T25-native.md#raster-handoff-and-device-deadlines)
through P16 f90b5162e. SP2 early met both. XP Start remains open.

[DMA repair](../history/M1-T25-native.md#dma-deadline-repair) through P13
9c4a9262e. Keep S8 and S21 open on early XP, SP2 Start and display evidence.

[Corrected release](../history/M1-T25-native.md#corrected-release) through P9 90a1ce909.
VGA handoff, bank revocation and protected pointer tests passed.
Both guests reached S5. Retain S8 and S21 holds for XP timing,
SP2 Start, the resize latency excursion and remaining display evidence.

[Joint evidence](../history/M1-T25-native.md#s19-to-s21-joint-windows-delivery)
through P3 7b4c05318. Windows functional delivery passed. S8 and S21
held on XP startup/shutdown, unresolved S17 diagnosis and incomplete
service and display evidence. Keep T25 open. No successor admission.

Identifier Mode: Continuing after S18. Owner approved one Windows full
run after implementation across S17-S21. Retain S17 and S8 holds.
Read S17-S20 authorities, [acceptance](../history/M1-T25-native-proposal.md#s21-performance-and-s8-disposition)
and [timing](../design/PERFORMANCE.md#t25-release-measurements).
Shared VGA, RunOS PCI, guest probe, ROM, tests and release outputs
by owner and P, then review results. No other App integration.
Installed XP and SP2 serial Overlay, one early and one settled boot
each. Capture Start menu pixels, confirmation, S5 and process wall
clock. One drag, maximize, restore, repeat and fullscreen sequence
each, report sparse sample limitations, unavailable instrumentation,
CPU costs, seven checks, size and residuals. Keep S17 slot, resource
limits and release evidence. Stop on failed gate, inadequate space,
unexplained errors or unmet required results. No automatic next T.

### M1 T25 S20 protected entry and interoperability

Identifier Mode: Continuing with S19 in joint S17-S21 delivery.
Read S17-S19 authorities, protected mode restrictions and
[interoperability](../history/M1-T25-native-proposal.md#s20-protected-mode-and-interoperability).
P1 admit. Own RunOS firmware, build generation and matching DOS caller.
Distinguish 32-bit compatibility block and 16-bit protected entry.
No installed driver change. Require real protected calls, selector
setup, legacy handoff, release checks and seven gates. Keep S17 limits,
record every unproved path and block unsupported claims.

### M1 T25 S19 core services

Identifier Mode: Continuing after S18 audit 746db138f.
Owner approves joint S17-S21 Windows delivery. Read S17 and S18
authorities and [core scope](../history/M1-T25-native-proposal.md#s19-complete-core-services).
P1 scope. Firmware and caller tests, device behavior, Board wiring
and matching tests by owner. Preserve legacy consumers, DAC, direct
pixels, installed drivers, frozen trees and public Machine ABI.
Test real state and invalid requests in DOS plus device unit tests.
Keep the S17 resource limits. Stop on unrelated changes, lost data,
unverified claims or timing regression. Joint release and audit in S21.

### M1 T25 S18 shared display contract

Identifier Mode: Continuing. Owner approves joint S17-S21 delivery.
P1 scope and contract audit. S17 reliability remains open for S21.
Read S17 authorities, VBE ownership, VESA VBE Core 3.0 and the
[service plan](../history/M1-T25-native-proposal.md#s18-shared-display-contract).
Audit actual owners, flags, failures and tests in the firmware, PCI,
display and VGA paths. No ABI, executable or media changes. Document
gates, diff, service inventory and linked evidence. Stop on ambiguous
ownership. Carry real caller verification to S19-S21.

### M1 T25 S17 reliability and retirement

Identifier Mode: Continuing after S16, T608 S8 and Td S9 1450d90af.
Owner requests the [remaining sequence](../history/M1-T25-native-proposal.md#s17-reliability-and-retirement).
P1 admission, P2 trace and repair, P3 tests and preview, P4 evidence,
split by actual ownership. Inspect RunOS display, host, add-on, firmware,
diagnostics, controls, tests and active guidance. Keep ABI, five disks,
existing drivers and frozen peers. No unapproved media edits.
Use the guide, execution, source policy, architecture, coding, UI,
[display](../etc/display-firmware.md), performance and T25 evidence.
Require first failure state, guest and published pixels, S5, XP work
area and DPI, capture, fullscreen and mode changes. Sweep stale ATI
and shortcut assumptions. Report causes, unresolved events, costs and
size. Use installed Overlay, 275 GiB floor, no backup, Windows full
with RunOS integrations only, preview, seven checks and remote.
Stop on unexplained failure, coverage loss or resource pressure.
Owner approves joint S17 through S21 Windows RunOS delivery after code completion.
Keep separate evidence and retain S8 until S21. Use build/current/runos/x64/slot-0
for serial diagnostics (RunOS owner, 12 MiB, 180 s per operation, 60 s without
progress). Clean after process exit and evidence transfer.

[T25 S16 mouse capture](../history/M1-T25-native.md#s16-mouse-capture) closed after 7ffd997bf. S8 pending.

[T25 S15 event-driven viewport](../history/M1-T25-native.md#s15-event-driven-viewport) closed after 9b64ba335. S8 pending.

[T25 S14 dynamic desktop](../history/M1-T25-native.md#s14-dynamic-desktop) closed after 72101a153. Both NT5 installed disks updated. S8 pending.

[T25 S13 interactive resolution](../history/M1-T25-native.md#s13-interactive-resolution) delivered after 1be7d6c24. Owner approved both installed add-ons. T608 S7 superseded the toggle with automatic Adaptive. S8 remains pending.

[T25 S12 peer audit](../history/M1-T25-native.md#s12-peer-library-audit) closed after 5c1df3c9e. Candidate c2ebfb5d is suitable for unchanged import. T608 S2 synchronized at 34611574a. S8 pending.

[T25 S11 driver-only investigation](../history/M1-T25-native.md#s11-monitor-reenumeration) closed after admission 758390018. Neither NT5 desktop followed the EDID hint. No installed changes. S8 remains pending.

[T25 S10 closed](../history/M1-T25-native.md#s10-independent-vbe-add-on) after S9. P1 d9665b3b4 admission, P2 73428d6ad logical DPI sizing,
P3 165e1f8c4 firmware, independent add-on, BAR retirement and preview, P4 evidence.
S8 remains pending. No other App integration.

[T21 S2](../history/M1-T21-display.md#s2-evidence) closed after 6da33a313.
[T22 S1 takeover](../history/M1-T22-acpi.md#s1-takeover-evidence) closed after 2129852f5. [T23 S1](../history/M1-T23-xp.md#s1-media-and-boot) closed after de930cad3. [T23 S2](../history/M1-T23-xp.md#s2-graphical-installation) closed after 3818f9287. [T23 S3](../history/M1-T23-xp.md#s3-acceptance) closed after 3f1aad073. [T23 S4](../history/M1-T23-xp.md#s4-xp-performance-correction) closed after 219dfc7cd. [T23 S5](../history/M1-T23-xp.md#s5-xp-startup) closed after d70eab83f. [T23 S6](../history/M1-T23-xp.md#s6-ten-second-xp-desktop) handed off after 4eea1e0d9. [T23 S7](../history/M1-T23-xp.md#s7-pae-continuation) and [T23 S8](../history/M1-T23-xp.md#s8-hardware-waits) closed with [S9 joint acceptance](../history/M1-T23-xp.md#s9-joint-acceptance) after f9212241d. T23 closed after [S10](../history/M1-T23-xp.md#s10-build-dependency-correction) at 47319285d. [S11 common default board](../history/M1-T23-xp.md#s11-common-default-board) closed after 5d5ffaa67 with a one-time recheck exception. [S12 timing](../history/M1-T23-xp.md#s12-boot-and-shutdown-timing) closed. [S13 investigation](../history/M1-T23-xp.md#s13-shutdown-attribution-and-power-off) closed. [S14](../history/M1-T23-xp.md#s14-automatic-service-shutdown) closed. [S15](../history/M1-T23-xp.md#s15-guest-clock-delivery) closed. T23 closed after [S16 installed disk maintenance](../history/M1-T23-xp.md#s16-installed-disk-maintenance). T24 S1 [inventory](../history/M1-T24-execution.md#s1-inventory) closed. S2 [implementation checkpoint](../history/M1-T24-execution.md#s2-implementation-and-joint-checkpoint) delivered through 57dfcbb82. S2 transferred remaining qualification to S3. T24 closed with [S3 joint evidence](../history/M1-T24-execution.md#s3-bounded-continuation-and-joint-delivery). Corrective [S4 direct ports](../history/M1-T24-execution.md#s4-direct-scalar-ports-and-machine-overhead) closed. T24 S14 [response and shutdown investigation](../history/M1-T24-execution.md#s14-response-and-shutdown-investigation) closed by owner acceptance at [S14 delivery](../history/M1-T24-execution.md#s14-delivery) following [joint functional delivery](../history/M1-T24-execution.md#s12-and-s13-joint-functional-delivery) through d0eca347a. Historical minima remain comparison points. S12 reopened after [S11 continuation stops](../history/M1-T24-execution.md#s11-continuation-stops) following [S9 and S10 joint acceptance](../history/M1-T24-execution.md#s9-and-s10-joint-acceptance) following [S8 string and dispatch results](../history/M1-T24-execution.md#s8-symmetric-strings-and-dispatch) following [S7 scalar and exit results](../history/M1-T24-execution.md#s7-scalar-cost-and-remaining-exits) following [S6 continuation and memory exits](../history/M1-T24-execution.md#s6-continuation-and-memory-exits) following [S5 scalar retirement](../history/M1-T24-execution.md#s5-scalar-retirement). T25 S8 suspended. QEMU comparison deferred by owner. T23 S9 results retained. XP 9.030 s, SP2 12.115 s with owner-accepted native retry. M1 remains open.

T25 [S1 inventory](../history/M1-T25-native.md#s1-display-first-inventory) closed. T25 reopened.

### M1 T25 S10 independent VBE add-on

| Field | Required record |
| --- | --- |
| Identifier Mode | New after [S9](../history/M1-T25-native.md#s9-workspace-modes) ddfc58162 within T25. S8 remains pending. |
| Admission And Approval | Owner requests independent add-on, VBE expansion and standard NT5 miniport. |
| Objective | Separate portable mode logic and NT adapter, validate firmware discovery and setup before retiring legacy control. |
| Non-goals | No login helper, new disk, full VBE compliance claim, NT3/4 or Win9x qualification. |
| Reference Baseline | S9 installed media and performance. |
| Candidate Proposal | [Display](../etc/display-firmware.md). |
| Files And ABI Surface | RunOS isolated add-on, firmware, board, matching tests and tools. P1 brief, P2 add-on and VBE, P3 acceptance. No Core ABI. |
| Applicable Rules | [Guide](../README.md#task-reading-set), source policy, execution, architecture and code rules. |
| Verification | Independent guest build and tests, Windows RunOS Large, installed XP and SP2 probes, switching, recovery, cold start, GDI and power. |
| Expected Markers | Real controller and mode responses, verified LFB bounds, direct pixels, legacy resume. |
| Asset Needs | Five disks, Overlay first, free space at least 275 GiB. |
| Reporting Requirements | Separate firmware services, adapter binding, direct mapping, residual dependencies, time, size and captures. |
| Stop Conditions | Unsafe mapping, regression or lost boot display. Keep live legacy consumers working. |
| Exit Criteria | Tested VBE path or evidenced minimum compatibility exception, verified preview and documented limits. |
| Original Owner Request | Separate the guest code and prefer standard VBE over private mode MMIO. |
| Similar-Issue Sweep | API availability, buffers, resources, pitch, origin, reset, palette, workspace and old installed drivers. |

### M1 T25 S9 RunVid workspace modes

[S9 closed](../history/M1-T25-native.md#s9-workspace-modes) after 0e1eba818. Keep S8 pending. No login helper.

| Field | Required record |
| --- | --- |
| Identifier Mode | New within T25 at e913bbf8b. Preserve suspended S8 and its XP timing debt. |
| Admission And Approval | Owner requests multi-mode RunVid and both installed driver updates. |
| Objective | Measure current DPI and physical size, recommend a fitting native mode and keep manual switching. |
| Non-goals | No disk-dependent hardware, automatic helper installation, dynamic drag protocol or guest bypass. |
| Reference Baseline | [S8](../history/M1-T25-native.md#s8-standard-display), current installed guests. |
| Candidate Proposal | [Firmware and sizing](../etc/display-firmware.md). |
| Files And ABI Surface | RunOS guest kit, board MMIO, host sizing, tests and docs. No shared ABI. P1 admission, P2 selector correction, P3 implementation and preview, P4 evidence. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), source, execution, architecture, coding and performance. |
| Verification | Overlay discovery, authorized direct updates, normal shutdown, cold persistence, small workspace, low and high switch, pointer, frame and timing. Windows RunOS Large. |
| Expected Markers | Actual guest pixels and settings agree. Retain VGA and VBE. |
| Asset Needs | Five approved disks, no backup. Maintain 275 GiB free. |
| Reporting Requirements | Screens, modes, DPI, startup, display, code size, verification times and residuals. |
| Stop Conditions | Unsafe media, lost handoff, missing evidence, stale modes or unexplained regressions. |
| Exit Criteria | Both installed drivers verified and preview delivered. Retain S8 unresolved items. |
| Original Owner Request | Fit the host work area and let both guests select real resolutions. |
| Similar-Issue Sweep | VRAM mapping, pitch, current query, reset, monitor limits, cursor and test geometry. |

### M1 T25 S8 standard firmware and RunVid

[P2 preview and measurements](../history/M1-T25-native.md#s8-standard-display) at 95a6ac486. XP missed both in S8. [S10](../history/M1-T25-native.md#s10-independent-vbe-add-on) improved XP Start to 6.015 s but XP S5 and SP2 Start still missed. Keep S8 open through the [remaining sequence](../history/M1-T25-native-proposal.md#t25-remaining-sequence). [XP diagnostics](../history/M1-T25-native.md#s8-xp-timing-investigation) did not justify a new release.

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after S7 P4 593f3e96a. No successor. |
| Admission And Approval | Owner reopens T25 for VGA, VBE and independent RunVid, retiring ATI after verification. |
| Objective | One virtual PCI adapter, legacy VGA handoff, standard VBE discovery and linear modes, optional independent NT5 miniport. |
| Non-goals | No disk detection, second adapter, new historical GPU, NT6 qualification or guest bypass. |
| Reference Baseline | [S7](../history/M1-T25-native.md#s7-optional-runvid), T24 fastest Start 6.453/10.593 s. Audit shutdown minima separately. |
| Candidate Proposal | [Display firmware](../etc/display-firmware.md) revised by owner to remove the ATI dependency. |
| Files And ABI Surface | RunOS board, firmware, driver kit, scanout, matching tests and documentation only. No Machine ABI change. P1 admission, P2 implementation and release, P3 evidence. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), architecture, execution, coding, source and performance. |
| Verification | Windows RunOS Large after code complete. Real VGA and VBE rendering, mode handoff and performance. Installed XP and SP2 Start and normal power off. |
| Expected Markers | Relocation, reset, real pixels, visible animation, interactive menu and guest power off. |
| Asset Needs | Five local VHDs. Overlay first, no backups. Preserve 275 GiB. |
| Reporting Requirements | Runtime, workload, code size, release identity, verification and remote. |
| Stop Conditions | Lost graphics, unsafe installation, invalid timing, regression or missed mandatory targets. |
| Exit Criteria | All three measured, no residual ATI implementation, both RunVid boot and shutdown at least historical best. |
| Original Owner Request | Implement VGA, VBE and RunVid. Measure all three and require best boot and shutdown with RunVid. |
| Similar-Issue Sweep | PCI decode, ROM, reset, legacy and linear drawing, both NT5 packages, checks and references. |

[Archived S2 through S7 briefs](../history/M1-T25-native.md#retired-adapter-briefs) are superseded by S8.

### M1 T24 S14 response and shutdown

Closed through b0391c571. Owner accepted the measured misses and the input tail.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S13 P5 28577a6a5. No successor. |
| Admission And Approval | Owner requests S14, preserve startup gains, no controls, code first then one joint qualification. |
| Objective | Separate guest work, host waits and instrumentation. Improve input response, XP power-off and SP2 service cost. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [Prior evidence and historical minima](../history/M1-T24-execution.md#s12-and-s13-joint-functional-delivery), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, RunOS driver, input and scanout and affected outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s12 work until exit. |
| Reporting Requirements | Runtime, build and test cost, code size deltas by owner, stop totals, evidence and residuals. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Target historical minima XP and SP2 menu 7.328 and 10.593 s, CPU 6.781 and 6.984 s, input 16 and 203 ms, power 4.156 and 20.734 s, diagnostic exits may increase to reduce real cost. Explain SP2 cost and report direct exits, guest waits and sampling limits. Zero VGA and string SDK. Report configuration differences. |
| Original Owner Request | Preserve S13 gains and meet best historical results without control runs. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S13 adaptive admission

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S12 P1 1dd889c52. No successor. |
| Admission And Approval | Owner approves trading exits for installed performance in S13. Joint delivery with S12. |
| Objective | Use paid page walks and useful operations per origin to decide when to defer speculation. Retry and recover after phase changes. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S11 evidence and historical minima](../history/M1-T24-execution.md#s11-disposition), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, RunOS driver service budget and affected outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s12 work until exit. |
| Reporting Requirements | Runtime, build and test cost, code size deltas by owner, stop totals, evidence and residuals. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Target historical minima XP and SP2 menu 7.812 and 11.094 s, CPU 7.078 and 7.671 s, power 4.156 and 20.734 s, diagnostic exits may increase to reduce real cost. Report exit and translation deltas separately from installed performance. Zero VGA and string SDK. Report configuration differences. |
| Original Owner Request | Minimize total cost and meet best historical results without control runs. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S12 PCI execution

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after ca8ee9359. Last closed T24, no successor. |
| Admission And Approval | Owner reopens T24 for S12. Extend executor efficiency and qualify jointly with S13. |
| Objective | Recover productive PCI prefixes, lower translation costs and reuse decoded instruction structure. Count logical and native operations independently. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S11 evidence and historical minima](../history/M1-T24-execution.md#s11-disposition), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s12 work until exit. |
| Reporting Requirements | Runtime, build and test cost, code size deltas by owner, stop totals, evidence and residuals. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Target historical minima XP and SP2 menu 7.812 and 11.094 s, CPU 7.078 and 7.671 s, power 4.156 and 20.734 s, diagnostic exits may increase to reduce real cost. Report S12 executor efficiency separately from installed performance. Zero VGA and string SDK. Report configuration differences. |
| Original Owner Request | Preserve S11 gains and meet best historical results without control runs. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S11 continuation stops

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after 062a8be28. Last closed T24, no successor. |
| Admission And Approval | Owner reopens T24 for S11. Code complete before one RunOS Large. |
| Objective | Attribute every attempted continuation miss on both installed guests and remove avoidable stops using existing Base semantics. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S10 measurement](../history/M1-T24-execution.md#s10-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s11 work until exit. |
| Reporting Requirements | Runtime, build and test cost, code size deltas by owner, stop totals, evidence and residuals. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Reconcile attempts, hits and all stop classes by origin, prove safe improvements, verify power and menus. Retain legitimate boundaries. |
| Original Owner Request | Complete coverage audit and corrective delivery without control runs. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S10 Machine service

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S9 P1 6a82889a8 with bounded code and store tests ready. Deliver both under S10 after joint acceptance. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP and SP2 measurements. |
| Objective | Reduce work on every Machine turn and device deadline, preserve access order, stop, interrupt and time publication. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S8 measurement](../history/M1-T24-execution.md#s8-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s10 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Account for scheduling costs, verify S9 on both guests, preserve normal shutdown and issue one reviewed Windows release. |
| Original Owner Request | Resolve both yellow execution areas. No control run. Code complete first. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S9 bounded continuations

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T24 closed at ff29df4f2 with no successor. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP and SP2 measurements. |
| Objective | Complete memory extension, real ES, near indirect branches and port probe policy. S10 follows for Machine scheduling with owner-approved joint qualification. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S8 measurement](../history/M1-T24-execution.md#s8-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s9 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Demonstrate safe coverage of XP stop sites, separate PCI device traffic from exits, retain scalar and VGA coverage and audit both guests with S10. |
| Original Owner Request | Resolve both yellow execution areas. No control run. Code complete first. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S8 symmetric strings and dispatch

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T24 closed at 8c0674c20 with no successor. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP and SP2 measurements. |
| Objective | Unify MOVS, STOS, INS and OUTS across guest modes and widths. Then tune port probes, register publication and Machine scheduling. Combine the proposed three workstreams under one final qualification. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S7 measurement](../history/M1-T24-execution.md#s7-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests, RunOS ATA test command sequencing and affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s8 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Explain per-class costs with actual counters, retain scalar gains and verify zero SDK callbacks for SP2 text fills, retain coverage, correct remaining exit paths and audit before closure. |
| Original Owner Request | Remove all four SP2 text fill fallbacks and complete the whole family symmetrically. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S7 scalar cost and remaining exits

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T24 closed at dc27acf02 with no successor. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP and SP2 measurements. |
| Objective | Isolate and remove the S6 scalar cost regression. Then reduce polling and MMIO exits, string work, register and scheduling overhead. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S6 measurement](../history/M1-T24-execution.md#s6-final-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private Core Base port routing and WHP executor, matching tests, manifests and affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. Include NXVM Td S208 at 7052f41d6 in the reviewed parent. Its [hardware isolation proposal](../../nxvm/proposals/m5-hardware-dependency-isolation.md) stays queued under NXVM. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s7 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Explain per-class costs with actual counters, recover scalar performance on both guests, retain coverage, correct remaining exit paths and audit before closure. |
| Original Owner Request | Reopen T24 and resolve the scalar regression first, then address remaining execution costs. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S6 continuation and memory exits

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T24 closed at 736749db6 with no successor. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP and SP2 measurements. |
| Objective | Reduce port and memory exits, SDK traffic and per-transfer cost. Audit strings, register traffic and Machine service before considering hardware choices. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S5 measurement](../history/M1-T24-execution.md#s5-final-observations), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests and affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s6 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Preserve observed scalar coverage. Prove actual savings and document residual paths, risks and unmatched QEMU comparisons. |
| Original Owner Request | Follow priority order on remaining WHPX performance gaps. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S5 scalar retirement

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T24 closed at fb59a2a22 with no successor. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP and SP2 measurements. |
| Objective | Complete scalar handling for VM86, TF, RF, debug and interruption states. Prove privilege, restart and event ordering before credit. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S4 measurement](../history/M1-T24-execution.md#s4-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests and affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s5 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Audit each iteration. Verify actual VM86 grants and denials, traps, shadow retirement, exact operands and installed menu and shutdown. Aim for 100% scalar coverage. |
| Original Owner Request | Reopen T24 for complete scalar handling and qualify both installed guests. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S4 scalar and transaction cost

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T24 closed at d1fca034c with no successor. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP measurement. |
| Objective | Retire ordinary scalar I/O directly and eliminate redundant per-transfer work. Preserve one device completion and Machine arbitration. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S3 measurement](../history/M1-T24-execution.md#s3-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests and affected product outputs. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared code and tests, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24s4 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Audit direct paths, error and IRQ behavior, transaction savings and actual XP benefit. Continue corrections on any failure. Disclose unmet challenges. |
| Original Owner Request | Reopen T24 for direct I/O and Machine overhead. Self-review every round. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S3 continuation cost and joint qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S2 P5 eb89ce828. |
| Admission And Approval | Owner authorizes code completion followed by one joint RunOS Large and installed XP measurement. |
| Objective | Combine proposed short execution, port coverage, scheduling and joint review in one delivery. Reduce hardware crossings using shared CPU operations. |
| Non-goals | No guest, ROM, HAL, API, Soft, frozen or time-policy changes. |
| Reference Baseline | [S2 measurement](../history/M1-T24-execution.md#s2-installed-guests), S16 and S1. |
| Candidate Proposal | [Ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). |
| Files And ABI Surface | Shared private WHP executor, matching tests, manifests and correction of native-only selection in PublishProducts. NXVM, MyNES and MyRaidenII own affected Windows artifacts. runos owns preview and records. No ABI change. |
| Applicable Rules | S2 reading set, execution and source policy. |
| Verification | Windows affected build, unit and release, RunOS integrations only, installed XP and SP2 serialized. P1 packet, Shared execution and publication fixes, affected artifacts by target, then runos evidence. |
| Expected Markers | Correct partial registers, one transfer per arbitration, fault restart, no stale translation, menu, guest power, exit and service costs. |
| Asset Needs | Existing installed disks on Overlay. RunOS owns temporary build/t24 work until exit. |
| Reporting Requirements | Separate diagnostic and preview. Compare XP to historical records. No unsupported parity claim. |
| Stop Conditions | Incorrect access, hidden failure, unaccounted regression or uncertain ownership. |
| Exit Criteria | Preserve S2 gates and all joint obligations. Disclose unmet challenges. |
| Original Owner Request | Prioritize software executor cost, reuse shared calculation cores, deliver T24. |
| Similar-Issue Sweep | Isolated, paired, repeated, mixed I/O, MMIO, gating, map changes, IRQ, reset and shutdown. |

### M1 T24 S2 scalar port execution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S1 inventory 0a8064f97. |
| Admission And Approval | Owner requests code-first optimization. Defer runtime comparison. |
| Objective | Consume [scalar and port continuation batches](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). Reduce avoidable hardware returns and work per operand. Include VGA and Machine work in this same delivery before a single joint qualification. |
| Non-goals | No driver, firmware, disk, Soft, frozen tree or public ABI change. |
| Reference Baseline | [S1 inventory](../history/M1-T24-execution.md#native-exit-census). |
| Candidate Proposal | [WHP I/O and VGA](../proposals/m1-whp-io-vga.md). |
| Files And ABI Surface | Shared WHP private execution, Machine service budgeting, x86-nxvm planar video and matched tests. NXVM publishes the five PC products. runos publishes the preview. No public ABI change. |
| Applicable Rules | S1 reading set plus shared architecture, coding and delivery contracts. |
| Verification | Implement first. At qualification run affected Windows gates, RunOS integrations only, installed XP comparison and SP2 regression. |
| Expected Markers | Exact accumulator, port order, width, completion, committed IP, IRQ boundary, deadlines, VGA latches and pixels. |
| Asset Needs | None during implementation. Installed guests on Overlay later. |
| Reporting Requirements | Structural savings separate from measured outcomes. |
| Stop Conditions | Ambiguous state, device side effects or regression. |
| Exit Criteria | Prove operand correctness, real benefit and residual coverage before delivery. |
| Original Owner Request | Optimize by code analysis before running comparisons. |
| Similar-Issue Sweep | Immediate and DX, byte, word and dword, REP, paging, debug state and interrupts. |

### M1 T24 S1 execution cost inventory

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T23 closed at 39f316abe. |
| Admission And Approval | Owner starts T24 with per-metric QEMU parity as design target. |
| Objective | Consume [inventory batch](../proposals/m1-whp-io-vga.md#t24-convergence-ledger). Attribute current VP exit work and comparison readiness. |
| Non-goals | No runtime patch, firmware, profile change, guest write or comparative claim from estimates. |
| Reference Baseline | T23 S16 delivered preview d4e1b6a57 and updated SP2, XP SP3. |
| Candidate Proposal | [WHP I/O and VGA execution](../proposals/m1-whp-io-vga.md). |
| Files And ABI Surface | RunOS records and disposable diagnostic only. No ABI change. |
| Applicable Rules | RunOS guide reading set, source policy, performance, execution, architecture and coding. |
| Verification | Check T20, T21, T23 and live source. Verify preview identity and capture diagnostic guest evidence separately. |
| Expected Markers | Counts by path, graphic boot, interactive desktop, clean quit and original disk digests. |
| Asset Needs | Installed SP2 and XP Overlay only, serial. Maintain 275 GiB free. |
| Reporting Requirements | Workload, wall and CPU boundaries, missing comparison inputs, planned fixes. |
| Stop Conditions | Invalid attribution, disk or space risk, uncertain comparison. |
| Exit Criteria | Classify inventory rows and identify evidence-based implementation order. Never substitute estimates for QEMU observations. |
| Original Owner Request | Aim to meet or exceed QEMU across all performance measures. |
| Similar-Issue Sweep | Separate port, MMIO, VGA, frame and scheduling costs. Include early and settled shutdown. |

### M1 T23 S16 APM power-off

Closed after d4e1b6a57. Both installed guests verified.

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after 07dc2802d. No successor. |
| Admission And Approval | P5 owner authorized persistent APM enablement on win2k_installed.vhd after board qualification. Supersedes the initial unchanged guest constraint. |
| Objective | Supply SeaBIOS PM discovery and power-off. Verify installed SP2 shutdown and preserve XP ACPI S5. |
| Non-goals | No other disk, service tuning, HAL replacement or ROM edits. Never infer power-off from pixels or HLT. |
| Reference Baseline | [S13](../history/M1-T23-xp.md#s13-shutdown-attribution-and-power-off) and S15 release. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) interactive boot and power. |
| Files And ABI Surface | RunOS Board, monitor, firmware contract and tests. No shared ABI change. |
| Applicable Rules | S15 reading set, source policy, architecture, coding, execution and performance. |
| Verification | Direct SP2 maintenance, update the test digest, RunOS Large and Overlay cold shutdown of SP2 and XP. |
| Expected Markers | Actual APM power write and ACPI S5 distinguished from safe halt. |
| Asset Needs | Existing five disks only. Keep 275 GiB free. |
| Reporting Requirements | PCI decode, shutdown path and times, actual installed guest outcomes. |
| Stop Conditions | No guest request, disk risk or ACPI regression. |
| Exit Criteria | Verify real power requests and require automatic SP2 and XP power-off for full closure. |
| Original Owner Request | Update installed hardware support in place and preserve XP. |
| Similar-Issue Sweep | Reset, ACPI disabled, PM timer and SCI. |

### M1 T23 S15 guest clock delivery

Closed after 7d4b6a4cb. See [release timing](../history/M1-T23-xp.md#s15-guest-clock-delivery).

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after dda00d0b3. No successor. |
| Admission And Approval | Owner requested continuing shutdown work without changing services. |
| Objective | Deliver device deadlines promptly without unconditional millisecond wakes. |
| Non-goals | No service, disk, HAL, APM or firmware edits. |
| Reference Baseline | [S14](../history/M1-T23-xp.md#s14-automatic-service-shutdown). |
| Candidate Proposal | [XP](../proposals/m1-xp.md) interactive boot and power. |
| Files And ABI Surface | RunOS Machine driver and tests. No ABI change. |
| Applicable Rules | S14 reading set, execution, architecture, coding and performance. |
| Verification | Private probes, then one RunOS Large for retained implementation. |
| Expected Markers | Guest ticks, CPU time, animated boot, menu, safe halt or S5. |
| Asset Needs | Installed SP2 and XP Overlay, no copies. Keep 275 GiB free. |
| Reporting Requirements | Timing, remaining loss and wake cost. |
| Stop Conditions | Disk risk or incompatible timing. |
| Exit Criteria | Verify clock progress and shutdown and publish only supported changes. |
| Original Owner Request | Continue from S14, retain automatic Removable Storage. |
| Similar-Issue Sweep | Compare busy and halted paths, input and reset. |

### M1 T23 S14 automatic service shutdown

Investigation closed. See [timing evidence](../history/M1-T23-xp.md#s14-automatic-service-shutdown).

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after 02a873f84. No successor. |
| Admission And Approval | Owner requires retaining automatic Removable Storage. |
| Objective | Separate service startup delay from device presence and shutdown cost. |
| Non-goals | No implementation change, HAL edits, shortcuts or baseline reruns. |
| Reference Baseline | [S13](../history/M1-T23-xp.md#s13-shutdown-attribution-and-power-off), unchanged default preview. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) interactive boot and power. |
| Files And ABI Surface | RunOS records and disposable observer only. No ABI change. |
| Applicable Rules | S13 reading set, execution, performance and five-disk policy. |
| Verification | Serial private desktop launches, Overlay, hash and documentation checks. |
| Expected Markers | Animation, Ctrl+Esc menu, shutdown confirmation, S5 or safe screen and monitor quit. |
| Asset Needs | Installed SP2 only. No backups. Keep 275 GiB free. |
| Reporting Requirements | Stage times, observed limits and optimization priorities. |
| Stop Conditions | Disk risk, wrong preview or ambiguous evidence. |
| Exit Criteria | Correct the earlier attribution and check shutdown after startup has settled. |
| Original Owner Request | Preserve guest settings and future removable device support. |
| Similar-Issue Sweep | Observe console even after window loss. Distinguish safe halt from S5. |

### M1 T23 S13 shutdown attribution and power-off

Closed. See [S13 evidence](../history/M1-T23-xp.md#s13-shutdown-attribution-and-power-off).

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after 907fa9d10. No successor. |
| Admission And Approval | Owner requested shutdown investigation including automatic SP2 power-off. |
| Objective | Attribute SP2 and XP waits and identify a real automatic power-off path. |
| Non-goals | No persistent guest changes, forced shutdown, clock edits or installation. |
| Reference Baseline | [S12](../history/M1-T23-xp.md#s12-boot-and-shutdown-timing) and T22 takeover. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) interactive boot and power. |
| Files And ABI Surface | RunOS records and disposable observer only. No ABI change. |
| Applicable Rules | S12 reading set, execution, performance and five-disk policy. |
| Verification | Serial private desktop launches, Overlay, hash and documentation checks. |
| Expected Markers | Animation, Ctrl+Esc menu, shutdown confirmation, S5 or safe screen and monitor quit. |
| Asset Needs | Installed SP2 and SP3 only. No backups. Keep 275 GiB free. |
| Reporting Requirements | Stage times, observed limits and optimization priorities. |
| Stop Conditions | Disk risk, wrong preview or ambiguous evidence. |
| Exit Criteria | Explain evidence, limits, feasible fixes and automatic power-off prerequisites. |
| Original Owner Request | Continue shutdown work and explain how to power off SP2 automatically. |
| Similar-Issue Sweep | Compare installed HAL, ACPI and legacy APM with observed device completion. |

### M1 T23 S12 boot and shutdown timing

Closed. See [S12 timing](../history/M1-T23-xp.md#s12-boot-and-shutdown-timing).

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after b4ec1e9e3. No successor. |
| Admission And Approval | Owner requested a new measurement after S11. |
| Objective | Repeat graphical cold starts and time guest shutdown through host cleanup. |
| Non-goals | No implementation change, HAL edits, shortcuts or baseline reruns. |
| Reference Baseline | [S11](../history/M1-T23-xp.md#s11-common-default-board), unchanged default preview. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) interactive boot and power. |
| Files And ABI Surface | RunOS records and disposable observer only. No ABI change. |
| Applicable Rules | S11 reading set, execution, performance and five-disk policy. |
| Verification | Serial private desktop launches, Overlay, hash and documentation checks. |
| Expected Markers | Animation, Ctrl+Esc menu, shutdown confirmation, S5 or safe screen and monitor quit. |
| Asset Needs | Installed SP2 and SP3 only. No backups. Keep 275 GiB free. |
| Reporting Requirements | Stage times, observed limits and optimization priorities. |
| Stop Conditions | Disk risk, wrong preview or ambiguous evidence. |
| Exit Criteria | Document both paths and distinguish guest completion from host exit. |
| Original Owner Request | Retest startup and shutdown and evaluate speedups. |
| Similar-Issue Sweep | Observe console even after window loss. Distinguish safe halt from S5. |

### M1 T23 S11 common default board

Closed. See [S11 delivery and one-time owner exception](../history/M1-T23-xp.md#s11-common-default-board).

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after 06073069d. No successor. |
| Admission And Approval | Owner reopened T23 for one default hardware configuration. |
| Objective | Switch only fixed_disk0 between DOS, installed SP2 and installed SP3. |
| Non-goals | No OS detection, HAL or image edits, ROM replacement or clock changes. |
| Reference Baseline | [S9 desktop results](../history/M1-T23-xp.md#s9-joint-acceptance) and S10. |
| Candidate Proposal | [XP](../proposals/m1-xp.md), one board with ACPI, PIC and APIC by default. |
| Files And ABI Surface | RunOS board, product, firmware, tests and guide. Include Shared x86-core-whp native APIC halt observation under standing non-frozen approval after run-c089acc8 failed the DOS masked halt check. No shared ABI changes. |
| Applicable Rules | S10 reading set, [disk policy](../etc/operations/policy/source-policy.md#local-test-disks), architecture, coding and execution. |
| Verification | One RunOS Windows gate. Serial Overlay checks without machine section. |
| Expected Markers | DOS input, graphical menus, real interrupts, shutdown appropriate to installed HAL. |
| Asset Needs | Canonical three disks only, no backup. Keep 275 GiB free. |
| Reporting Requirements | Existing timings, raw new observations, regressions, preview hash and remote. |
| Stop Conditions | Hardware divergence, false capability, media risk or unexplained regression. |
| Exit Criteria | All three work under identical default wiring, release and reclose. |
| Original Owner Request | Separate ACPI, APIC and drive-less FDC. Change only the disk. |
| Similar-Issue Sweep | MADT, SCI, cascaded PIC, IRQ6, DMA2, reset, empty media and explicit ACPI setting. |

### M1 T23 S10 build dependency correction

Closed. See the [build audit and delivery](../history/M1-T23-xp.md#s10-build-dependency-correction).

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective. Latest numeric T23 closed at b81f62ae7. No successor admitted. |
| Admission And Approval | Owner explicitly reopened T23 after S9 to correct excessive build invalidation. Shared and RunOS only within this boundary. No rule exceptions. |
| Objective | Contain the rebuild and relink impact of the T23 sector input and budget wake changes for consumers that do not use them. |
| Non-goals | No general T604 redesign, new runtime dispatch, guest tuning, timestamp bypass, frozen edits or queue reorder. |
| Reference Baseline | [S9 acceptance](../history/M1-T23-xp.md#s9-joint-acceptance). Of 411 retry links, 403 were first attempts and eight repeated product links. Of 395 successful first-time checks, 391 linked a Base variant. |
| Candidate Proposal | [XP](../proposals/m1-xp.md). Trace actual includes and archive membership. Narrow optional port declarations and isolate pure CPU checks from unrelated Machine link inputs where proven safe. |
| Files And ABI Surface | Relevant non-frozen Core, Board, RunOS and matching test headers and build descriptions. Preserve public contracts, Soft/WHP interchangeability and independent packages. |
| Applicable Rules | [Execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [seven gates](../../rules/CODING.md#seven-review-gates), [documentation](../../rules/DOCUMENT.md) and [media](../etc/operations/policy/source-policy.md#local-test-disks). |
| Verification | Use existing S9 logs and Ninja graphs. Check dependency propagation and affected paths before one combined Windows qualification at code completion. Both applicable ABIs, RunOS-only integration, frozen identities, manifests, release and preview checks. |
| Expected Markers | Account for header fan-out, object rebuilds, library-only relinks, stamp refresh and incomplete work separately. Prove true consumers still rebuild. Check sector transfers, wake and both graphical desktops. |
| Asset Needs | Canonical installed disks in Overlay only. Keep 275 GiB free on O: and retain Ninja and ccache. |
| Reporting Requirements | Per ABI and component report compile and link counts, wall time, residual dependencies and actual preview SHA-256. Retain failure evidence and verify remote by owner. |
| Stop Conditions | Missing dependency proof, stale outputs, changed device or CPU behavior, lost coverage, frozen drift or space risk. |
| Exit Criteria | Demonstrate reduced unrelated invalidation, explain residuals, pass affected gates, verify preview, clean temporary outputs and reclose T23 before any successor. |
| Original Owner Request | Reopen T23 and add S10 for build governance. |
| Similar-Issue Sweep | Check port, runtime, executor and HDC interfaces across both backends, trained and untrained archives, CPU-only tests and product entries. |

M1 Td S5 closed after c2e36158c. The owner superseded the manual
stop after NXVM T601. Admit one M1 task at a time in [queue](QUEUE.md)
order after the preceding exit. No change to acceptance, product,
preview or ABI. Four documentation gates and RunOS checks.

M1 Td S4 closed after P1 2df270fc2. Audited the seven side-session
drafts against T12 S8, the [queue](QUEUE.md#m1-implementation-record)
and shared governance. Restored the missing T12 task row. The four
[performance candidates](../history/M1-T16-display-proposal.md#candidate-sequence)
precede the original five. Labels are provisional. Manual admission applied at that time. No implementation, ABI, guest media or preview change.

Checked all 22 [diagnostic rows](../etc/m1-vga-access.md#abcd-priority-study),
recomputed A through D post-linear CPU means from the table and
checked R1 through R11 against their receiving stages. No archive
rerun. The sampled window cannot establish login, desktop idle or
release speed. Keep elapsed-time boundaries, the original T12 targets,
divergence and wake regression blockers. Four documentation gates,
RunOS structure, local links, frozen tree, staged scope and whitespace
checks. Coordinator retires build/rtd4 after remote verification.

M1 T12 closed. M1 remains open.
See [combined review](../history/M1-T12-ide.md#s8-acceptance).

M1 Td S3 closed. After P1 a7c5232a6 reviewed the five files in
c09643fa and the approved performance supplement against S6, DMA,
milestone order and manual admission. Updated the [queue](QUEUE.md)
and corrected the obsolete fixed IDE description. Four documentation
gates, structure, link and scope checks. No runtime or artifact edits.
Coordinator retires draft copies and build/m1tds3 after remote proof.


M1 Td S1 closed after 00660c09c. Reviewed tracked template removal,
guide, queue, [three roles](../etc/operations/policy/source-policy.md#local-test-disks)
and actual ignored files. Read-only inventory confirmed three VHDs,
local installed Overlay and no tracked disks. All four documentation
gates, RunOS links and diff passed. No runtime, media or release edits.
T12 S4 accepted at 82ac2bf69. S5 completed installed Overlay. S6 closed. S7 delivered after T601.

| Task | Accepted result |
| --- | --- |
| T23 | [XP and SP2 power-off](../history/M1-T23-xp.md#s16-installed-disk-maintenance) closed at 39f316abe. |
| T22 | [SP2 ACPI and S5](../history/M1-T22-acpi.md#s1-takeover-evidence) closed. |
| T21 | [RunVid and planar painting](../history/M1-T21-display.md#s2-evidence) closed. |
| T20 | [S8 shared execution](../history/M1-T20-vga-execution.md#s8-acceptance) closed. |
| T20 S7 | [S7 bounded execution](../history/M1-T20-vga-execution.md#s7-acceptance) closed. |
| T20 S6 | [S6 four groups](../history/M1-T20-vga-execution.md#s6-acceptance) closed. |
| T20 S5 | [Post-ALU inventory](../design/CPU-SEMANTICS.md#s5-post-alu-inventory) four groups approved. |
| T20 S4 | [Complete ALU](../design/CPU-SEMANTICS.md) closed. |
| T20 S3 | [Reuse review](../history/M1-T20-vga-execution.md#s3-reuse-review) delivered for decision. |
| T20 S2 | [Ordered MMIO](../history/M1-T20-vga-execution.md) closed after S2. |
| T20 S1 | [Delivery selection and VGA ledger](../history/M1-T20-vga-execution.md) closed. |
| T19 | [Inventory closed](../history/M1-T19-inventory.md). All XP qualification transferred. |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
| T12 | [Combined IDE acceptance](../history/M1-T12-ide.md#s8-acceptance) closed at 4ed8afb62. Preview 0.1.0018. |
| T12 S7 | [Extended addressing](../history/M1-T12-ide.md#s7-acceptance) through 579ce6dcc. Preview 0.1.0018. |
| T12 S6 | [Layout and title correction](../history/M1-T12-ide.md#s6-acceptance) through 9deeaefcc. |
| T12 S5 | [Installed Overlay](../history/M1-T12-ide.md#s5-p3-acceptance) at bf8d87b8d, same 0.1.0017 preview. |
| T12 S4 | [PCI IDE DMA](../history/M1-T12-ide.md#p3-through-p8-acceptance) through a6e49b774, preview 0.1.0017. |

### M1 Td S2 closure

P1 983f09a10 admitted governance after M1 Td S1 and T12 S5.
Shared P2 c8d87c67f aligned ownership, matching tests and integration
paths. P3 records the product mapping and technical handoff. Reviewed
the eight peer App roots, shared rules, Queue, root CMake, header checks,
impact tests and preview revision reader. Current links still target
the working tree. Four product governance checks, RunOS structure and
links, diff and target review passed. No implementation, ABI, asset,
historical evidence, frozen tree or T12 acceptance changed.

### M5 Td S199 closure

Owner assigned both queues and the linking proposal after S4. Reviewed
[NXVM P1](../../nxvm/states/CURRENT.md#m5-td-s199-governance) ffc7d79e8
and this RunOS P2 against S198, T601 S1 and T12 S4. The [queue](QUEUE.md)
pauses T12 until the cached linking study returns the tree. Next RunOS
work is S5 extended addressing followed by S6 combined acceptance.
Checked all three drafts against their saved hashes. Confirmed 42 C
compilations and 972 link actions in the S4 build log. Four documentation
gates, RunOS checks, links and diff passed. No technical changes, new
numeric identifier, reduced coverage or throughput claim.
