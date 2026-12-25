# M2 T38 installed guest startup

## S1 attribution

Admission 729c173757 after M2 Td S3. Keep [release measurements](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown)
separate from private inference. Baseline 2000/XP/Vista Start 14.396,
9.432, 17.034 seconds. Gaps to challenge 4.396, 2.432, 7.034 s.
The historical no-adapter deltas of 1.831, 2.464 and 3.221 s include
guest policy and run variation. They are not a removable budget.
No new release, control group or tuning in S1.

### Method

Visible, serial, windowed, native Intel installed disks as in T37 S10.
No mounted DVD. Single NAT, PCscsi on NT5 and LSI on Vista, Overlay.
QPC before CreateProcess, first visible window, taskbar, verified menu
after Ctrl+Esc, close 20 s after taskbar, normal process exit. Sampling
about every 25 ms with a 10 ms key transition delay. No guest agent.
Reused Ninja release inputs with private instrumented objects only.
A records SCB read/write and pending command service endpoints in
board/net.c and first packet metadata at link send and receive entry.
B additionally brackets the machine/driver.c link service call with
10 ms accounting bins, including the bin containing Start. These are
separate observations, not before and after an optimization.
NIC read/write and pending command times include probe and scheduling
cost, exclude WHP and dispatch before entry. The EEPROM subset is nested.
DHCP here means outbound UDP 68 to 67 through first reverse packet,
not full guest address readiness. No payload or private image retained.

### Elapsed partitions

Disjoint milliseconds rounded independently. First access means first
guest SCB register read/write, not PCI enumeration. EEPROM span starts
at that access and ends at the last offset 14 access. DHCP is split out
of the two adjacent spans. Menu and exit are seconds. The taskbar to
menu measurement includes host input and capture. All six exited zero.

| Probe | To window | To first access | EEPROM span | To request | Reply | To bar | To menu | Start s | X s | Exit after X s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| A 2000 | 4269 | 3322 | 881 | 2039 | 0.06 | 3943 | 117 | 14.571 | 34.461 | 0.252 |
| A XP | 2225 | 2665 | 732 | 944 | 0.07 | 815 | 117 | 7.499 | 27.397 | 4.172 |
| A Vista | 1249 | 4388 | 377 | 6845 | 0.05 | 9090 | 383 | 22.332 | 41.976 | 5.091 |
| B 2000 | 3990 | 3430 | 814 | 1702 | 0.05 | 3260 | 115 | 13.312 | 33.206 | 0.259 |
| B XP | 1315 | 2984 | 740 | 997 | 0.05 | 2942 | 119 | 9.096 | 29.005 | 4.131 |
| B Vista | 991 | 3219 | 233 | 3628 | 0.04 | 5879 | 586 | 14.535 | 33.974 | 5.131 |

### Direct costs and exclusions

| B to Start | Register + pending ms | EEPROM subset ms | Poll calls | Link service ms | Bins without receive ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2000 | 1.160 | 0.841 | 5277 | 4.300 | 4.300 |
| XP | 6.915 | 0.733 | 5012 | 6.309 | 6.034 |
| Vista | 8.609 | 0.551 | 12570 | 20.355 | 18.628 |

The last column sums calls in bins with no delivered frames, not proof
that those calls did nothing. Machine invokes link service after settle,
including before first access (1.695 / 1.375 / 1.094 ms). NAT fills socket
sets and polls with zero wait when sockets exist. This path cannot explain
seconds in these samples. Pending work includes synchronous outbound
processing. Do not add nested costs to wall intervals.

Decoded 93C46 select/clock/data writes using the rules in board/net.c.
B always showed 1497 reads and 4614 writes, 71 commands at addresses
0,8,9,6,0,1,2 then 0 through 63. Median inter-access gaps 151/144/35 us.
Summing only gaps below 1 ms gives 717/692/217 ms. This includes guest
instructions, deliberate timing, WHP and unrelated activity. It does
not measure VM Exit cost. PHY reset copies the link state immediately,
MDI sets completion in the write callback. No device timer for negotiation.

### Actions and decision boundaries

1. S2 map EEPROM accesses to instruction sites, VP return, handling
   and re-entry. Separate driver delays from host work. Preserve bit
   order and sample points. Reject skipping probes or reporting false
   link capabilities. Keep NAT polling low priority given measured cost.
