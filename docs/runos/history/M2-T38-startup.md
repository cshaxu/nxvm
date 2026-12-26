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

## S6 critical path (reopened at ebef24a7b5)

Owner rejected S5 closure for whole-boot performance. Same installed
Overlay images, no optical, one Intel NIC with NAT, ordinary desktop,
normal graphics, process creation to visually checked Start, X after
20 s from taskbar. Private instrumentation on the current code only.
6c uses 10 ms end buckets and 10 MHz QPC. Milliseconds through nearest
Start bucket, inclusive VP call is distinct from the remaining Machine
work. Probe is explicit process sampling inside Machine. Other trace
costs stay charged to their paths. Rounding, partial bins and unbracketed
edges remain in residual. No inferred speedups from diagnostic boots.

| ms | 2000 | XP | Vista |
| --- | ---: | ---: | ---: |
| Before driver slice | 418.8 | 534.7 | 430.1 |
| WHP call | 9898.2 | 7164.1 | 11463.8 |
| Remaining Machine | 3080.5 | 2601.1 | 3832.5 |
| Process probe | 59.2 | 43.6 | 78.5 |
| Arm and drain | 43.4 | 49.3 | 100.9 |
| Settle | 10.5 | 9.2 | 17.4 |
| Network service | 5.0 | 15.8 | 38.9 |
| IDE service | 74.0 | 157.4 | 313.5 |
| SCSI and USB service | 4.7 | 2.3 | 10.3 |
| Callback | 157.7 | 60.4 | 201.5 |
| Residual | 11.4 | 4.1 | 18.9 |
| Start | 13763.4 | 10642.0 | 16506.4 |
| X through exit (separate) | 287.2 | 4063.6 | 5316.1 |

6c VP calls 164523/188194/273026. WHP runtime counters sampled at first
exit per active bucket reached 5154.6/3664.7/9973.8 ms with hypervisor
1586.5/1065.6/1693.8 ms. These counters overlap and exclude parts of
the elapsed call. Never bill the difference as removable overhead.
Successful continuations 1201793/460295/607017 consumed 1160/1258/1699 ms
inside remaining Machine, failures 64/19/98 ms. IDE DMA counters reached
36.30/93.92/144.11 MiB. Service excludes guest work and inline port costs.
Clock target less publication at Start was 1.59/0.82/1.32 ms.

- 2000 first graphics 3.967 s includes loader polling documented in T23.
  6.42–7.42 s saw 858 ms VP calls with only 24 ms runtime. DHCP 10.30 s,
  ARP 10.31/10.46/11.47. 10.42–12.42 s includes 1.86 s in VP with only
  86 ms runtime. Explorer sampled at 13.21 s.
- XP graphics 1.383 s. DHCP 6.85 s, ARP 6.98/7.82/8.83, DNS 10.09.
  Explorer sampled at 7.00 s. 7.53–9.53 s contains 1883 ms VP with
  45 ms runtime. An independent process probe saw Idle in 249 of 250
  bins starting 7.41 s. Address readiness overlaps idle. No evidence
  for attributing all idle to a particular Windows thread.
- Vista graphics 1.020 s, DHCP 8.74, ARP 9.14/10.14/11.16. Explorer
  sampled at 9.20. From driver +10 to +12, LogonUI owned 159 of 200
  sampled bins, VP 1652 ms with 1594 ms runtime. See T36 for animation
  dependencies. First observed process is neither completion nor CPU share.
  The shell and network initialization overlap.

Do not skip address checks, change service startup, count time spent on
guest progress twice or disable RAM populate to shorten the first slice.

6d adds explicit timing around allocation, reset, WHP population and
the continuation walker. Start 13.5817/7.0377/15.8023 s, normal X
0.3086/4.1533/5.0523 s. XP now showed Start before address probes
finished (DHCP 6.24, ARP 6.27/6.46/7.46, DNS 8.75). This is evidence
against a mandatory three-second shell dependency. No guest policy
or software change between diagnostic paths.

| ms from process | 2000 | XP | Vista |
| --- | ---: | ---: | ---: |
| RAM allocation end | 323.5 | 267.0 | 246.3 |
| RAM clear | 340.9–516.0 | 286.2–454.6 | 263.8–435.6 |
| Populate | 547.0–660.5 | 502.1–629.9 | 469.8–599.4 |
| Grant code walks, lifetime ms | 42.9 | 720.3 | 544.7 |
| Grant data walks, lifetime ms | 48.2 | 324.2 | 605.6 |

The virtual allocation itself took under 0.1 ms. A reset can follow
exposure of writable backing, so skipping that clear is unsafe. Population
pays actual WHP residency costs (T35). Last observed native 176/177/376h
access in 2000 was before 6.0 s. During the subsequent low-runtime gap
native bins ended mostly at PIC, VGA or non-port exits. Later 379h
polls correspond to the existing disconnected SPP. No evidence to
change ATA absence or invent a printer. Lifetime walk totals include
desktop and shutdown. Never subtract them from launch time.

6e resolves code and data proof calls by native origin across the
whole lifetime. XP 10.6110 s Start, 4.0822 s X. 21h 64461 + 17 calls
517 ms, 1F6h 9924 + 18435 calls 213 ms, 1F1h 11165 + 15914 calls
205 ms. Vista 15.0022 s Start, 5.1778 s X. C064h 44772 + 55535 calls
757 ms for 88247 completed priced transfers, 70h 9257 + 9237 calls
162 ms, 3C4h 7349 + 7626 calls 113 ms for 152398 completions.
Origins can lead to other ports. These measurements do not price
the underlying devices or the cost of returning to native. A large
page in the memory snapshot does not prove the hidden PAE root still
maps that page across VP entries. Keep grant-local proofs (T36).

6f counts proof time through Start and records read LBAs in memory.
The only file service measured by the IDE bracket is the portion
serviced there. Initial PIO and other inline accesses are outside it.

| Guest | Start / X s | Code + data proof ms | IDE ms | Sectors read |
| --- | ---: | ---: | ---: | ---: |
| 2000 | 13.3233 / 0.2793 | 38.1 + 42.3 | 74.2 | 86492 |
| XP | 9.2695 / 4.0883 | 446.9 + 202.7 | 152.9 | 219138 |
| Vista | 15.4278 / 5.3184 | 397.9 + 450.4 | 315.0 | 342482 |

Estimated fill counts from the recorded read sequence, excluding write
invalidations, not executions of another build. Fixed 32 KiB windows
2252/4378/8670. Fixed 64 KiB increased Vista requests from 271 to
431 MiB. Retain 32 KiB after a miss away from the end and use 64 KiB
only on contiguous refill. Model 1986/3035/7382 fills at 73/145/279 MiB.
One lease owns the buffer. Preserve end clamp, write invalidation, and
single-sector retry after read-ahead failure.

6g private link omitted the product entry rebuild after the VHD
structure grew. Discarded the entire observation, withheld the capture
from the harness and stopped the sequence after normal 2000 Overlay
exit. No release candidate used these objects. Recompiled the allocator
and consumer together for 6h.

6h diagnostic Start 13.3637/10.2992/16.2655 s. X to exit
0.2846/4.1565/5.2312 s. IDE service 75.1/174.4/416.1 ms. Read-only
sequence model 2252 to 1987, 4386 to 3043 and 8767 to 7476 fills.
The live refill counter shared a slot with receive and is invalid.
6f code/data timing slots also include one tick per MDI or other
register access, less than 0.22 ms per boot. Treat the displayed
times as approximate. No gain established for read-ahead, discard
the buffer change and its candidate-only size assertions.

### Executor deadlines

6c counted 5324/5520/13209 driver entries. Both VP and halted paths own
the same private one-shot. Detach and drain the listener after a VP
slice as before. [Rearming](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-setwaitabletimer)
replaces a pending expiration and clears a late signal before either
wait. No APC or repeating period. Drop the redundant cancellation
after drain and interrupted direct wait. At most one removed syscall
per entry. An unobserved timer can expire once while paused, cannot
wake the VP or signal the separate control event and is closed on
destruction. Preserve the no-timer fallback and the Core deadline.

### Interpreting the XP split

| Probe | Explorer first s | Start s | RunGuest first s | Idle bins after Explorer | VP calls ms after Explorer | WHP runtime delta ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 6c | 7.00 | 10.642 | 10.40 | 270 | 3339 | 754 |
| 6d | 6.67 | 7.038 | 6.83 | 9 | 301 | 208 |
| 6e | 7.02 | 10.611 | 10.39 | 272 | 3289 | 718 |
| 6f | 6.59 | 9.270 | 9.02 | 182 | 2429 | 708 |
| 6h | 6.72 | 10.299 | 10.11 | 281 | 3292 | 671 |

From 6d to 6c, 0.33 s of the 3.604 s difference precedes the
first Explorer sample. Of the later 3.274 s, approximately 2.49 s
is additional VP call wall time outside counted runtime. This
correlates with Idle, but does not identify the waking thread.
RunGuest appears late too. Windows 2000 differs: first Explorer at
13.21/13.08/12.83/12.82 s in 6c/d/f/h, consistently about 2.9 s
after DHCP. Vista first Explorer 9.20/8.89/9.03/8.99 s in 6c/d/e/f,
with several seconds of actual overlapping work before the taskbar.
These are scheduling samples, not Windows service start events.

### S6 interim release

P2 f2abef6e1f. Same T37 S10 installed disks, PCscsi for 2000 and XP,
LSI for Vista. Intel NAT, no optical media, Overlay. Verified identical
published executable, ROMs and six network libraries in the visible
measurement slot. Ctrl+Esc, captured menus checked visually, Escape,
WM_CLOSE 20 s after taskbar. All exited zero. Seconds from creation
except X to exit. CPU is process kernel plus user at menu, not VP cost.

| Guest | Window | Taskbar | Start | CPU | X | X to exit | Total | Start vs S5 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 | 3.652 | 13.1407 | 13.2542 | 9.3594 | 33.1714 | 0.2200 | 33.3914 | +0.2047 |
| XP | 1.261 | 10.4906 | 10.6063 | 7.2656 | 30.5018 | 4.1011 | 34.6029 | -0.1341 |
| Vista | 0.932 | 16.3186 | 16.7355 | 16.2812 | 36.3221 | 5.1609 | 41.4830 | -0.1739 |

One RunOS Large run-43eece9d-a42c-4ff6-825b-c402c9643681.
Publication run-c7b5e368-52ff-422f-a3e6-ed6c96929f9b, review
run-940b54e9-a4f1-4e4c-bc92-9159d97adb50. SHA-256
3421f1b338cd45f9dc980975ab564f6a5714fa0aad0cc187bb53734fc21e9f6e.
Owned probe files removed, slot verified empty, six VHDs unchanged
by Overlay, original DVD restored by volume label and serial. O free
277.99 GiB. No retained test disks or trace snapshots.

### S6 interim review

1. Performance. Removes two cancellation sites, no demonstrated material
   startup gain. S5 deviations within historical spread. No acceptance
   of the 3.254/3.606/6.736 s gaps to 10/7/10.
2. Complexity. C decisions including short-circuit terms. Wait halted
   5 to 4, drain 1 unchanged, arm 2 unchanged. No new state.
3. Ownership. The executor owns both timer waits and callback drain.
4. Simplicity. Driver +2/-2, two comment lines replace two calls.
   No helper or extra polling. EXE 859643 bytes, down 208.
5. Boundaries. Same ABI and dependencies, no Core or frozen edits.
6. Coverage. Existing control lifecycle integration exercises busy VP,
   HLT, pause, reset and destruction. 30 passed including 21 integrations.
7. Efficiency. One inventory reuse, 6.215 s build, 0.021 publication,
   24.573 testing, 42.716 total. No other App or old control run.
8. Consistency. Busy and halted paths both arm before observation.
   The no-timer path is unchanged.

T38 remains open. The current probes cannot identify which sleeping
thread is unblocked or how much of the overlapping Vista work gates
visibility. Next evidence requires wait and wake correlation across
the NT5 service and shell boundary, plus a Vista scheduler trace tied
to first visible taskbar. A fast diagnostic menu is not release parity.

### S6 wait correlation

Current P2 code with private, read-only diagnostics only. Same no-media
NAT Overlay and visible desktop. QPC seconds from process launch for
taskbar and interactive Start. Packet and thread timestamps below use
milliseconds from the first observed VP return. Add origin to compare.
Samples of guest dispatcher state are at least 34 ms apart, only on
kernel exits. A new object or state bounds a transition, not its exact
time. Candidate module offsets on the saved stack are not an unwind or
evidence of the owner of an unnamed event. No code, identifiers from
guest data files or memory snapshots retained.

W1 located scheduling gaps. W2 added stack attribution. Discard W1
Windows 2000 thread layout and keep XP W2's 5.002 s origin outlier.
W3 checked wait objects and timer due times. W4 added sibling tracking
but could miss workers while the process slept. W5 still depended on
the initially sampled thread. W6 onward enumerate the XP process list
of threads while the main thread sleeps and cross-check thread IDs.
Probe cost includes work after Start, cannot be subtracted from Start.
An initial probe build failed on an incomplete type before guest launch.

| Probe | Guest | Origin ms | Taskbar s | Start s | CPU s | X to exit s | Probe ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| W1 | XP | 1078.6 | 10.5863 | 10.7016 | 7.2812 | 4.1135 | 297 |
| W1 | 2000 | 581.0 | 13.6829 | 13.7955 | 9.1406 | 0.3395 | 308 |
| W1 | Vista | 601.3 | 15.6537 | 15.9698 | 15.4531 | 4.9961 | 417 |
| W2 | XP | 5002.3 | 14.5756 | 14.6935 | 7.4844 | 5.0401 | 264 |
| W2 | 2000 | 967.1 | 12.9783 | 13.0941 | 8.7812 | 0.2866 | 263 |
| W2 | Vista | 988.5 | 15.8565 | 16.3191 | 15.3438 | 4.9300 | 416 |
| W3 | XP | 701.5 | 10.0321 | 10.1488 | 7.2500 | 4.1098 | 283 |
| W3 | 2000 | 570.3 | 13.4769 | 13.5943 | 9.5469 | 0.2919 | 241 |
| W3 | Vista | 980.7 | 15.7292 | 15.9944 | 15.3594 | 5.2644 | 449 |
| W4 | XP | 703.1 | 9.1353 | 9.2530 | 7.3125 | 4.1117 | 251 |
| W4 | Vista | 604.4 | 15.2250 | 15.8387 | 15.6094 | 4.9402 | 346 |
| W5 | XP | 671.3 | 10.0058 | 10.1245 | 7.0938 | 4.1023 | 231 |
| W6 | XP | 646.3 | 6.9077 | 7.0262 | 6.4688 | 4.1321 | 332 |
| W7 | XP | 613.3 | 7.0952 | 7.2162 | 6.5625 | 3.9658 | 326 |
| W8 | XP | 628.0 | 10.2789 | 10.3968 | 7.5625 | 4.0898 | 312 |
| W9 | XP | 658.5 | 10.2799 | 10.3987 | 7.5312 | 4.0575 | 382 |
| W10 | XP | 679.6 | 10.2943 | 10.4147 | 7.6562 | 4.0837 | 411 |
| W11 | XP | 688.1 | 10.4076 | 10.5246 | 7.5469 | 4.0599 | 421 |
| W12 | XP | 657.2 | 10.2165 | 10.3329 | 7.4219 | 4.1050 | 427 |
| W13 | XP | 677.6 | 10.2276 | 10.3485 | 7.5938 | 4.0534 | 476 |
| W14 | XP | 683.4 | 10.3590 | 10.5323 | 7.7344 | 4.0257 | 541 |

#### Win2000

W3 Winlogon TID 140 passed LSA and service-control event waits by
9428 and entered DelayExecution with 469 ms remaining before DHCP at
9581. Then 9909, 10409, 10909, 11411 show the same Winlogon +99b0
candidate and renewed timers with 489 ms remaining. At 11925 it waits
on an event with WINMM on the stack, not a 30 s elapsed delay. RPC at
12437, Explorer sampled at 12519, taskbar 12907. Last address probe
10811. Thus 2.497 s of repeated half-second sleep observations overlap
the address check. No proof of the Winlogon predicate or that removing
a network transaction would cancel those sleeps.

#### XP

W6 and W7 had Start before the third local ARP probe, before the
first DNS transaction. In W6 Explorer 1524 first sampled at 5983,
local reply wait at 6029, ready at 6065, message wait at 6100.
The menu was open by 6380, last probe 6761, DNS 8047. W7 first Explorer
6126, message wait 6228, menu by 6603, last probe 6854, DNS 8132.
The long gap is not a mandatory gate on usable IP connectivity.

W8 first Explorer 6129 just after DHCP 6100. TID 1396 at 6178 waited
on two synchronization events including its later message event.
Thread 1444 waited for messages, 1464 on a queue and 1468 on an LPC
reply with RPCRT4 and OLE32 stack candidates. All nine were already
present. No corresponding worker delay can be inferred from W4's late
first sightings. At 9366 thread 1468 was terminated, 1396 and 1444
had advanced. Last address probe 7930, first DNS 9257 to 9311. The
3.188 s interval spans both network checks and local COM work.