2. S2 correlate DHCP type, address readiness and DNS with actual
   logon/service waits. No evidence for a slow DHCP provider. In XP A
   the third address probe at 7.983 followed Start. In B it preceded
   Start at 7.389, DNS at 8.635 returned in 35 ms, NTP at 8.725 in
   62 ms. The extra 2.128 s after DHCP to bar is not explained by
   their wire times. Do not add probe intervals as mandatory waits.
3. S3 trace 2000 before first window and driver wake sites. In A the
   EEPROM to DHCP interval includes 947 and 1009 ms without register
   traffic before MDI writes. B has 918 and 664 ms gaps. B address
   probes 9.939/10.159/11.160 precede bar 13.197. Test whether shell
   actually waits for address assignment. Preserve guest timers.
4. S4 correlate Vista service transitions, disk activity and VP scheduling
   with the two variable windows. A/B first IPv6 send 6.314/4.688 s,
   first IPv4 DHCP request 12.859/8.070 s. The 7.797 s Start spread
   includes 3.218 s between EEPROM and DHCP and 3.211 s between reply
   and taskbar. It is not a gain. Retain both samples, unknown guest
   and host scheduling and the prior no-NIC shutdown risk.
5. S5 use the unmodified benchmark conditions for cumulative release
   qualification. Only ship changes with measured end-to-end gains
   and working connectivity and shutdown.

S1 scope is diagnostic only. No tracked code, ABI, preview or test
change. Restored original virtual DVD. Output and queue review, local
cleanup, documentation checks and verified remote required for P2.

### Admission record