W9 sampled the pending LPC message ID against valid received IDs in
the guest service processes. Read the actual server name from the
process record, not the shared scratch formatting label. Eight samples
6327 through 9171 show the same chain. Explorer 1472 (849) to svchost
924 (850) to svchost 1000 (852) to services 796. RPCSS on the middle
stacks, ADVAPI32 on the second, SCM on the last. The last TID waits on
the same unnamed synchronization event each time. DNS answered at 9131,
40 ms before the last blocked sample. At 9258 the worker was terminated
and the main wait had changed. The 2844 ms between matching samples is
inside the 3204 ms main-thread observation, not additive. This suggests
[service serialization](https://learn.microsoft.com/en-us/windows/win32/api/winsvc/nf-winsvc-startservicew)
and does not prove ownership of the synchronization event.

W10 replicated messages 849/850/852 through different threads.
At 7254 ms the final RPC recipient 1004 and two other SCM handlers
780 and 808 all waited on the same synchronization event. SCM 656
was waiting on a different notification event with a timeout, and
a separate PnP thread waited on SC_AutoStartComplete. The network
service threads were not the direct recipient of Explorer's request.

W11 restricted service identification to an allowlist of system
service names. The recipient of Explorer 1476 via RPCSS 924 and 1000
was 1384. Three stack references in that SCM handler consistently
identified ShellHWDetection. At 6647 it and TermService's handler
804 shared the same event. DHCP exchange 6042, RPC chain seen 6317
through 9161, DNS answer 9262, ShellHWDetection handler still blocked
at 9361. At 9432 worker terminated and main thread changed wait, by
9467 the latter had reached its normal message wait. The implicated
request is shell hardware detection, not a DHCP call by the shell.

W12/W13 correlated the same service requests with sampled SCM records
for a fixed list of Windows services. Interpret the contiguous type,
[state](https://learn.microsoft.com/en-us/windows/win32/api/winsvc/ns-winsvc-service_status),
controls, exit codes, checkpoint and wait hint together, not a single
value. These are inferred private layouts for this XP image, not an
SCM API trace. W12 at 6059 Dhcp already running, ShellHWDetection
and LanmanWorkstation stopped. Between 6609 and 8762 ShellHWDetection
running but its caller still queued, LanmanWorkstation start pending.
At 9163 Workstation running, worker terminated by 9293. W13 at 6002
same starting states, 6242 through 8616 Workstation pending, 8850
running. SharedAccess was also pending at 9085. Worker terminated and
main advanced by 9216 **before** first DNS request 9282. A DNS reply
cannot be the universal wakeup. Neither the whole queue nor the time
after Workstation started can be charged to that one service.

W14 sampled earlier and more frequently. At 6089 ShellHWDetection
was stopped. Explorer entered its two-event wait by 6194. By 6222
ShellHWDetection was running. Its request was still in the chain.
Workstation was pending at 6356 through 8950. At 9081 and 9221 it
was running with Netman pending. By 9357 Netman was running and at
9388 the shell worker was terminated. From the first wait to this
transition 3194 ms comprise 162 ms up to first observed Workstation
pending, 2594 ms between pending observations, 131 ms transition
uncertainty and 307 ms remaining. These partitions describe the
observed timeline, not exclusive CPU costs. The inner 2594 ms are
81% of this interval. They are not a projected host saving.

The best explanation is ordering. If the shell issues a start while
the automatic startup queue is busy it can remain queued even after
the target is running. Otherwise it can enter the message loop before
address validation ends. W6 and W7 show the second behavior, not the
exact service order. The kernel event owner was not exposed. No proof
of a single universal blocker or a deterministic threshold.

#### Vista

W4 Explorer 1648 first seen at 8746 after DHCP 8194. By 10614 it
reached a message wait after several local RPC and ready/running
transitions. Next observed running at 12836. First DNS request
12856, response 12904. Taskbar 14621, another 1717 ms later. The
third address probe at 10697 overlaps Explorer. This is compatible
with a functioning message pump before address readiness. It does
not prove the shell was visible then, nor that DNS accounts for the
remaining time. W3 also has different waiting threads in the same
process. Do not use the longest wait of a secondary thread as
elapsed desktop delay.

#### S6 decision

The host supplies a response in the same millisecond on the traced
XP paths. Do not delay link up, reorder guest services, force static
addressing, suppress probes or target timing windows in guest code.
None would establish stable parallelism under the selected contract.
A service-start trace with an independently identified database holder
on the fast and slow paths is needed before changing guest policy.
Win2000 still needs the predicate behind Winlogon's periodic checks.
Vista needs a message-to-visible-frame correlation beyond the first
pump. No new production fix or speedup established here. Keep S6 open.

All listed guests exited zero. The scope since P3 is evidence only.
Reuse the single P2 RunOS gate for unchanged production inputs, with
document checks for this update. No app, test, release, guest media,
ABI, complexity, dependencies or frozen tree changes. No older control.
Research reference for XP
[thread](https://www.vergiliusproject.com/kernels/x86/windows-xp/sp3/_ETHREAD)
and [process](https://www.vergiliusproject.com/kernels/x86/windows-xp/sp3/_KPROCESS)
layouts. No external source added.

Original DVD volume and serial verified after restoring its drive.
Owned slot empty, six VHD names intact, O free 276.76 GiB at cleanup.
Published executable SHA-256 matches P2.

### S6 critical section owner

P5 follow-up to P4. Same installed disks, single 82557C NAT, no optical
media, visible Windows Overlay, Ctrl+Esc then Escape and X. W15 through
W21 are private diagnostics of P2 only. Process QPC for the table and
first VP return as zero for the timelines below. Probe column is time
inside the sampler across its observation window, excluding traps and
secondary effects. It cannot be deducted from the measurements.


| Probe | Guest | Origin ms | Taskbar s | Start s | CPU s | X to exit s | Probe ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| W15 | XP | 1221.4 | 9.9602 | 10.0783 | 7.8125 | 4.1074 | 583 |
| W16 | XP | 702.7 | 10.3960 | 10.6233 | 8.1094 | 4.1047 | 650 |
| W17 | XP | 696.8 | 10.3294 | 10.4467 | 7.6406 | 4.0098 | 624 |
| W18 | XP | 693.2 | 10.2279 | 10.3423 | 7.7031 | 4.1529 | 623 |
| W20 | XP | 697.3 | 10.1782 | 10.2974 | 7.5625 | 4.0971 | 625 |
| W19 | 2000 | 702.0 | 13.1842 | 13.3029 | 9.4219 | 0.2242 | 537 |
| W19 | Vista | 600.1 | 13.9393 | 14.2031 | 13.9531 | 5.3011 | 657 |
| W21 | XP | 689.9 | 9.2005 | 9.3176 | 7.4531 | 4.1125 | 417 |

W15 found the three actual waiters on one synchronization event.
W16 and W17 did not identify the signaling thread. A temporary WHP
write watch for one ordinary RAM page in W16 through W18 restored
write permission on a diagnostic fault and retried in hardware.
W18 at 9098 ms observed services.exe TID 652 touch the object header,
then the first waiter left by 9102. This is not a direct write to the
event signal field. The common user stack address in the release
and wait paths led to a separate unmodified-mapping test in W20.
The [debugger fields](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/displaying-a-critical-section)
identify a user-mode critical section. The event alone has no owner.
No instruction bytes, service database, driver or guest files imported.
Image-relative offsets and TIDs are for this XP SP3 sample only.

#### XP owner and handoff

W20 services.exe +1A358, decimal thread IDs. Observed fields and the
independent wait list agreed. No inference from packet times required.

| ms | Owner | Recursion | LockCount | Event queue |
| ---: | ---: | ---: | ---: | --- |
| 5169 | 656 | 1 | 0 | not yet tracked |
| 6032 | 656 | 1 | 3 | 800, 808, 1004 |
| 9046 | 800 | 1 | 2 | 808, 1004 |
| 9138 | 800 | 1 | 3 | 808, 1004, 1732 |
| 9141 | 808 | 1 | 2 | 1004, 1732 |
| 9159 | 0 | 0 | -1 | empty |

The holder is the initial SCM thread, not Dhcp, Workstation, or
ShellHWDetection. At 6032 TID 656 was itself sleeping on a different
notification event. TID 800 had TermService stack references. TID 1004
had ShellHWDetection references and was the matching terminal receiver
of Explorer 1484 through the two RPCSS threads. Sampling does not prove
which lock acquisitions shorter than a sample occurred after 9141.

W20 Explorer 1436 first observed at 5929, two-event wait at 5993,
worker terminated and main advanced by 9215. Partition this observed
3222 ms interval at actual samples.

| Segment | ms | Interpretation |
| --- | ---: | --- |
| 5993 to 6032 | 39 | First main wait to identified waiter list |
| 6032 to 9046 | 3014 | Initial SCM owner up to first observed handoff |
| 9046 to 9159 | 113 | Remaining queue up to observed idle lock |
| 9159 to 9215 | 56 | Until observed worker termination |

Workstation was start pending from 6026 through 8740, running with
SharedAccess still pending at 9034. Dhcp and ShellHWDetection were
running already at 6026. First DNS request at 9131 follows the first
handoff. No single service owns the critical section during the wait.

W21 independently observed TID 652 as owner, first at 5595. LockCount
rose to 1, 2, 3 at 5867, 5927, 5994. ShellHWDetection was stopped at
5935, main wait observed at 5999, service running by 6010. At 6146
the lock still belonged to 652, with queue 804, 1012, 1432. Last was
the RPC recipient for shell activation. First observed handoff at
8087. The 2077 ms after a running service was observed is queue
overlap, not the runtime of that service. W21 narrow name filter
did not capture Workstation continuously. Use the full records for
the sampled status, not an inferred change time.

#### Other systems and decision

2000 W19. DHCP 9117, last probe 10338. SCM 212 observed waiting
9355 to ready 11360. Winlogon 140 had entered a half-second delay
already at 8928. Renewals at 9436, 9927, 10427 and 10945. Running
at 11430, 70 ms after the SCM ready observation. WINMM event wait
at 11464, RPC by 11960, Explorer at 12055, visible bar at 12482.
The waits overlap. Timing does not identify the predicate or prove
XP lock identity on 2000.

Vista W19. DHCP 7427, Explorer 7970. Winlogon 520 has repeated
short USER32 delay samples from 11628 to 12628. Three LogonUI
threads terminated by 12663, bar at 13339. That leaves 676 ms
between observed termination and visible taskbar. A subsequent DHCP
packet at 13947 follows even the interactive menu at 13603. Discard
W19 process-total CPU samples for attribution. They do not reliably
account for live threads, and one process record was already reused
after teardown. Host process CPU to menu remains separate.

The slow-path owner is resolved. Earlier W6/W7 show early menu access
without completed address checks. They lack the lock probe, so the
precise fast ordering is still a hypothesis. A promising guest-only
experiment is to have shell hardware detection ready before activation,
keeping the Workstation, server, firewall, DHCP and DNS services enabled.
That requires separate guest startup policy scope and proof of actual
service order, network functionality and cold start. Do not force timing
by holding back a link, logon or packet, spoofing address readiness,
or changing Windows services within S6. No host optimization was
demonstrated. Stable 7 s XP remains open.

Only local diagnostics and evidence since P4. No new production,
test or release changes. P2 coverage and release digest unchanged.
All guests exited zero. No older binaries, control group or guest
writes to persistent media. The initial DVD helper build with duplicate
GUID definitions failed before media access. Corrected that local build,
restored the original DVD by volume label and serial, removed private
probes and verified the slot empty.
O free 276.40 GiB at cleanup.

### S6 XP shell startup ordering

P6. Owner permits temporary guest verification in Overlay, including
XP ShellHWDetection load order here. No persistent service change.
No product edits. Same visible installed XP SP3, PCscsi without
optical media, one 82557C NAT. No old executable or control group.

W22 and W23 use the P5 boot clock and closer service status tracking.
Both are instrumented process launches on the unchanged image.

| Probe | Guest | Origin ms | Taskbar s | Start s | CPU s | X to exit s | Probe ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| W22 | XP | 1353.8 | 10.9363 | 11.0530 | 7.7344 | 4.1289 | 402 |
| W23 | XP | 848.5 | 10.4562 | 10.5791 | 7.7031 | 4.1086 | 254 |

Times below in ms from the first VP return. W22 main wait 6019,
ShellHWDetection first observed running 6028, Workstation pending
6065 to running 8808, SCM 656 to next owner 9123, shell worker
terminated by 9284. W23 lighter sampling, same sequence at 6080,
6089, 6116 to 8902, 9153 and 9264. Both 9 ms separations are
observations, not an instruction ordering proof or a delay setting.

W24 and W25 are **in-guest restarts**, not process cold starts.
Checked XP service configuration before changing anything. Auto-start,
RpcSs prerequisite and no registered dependents. In this installation
COM Infrastructure precedes PlugPlay, TDI and ShellSvcGroup. With
[SCM load ordering](https://learn.microsoft.com/en-us/windows/win32/services/automatically-starting-services),
changed only the load group of ShellHWDetection from ShellSvcGroup
to PlugPlay in each disposable Overlay. No global group list edit,
service disablement, delayed link, NIC change or persistent write.
This is a local compatibility experiment, not a Windows default.

| XP restart marker, ms | W24 | W25 |
| --- | ---: | ---: |
| DHCP request and response | 6018 | 6072 |
| ShellHWDetection observed running by | 6314 | 6086 |
| First Explorer sample | 6330 | 6125 |
| Main thread two-event wait | 6370 | 6177 |
| Next observed wait | 6399 | 6224 |
| Workstation pending observed | 6384 | 6261 |
| Taskbar | 6626 | 6440 |
| Interactive Start | 6745 | 6559 |
| Workstation running observed | 8073 | 9015 |
| First SCM ownership handoff observed | 8297 | 9256 |

Origin is first observed VP return after machine reset. Observer
start offsets 140.388 and 69.630 ms added to its QPC measurements.
Includes sampler overhead, excludes shutdown, process start and first
VP entry. No comparison of these numbers to a cold boot as a speedup.
Start was verified visually after Ctrl+Esc. In both restarts TID 652
still held the startup section at menu time. The two-event waits
changed within 29 and 47 ms. Workstation was still pending. The
desktop therefore did not require an early release of the SCM lock.

Both guests acquired the expected NAT address and replied to the
gateway check within 1 ms. Forward lookup of example.com through
the NAT resolver returned two IPv4 addresses, reverse lookup of
the resolver itself had no PTR. Confirmed Shell Hardware Detection,
Workstation, Server, DHCP Client, DNS Client and Windows Firewall/ICS
running after logon. This does not test every network protocol or
removable device notification. Normal X exits zero. W25 started
from the original ShellSvcGroup, confirming W24 was not persisted.
A host observer command quoting failure preceded the first restart.
No data from that attempt used. Corrected guest Run input focus before
network checks.

Owner permits ongoing temporary verification in guest Overlay only.
No change to default hardware, original media or installed configuration.
No new shipping code, dependencies or executable. Reuse P2 gate. Cold
start target still open. Next decision is whether to qualify the XP
image-specific group change across process restarts. Do not apply it
to other guests or infer stable cold startup from these two restarts.

Clean slot verified, original DVD volume and serial restored, O free
275.84 GiB after cleanup. Six managed VHD names intact.

### S6 installed XP follow-up

P7. Owner approved only the tested XP load group change in Direct
without backup. Same installed SP3 x86, normal desktop and startup
graphics, no optical media, Intel NAT. T37 original SHA-256
97514990acf29c5f1cf11881c67e51df0fef0142c9fca47c96664335f6b9cdb7.
Verified ShellSvcGroup before the change. The guest service manager
accepted PlugPlay for ShellHWDetection. Automatic start and the
RpcSs prerequisite remain. Normal X shutdown. Installed digest
8085bff4128a7319f4b806a5a6ba3dc15fd983614d09f82775933f45b3f0252f
matched before and after fresh Overlay processes.

Uninstrumented P2 preview, SHA-256 verified. QPC from CreateProcess
through visible taskbar and Ctrl+Esc to inspected menu. Escape, X
20 s after taskbar. Seconds except as noted.

| XP cold | Window | Taskbar | Start | Host CPU to Start | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| First | 1.247 | 6.8805 | 6.9984 | 6.6094 | 26.9102 | 4.0778 | 30.9880 |
| Persistence | 1.221 | 6.7741 | 6.8923 | 6.4531 | 26.8055 | 3.7396 | 30.5451 |

Read back PlugPlay on the second boot after the menu, with DHCP
address and 1 ms gateway reply. Both exited zero. Second shutdown
includes the post-menu command session and is not an isolated speedup.
Mean Start 6.94535 s, 3.661 s below S6 P2 10.6063 s. Both samples
within 7 s, first by only 1.6 ms. This is an installed image change,
not a general RunOS speedup or a bound on future boots.

### S6 other installed systems

Same release and network baseline. Overlay only. Windows 2000
listed DHCP Client and Workstation but no Shell Hardware Detection.
Export of its service key produced no file while the neighboring
LanmanWorkstation export worked. No service to reorder. X exit zero.
Retain W19's observed two-second service sleep and Winlogon polling
as separate leads. No new timed cold sample for this inspection.

Vista RTM initially used ShellSvcGroup. Checked group order, RpcSs
prerequisite and dependent WIA service. Changed only the same load
group in Overlay. From guest restart command completion to taskbar
18.3968 s, to inspected Start menu 18.7805 s. First KVM window
disappeared at 5.031 s. The remaining 13.750 s includes the mode
transition and is not a process cold start or an exact reset time.
After restart confirmed PlugPlay, running service, DHCP address and
gateway reply below 1 ms.

Vista Diagnostics-Performance event 100, milliseconds. First boot
was the inspection process. Second was its in-process restart.

| Boot instance | Main path | Explorer init | Critical services | Post boot |
| --- | ---: | ---: | ---: | ---: |
| 5 original | 8421 | 2410 | 806 | 21400 |
| 6 reordered | 6683 | 1251 | 1072 | 22500 |

These are guest metrics, not additive or comparable to QPC Start.
Restart state and caches changed too. Explorer warrants follow-up,
but this does not isolate a group effect. W19 already had Explorer
before Workstation. No Vista persistence recommendation on this
evidence. X to exit 4.801 s after service checks, status zero.
Original DVD volume and serial restored. Slot empty, six managed
images retained, 275.59 GiB free. P2 gate reused. No source, ABI,
build, test or release changes. S6 stays open for the non-XP paths.

### S6 overlapping startup gates

P8. Current P2 code with temporary observers in the RunOS slot.
Installed x86 Overlay, normal visible desktop, single Intel NAT, no
optical media. No XP run or installed writes. No old build. Thread
samples are observations rather than exact transition timestamps.
Stack module offsets are candidates, not decoded call chains. Use the
first observed VP return as origin for guest traces. All times below
in seconds. Cold process origin is earlier by 1.113 for W28 and
0.583 for W29. Restart observers began 0.1415, 0.0578 and 0.0850
after trace start for W31, W32 and W33 respectively.

#### Win2000 overlapping events

| Trace | DHCP pair | Self ARP | Winlogon half-second samples | First common event waiter | Main thread joins | Both leave by | Start from VP origin | Probe wall cost |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W28 cold | 9.042 | 3 | 5 | 8.857 | 11.401 | 11.866 | 12.507 | 0.615 |
| W31 restart | 9.244 | 1 | 2 | 9.079 | 10.213 | 12.236 | 13.063 | 1.442 |
| W32 restart | 10.105 | 1 | 2 | 9.852 | 11.000 | 12.987 | 13.686 | 1.271 |

W28 process to menu 13.6195, CPU 9.3125, X to exit 0.2974.
SCM 212 at 9.255 waited on an event with 80 s timeout, not a
two-second Sleep. Worker 468 waited by 9.180, with wkssvc and
service reporting candidates by 11.215. Last probe 10.200.
TID reuse precludes chaining later same-number observations.

W30 default shutdown discarded the scratch change before reset.
No timing used. W31 requested ArpRetryCount 1, preserving DHCP but
reducing duplicate-address protection. W32 additionally cleared the
current user's SystemStart sound and verified its empty value.
Do not deploy either change. W31 worker 468 already showed wkssvc
at 9.560. Earlier service progress moves the bottleneck. Winlogon
256 and 140 wait on the same event within each trace, with WINMM
+596a and +3e16 candidates. The first wait spans 3.009, 3.157 and
3.135 s respectively. The main thread's exposed tail grows from
0.465 to 2.023 and 1.987 s. Clearing sound did not remove the gate.
No direct identification of the signal producer or exact predicate
of the polling loop. Do not add overlapping waits or trade network
safety for an unproved desktop gain. Probe costs are elapsed time in
sampling code, not subtracted, and include extra service scanning
in W31 and W32.

#### Vista shell and presentation

| Trace | First Explorer | USER32 message wait | LogonUI thread exits | RunGuest | Taskbar | Start | Probe cost |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W29 cold | 8.132 | 9.687 | 12.977 | 13.229 | 14.194 | 14.930 | 0.732 |
| W33 PlugPlay restart | 8.332 | 9.436 | 13.000 to 13.049 | 13.556 | 15.228 | 15.645 | 0.890 |

W29 process to Start 15.5130, CPU 15.2031, X to exit 5.1467.
W33 verified group, running service and gateway below 1 ms. X to
exit 5.1693 after checks. Same USER32 +1b5b4 and SHELL32 +80806
candidates, earlier wait entry but no corresponding earlier LogonUI
teardown. A wait is not proof of continuous blockage. No cold speed
claim from changing service order. Keep installed Vista unchanged.

Separate Vista scanout traces, process origin, no VP sampling.
W34 original client 664x521. Button colors in 800x600 raster at
14.6042. First 664x521 raster 15.5041, button colors again 17.0863,
visible at 17.1432 and inspected menu 17.5620. The 2.539 s gap
contains 0.900 before mode change, 1.582 to guest repaint and
0.057 to host detection. It is not all host presentation time.

W35 resized the real client to 800x600 before login. Raster and
window markers 14.0127 and 14.0360. Reject 17.6212 menu detection,
the image showed Welcome Center. W36 required both light panel and
dark menu rail. Raster 14.0199, visible 14.0959. No confirmed menu
from first Ctrl+Esc. Retry 19.1255, verified menu 19.2425, X to
exit 5.0925. The retry schedule is observer time. No interactive
speedup proven by avoiding the mode switch. Keep adaptive behavior.
Next isolate event producer in 2000 and foreground/input ownership
on Vista across login. Do not infer service delays from pixel timing.

All monitored processes exited zero. Temporary probes removed, slot
verified empty, DVD restored with original volume and serial after
a different automatic letter assignment. O free 276.32 GiB at
cleanup. No production or test changes. Reuse P2 gate. S6 open.

### S6 login notification and input investigation

P9. Installed images, one Intel NAT, no optical drive. All writes
in Overlay. No XP changes or old builds. QPC seconds on host,
guest tick times in milliseconds. No guest times subtracted from
host times. Temporary diagnostic builds, not release benchmarks.

#### Vista

P8's solid white area alone was insufficient. Require the dark right
panel and light left panel plus inspection. Boot observer sends
Ctrl+Esc when the button appears. A retry is an upper bound on
availability, never a failed first press reclassified as success.

Current preview and temporary RunGuest with event and mode logging.
FAT12 diagnostic kit, binary comparison after staging in the guest.
Command to menu includes guest shutdown, firmware and reboot.

| Trace | Client | Taskbar | Retry | Menu | Guest helper start | Mode request to return |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| W38 | 664x521 | 19.5382 | none | 19.9534 | 11328 | 1593 ms |
| W39 | 800x600 | 16.9704 | 18.4071 | 18.5388 | 11281 | no request |
| W41 | 664x521 saved in Overlay | 17.5798 | 18.9931 | 19.1128 | 11437 | no request |

W38 started in 800x600. Enumeration and set began in the same
tick. ChangeDisplaySettings returned success at 12921. Tray
notification finished by 13156. Foreground event for DV2ControlHost
was timestamped 13015, dispatched by the observer at 13390.
The tray call cannot be counted as another 235 ms of input blocking.

W39 resized the host client once at 8.041 during reboot. No guest
mode change. The first probe left the desktop without a confirmed
menu. Shell_TrayWnd foreground at guest tick 12140 followed by
DV2ControlHost at 12171. Welcome Center came later at 13718.
W41 saved the active 664x521 only inside Overlay (success), verified
664x521 on the next login with no mode change. Last input tick 10718
preceded helper start by 719 ms. Start panel foreground at 12109.
The 1391 ms gap agrees with the retry spacing, though last input
does not identify the key or recipient. The first frame can appear
before shell activation works even without a resize. Neither
trial proves that earlier presentation equals an earlier menu.
Avoid persistent mode forcing, hidden delays and synthetic retries
in the product. Both guest processes exited zero. X to exit after
inspections 5.734 and 4.924 s. Not early-shutdown results.

W46 moved the diagnostic helper to the current user's Run key instead
of the Startup folder in a fresh Overlay. No saved mode. Resize from
800x600 began at tick 11828, returned at 13515, tray calls complete
13609. Start panel foreground event timestamp 13562. Host bar 20.1278,
panel detected 20.3963 on first request. Image had dark panel and
blank light pane, not evidence of fully populated menu contents.
X to exit 5.2284 s. No earlier launch or setting cost reduction
demonstrated. Keep the existing login mechanism.

#### Windows 2000 signal source

Trace time from first VP return. Cold columns from process creation.
Current build plus temporary observer only, seconds. Sampler cost
0.487 to 0.503 s excludes page-watch exits and was not deducted. No speed
comparisons across probes.

| Trace | First wait | Main joins | Signal observed | Taskbar | Start | CPU | X to exit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W37 | 9.424 | 11.911 | both out by 12.412 | 14.2739 | 14.3910 | 10.1094 | 0.3618 |
| W42 | 9.201 | 11.713 | not trapped | 13.5305 | 13.6470 | 9.5781 | 0.3121 |
| W43 | 10.443 | not sampled | 13.447 | 15.4598 | 15.5791 | 10.8906 | 0.3352 |
| W44 | 9.339 | 11.840 | 12.380 | 13.6672 | 13.7985 | 10.0469 | 0.3331 |
| W45 | 9.204 | 11.678 | 12.216 | 13.5561 | 13.6713 | 9.7812 | 0.3084 |

W40 checked the [archived Microsoft KB 266327](https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/266327)
hypothesis. Drivers32 already maps aux to mmdrv.dll and the file
exists on SP2. No registry change. Inspection X to exit 0.262 s.

W37 included the Winlogon thread list. TIDs 256 and 140 share
an event, each with a 30 s timeout. TID 332 is in the USER32 and
WINMM message loop. W42 through W45 watched the event page late
in the wait, restoring normal RAM permissions on the next write and
letting WHP execute it. Same-page activity can obscure the exact
store. W42 missed it. W43 observed the state transition at guest
age 3004 ms while TID 140 was still polling until 13.892. W44 saw
SetupAPI and RPC on TID 332 and a signaled state by age 3044 ms.

W45 narrowed this to a timer dispatch. Six TID 332 samples had a
WM_TIMER candidate at the same stack depth, consistent window,
time 9043 matching guest tick 9043, cursor 320x240. Other apparent
messages with inconsistent times or coordinates were discarded.
At event age 3004 ms the stack included SetupAPI and RPC. At 3014 ms
the same thread referenced the event's object header with WINMM +3364
and USER32 frames. Event still clear, then set at the next observation
3 ms later. TID 140 was already past it at 12.230. Strong evidence
for a guest timer followed by device enumeration and notification.
The header access is not the signal instruction itself. The exact
device class and the reason Windows chose its interval remain unknown.
About 0.54 s exposed in W45, not three seconds of disk or network
work. Neither shortening guest timers nor bypassing enumeration
preserves behavior. No supported host shortcut identified.

SP2 pinned SHA-256 matched before and after. All hosts exited zero,
original DVD letter, label and serial restored. Slot empty and six
images intact, O free 276.59 GiB. No code or ABI delta. P2 unchanged.
Keep S6 open. No durable image tuning or product acceleration claimed.

### S6 parallel guest investigation

P10 after 95694b32d2. Three parallel reviews, one visible VM at a time.
No optical medium, single Intel NAT, Overlay, same controllers and
664x521 client. Private Release links from the current Ninja graph,
no historical rerun. QPC seconds from process creation, host process
CPU at panel, WM_CLOSE at taskbar plus 20 s, all five exit codes zero.
Start means a visible response to one Ctrl+Esc, not all items painted.
Both 2000 frames show the opening menu over Getting Started. Vista
required the light pane and dark rail together, confirmed visually.

| Trace | System | Window | Bar | Start | CPU | X to exit |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| W47 | 2000 VP counters | 4.759 | 14.1723 | 14.3053 | 9.3281 | 0.3909 |
| W48 | Vista key delivery | 1.648 | 16.6835 | 27.0666 | 22.3281 | 5.1003 |
| W49 | XP key delivery | 2.236 | 7.8470 | 7.9789 | 6.8125 | 4.1955 |
| W50 | Vista panel transitions | 1.505 | 15.2731 | 15.5899 | 14.7500 | 4.9619 |
| W51 | 2000 UART accesses | 3.965 | 13.4487 | 13.5687 | 9.2812 | 0.3390 |

W47 first VP entry 1.7753 s after process creation. Do not count
private binary launch variation as a guest penalty. Sample WHP counters
at first return per 100 ms bin. Three **disjoint** intervals since
VP entry, in seconds, show little work. At 5.2–6.4, 7.4–8.1 and
9.3–11.3, elapsed 1197/701/2003 ms, runtime 25.35/14.27/36.00 ms,
Halt count deltas 120/24/199. The first had 120 IRQ0 acknowledgments,
IRQ4 on either side. Vector 30h continued throughout. These are not
three independent savings or evidence of a slow virtual processor.

W51 recorded all 235 accesses at the RunOS COM1 provider, including
software continuations. Modem control 09h at 6.1971 s. At 6.3896 s
MSR zero, divisor 96 (1200 baud), line control 02h (7N1). MCR values
08/09/0B/08/0B at 6.3902/6.5896/6.7901/7.0341/7.2375 s, modem status
still zero at 7.4712, MCR zero at 7.5521. Six gaps of approximately
193/199/200/244/203/234 ms. Consistent with probing an unattached
serial device, not proof that 1.274 s is fully serialized with login.
The [KB 283063 archive](https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/283063)
describes a later serial enumerator fix. Do not assume stock SP2
supports SkipEnumerations or discard device detection. This precedes
the W45 multimedia timer. Next trace the waiting PnP caller and the
first notification result, including concurrent service progress.

W48/W49/W50 time just before posting Esc down to consumption of set 1
01h at 60h, in ms. Respectively 3.468/3.247/2.625. IRQ1 assertion to
read 0.150/0.468/0.119. Each saw 1D 01 81 9D. The slow Vista path
also consumed both releases within 46 ms of the taskbar. No basis
for faster serial timing, retry injection or a shorter shell timeout.
W48 shows a populated menu and Sidebar by 27.0666. First threshold
match is an upper bound. W50 still shows wallpaper at 15.5436 then
a populated menu at 15.5899. No proof the two paths had the same
foreground owner or that W48 spent ten seconds executing Explorer.
Capture foreground, first panel paint and content separately next.

XP retains the P7 ordering. A second large-page leaf read and a
repeated page lookup on scalar RAM stores are candidates only. No
evidence that either dominates the grant proof or justifies changing
shared execution yet. Preserve map, permission and interrupt checks.
No production, test or ABI changes. Original DVD restored at H by
volume label and serial. SP2 digest matched before and after. Verified
empty slot, six images retained and 276.88 GiB free. P2 remains the
functional release. No performance acceptance or T closure.

### S6 startup thread and desktop transitions

P11 after 403e9d8047. Three independent reviews with serialized
visible diagnostics on the current graph. Same installed x86 images
in Overlay, one Intel NAT, no optical drive. Owner explicitly requested
leaving the virtual DVD detached. Private changes never published.
Windows 2000 and XP seconds from process creation, Ctrl+Esc on the
first taskbar, Start verified from the image, X after twenty seconds.

| Run | Window | Taskbar | Start | Host CPU to Start | X | Exit | Shutdown |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W52 Windows 2000 | 4.037 | 14.6061 | 14.7183 | 10.0312 | 34.6071 | 34.9791 | 0.3720 |
| W53 XP | 1.864 | 7.5479 | 7.6622 | 7.2656 | 27.5740 | 31.4901 | 3.9161 |

#### W52 owner and overlap

First VP return 1.340804 s after launch. Relative milliseconds
below. Kernel context and dispatcher observations added 730.46 ms
over the probe lifetime. Do not deduct this from Start. Of 30 modem
control writes, 29 occurred in System PID 8 thread 4, the first zero
at 5885 in thread 40. Six gaps 5889–6092–6292–6493–6734–6934–7175.
The 203/200/201/200 ms intervals each included a wait on the same
timer, with 179 ms remaining in the samples. The two 241 ms intervals
each included a wait on the same event following MCR 0Bh. Another
reset tail through 7259. No loaded module list in this sample.
Neither the exact driver nor the event producer is established.
The disconnected UART has no pending serial traffic to accelerate.
Do not simulate a peripheral response. System thread 4 next observed
waiting on a process at 9054. Winlogon observed by 9483, services by
9532, DHCP at 9912 and response by 9916. The COM delay is upstream
of all three. At 9726 and 12321 Winlogon threads 256 and 140 waited
on the same event, the latter through WINMM +3e16. The trace ended
before release. Never add the full multimedia interval to that tail.

#### W53 first touch

Tried a private first reset of the same 1 GiB. Caller and one system
pool worker cleared disjoint halves, joined before reset continued.
Caller 131.804 ms, worker start +0.201 ms, worker finish +133.285 ms,
total 133.317 ms. Large WHP populate 206.135 ms, success. Combined
339.451 ms. 6d XP history 168.4 plus 127.8 ms. Workload and host
variation preclude a causal claim, and the apparent clear improvement
did not survive the next step. Reject the extra concurrency. No
change to memory reset, attachment semantics or the P7 installed disk.

#### W54 Vista foreground

First noninteractive launch exited zero without a timing result.
Used a visible console and interactive Vista RTM Overlay, temporary
diagnostic kit and per-user event monitor inside this Overlay only.
Count from sending the restart command. First window lost at 5.040 s,
another transition at 19.053. Button at 20.8986, populated panel at
21.2812 on first input, no retry. Inspected the image. This includes
guest shutdown and restart and is not a boot score. Exited normally
after inspection. Of 152 observed tagged sector writes, 47 distinct
sequence numbers 0–46, no conflicting data, four hooks registered,
END after 20 s with zero loss. Repeat writes are not distinct events.

Guest ticks in ms. Monitor starts at 12609, first sample at 13265
already 664x521. Hidden panel at 14296. Explorer thread 1628 creates
a new DV2ControlHost at 14531, taskbar foreground at 14546, last input
14562, panel show and foreground events at 14812, popup start 14859.
The 14812 events reached the observer at 15125. Use event source
time, not delivery time. CabinetWClass at 15390 and Sidebar at 15703
followed this transition. No evidence they blocked this opening.
This sample cannot explain W48. A 250 ms guest interval and 383 ms
host interval have different boundaries and clocks.

No code, test, ABI, saved settings or artifact change. Retain the
S6 P2 functional evidence. No time credited toward either target.
SP2 digest matched before and after, six images, empty verified slots,
275.62 GiB free after cleanup. S6 open.


### S6 continuation pricing and framebuffer attribution

P12. Same installation and display protocol as P10. Native hardware
and production guest configuration in Overlay. Private diagnostics
only. Two probe compilation errors (timer scope in display and missing
counter declarations in store) corrected before their launches. No
old version, publication or comparison build.

| Run | Window | Taskbar | Menu | Host CPU | X | Exit | Shutdown |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W55 XP | 1.764 | 7.4226 | 7.5398 | 6.5312 | 27.4449 | 31.5434 | 4.0985 |
| W56 Vista | 0.939 | 15.6005 | 15.9355 | 15.5156 | 35.6316 | 40.6894 | 5.0578 |
| W57 XP priced retry | 1.281 | 7.0540 | 7.1735 | 6.4688 | 27.0669 | 31.2002 | 4.1333 |

Seconds from process creation except shutdown. W56 responded with
the rail and light panel but without populated left pane contents.
Do not claim complete rendering from the threshold alone.

QPC totals in ms from first observation through the last complete
100 ms bin before taskbar. Nested timings include instrumentation.
Register access and translation scopes are only those in store.c.
They overlap continuation. No summation across nested scopes.

| Scope | XP W55 | Vista W56 | XP W57 |
| --- | ---: | ---: | ---: |
| Origin from launch | 1122.0 | 561.3 | 674.0 |
| Store next, inclusive | 1195.90 | 1773.49 | 895.82 |
| Short operand attempts | 36600 | 7 | 284 |
| Short operand time | 302.18 | 0.05 | 2.66 |
| Of which read registers | 8.07 | 0.002 | 0.14 |
| Of which translate | 278.19 | 0.047 | 2.28 |
| Other translations | 410.12 | 964.81 | 422.01 |
| Linear scanout | 8.08 | 114.88 | 6.60 |
| VGA snapshot plus frame conversion | 21.22 | 35.31 | 20.54 |


W55 36,600/36,600 completed short operands. W56 0/7, so Vista's
124,312 translations outside that branch dominate this scope. Keep
the privilege, debug and translation checks. W57 tried a bounded
127-visit hardware retry interval after a short pair needing a walk.
It shifted about 300 ms out of software continuation. The 35,882
tagged following VP intervals cost 332.58 ms including guest work.
The expected next-IP tag matched none. Do not label them confirmed
port pairs or pure transition overhead. First cost observation also
moved earlier by 448 ms while the menu moved by only 366 ms. Reject
this policy. No credit from shifting work into the VP.

W56 BAR1 resets at 1.863 and 13.821 s, 800x600 at 5.811 and
664x521 at 13.996 s. The last write took 0.320 ms. Time to bar
after that was 1.605 s. No evidence of a long register handler.
W55/W56 combined BAR timing also includes the first linear
scanout marker, which overlaps the scanout row.

W58 current production paths with a private raster and kernel
context observer. Processor return origin 0.734501 s. Raw button
colors first at 13.265 s in 800x600, outside the 664x521 viewport.
First observed smaller raster 14.332, same colors at 14.916, visible
at 14.9561. Panel at 15.5741 with an empty left pane. Host CPU
15.2656, X 34.9844, exit 40.1624. Sampled kernel exits during
the transition included svchost, RunGuest, SLsvc and Explorer.
Exit sampling is biased by I/O frequency. No thread CPU shares
inferred. Measured observer cost 113.83 ms across the trace.


W59 requested an 800x600 client once at 7.061 s (observer only).
First VP return +0.554194 s. Raster button colors 13.485, visible
13.5383. First Ctrl+Esc not confirmed. Inspected the image immediately
before retry at 15.1716. No menu then. A populated panel at 15.2886,
CPU 14.7188, X 33.5630 and exit 38.8795. Observer 115.39 ms.
No smaller mode recorded. This bounds response after retry only.
Do not force window size, save user settings or replay input.


W60 and W61 kept the original client and displayed populated panels.

| Run | Window | Taskbar | Menu | Host CPU | X | Exit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| W60 Vista | 1.075 | 14.2229 | 14.7741 | 15.2969 | 34.2346 | 39.4695 |
| W61 Vista | 1.160 | 16.0291 | 16.4460 | 16.2031 | 36.0516 | 41.3834 |

First VP return +0.7328 and +0.7556 s. Observer cost 45.26 and
131.83 ms over the traces. W60 process counters alone omit active
thread time. W61 adds active thread counters after checking list
closure, owner and count. Vista x86 SP2 layout references for
[KPROCESS](https://www.vergiliusproject.com/kernels/x86/windows-vista/sp2/_KPROCESS),
[EPROCESS](https://www.vergiliusproject.com/kernels/x86/windows-vista/sp2/_EPROCESS)
and [KTHREAD](https://www.vergiliusproject.com/kernels/x86/windows-vista/sp2/_KTHREAD)
supplied offset hypotheses only. RTM samples passed list checks for
LogonUI 28/28, SLsvc 48/48, Explorer 43/43 and RunGuest 38/38.
Exclude incomplete rows. Approximate tick accounting at 15.625 ms,
not host CPU or precise waits. Times below relative to W61 VP origin.

- 9.718 to 12.244 s. LogonUI gained 124 ticks, Explorer 17.
- 13.508 to 14.352 s. RunGuest gained 16 ticks.
- 13.930 to 15.205 s. SLsvc gained 54 ticks, Explorer 10, RunGuest 3.
  Overlap supports CPU competition but does not prove a blocking
  dependency. Preserve service and licensing behavior.
- Raw button at 12.720 in 800x600. First smaller raster 13.802,
  button at 15.250, visible about 24 ms later.

No production change. Keep S6 P2 coverage. Owner approves separate
empty UART and two-VP feasibility studies only. The reference machine
and installed guest settings remain unchanged. Keep DVD detached per
owner direction.

### S6 optional serial and processor study

P13 after 0b31bf9ca2. Owner authorized optional serial exposure and
two-processor research. These are private Overlay probes, no replacement
of T26 hardware, release or installed settings. Timings in seconds from
process creation, VP origin means first observed native return. X sent
20 s after taskbar, normal exit 0. No optical media, single Intel NAT.

| Trace | VP origin | Window | Taskbar | Start menu | CPU | X | Exit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W62 2000 without COM1 | unobserved | 4.469 | 12.4686 | 12.5813 | 9.1250 | 32.4833 | 32.7900 |
| W63 XP | 1.1114 | 1.774 | 7.4038 | 7.5222 | 6.4844 | 27.4252 | 31.4583 |
| W64 2000 without COM1 | 1.1338 | 4.357 | 13.4186 | 13.5495 | 9.4219 | 33.4202 | 33.7095 |
| W65 2000 controller trace | 1.1047 | 4.234 | 13.5718 | 13.6897 | 9.2812 | 33.5750 | 33.9877 |
| W66 2000 without COM1 | 1.0309 | 4.512 | 12.2191 | 12.3360 | 8.9219 | 32.2360 | 32.5241 |
| W67 Vista | 1.1065 | 1.480 | 15.3242 | 15.7569 | 14.7969 | 35.3546 | 40.3020 |

#### Device timeline

From VP origin in ms. W62/64/66 omitted both the COM1 AML device
and 3F8h provider. LPT1 still present. W64/66 recorded no serial
provider calls. W64 5072 to 6042 included 34 Idle observations,
20.50 ms VP runtime and no additional native PM timer exits.
First DMA read callback at 6063, EEPROM at 6393, smss sampled by
8227. W66 first DMA at 5008, EEPROM at 5347, smss by 7169. Both
had over 138k printer accesses. No reliable savings of the entire
1286 ms modem sequence. Preserve default COM1.

The W65 serial-equipped path first selected A0 at 4891, B0 by
4945, first DMA at 4952, serial writes from 5263 to 6619, EEPROM
6668 and smss by 8476. W65's separate interval profiler lacked
the entry stamp. Discard its invalid durations. Device timestamps
and external timer remain valid. W66 observed B0 selection at 4964
and 50h status even though only the master is installed. The same
status at 5002 preceded first read by only 6 ms. Track the absent
slave behavior separately. This does not prove an IDE timeout.
In particular W64's idle interval is not present in all probes.

XP W63 first read DMA 2444, first EEPROM 3690, 6111 EEPROM accesses
by 4481. From 4456 to 4611 printer port traffic grew by 46852 with
DMA unchanged. Repeated modem control writes between 4542 and 8495
straddle first observed Explorer at 5979 and menu at 6411. Not a
serial wait to deduct. Device counts include software continuations,
process names are sampled at native exits.

#### Vista translation and SMP limits

By 14240 ms from W67 origin (before taskbar), 113871 WHP translation
calls took 834.72 ms. Within the same continuation grant, one prior
successful same-page translation covered the requested access
bits (8.3 microseconds). Another 2159 probes lacked matching rights,
no table overflow. Even the one potential match needs mapping and
state validation. No extra cache justified, no cross-VP reuse.

WHP currently owns one VP, one time base and one set of continuation
proofs. A second processor would require a distinct APIC ID (1 is
already assigned to the I/O APIC), matching MADT, fw_cfg, CPUID and
startup delivery, per-VP state, mapping and reset barriers, and
synchronization of speculative memory accesses with other writers.
[Partition time](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvsuspendpartitiontime)
requires stopped processors. [VP creation](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvcreatevirtualprocessor)
ties the initial APIC ID to the index. No second VP advertised.
For the 16.5064 s historical sample, even halving just 8.28 s
of non-hypervisor runtime would leave 12.37 s. This is a sensitivity
calculation, not measured parallel speedup. Separate platform work.

#### Price by native origin

W68 XP from launch 1.0704 first VP return, 1.725 window, 7.1914 bar,
7.3130 populated Start, 6.3750 CPU, X 27.2124, exit 31.3800.
W69 Vista 0.9788, 1.387, 15.5939, 15.8422 panel with blank left
pane, 15.3125 CPU, X 35.6164, exit 40.7482. Diagnostic only.
Use complete half-second buckets from VP origin before bar (6.0 and
14.5 s). A port labels the initiating exit, not every transfer.
Counts are store-next calls, including failed attempts. Times include
translation and the transfer itself. Do not add to W67 or VP expenses.

| Guest and native origin | Calls | Completed | Walks | Inclusive ms |
| --- | ---: | ---: | ---: | ---: |
| XP 21h 806D1026 and 806D108B short pairs | 32756 | 32756 | 32756 | 257.89 |
| XP 1F6h 806D66B4 | 17361 | 15271 | 13767 | 126.18 |
| XP 1F1h 806D664A | 19289 | 16634 | 14637 | 125.71 |
| XP 379h 806D664A | 42822 | 42820 | 438 | 103.50 |
| XP 3F6h FAA59 and FABF1 | 127762 | 127573 | 0 | 128.12 |
| Vista C064h 81BB4230 | 63922 | 63895 | 72513 | 712.46 |
| Vista 3C4h 81BB4220 | 151679 | 151437 | 14928 | 260.72 |
| Vista 3F6h FAA59 and FABF1 | 245268 | 244881 | 0 | 262.77 |
| Vista 379h 81BB41AA | 59852 | 59850 | 608 | 129.41 |
| Vista 70h 81BA477A | 12429 | 9341 | 12432 | 126.20 |

Vista's C064h site initiated 8051 grants and completed about eight
transfers per grant. With 72513 walks this is primarily the cost of
successful continuations, not failed prediction. No general retreat
to native execution or duplicate proof table justified.

No production or test delta, no new executable. SP2 SHA-256 matched
before and after. Six disks retained. Verified empty work slot with
276.48 GiB free. Preserve P7. Both slower platforms remain open.

### S6 Vista runnable work

P14 after d77c8cdf98. W70 Vista RTM x86 cold Overlay, one Intel
NAT, no optical drive, visible normal desktop, no guest changes.
Process-relative seconds: first VP return 1.4835, first window 1.906,
bar 16.0594, populated Start 16.5923, host CPU 15.2188, X 36.0911,
normal exit 40.9995. Shutdown 4.9084. Observer cost over the trace
223.80 ms. Keep it in the measurement.

Used the W61 process and thread checks. Tested the
[KTHREAD State offset](https://www.vergiliusproject.com/kernels/x86/windows-vista/sp2/_KTHREAD)
against the current thread in RTM kernel context. Minimum 190 ms
spacing at kernel exits. Exclude 5 of 1956 process observations for
incomplete lists or inconsistent data. Require the current thread to
be reported running and only one process to report running work.
Windows below are relative to first VP return, through the last sample
before the visible bar. Ready counts mean at least one thread in that
process observed in state 1. They can overlap.

| Window s | Samples | Matched | Other work ready | Explorer ready | RunGuest ready | SLsvc ready |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.4 to 7 | 25 | 25 | 19 | 0 | 0 | 1 |
| 7 to 14.576 | 39 | 38 | 38 | 19 | 30 | 31 |
| Last five samples | 5 | 5 | 5 | 5 | 5 | 1 |

In eight matched samples LogonUI ran while an Explorer thread was
ready. This establishes competing work on a single VP. It does not
identify a particular shell thread as the critical path, quantify
time saved by concurrency, or show that all ready threads could run
on a different processor. No affinity, priority or activation changes.
Dual VP needs separate implementation scope. Preserve the single-VP
reference. No source, test or release changes. Slot verified empty,
six disks retained, 276.48 GiB free.


### S6 controller and installed helper

P16 after 6de0fa06b3. Installed systems in Overlay. W71 first probe
generation had a missing statement separator, so the absent HDC input
failed compilation. Corrected before running. Timings from process
creation in seconds. Same private optional no-COM1 branch as W66.

- W71 Windows 2000. First VP return 1.2915, window 4.622, bar 12.7042,
  menu 12.8221, CPU 9.5156, X 32.7216, normal exit 33.0731.
  Observer 57.59 ms across the trace.
- Relative to first VP return, primary drive select A0 and B0 at
  5085 ms each returned 50h. Main System thread list entry first
  sampled waiting on the same synchronization event from 5092 through
  5207. Primary selects resumed 5208. Bus master start 09h and first
  512-byte DMA read at 5224. First secondary status FFh at 5242.
  EEPROM 5565 and smss by 7302. This gap predates DMA submission
  and secondary status access. Do not attribute a 120 ms host disk
  read or a one-second retry to a command that did not yet exist.
  W64's longer interval is still not fully explained.

- W76 same optional topology, standard RAM reset. First VP return
  0.7040, window 3.745, bar 11.8148, menu 11.9305, CPU 9.1094,
  X 31.8438, exit 32.1433. Instrumentation accounted 62.29 ms.
  Primary select at +4762 and +4907 ms corresponded to guest
  interrupt time 1762 and 1912 ms. No whole-second boundary.
  First IDENTIFY 4913, secondary target A1/EC 4920/4924, C8 4925.
  First System thread sampled blocked on event f201f628 from 4766,
  running by 4961. W71 also still showed the event at 5232.
  Neither first resumed I/O nor a repeated stack address proves
  which worker released the event. Preserve COM1 and real waits.

W72 Vista Overlay only, current release. The installed Startup
RunGuest is 6144 bytes (463268ae4cfc019996cc2bddffd60d01930267bdee011fdbd4df0b32829c937e),
without the later desktop-switch hook. Current kit 6656 bytes
(9eb7567712abe76f2a4a06b6c6958ad41a8535eeb9ca5cdbc79942b72f3c5291).
After an unmeasured detached launch, wrapper quoting failure and
unconfirmed Run dialog, used the Start menu and guest command prompt
to replace the helper in Overlay. Normal restart to bar 19.2971,
panel 19.5646 from restart command including shutdown and kit media.
Right side populated, left blank at capture. Guest binary comparison
matched after restart. Normal X exit after inspection. No cold boot
credit or persistent changes. The T36 transient retry improvement
does not establish savings on the desktop critical path.

W73 to W75 private diagnostic, standard topology with COM1. Observed
the allocated map through first reset. Queried size without taking a
writable storage view. No backing write, page request or storage loan
recorded before first reset on any system. Omitted only the duplicate
initial zero fill under that condition. Retained later reset and WHP
populate (1071644672 bytes, success). QPC 10 MHz.

| Guest | Reset ms | Populate ms | First VP entry s | Bar s | Menu s | CPU s | X to exit s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 | 0.292 | 131.120 | 0.557 | 14.1540 | 14.2878 | 9.6094 | 0.2945 |
| Vista | 0.419 | 132.424 | 0.445 | 14.8215 | 15.4232 | 15.5625 | 4.9684 |
| XP | 0.325 | 134.766 | 0.461 | 6.6099 | 6.7400 | 6.2969 | 4.1186 |

Reset includes diagnostic logging. Earlier full clear cost roughly
0.17 s. No matched overall gain established. Vista panel left area
still incomplete. XP met ten seconds. Neither other system did.
SP2 digest after W73 and W76 matched the prior d056cf0e27f6 record,
no separate immediate pre-W71 hash. No optical media, one NAT NIC.

W77 standard topology, 2000 window 4.198, bar 13.6603, menu
13.7960, CPU 9.6094, X 33.6654, exit 33.9728. Relative to VP,
3044 to 3446 ms buckets attributed 271.042 ms after VGA port
returns and 99.870 ms after memory returns. Includes continuation
and board work, not device-exclusive. First C8 4957, last 3FCh
6622, EEPROM 6667. 6851 to 7451 saw 32334 PM exits and 5136
memory returns. Do not assign this interval to serial detection.

Parallel probe 37Ah control sequences began at 7544, 7735, 7928.
Within the first, guest interrupt time 4566, 4616, 4666 and 4716 ms
corresponded to provider counts 37, 16307, 32099 and 47235.
Last two intervals in the third sequence advanced from 4997 to
5047 to 5097 ms with counts 113472, 133072 and 152936.
Different poll counts for essentially fixed intervals. Cheaper
port handling alone cannot claim to remove a half-second. No
port suppression, timing alteration or fake printer response.
Private tools and results consumed, slot empty. No production
or release change. Continue investigation under S6.

### S6 Vista first transfer cost

P17 after 480108262c. Serial private Vista Overlay probes, no optical,
one NAT, one VP. Wall and CPU seconds through first panel detection.
X to exit after the usual 20 s from bar. Software ms sum in the first
15 s after the first transfer probe, including guest execution in the
scalar transfer helper, excluding surrounding preparation, VP and post.
No historical binary run. Different amounts of startup covered.

| Probe | Bar | Panel | CPU | X to exit | Software ms | Completed | Walk counter | Policy returns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W78 | 14.8369 | 15.2706 | 14.7188 | 5.2428 | 1266.56 | 375754 | 97793 | 0 |
| W79 | 16.0917 | 16.4748 | 16.6094 | 5.3360 | 1132.92 | 334439 | 89365 | 31537 |
| W80 | 16.9876 | 17.1870 | 16.5625 | 5.3029 | 1192.28 | 351158 | 93433 | 11127 |

W78 C064h at 81BB4230h. All 7989 first transfers completed at
35 steps and eight additional walks each (542.85 ms). The next seven
positions added no walks and reached the eighth transfer 7920 times.
The count starts after context preparation. W79 learned a return
after five completions with at least seven initial walks and no more
walks. New hot start 1F3h (289.35 ms). W80 required eight completions
and eight walks and suppressed consecutive hint use. 1F1h now cost
326.05 ms. Changing the origin loses previously shared translations.
The returns are decisions, not a count of saved or added exits.
No end-to-end benefit demonstrated. W80 panel left area unfilled at
detection, unlike W78 and W79. Rejected both trials. Private slot
verified empty, six disks retained, free 276.63 GiB. Proceed with
the distinct initial RAM optimization proven eligible on W73 to W75.

### S6 first reset implementation and storage timing

P18 Shared 9f7dacd5f2 after scope 7d4c450cae. Base retains the
zero-allocation proof only until first reset, backing write, page
request or storage loan. Size inspection needs no loan. No new
allocation, lifecycle gate, observer or backend dispatch. Internal
storage borrowing now takes a mutable map (C qualifier change,
same pointer ABI). Cost includes a flag store on write and loan
paths. No claim of free steady-state performance. One reset path,
no soft/hardware policy split, private state consumed on reset,
no extra thread, no change to timing, parity or route invalidation.
Production delta +12/-5 lines excluding manifests, RunOS App zero.
Test differential +40/-1. x64 focused routes passed, expanded to
test CPU and DMA separately and passed again. Retained pointer
tested across resets. Windows joint qualification still pending.

Private probes in Overlay. First CPU-set tool compile failed for
missing declaration, diagnostic rebuilt for local SDK. First private
link lacked the backend runtime object, corrected using WHP's compile
command before launch. W81/82 constrained only the launched process
to logical processors 0 to 7, the higher EfficiencyClass on this
24-thread host. All sampled VP entries in the first 15 s were there.
No change to host policy or production scheduling. W83/84 normal
scheduling, instrumented VHD calls instead. Visible window, one
VP and NAT, no DVD. Time from creation, seconds except last column
measured from X, all processes exited zero.

| Probe | Window | Bar | Panel | CPU | X to exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| W81 Vista | 1.897 | 17.6263 | 18.2592 | 17.1406 | 5.0025 |
| W82 2000 | 3.929 | 13.2776 | 13.4097 | 8.8906 | 0.3396 |
| W83 Vista | 1.543 | 17.0882 | 17.3337 | 16.6094 | 5.2919 |
| W84 2000 | 3.823 | 13.2498 | 13.3851 | 9.2812 | 0.3570 |

W83 left panel blank at detection. No gain established for affinity.
First 16 s from first VHD access, including observer overhead. Read
scope ends before final sector copy. First write to a 4 KiB page is
a subset of writes. Vista window ends before panel.

| Guest | Reads | Refills | Read ms | Writes | Write ms | First write ms | Write invalidations |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vista | 347250 | 8796 | 246.115 | 15719 | 20.478 | 19.534 | 15 |
| 2000 | 92084 | 2378 | 56.329 | 402 | 1.961 | 1.914 | 5 |

At normal Overlay close, Vista SetupAPI.dev.log MFT extent 39193
still pointed to record 39132 with 1182258 bytes. 2000 WINNT
setupapi.log FAT directory entry still 106549 bytes. Lengths match
the installed media, not evidence of new installation records.
This cannot exclude same-size changes, ordinary device detection
or prove every driver active. No reason here to write either disk
or replace the cache. Slot verified empty, six images, 276.58 GiB
free. No new release. Both older desktop and Vista targets open.

### S6 processor and optional port partition

P20 after 9558271d28. Corrected P19 line count against numstat.
Private current reset implementation, visible window, one VP, one
Intel NAT, no DVD, serial Overlay. Ctrl Esc panel visually populated
in each capture. Seconds from CreateProcess boundary. Last column
from X after 20 s at bar, all zero exits.

| Probe | Window | Bar | Panel | CPU | X to exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| W85 Vista | 1.856 | 15.1329 | 15.8138 | 14.6719 | 5.0648 |
| W86 XP | 1.648 | 7.3674 | 7.5056 | 6.7188 | 3.9072 |
| W87 2000 | 3.812 | 13.1863 | 13.3124 | 8.8281 | 0.3165 |
| W88 optional 2000 | 3.938 | 11.3369 | 11.4654 | 8.2656 | 0.3068 |

First 20 ms cadence sample at or after panel. Before VP + VP calls
+ gaps between calls = elapsed to sample. Gaps include all Machine
and device processing, scheduling and instrumentation, not merely
dispatch. WHP counters sampled from VP start, nested, not additional
cost. Process identity probe inconclusive. Do not infer thread time.

| Probe | Before VP | VP calls | Gaps | Sample | Runtime | Hypervisor | Observer | Returns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| W85 | 1.4643 | 10.6253 | 3.7333 | 15.8229 | 9.0241 | 1.6395 | 0.0551 | 264591 |
| W86 | 1.0143 | 4.2267 | 2.2905 | 7.5315 | 3.1291 | 0.9884 | 0.0244 | 182853 |
| W87 | 1.1190 | 9.4981 | 2.7133 | 13.3304 | 4.7246 | 1.4049 | 0.0416 | 167386 |
| W88 | 1.1990 | 8.1725 | 2.1140 | 11.4856 | 4.7048 | 1.3422 | 0.0335 | 161934 |

Vista versus XP: extra 6.399 s inside VP calls, 1.443 s gaps,
0.450 s before entry at sample resolution. Ports C000h and above
preceded 1.533 s of Vista gaps including continuations. PM reads
preceded 0.279 s, not the 4.772 s in VP ending on these reads.
No basis for erasing that guest work.

Owner approved an isolated optional serial and parallel trial.
W88 removed both AML declarations and both guest I/O registrations
only in the private executable. Default devices unchanged. Sample
intervals at least 15 ms, over 75 percent VP call occupancy and
under 20 percent runtime grouped within 88 ms. W87 5.988 to 7.386 s
contains 1291 ms of such samples with just 31 ms runtime. Absent
in W88. The 2.033 s cluster at 10.069 moved to 8.168 (2.058 s,
41 ms runtime). Further 418 versus 420 ms cluster. Consistent
with earlier serial and overlapping login traces. Observed panel
difference 1.847 s, not proof of stable improvement or a default
machine result. All probes consumed. SP2 d056cf0e27f6 still matches,
six images retained, slot empty, free 276.36 GiB. S6 open.

### S6 RunOS fullscreen correction

P23 and P24 changed a shared routing preference. P25 062c0a0941 and
P26 c50c0b74b0 reverted both changes. All ten shared trees matched
SoftPC again. No shared policy, timing or keyboard change remains.

In an XP Overlay with Console startup one CAF at 1.812 s established
fullscreen at 1.829 s. RunVBE reset to mode 3 between linear modes
for 20.7 ms. Publishing the transient text frame retired the Window.
Recreating it sent 664 by 521 then 1280 by 720 to RunGuest. The
resulting mode changes exposed text again. Multiple new handles
between 6.512 and 7.246 s confirmed the loop. Vista showed an 84.7 ms
text interval. Initial Window selection alone did not reproduce the
Console retirement. No evidence of a second keyboard trigger in this loop.

P34 c5f478a6bf defers only linear to text handoff for six nominal
refresh intervals, about 100 ms. Graphics resumes immediately.
A real text return is delivered on the first sample at or after the
deadline. This bound cannot mask a longer mode reset. No polling,
new thread, guest installation, disk or INI edit. The matching
scanout test covers cancellation, deadline and real handoff.

Release XP Overlay, ordinary startup, repeated F makes in one chord
at 1.074 s, fullscreen 1.106 s. One HWND through 21 s. Vista
Overlay, initial fullscreen, targeted CAF at 19.009, 22.007,
25.009 and 28.007 s. Four style transitions, same HWND through
32 s. Settled sizes 996 by 781 and 1920 by 1080. A transient
1020 by 840 during native placement remains possible. Both exited
normally. Foreground misses without delivered keys excluded.

Windows delivery run-0a48893f-8ae9-477b-8daf-0fc746fcdf78,
20.154 s build, 0.340 s publication, 117.439 s to a native DOS
console failure (Win32 13 after pause, exact source unresolved).
Same publication run-89c1a8ab-89ad-4e0d-b1e9-4ac04bc0c8c5 passed
on unchanged resume run-06235657-9f13-4c50-9516-9c58080b3f66
in 38.132 s, including the failed batch in 7.732 s. Both ABIs,
17 regular executables and preview, 21 RunOS integrations only.
Earlier interrupted LTO, vocabulary and ownership failures retained
in build records. P28 registered actual dependency edges and entry
bindings, P29 used Lib scalar names. Optional NAT DLL not rebuilt.
P30 through P32 published unchanged shared behavior.

P27 and P33 deliver OHCI and host port discovery separately.
USB serial INF with built-in usbser bound COM3 in temporary 2000,
XP and Vista sessions, device problem zero, mode query 9600 8N1.
No physical transport or automatic driver installation claimed.
Pre-release W89 through W91 menu times 13.3871, 8.5898 and 19.7493 s.
W92 interrupted after the menu, W93 panel 26.0980 s with taskbar
15.7194 s. No ten-second claim. S6 remains open. Diagnostic slot
verified empty, free space 276.85 GiB. Retain build caches and receipts.

### S6 viewport feedback correction

Supersedes the P34 deadline. No time or page-content filter remains.
Every genuine text frame, including a blank one, follows normal Console
routing. SET_CURRENT_MODE already sets graphics directly. A separate
[Windows reset request](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntddvdeo/ni-ntddvdeo-ioctl_video_reset_device)
requires the miniport to restore the boot mode. Its caller supplies
no upcoming target. Preserve that contract and the installed drivers.

KVM Window starts each viewport sequence at one. Seed the first size,
then ignore creation snapshots when a target exists. A later revision,
including a coalesced first delivery, remains eligible. Equal requests
do not wake the executor. No timer, second key handler, guest change,
frame suppression or shared component delta. A recreated normal Window
can briefly appear and can differ from the last target until resized.
A genuine text transition can still recreate a Window.

Visible Overlay diagnostics, Console start, Ctrl+Alt+F during boot,
then out and back at the desktop. All three processes exited normally.
XP at 14.000 and 18.000 s, 2000 at 18.000 and 22.000 s and Vista at
27.000 and 31.000 s. XP restored fullscreen at 18.063 s, 2000 at
22.094 s and Vista at 31.016 s. These are sampled host style changes,
not guest redraw timings. XP and 2000 exposed the recreation pair
664 by 521 then 1280 by 720 with the previous requested size still
1280 by 720. No repeated resize cycle. Vista had separate boot
handoffs around 1.9 and 14.0 s. Diagnostic logging removed before
delivery. Regression in RunOS control covers seed, resize, recreation
and a real resize back to the original size.

Windows full run-9c3d16ab-07d1-49ff-b12c-c5b0bbd7278f passed,
128.365 s total, 23.495 s build, 0.379 s publication, 92.227 s
tests. Missing pending output proof expanded build and units. Only
21 RunOS integrations selected. Restored the 17 unrelated refreshed
receivers after checking both published and previous hashes.
Final preview XP Overlay CAF at 1.172, 13.000 and 17.000 s.
The last text handoff recreated the normal Window at 17.078 s,
fullscreen at 17.094 s, stable until close at 22 s. Exit zero.
Production +11/-25 lines, tests +11/-13. No new shared dependency,
ABI, guest software, INI or persistent media change. S6 remains open.

### S6 first-show fullscreen placement

P37 345275dcf2 and P38 35e7ea293d synchronize SoftPC
0e13c166d89663130bfc30a065f21c28ea373473 (implementation 20ebddec).
The ten old tree IDs matched ab197a78. Six trees changed, 26 paths,
ten new IDs verified and 416 manifest entries checked. No local fork.
Lib defers native size reporting through placement and show. KVM
Session passes the retained preference directly to each Window.
Window publishes its settled viewport and handles capture on show.
The shared first-show tests cover popup style before visibility,
first viewport dimensions, capture, retry and windowed restore.

RunOS selects window.full_screen. This supersedes the P36 revision
filter. Accept every settled size including the first one after
recreation. Only an unchanged target avoids waking the Machine.
The control test checks the actual wake event for change, duplicate
and change back. No extra lifecycle, timer, pixel heuristic, guest
modification, or change to Console routing. A real text frame can
still retire the Window. Normal window placement is not persisted.
Production RunOS C/H +5/-11, matching test +8/-6. The control path
drops a revision test and two Boolean operators. Common ownership,
ABI consumers, dependency direction and platform split reviewed.

Windows run-4ca66b7d-3eea-4718-8c3d-fe2910a9a350 took 154.883 s
including build 62.355 s and publication 0.360 s. DOS native failed
with Win32 13 after pause, following successful fullscreen, release
and glyph checks. Exact failing API unresolved as in P35. Unchanged
publication run-e101a4d3-fc34-4bd4-8086-e0195eb8d882 passed on
resume run-b82a4adb-dec2-40c3-8f4d-4b69c232dae4 in 36.566 s
including 28.568 s tests and 8.032 s native. Both Windows ABIs,
21 RunOS integrations, 145 other integrations excluded. Checked
all installed hashes. PC P39 7b26804497, MyNES P40 34974f5aab,
MyRaidenII P41 b7b4032d29, RunOS P42 dbfdb46299.

Visible installed Overlay, release bytes, same INI except test disk,
Overlay and initial display preference. XP and 2000 started in Console.
At 17.000 and 18.000 s respectively CAF entered fullscreen. After
text handoff the next visible HWND was already popup 1920 by 1080
at 17.063 and 18.062 s. Both restored windowed 996 by 781 on exit
from fullscreen. Vista initial fullscreen first observed at 422 ms,
windowed 15 ms after CAF, second synthetic CAF without observed
transition. Focus probe follow-up first popup at 406 ms, same HWND
out and back within 15 ms each. Neither foreground sample was true,
so the first missed toggle remains unattributed. No repeated
oscillation, all processes exited zero. Host observations only,
not guest repaint or boot metrics. No guest, user INI or disk changes.
Diagnostic slot verified empty, free space 275.70 GiB. S6 remains open.

### S6 handoff

P43 39f8a24361 completed the last technical delivery. P44 closes the
measurement stage only. Retain the established XP image result and both
remaining guest gaps. A fresh XP install does not inherit the modified
ShellHWDetection load group. Do not credit that image change to the
product or promise the same startup time after Setup. No new binary.

#### Archived S6 packet

P2 f2abef6e1f passed [functional delivery](../history/M2-T38-startup.md#s6-interim-release).
P4 [wait correlation](../history/M2-T38-startup.md#s6-wait-correlation)
traces XP shell activation to a queued service request. P5 identifies
the [SCM startup owner](../history/M2-T38-startup.md#s6-critical-section-owner).
P6 [XP restart experiment](../history/M2-T38-startup.md#s6-xp-shell-startup-ordering)
verified overlap twice in independent Overlays. S6 and T38 remain open.
P7 [installed XP](../history/M2-T38-startup.md#s6-installed-xp-follow-up)
uses the approved PlugPlay group without backup. Fresh cold starts
6.9984 and 6.8923 s. Other guests inspected in Overlay only.
P8 [overlapping startup gates](../history/M2-T38-startup.md#s6-overlapping-startup-gates)
found a shared Winlogon event and separate Vista rendering and input
markers. Neither guest experiment justified a persistent change.
P9 [login notification and input](../history/M2-T38-startup.md#s6-login-notification-and-input-investigation)
traces a Windows 2000 timer and separates Vista mode changes from
Start panel readiness. S6 remains open. XP configuration retained.
P10 [three guest investigation](../history/M2-T38-startup.md#s6-parallel-guest-investigation)
identifies serial line probing and measures key delivery through port 60h.
Ten seconds for all, stretch five. Keep XP P7 performance.
P11 [startup thread and desktop transitions](../history/M2-T38-startup.md#s6-startup-thread-and-desktop-transitions)
finds four timer waits and two event waits, rejects parallel RAM clear
and distinguishes Vista menu creation, foreground and observation.
P12 [continuation and framebuffer](../history/M2-T38-startup.md#s6-continuation-pricing-and-framebuffer-attribution)
rejects a short operand retry change and identifies concurrent guest CPU work.
P13 [optional hardware and origin costs](../history/M2-T38-startup.md#s6-optional-serial-and-processor-study)
reports the empty serial experiments separately from installed defaults.
P14 [Vista runnable work](../history/M2-T38-startup.md#s6-vista-runnable-work)
finds CPU contention while preserving the single-VP reference.
P15 places [dual vCPU](../proposals/m2-dual-vcpu.md) first after T38. No SMP implementation in S6.
P16 [controller and installed helper](../history/M2-T38-startup.md#s6-controller-and-installed-helper) records W71 to W77.
P17 admits Shared initial RAM reset work under the owner's standing
non-frozen Core approval. Base owns zero allocation, writes and loans.
Only skip a redundant first fill while the backing is still private
and untouched. No change to the Machine API, delivery of writes,
parity, reset state, guest size, hardware or timing. Internal writable
storage lookup may require a mutable map. Verify fresh, written,
borrowed and repeated resets in Base, both backends and affected
Windows builds, units and releases for NXVM, My5160, My5170, MyOB300,
MyPC110, MyRaidenII and RunOS. Only RunOS integrations. One combined
delivery after implementation. Keep speculative policy trials private.
P18 9f7dacd5f2 and P19 [first reset and storage timing](../history/M2-T38-startup.md#s6-first-reset-implementation-and-storage-timing) passed focused routes. Joint delivery pending.
P20 [processor and optional port partition](../history/M2-T38-startup.md#s6-processor-and-optional-port-partition) includes owner-approved optional COM1 and LPT1 trial only. Default unchanged.
Owner extended S6 after P20 to follow host port identity. Do not
substitute ISA COM1 for USB COM3. Product discovers supported active
ports once, Board registers matching ISA COM1 and LPT1, IRQ and
ACPI only when present. Model USB CDC ACM on the existing OHCI.
Preserve host COM number as device identity and check guest naming
separately. No host peripheral I/O or physical passthrough.
Shared nxvm-hardware owns OHCI transfer, reset and NAK semantics.
Only RunOS uses this controller. Test mixed endpoints, optical
regression, legacy presence, USB enumeration and guest binding in
Overlay. Keep W87 and W88 separate. No persistent guest changes,
no frozen edits for port work. Deliver by ownership and retain joint acceptance.

P25 through P34 [RunOS fullscreen correction](../history/M2-T38-startup.md#s6-runos-fullscreen-correction) restored SoftPC identity.
P36 [viewport feedback correction](../history/M2-T38-startup.md#s6-viewport-feedback-correction) replaces the P34 deadline.
P37 through P43 [first-show fullscreen placement](../history/M2-T38-startup.md#s6-first-show-fullscreen-placement) replaces the P36 creation filter with the settled SoftPC Window contract.
Urgent owner extension to S6. Investigate Ctrl+Alt+F oscillation
before resuming timings. Only the confirmed hotkey or window path,
matching tests, manifests and shared pins may change in frozen pairs.
Check real transitions, repeat, window placement and capture. Preserve
the user INI. Qualify affected products and keep port edits separate.
No demonstrated ten-second 2000 or Vista path yet. S6 remains open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T38 S5 P3 406417a8e3. No successor. |
| Admission And Approval | Owner approved reopening for S6, per-stage measurement, one final Windows delivery. |
| Objective | Attribute all three startup paths and remove measured avoidable host work. |
| Non-goals | No persistent driver or service changes except the approved XP group, no optical optimization or historical reruns. Owner permits temporary guest verification in Overlay, including XP shell service ordering. |
| Reference Baseline | [Installed release](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 admission, evidence by stage, implementation by owner where justified. RunOS and affected Core only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding and performance. |
| Verification | Three installed x86 Overlay boots, QPC markers, visible Start, normal X, document gates, diff and remote. |
| Expected Markers | First access, initialization, packets, taskbar and menu. |
| Asset Needs | Six disks under managed root, no writes or backups. Leave DVD detached per owner. Keep O above 275 GiB. |
| Reporting Requirements | Per-system spans, measured cost, uncertainty and actions. |
| Stop Conditions | Wrong media, unsafe space, ownership conflict, missing evidence. |
| Exit Criteria | Reconcile elapsed time, guest progress and host costs. No closure on device counts alone. |
| Original Owner Request | 重开 T38，三系统剩余耗时实测归因，消除可优化项，无盘单网卡 NAT，不跑对照，统一验收。 |
| Similar-Issue Sweep | Distinguish SCSI reset, NIC presence, NAT and service readiness. |

### S7 parallel guest attribution

S6 handoff b09f54bc26, admission 867718b159. Analysts nt5path and
nt6path independently reviewed the traces and images. Coordinator
serialized both cold boots. S6 P42 preview SHA-256
97a702ab85d45b9c743b28bb8e6509575491f66d3b4ef576f6e771c4b044e681,
normal visible desktop, windowed 664 by 521, matched ROMs and NAT kit,
one VP, one Intel NAT, no optical drive, installed disks in Overlay.
No old executable, no media change. QPC seconds from just before
CreateProcess. Sample the client at roughly 25 ms plus capture cost.
One Ctrl+Esc sequence (10 ms between transitions), no resend. Inspect
the resulting images, not just pixel differences. Dismiss with Escape.
X 20 seconds after the bar. CPU at panel observation is process time.

| Guest | First window | Bar | Ctrl | Visible menu | CPU | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 SP2 PCscsi | 3.6311 | 11.4684 | 11.4695 | 11.6673 | 8.7500 | 31.4966 | 0.2986 | 31.7952 |
| Vista RTM LSI | 0.8731 | 16.0408 | 16.0425 | 16.2752 | 15.9062 | 36.0427 | 5.4154 | 41.4581 |

Both exited zero. Earlier 2000 attempt sampled the wrong edge with
DPI scaling and black margins, never sent Ctrl, X at 39.0182 s.
Discard that timing. Use the actual content boundary. The Vista
probe retained later frames longer than the 2000 probe. No detection
threshold is a product setting. One valid run each, no speedup claim.

2000 showed Start text during animation by 11.6673. Found New Hardware
and Getting Started visible at 12.5842. Do not identify the device
from the wizard alone or subtract its visible duration. W45 exposed
only about 0.54 s of the longer WINMM wait to the main thread.
Vista already showed a USB Serial prompt at the bar. The right menu
appeared by 16.2752, left list visible by 16.8460 with tooltip overlap.
The actual fill occurred between samples. Neither system repeated
the W48/W93 long tail. Neither meets ten seconds even before Ctrl.

Next measure installation and enumeration on the same clock as
the shell. Check USB instance and service, configuration and class
requests, not just the address. Separate SetupAPI installation from
normal discovery. Inspect OHCI list submission to completion before
adjusting scheduling. Keep Vista activation and first populated menu
separate. No permanent USB driver change, timed wait removal or
production adjustment is justified by this sample. No source or ABI
change, no build or publication needed. Retain S6 Windows qualification.

### S7 shared contract sync

Owner requested the latest committed SoftPC ten trees and general
COM numbering coverage. Shared P3 0e42e2307b imports the two header
comments and two manifests verbatim. NXVM P4 22de675c3f records the pin.
SoftPC main e49351ef222deb571f8bac37a79b578515e35de8, change 8d0d13b7,
compared with 0e13c166. All ten old tree IDs matched before import.
All ten resulting tree IDs match the source. Verified 416 manifest
entries. No sibling build or runtime dependency.

Lib documents initial sink readiness before broker publication.
PC Entry owns both hotkey registries and Presentation binds delivery.
Checked the call sites. Removing comments leaves identical headers.
No declarations, control flow, dependencies, ABI, testing obligations
or executable behavior changed in the import. Documentation verification
only for this addendum. No new build, release or guest timing.
P5 records the [USB serial matrix](../proposals/m2-network-startup.md#usb-serial-acceptance-scope)
as planned coverage. No new driver or port assignment result.

### S7 adaptive window correction

P7 ad1d02eb56. XP reproduced loss of the window twice for a single
maximize. The host reported 1280x649 then 664x521 on window creation.
The guest acknowledged both sizes and dropped linear scanout between
modes. Multiple changed text snapshots appeared during the first drop.
Suppressing one snapshot failed. T36 S21 removed the T25 transition
renderer. The S6 fullscreen fix alone did not preserve ordinary placement.

The RunOS board tracks a pending acknowledged resize from a different
active raster. While linear scanout is dropped during that transition,
the presenter retains the last committed surface. Mode programming,
repeat drop, disarm, cleared target, decode loss or reset ends the hold.
No deadline, blank-page comparison, key handling or public tree change.
The interrupt acknowledgement proves receipt, not that RunGuest finished.
An interrupted guest that drops the mode without committing or cancelling
can leave the last frame visible. No positive cancellation protocol exists
in the installed guest. Do not generalize the observed paths to that case.

RunOS Large run-347fdd37-6fe8-4c98-87f2-421c1b12be3f, explicit baseline
68d77c4115 after the comments-only import. Build 6.609 s, tests 25.908 s,
total 41.901 s. Eight unit, 21 integration, RunOS checks. Preview SHA256
1d52dcb62c62ec45ffac8578340c384d81009a85b8309a0b3731bf69afcd3b29.
Production C and headers +22 net lines, integration +18, EXE unchanged
at 871607 bytes. No startup speed claim.

Visible Overlay on XP, 2000 and Vista. Native maximize command 1280x649,
restore 664x521, enter sizing, two bounds, exit sizing 994x633, CAF
1280x720 then back to 994x633. Logical client bounds, not guest pixel
timings. Same HWND per guest. XP hotkey needed the input queue modifier
state as in native.c. Its successful chord sequence began at 994x633.
2000 minimized to zero area during earlier attempts, discarded and
verified again while visible. No guest media writes. Diagnostic slot
verified empty. Outstanding USB work remains separate.

### S7 serial binding and window regression

P9 1d9e6ab91c, after P7 and P8 took priority over the P6 draft sequence.
The presenter unit drives the actual capture object through ordinary,
maximized, restored, resized, fullscreen and restored modes. Two captures
during each acknowledged drop publish nothing and keep the previous
surface. Each committed size produces graphics. The BAR integration
covers acknowledgement and release. P7 provides the live HWND evidence.
This unit does not inject native window commands. An abandoned transition
without a new mode or cancellation can retain the last frame.

Disposable visible Windows sessions, with the RunOS add-on mounted.
No installed media writes. The host USB serial COM3 snapshot bound on
2000 SP2, XP SP3 and Vista RTM with the guest inbox usbser service.
Observed COM3 in each, including Vista after administrator and publisher
confirmation. XP retained its assignment on restart inside the Overlay.
The guest package contains the INF, co-installer and a one-shot installer.
The installer path lookup was hardened before the final XP fixture.
No silent policy override. Driver installation is not part of cold boot
timing and an Overlay does not provision the base disk.

Temporary host inventory fixtures, real guest OHCI and Windows PnP:

- 2000 and XP reported COM17 with mode. XP with COM1 and COM4 reported
  USB serial mappings COM3 and COM4. XP ComDB already began with 01
  before attachment in the empty fixture, reserving COM1. COM3 was usable.
  An occupied number cannot be guaranteed. Never force a claim.
- XP with no initial serial device showed only CON. Connect COM17,
  install, remove, reconnect. Mode showed COM17, only CON, then COM17
  without a second installer. Change to COM23 and the hardware wizard
  returned. Automatic search found the package and signature confirmation
  was still required. Mode then showed COM23. This was a diagnostic
  controller fixture, not production live host hot-plug.

Tests enumerate COM1 through COM255 in product selection and USB string
packets, plus unsupported input, duplicate, reversed COM4 and COM1,
ISA collision, slot saturation and overflow. Existing assignments take
precedence. Unsupported services and excess devices remain diagnosed.
No host serial data forwarding. No claim of automatic installation on
unprepared guests or exhaustive PnP permutations on all three systems.

Quality review: bounded parsing, product selection separate from board
packets and guest policy, shared object files, no additional resident
loop, explicit collect and resolve phases, documented assignment limits,
separate actual and simulated observations, matched source and test
coverage. Source tree change under src/app-runos +142/-14 lines including
build files. Preview +646 bytes. No startup improvement claimed. Retain
[P2 measurements](#s7-parallel-guest-attribution) and both open ten-second
gaps. Next correlate PnP and shell waits without counting wizard display
as blocking time.

Initial automatic baseline lacked output proof and stopped before build.
P7 accepted, P8 documentation only. Scoped RunOS Large
run-3015ca24-618a-4bd5-96e6-49f602628213 passed in 53.672 s, build
19.949 s, tests 23.819 s, one governance, eight unit and 21 integration
checks. Preview SHA-256
42d5ae796f2db337160c5c7b1f8b232d254e8fa747e8f64610098bd5c1be6c28.
T38 slot verified empty. Retain installer image, build cache and receipts.

## S8 final disposition

S8 P1 d2d5ead94a. Owner accepts the gaps and reuses qualification.
T38 closed by S8 P2. No new guest run, build or publication. The S5
closure above is historical. S6 reopened attribution. S7 combined the
two guest studies and added the owner-requested component, presentation
and serial work. This decision replaces the tentative S8 through S10
sequence, without credit for experiments not run.

Single VP, Intel NAT, no mounted disc, normal graphics, verified Start.
S1 references 14.396/9.432/17.034 s. S7 P2 on the S6 release saw
2000 11.6673 s and Vista 16.2752 s to visible menu, Vista left list
by 16.8460 s. XP S6 P7 measured 6.9984 and 6.8923 s after the approved
image edit. Diagnostic XP 6.7400 and W86 7.5056 are separate observations.
Not a paired comparison, S7 P9 timing or fresh Setup guarantee. Ten
seconds missed on two systems. Seven seconds not stable on XP and five
unmet. See [debt](../states/TODO.md). No automatic dual-VP admission.

### Cumulative review

Reviewed 62 commits S1 through S7 including shared work, published files,
tests, tooling, headers, proposal, queue, packet and failure records.
Against 697cf2809b, Git numstat through S7 P10 excluding documentation,
artifacts, manifests and JSON metadata. Production src 45 paths
+776/-121 net +655, test 22 +435/-49 net +386, tools 3 +11/-2 net +9.
Includes CMake and INF. The changed JSON files are ownership and pin data.

1. Performance accepted with debt. S1 to S5 separate register and
   packet time from elapsed waits. EEPROM function time below 1 ms
   in S2 does not justify hiding second-scale delays. Keep selective
   IRQ updates. S6 service attribution and S7 visible menu results
   do not establish a general product speedup.
2. Complexity reviewed with the inventory below. Session 38 to 43
   includes optional power and inventory branches for both ISA ports.
   USB request dispatch counts independent control requests and range
   checks. Keep protocol decisions together. OHCI transfer 18 to 7
   moves packet handling into a shared endpoint path, not a net removal
   of all decisions. Display guards cover acknowledgement and release.
3. Ownership passed. Product takes the PnP snapshot, board owns serial
   state, ACPI describes the same ports, OHCI owns transport and the
   guest owns allocation. Base owns initial RAM reset. The presenter
   owns the previous frame, the board owns acknowledged resize state.
4. Simplicity passed. Added code pays for USB packet and setup support
   and matching tests. Legacy ISA and USB differ by bus. One COM database
   arbitrates existing assignments. No port stealing, shadow driver,
   resident installer or timed suppression. P7 and P9 retain real text.
5. Dependencies passed. Product discovery feeds board configuration,
   replacing unconditional legacy declarations. Board attaches USB
   functions to hardware, not the reverse. No guest binary links into
   the host. KVM consumes Lib window lifecycle, not RunOS policy.
6. Correspondence passed. S6 memory routes, optical transport and ACPI
   checks cover shared and firmware changes. S7 BAR, resources, scanout
   and USB packet tests complement actual desktop and guest checks.
   No serial data transport or production hot-plug credit.
7. Efficiency passed. S6 joint Windows scope retained both ABIs and 21
   RunOS integrations, excluding 145 unrelated integrations. Native
   pause failure and unchanged resume remain recorded. S7 P7 and P9
   exercised different changes. P9 scope failure preceded build. Its
   accepted 53.672 s delivery executed all 30 planned cases once, zero
   skipped. S8 checked the same preview digest and only reran document
   gates. No duplicate product tests.
8. Symmetry passed. Shared window lifecycle and consumer changes have
   matching tests. USB reset and attach preserve identity, ISA presence
   agrees with firmware, mapping and release paths retain reset semantics.
   Reviewed packet progression, history links and unnumbered queue order.
   Scope exceptions and measurements remain with the originating rounds.

### C function inventory

697cf2809b to 8faeae7060. Same Windows source scan on both trees,
including conditional branches before preprocessing. For changed C
definitions count one plus if, loops, non-default case, ternary and
short-circuit operators outside comments and literals. Dash means absent.
Summed decisions across changed functions 562 to 842, not dynamic path
length. Peak app_runos_machine_session 43.

- src/app-runos/addon/winnt/runcom.c — runcom_number new to 7, runcom_assign new to 8, RunCom new to 8
- src/app-runos/addon/winnt/runcom_install.c — start new to 8
- src/app-runos/board/display.c — app_runos_board_decode_changed 3 to 4, app_runos_board_display_viewport 2 to 3, app_runos_board_port_write 8 to 13, app_runos_board_display_reset 1 to 1, app_runos_board_viewport_ack new to 4
- src/app-runos/board/net.c — app_runos_board_mdi 10 to 10, app_runos_board_intel_write 16 to 17
- src/app-runos/board/ohci.c — app_runos_board_ohci_install 3 to 5
- src/app-runos/board/ports.c — app_runos_board_ports_reset 1 to 2, app_runos_board_ports_destroy 1 to 2, app_runos_board_ports_bind 5 to 7
- src/app-runos/board/usb_serial.c — app_runos_board_serial_reset new to 1, app_runos_board_serial_string new to 7, app_runos_board_serial_descriptor new to 7, app_runos_board_serial_request new to 30, app_runos_board_serial_control new to 16, app_runos_board_serial_packet new to 11, app_runos_board_usb_serial_init new to 1
- src/app-runos/firmware/acpi.c — app_runos_firmware_acpi_install 5 to 4, app_runos_firmware_acpi_dsdt new to 8
- src/app-runos/firmware/firmware.c — app_runos_firmware_install 11 to 11
- src/app-runos/machine/console.c — app_runos_machine_capture 24 to 26
- src/app-runos/machine/driver.c — app_runos_machine_arm_deadline 2 to 2, app_runos_machine_drain_deadline 1 to 1, app_runos_machine_wait_halted 5 to 4, app_runos_machine_request_viewport 1 to 2
- src/app-runos/machine/session.c — app_runos_machine_session 38 to 43
- src/app-runos/network/nat.c — app_runos_network_time 1 to 1, app_runos_network_reply 3 to 3, app_runos_network_service 5 to 5, app_runos_network_send 1 to 1, app_runos_network_open_v1 10 to 10
- src/app-runos/product/controls.c — app_runos_product_configure 5 to 5
- src/app-runos/product/host_ports.c — app_runos_product_com_number new to 7, app_runos_product_port_name new to 2, app_runos_product_port_device new to 7, app_runos_product_port_collect new to 9, app_runos_product_port_resolve new to 6, app_runos_product_host_ports new to 8
- src/app-runos/product/main.c — app_runos_product_start 33 to 35
- src/kvm/session/session.c — kvm_session_create_window 4 to 2, kvm_session_handle_hotkey 9 to 9
- src/kvm/window/events.c — kvm_window_events_handle_signal 10 to 11, kvm_window_start 1 to 1
- src/kvm/window/window.c — kvm_window_create 12 to 12
- src/kvm/window/worker.c — kvm_window_initialize 1 removed, kvm_window_worker_prepare 3 to 5, kvm_window_consume_mailboxes 12 to 10, kvm_window_auto_capture new to 3, kvm_window_shown new to 1
- src/lib/window/win32/component.c — lib_window_win32_worker 16 to 16
- src/lib/window/win32/geometry.c — lib_window_win32_enter_fullscreen 5 to 6
- src/nxvm-hardware/chips/optical/ohci.c — nxvm_hardware_chips_optical_reset_controller 3 to 4, nxvm_hardware_chips_optical_ohci_create 3 to 3, nxvm_hardware_chips_optical_ohci_connect 3 to 3, nxvm_hardware_chips_optical_port_write 8 to 8, nxvm_hardware_chips_optical_ohci_read 3 to 3, nxvm_hardware_chips_optical_ohci_write 17 to 17, nxvm_hardware_chips_optical_find_device 4 to 5, nxvm_hardware_chips_optical_transfer 18 to 7, nxvm_hardware_chips_optical_service_list 11 to 15, nxvm_hardware_chips_optical_frame 14 to 16, nxvm_hardware_chips_optical_ohci_attach new to 4, nxvm_hardware_chips_optical_reset_disc new to 1, nxvm_hardware_chips_optical_disc_packet new to 1, nxvm_hardware_chips_optical_next_buffer new to 3, nxvm_hardware_chips_optical_ohci_packet new to 24, nxvm_hardware_chips_optical_periodic new to 5
- src/x86-core-base/machine/memory.c — x86_core_base_machine_memory_allocate_for 7 to 7, x86_core_base_machine_memory_map_page 26 to 26, x86_core_base_machine_memory_write_backing 4 to 4, x86_core_base_machine_memory_reset 4 to 5, x86_core_base_machine_memory_map_storage 1 to 1
- src/x86-core-base/machine/runtime.c — x86_core_base_machine_get_memory_bytes 3 to 3
- test/app-runos/board/resources.c — main 1 to 1
- test/app-runos/board/usb_serial.c — app_runos_test_board_check_usb_serial new to 14
- test/app-runos/integration/firmware/check.c — app_runos_test_integration_firmware_verify_acpi 19 to 16, main 11 to 15, app_runos_test_integration_firmware_verify_isa new to 18
- test/app-runos/integration/machine/bar.c — app_runos_test_integration_machine_net 3 to 3, app_runos_test_integration_machine_check_bar 7 to 9, app_runos_test_integration_machine_mdi new to 2
- test/app-runos/integration/machine/control.c — app_runos_test_integration_machine_exercise 15 to 17, main 6 to 6
- test/app-runos/integration/machine/power.c — app_runos_test_integration_machine_check_power 8 to 8
- test/app-runos/integration/product/monitor.c — app_runos_firmware_install 2 to 2
- test/app-runos/machine/console.c — app_runos_test_machine_resize new to 10, app_runos_test_machine_window_roundtrip new to 1
- test/app-runos/machine/scanout.c — main 3 to 3
- test/app-runos/product/host_ports.c — app_runos_test_product_usb new to 2, app_runos_test_product_host_ports new to 9
- test/emulator/session/presentation_smoke.c — kvm_window_create 1 to 3, emulator_session_test_check_initial_fullscreen_failure 2 to 2, main 36 to 35
- test/ibmpc-product/entry_smoke.c — emulator_product_run 24 to 24, ibmpc_product_command_dispose 24 to 24
- test/kvm/integration/frontend_smoke.c — main 15 to 17
- test/kvm/session/session_smoke.c — kvm_window_create 2 to 3, kvm_window_source_identity 2 to 1, main 25 to 24
- test/kvm/window/retirement.c — kvm_window_test_start 9 to 9
- test/lib/window/win32/capture.c — lib_window_win32_test_restore_placement 1 to 1
- test/lib/window/win32/retirement.c — lib_window_win32_test_hide_window 11 to 1, lib_window_win32_test_no_foreground new to 11
- test/nxvm-hardware/chips/optical/transport_smoke.c — main 1 to 1, nxvm_hardware_test_chips_optical_reset_function new to 1, nxvm_hardware_test_chips_optical_packet new to 5, nxvm_hardware_test_chips_optical_check_function new to 20
- test/x86-core-base/machine/memory_routes_smoke.c — main 12 to 13, x86_core_base_test_machine_initial_reset new to 11

## Archived S7 and S8 packet

Closed S6 at P44. See [handoff](#s6-handoff). T38 remains open.

### M2 T38 S7 parallel installed startup attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S6 P44. |
| Admission And Approval | Owner requests simultaneous Windows 2000 and Vista investigation. |
| Objective | Separate service, device and menu readiness from host execution under the current release. |
| Non-goals | No XP service deployment, guest persistence, SMP, optical media, hardware removal or frozen changes. |
| Reference Baseline | [S6 evidence](#s6-interim-release) and [installed protocol](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown). |
| Candidate Proposal | [Network startup](../proposals/m2-network-startup.md). |
| Files And ABI Surface | P1 packet, P2 evidence. Diagnostics and RunOS records only. No ABI change. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding, UI and performance. |
| Verification | Serial visible Overlay, QPC, taskbar, Ctrl+Esc, verified Start panel, X after 20 seconds. Check governance and actual remote. |
| Expected Markers | Time to bar, panel, CPU, shutdown and unconfirmed intervals. |
| Asset Needs | Installed SP2 and RTM, PCscsi and LSI respectively. One Intel NAT, no DVD. No disk writes. |
| Reporting Requirements | Preserve failures, distinguish guest setup from product gains and prior diagnostic from new measurements. |
| Stop Conditions | Ownership conflict, missing evidence, wrong disk, O free space below 275 GiB. |
| Exit Criteria | Evidence per guest, causes bounded, concrete next investigation or measured fix. No T closure on attribution. |
| Original Owner Request | 多agent并行，把win2k和vista同时进行。 |
| Similar-Issue Sweep | Compare both shell paths with XP service ordering without changing the guests. |

nt5path reads device and WINMM evidence. nt6path reads Vista input and
shell evidence. Both use the shared code and history read-only, no outputs
or guest runs. Coordinator owns diagnostics in the RunOS T38 slot, guest
execution, docs and Git. Join findings and independent review before exit.

S7 evidence complete at P2. See [parallel attribution](#s7-parallel-guest-attribution). No product change. T38 remains open.

Owner addendum after P2. [P3 through P5](#s7-shared-contract-sync)
import only the two upstream header comments and manifests, update the
NXVM pin and clarify [port coverage](../proposals/m2-network-startup.md#usb-serial-acceptance-scope).
No guest change or additional performance claim.

S7 extension after P5. Owner requests automatic USB serial binding and
host numbering with normal Windows PnP prompts preserved. P6 amend the
scope. P7 guest add-on, packaging and tests. P8 evidence and handoff.
Use only the RunOS USB identity, guest inbox driver and supported port
arbitration. No forced allocation, guest policy change, host driver or
new resident process. Verify NT5 and Vista with disposable Overlay,
inspect actual device status and numbering, separate an initial consent
prompt from repeat detection. No installed-disk writes. Preserve S6
startup measurements separately. Apply the product verification tier
and report unverified combinations.

S7 priority correction after P6. Owner reports loss of native maximize
after a guest mode change. Suspend USB work without mixing the changes.
RunOS display and matching tests only, no frozen edits. Preserve real
text routing, resize on release and fullscreen. Verify actual window
identity, maximize, restore and settled resize in installed Overlays,
then product Large, release, audit and remote. No time-based filter.
Do not change installed media.

P7 ad1d02eb56 released the [adaptive correction](#s7-adaptive-window-correction).
P8 records the three installed Overlay results. Resume the USB scope
at P9 with the guest package, discovery and descriptor coverage, and
the requested maximize, restore, resize and fullscreen regression.
P10 records measured assignments, prompts, unsupported cases and handoff.

S7 closed at P10 after [P9 delivery](#s7-serial-binding-and-window-regression).
T38 remains open for the closure review.

### M2 T38 S8 cumulative review

Identifier Mode: Continuation after S7 P10 8faeae7060. Owner accepts
the performance gaps for handoff and authorizes evidence reuse.
P1 admit, P2 reconcile [proposal](../proposals/m2-network-startup.md),
[history](../history/M2-T38-startup.md), CURRENT, TODO and Queue.
Review the cumulative ledger since 697cf2809b, including all owners,
with the RunOS reading set, shared execution, documentation and eight
review gates. Record scope, timing, failure dispositions and source size.
Verify S7 Large, preview identity, links, document gates, diff and remote.
Stop for changed inputs, missing proof or conflicting ownership.
No implementation, ABI, guest writes, new timing, rebuild or next T.
Exit on truthful closure with open risks transferred.