#### M2 T38 S1 network startup attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T37 S10 and M2 Td S3, verified at 697cf2809b. |
| Admission And Approval | Owner approved T38 before Windows 7 and requested timing attribution and actions. |
| Objective | Separate NIC initialization, wire waits and guest desktop progress. |
| Non-goals | No product changes, driver or service changes, optical optimization, or historical reruns. |
| Reference Baseline | [Installed release](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 admission and plan, P2 evidence. Local diagnostics only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding and performance. |
| Verification | Three installed x86 Overlay boots, QPC markers, visible Start, normal X, document gates, diff and remote. |
| Expected Markers | First access, initialization, packets, taskbar and menu. |
| Asset Needs | Six disks under managed root, no writes or backups. Restore DVD. Keep O above 275 GiB. |
| Reporting Requirements | Per-system spans, measured cost, uncertainty and actions. |
| Stop Conditions | Wrong media, unsafe space, ownership conflict, missing evidence. |
| Exit Criteria | Explain covered intervals without assigning unknown time to a device. Leave T open. |
| Original Owner Request | 仔细调研，给出时间拆解、归因和后续行动。 |
| Similar-Issue Sweep | Distinguish SCSI reset, NIC presence, NAT and service readiness. |

## S2 results

Admission e112b67b9f. Temporary WHP and Intel probes, same images and
single NAT, no DVD. Measured consecutive EEPROM gaps under 1 ms, retaining
longer gaps in the full span. VP includes guest instructions, host waiting
and transitions. Other time includes handling, dispatch and sampling.

| Guest | Start s | X to exit s | Full span ms | Short gaps ms | VP ms | Other ms | VP returns | Dominant 608h site |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 | 13.582 | 0.305 | 809.85 | 717.39 | 606.19 | 111.20 | 44526 | 38269 |
| XP | 9.513 | 4.134 | 734.19 | 688.65 | 573.92 | 114.73 | 44978 | 38728 |
| Vista | 15.601 | 4.948 | 252.64 | 237.36 | 160.60 | 76.76 | 17016 | 10939 |

6111 accesses each. Median low to high write interval 153/145/36 us,
representative 9/9/2 native PM reads. Dominant PM call intervals total
540/507/98 ms. Function time for EEPROM itself 0.552/0.638/0.594 ms.
PHY address 1 status queries 243/169/22, plus a 31-address scan on each.
Driver writes control 3100 once. The device sets completion synchronously.
Do not remove PHY reads or replay a stale PM result. Trace guest-visible
PM time and progress next. No production edits or timing gain claimed.
All three Start frames confirmed, all exits zero. Joint gate remains S5.
#### M2 T38 S2 EEPROM and PHY execution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T38 S1 P2 db47f2f859. |
| Admission And Approval | Owner approved S2 through closure, per-stage measurement, one final Windows delivery. |
| Objective | Resolve serial reads, PHY activity, native exits and available execution savings. |
| Non-goals | No driver or service changes, optical optimization, or historical reruns. |
| Reference Baseline | [Installed release](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 admission, evidence by stage, implementation by owner where justified. RunOS and affected Core only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding and performance. |
| Verification | Three installed x86 Overlay boots, QPC markers, visible Start, normal X, document gates, diff and remote. |
| Expected Markers | First access, initialization, packets, taskbar and menu. |
| Asset Needs | Six disks under managed root, no writes or backups. Restore DVD. Keep O above 275 GiB. |
| Reporting Requirements | Per-system spans, measured cost, uncertainty and actions. |
| Stop Conditions | Wrong media, unsafe space, ownership conflict, missing evidence. |
| Exit Criteria | Partition serial activity and gate changes on measured opportunity. Continue through S5. |
| Original Owner Request | 优先解决 EEPROM 和 PHY，每个 S 实测归因，无盘单网卡 NAT，统一验收。 |
| Similar-Issue Sweep | Distinguish SCSI reset, NIC presence, NAT and service readiness. |

## S3 results

P1 02bcd72486. Installed no-disc NAT Overlay diagnostics (seconds to
window / bar / Start / X-to-exit, both exit 0) measured 2000
3.793 / 13.1183 / 13.2341 / 0.2615 and XP
1.135 / 8.9764 / 9.0948 / 4.0769. Before the IRQ change, adjacent
EEPROM accesses less than 1 ms apart containing at least two PM reads
gave the following non-overlapping QPC breakdown in ms.

| Guest | gaps | before first PM | first to last | after last | guest PM elapsed within middle |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2000 | 4325 | 53.387 | 529.494 | 89.362 | 526.169 |
| XP | 4327 | 53.161 | 503.174 | 88.675 | 489.835 |

Both medians were nine PM samples. Penultimate to final elapsed medians
from the first read moved from 95 to 118 us and 85 to 107 us, consistent
with a timed stall. PM time overlaps QPC. Preserving guest time precludes
deleting those waits. DHCP TX to RX at 9.816 and 6.336 took 50 and 60 us.
ARP probes reached 11.068 and 7.344. XP DNS at 8.585 received a response
at 8.640 before NTP at 8.670. These are observations, not proof that
login blocked on those packets. Limit PIC updates to interrupt-producing
writes and test pending IRQ preservation in the joint S5 technical delivery.

#### M2 T38 S3 NT5 clock and login investigation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T38 S2. |
| Admission And Approval | Owner approved S2 through closure, per-stage measurement, one final Windows delivery. |
| Objective | Measure PM timer progress, guest control flow and NT5 login. Reduce demonstrated overhead. |
| Non-goals | No driver or service changes, optical optimization, or historical reruns. |
| Reference Baseline | [Installed release](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 admission, evidence by stage, implementation by owner where justified. RunOS and affected Core only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding and performance. |
| Verification | Affected installed x86 Overlay boots, QPC markers, visible Start, normal X, document gates, diff and remote. |
| Expected Markers | First access, initialization, packets, taskbar and menu. |
| Asset Needs | Six disks under managed root, no writes or backups. Restore DVD. Keep O above 275 GiB. |
| Reporting Requirements | Per-system spans, measured cost, uncertainty and actions. |
| Stop Conditions | Wrong media, unsafe space, ownership conflict, missing evidence. |
| Exit Criteria | Measure the declared scope. Preserve guest semantics. Disclose residuals. |
| Original Owner Request | 优先解决 EEPROM 和 PHY，每个 S 实测归因，无盘单网卡 NAT，统一验收。 |
| Similar-Issue Sweep | Distinguish SCSI reset, NIC presence, NAT and service readiness. |

## S4 results

P1 433e2df676. Vista RTM installed Overlay, no DVD, one Intel NAT.
Instrumented candidate observed window 1.136, first register 4.44880,
last EEPROM write 4.70951, first IPv6 TX 4.93855, DHCP 8.39157 to
8.39161, three ARP probes 8.56011 / 9.56028 / 10.57687,
gateway reply 13.08742, three DNS exchanges 13.18030 to 13.39788
(37.19 / 12.14 / 12.71 ms), another client DHCP packet 14.72531,
NTP reply 14.80629, bar 15.6285 and verified Start 15.8917 s.
X 35.6386 to normal exit 40.7001. The 3.69 s between the last EEPROM
write and first DHCP and 7.24 s from reply to bar include OS work.
No evidence that removing address probes would advance Explorer.
Prior T36 shell traces cannot assign current service wait time.

6791 register accesses cost 0.812 ms inclusive of instrumentation.
Of 4905 writes, 4614 EEPROM and 69 polled MDI did not need a PIC
update. Only 296 line evaluations across **all** producers before Start.
66 pending commands took 17.618 ms including 13.923 ms around first
DNS transmission. This bounds the opportunity here. No multi-second
host network bottleneck established. Retain the simpler IRQ ownership.

#### M2 T38 S4 Vista service and desktop attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T38 S3. |
| Admission And Approval | Owner approved S2 through closure, per-stage measurement, one final Windows delivery. |
| Objective | Relate Vista device and network milestones to Start and X. Count IRQ work. |
| Non-goals | No driver or service changes, optical optimization, or historical reruns. |
| Reference Baseline | [Installed release](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 admission, evidence by stage, implementation by owner where justified. RunOS and affected Core only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding and performance. |
| Verification | Affected installed x86 Overlay boots, QPC markers, visible Start, normal X, document gates, diff and remote. |
| Expected Markers | First access, initialization, packets, taskbar and menu. |
| Asset Needs | Six disks under managed root, no writes or backups. Restore DVD. Keep O above 275 GiB. |
| Reporting Requirements | Per-system spans, measured cost, uncertainty and actions. |
| Stop Conditions | Wrong media, unsafe space, ownership conflict, missing evidence. |
| Exit Criteria | Measure the declared scope. Preserve guest semantics. Disclose residuals. |
| Original Owner Request | 优先解决 EEPROM 和 PHY，每个 S 实测归因，无盘单网卡 NAT，统一验收。 |
| Similar-Issue Sweep | Distinguish SCSI reset, NIC presence, NAT and service readiness. |

## S5 results

P1 ff1ac2d985. Joint S2 through S5 Windows RunOS qualification
run-249e613f-57bc-406d-a33b-2ec444d4e903 on the T37 installed baseline.
Publication run-95f11385-fa75-426a-90a7-803e1d18782a. SHA-256
0066361dfee32756e9acd36ae57c748a91593d5b74ef083f7202bd0f6a6d08be,
859851 bytes, unchanged size. Build 6.102 s, tests 25.117, publication
0.024, total 43.245. Eight unit/link cases, one check, 21 integrations.

Installed windowed Overlay, one Intel NAT, normal boot, PCscsi for NT5
and LSI for Vista. No optical device or test floppy. Matched binary,
firmware and NAT provider. Visible verified Start and X after 20 s
from taskbar. Seconds from launch except exit relative to X.

| Guest | Window | Bar | Start | X | Exit after X | Total | Start delta vs Td S3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 | 3.493 | 12.9314 | 13.0495 | 32.9629 | 0.2617 | 33.2246 | -1.3465 |
| XP | 1.391 | 10.6240 | 10.7404 | 30.6419 | 4.0737 | 34.7156 | +1.3084 |
| Vista | 0.995 | 16.5460 | 16.9094 | 36.5641 | 5.3260 | 41.8901 | -0.1246 |

Separate connectivity checks with the same release and boot path.
Process CPU seconds (kernel plus user at menu, no hypervisor cost
inference) and Start sampled before commands. Desktop use changes
shutdown workload. Do not pool X times with the idle sample above.

| Guest | Bar | Start | CPU | X | Total | Result |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| XP | 9.1101 | 9.2762 | 7.0469 | 29.1294 | 32.3662 | lease and DNS |
| 2000 | 13.6152 | 13.7332 | 9.0781 | 33.6384 | 33.8441 | prematurely shutting down, invalid network and X |
| Vista | 15.1418 | 15.6257 | 15.2344 | 35.1445 | 40.4136 | lease and DNS |
| 2000 | 12.7978 | 12.9147 | 8.7812 | 32.8033 | 33.1684 | covered by welcome |
| 2000 | 12.7504 | 12.8621 | 8.8906 | 32.7691 | 33.0712 | still covered |
| 2000 | 13.1244 | 13.2411 | 9.4062 | 33.1475 | 33.4445 | lease and DNS |

All exited zero. Removed Alt+F4, delayed command entry, then matched
10.0.2.15 in ipconfig and the Addresses line of nslookup example.com
via 10.0.2.3 using conditional echo markers outside the occluded area.
Forward lookup succeeded despite missing server reverse name on NT5.
No additional build or second delivery. No historical control run.

#### M2 T38 S5 Installed release and joint qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T38 S4. |
| Admission And Approval | Owner approved S2 through closure, per-stage measurement, one final Windows delivery. |
| Objective | Qualify the cumulative IRQ change, measure installed Start and X, review actual costs and document remaining gaps. |
| Non-goals | No driver or service changes, optical optimization, or historical reruns. |
| Reference Baseline | [Installed release](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 admission, evidence by stage, implementation by owner where justified. RunOS and affected Core only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding and performance. |
| Verification | Affected installed x86 Overlay boots, QPC markers, visible Start, normal X, document gates, diff and remote. |
| Expected Markers | First access, initialization, packets, taskbar and menu. |
| Asset Needs | Six disks under managed root, no writes or backups. Restore DVD. Keep O above 275 GiB. |
| Reporting Requirements | Per-system spans, measured cost, uncertainty and actions. |
| Stop Conditions | Wrong media, unsafe space, ownership conflict, missing evidence. |
| Exit Criteria | Measure the declared scope. Preserve guest semantics. Disclose residuals. |
| Original Owner Request | 优先解决 EEPROM 和 PHY，每个 S 实测归因，无盘单网卡 NAT，统一验收。 |
| Similar-Issue Sweep | Distinguish SCSI reset, NIC presence, NAT and service readiness. |

### Eight-gate review against the parent of 729c173757

1. Performance. Installed operational work fell by at least 4683 PIC
   evaluations on the observed Vista write stream. S3 traces contain
   4614 serial writes each plus 435/370 non-IRQ MDI writes on 2000/XP.
   These would avoid 5049/4984 evaluations for identical traffic. The
   device-level reduction is established. No repeatable whole-boot win
   established, see S5. Keep the event ownership fix, no timing workaround.
2. Complexity. Manual C rule on the x64 release path. Intel write
   16 to 17 (one decision to distinguish SCB writes), MDI 10 to 10,
   combined decisions 24 to 25. File peak remains 17. Machine net
   test 3 to 3, new MDI test 2 including one short circuit, file peak 8.
3. Cohesion. Board net owns cause, acknowledgement and mask. No new
   state or files. Reset already updates the line.
4. Simplicity. Production +12/-5, tests +17/-0. Removed unconditional
   IRQ recalculation. No extra validation, dispatch, fast-path duplicate
   or error policy. Existing BAR access and pending work rules stand.
5. Layers. No new edge, include, ABI, Core or PIC change. Both access
   routes still reach the Intel owner. No changes to ten frozen trees.
6. Coverage. Existing machine BAR test exercises MDI completion, serial
   and polling reads with a pending interrupt and write-one acknowledgement.
   No duplicate registration. 30/30, zero skipped or failed in the gate.
7. Efficiency. Private cached build, single gate, one inventory reuse,
   parallel test batches then serial guest work. No other App or old
   control. The failed manual network observation alone required recovery.
8. Consistency. Both MMIO and port writes share the existing path.
   Reset, mask, explicit MDI request, receive and completion still own
   their transitions. No NIC-specific logic moved into shared mechanisms.

## T38 closure

S5 P2 8d75ea1267 includes the S3 production and test work qualified
through S5. Review run-178196ab-9e41-42cc-bff3-7c22a39f4072.
S1 through S5 complete for the measured device scope. No claim of
meeting 10/7/10 or of a causal seconds-level gain. Primary Starts
miss by 3.050/3.740/6.909 s. Across all visually checked pre-command
Starts the observed ranges are 12.862–13.733, 9.276–10.740 and
15.626–16.909 s (5/2/2 observations, medians 13.050/10.008/16.268).
No percentile inference. XP straddled the previous observation. Vista X
was 0.399 s slower in the idle sample. Neither difference is explained
by NIC register cost. Retain as [open measurements](../states/TODO.md).
No waiting policy or service adjustments. The bounded result is reduced
host work per installed boot with full connectivity, not general startup
parity. All probes exited. Original DVD restored by volume identity.
Owned slot empty, six disks, O free 279.26 GiB. Keep receipts and caches.
