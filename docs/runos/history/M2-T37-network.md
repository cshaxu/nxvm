# M2 T37 Network adapter productization

## S1 Zero adapters

P1 7179b15551. Owner requested a no-NIC option, inbox matrix and design
before implementation. Private Windows x64 diagnostic from the current
release graph replaced only the RunOS session object to omit registration
of the PCI NIC. The ACPI tables, IRQ routing, SCSI, USB and installed
drivers remained unchanged. Existing Vista Ultimate RTM x86 image in
Overlay, visible desktop. No change to guest services or clock.

From process launch taskbar 15.979 s, Ctrl+Esc panel 16.594 s (left
list still filling, not full paint), X 60.054 s, clean exit 72.904 s.
Shutdown 12.851 s, process CPU during shutdown 3.875 s. A boot without
the adapter works. It does not establish fresh installation behavior.
The [T36 service trace](M2-T36-vista.md#s27-isolated-ethernet) observed
21.615 s without usable binding and 5.647 s after binding at a similar
X trigger. Different software, disk and loads rule out a paired speedup
claim. Previous Workstation start overlapped the shutdown window. No
per-service probe this time, so do not assign all 12.851 s to it.
Unplugging a cable would still expose PnP and driver costs. A disconnected
NIC is not equivalent to zero devices. No IP lease is required to boot.
Keep zero devices possible but do not remove the working isolated default
on this evidence. Verify a clean profile and device removal separately.
No production delta, no preview refresh, no guest helper added.

## S2 Driver matrix

Read only, x86. Inspected model sections, qualifiers and package filenames
in local Chinese 95/98/Me setup cabinets, English SP2POEM_EN and GRTMPVOL_EN
I386 sources, Chinese LRMCFRE_CN_DVD Ultimate index 4 and GRMCULFRER_CN_DVD
Ultimate index 5. NT6 evidence is installed-image DriverStore metadata,
not boot.wim. Windows mounted the optical sources read-only. CAB and INF
decompression used Setup APIs. WIM extraction via WIMGAPI failed (161/1314),
so a local archive reader enumerated the mounted install.wim as data.
No driver executed or imported. No claim for other releases including
98 SE, other service packs, SKUs or architectures.

G = generic PCI model match. Q = qualified model only or qualified example.
Dash = no matching entry found in inspected sources. Neither G nor Q proves
PnP ranking, install without prompts, silicon revision or packet transfer.

| Source | PCnet 1022:2000 | RTL 10EC:8139 | Intel 8086:1229 | 8086:1004 | 8086:100E | 10EC:8169 |
| --- | --- | --- | --- | --- | --- | --- |
| 95 | G | - | - | - | - | - |
| 98 | G | - | Q | - | - | - |
| Me | G | G | Q | - | - | - |
| 2000 SP2 | G | G | Q | - | - | - |
| XP SP3 | G | G | Q | Q | - | - |
| Vista RTM | - | G | Q | - | G | Q |
| 7 RTM | - | G | Q | - | G | Q |

- NETAMD PCIpcnet.ndi uses pcntn3.vxd on 95, pcntn4m.sys on 98 and
  pcntn5m.sys on Me/2000. XP NETAMD2 lists pcntpci5.sys. Prove the
  selected PCnet revision, PCI bus and PHY before claiming that profile.
- 98 NETRTF lists 10EC:8129, not 8139. Me through XP NETRTSNT uses
  RTL8139.ndi and rtl8139.sys. NT6 netrtl32 uses RTL8139x.ndi and
  Rtnicxp.sys. Only [S27](M2-T36-vista.md#s27-isolated-ethernet) gives
  installed system evidence here for 2000, XP and Vista including IRQ,
  DMA and local echo. Me and 7 remain candidates.
- The two 82557C subsystem examples SUBSYS_1200103C (HP) and
  SUBSYS_005C1014 (IBM) match across 98 through 7. NET557 has PCIHPTXC
  and PCIIBMFEC on 98 (e100bnt.sys), HPTX and IBMFE on Me/2000
  (e100bnt5.sys), E100B on XP and netefe32 E100B on NT6 (e100b325.sys).
  Revision-only matches on 98 and NT6 differ. An arbitrary 1229 or
  impersonating an OEM board does not establish compatibility.
- XP NETE1000 has qualified 1004 entries including REV_02. The 2000
  file instead identifies qualified 1000. NT6 nete1g32 matches 100E
  and 100F (E1G60I32.sys). NT6 NETRTX32 qualifies 8169 by revision
  or subsystem. A gigabit label gives no universal inbox solution.

### Earlier systems

DOS and Windows 1.x/2.x/3.x can run offline. A DOS packet driver,
ODI or NDIS stack requires separate proof per application. The local
plain 3.1 filename survey found no PCnet or NE2000 package by name.
Windows for Workgroups needs its own audit. No early NT discs verified.
[NT 3.x installation notes](https://www.os2museum.com/wp/installing-windows-nt-3-x-in-virtualbox/)
report no bundled PCnet for 3.1. [Archived KB Q130209](https://jeffpar.github.io/kbarchive/kb/130/Q130209/)
lists AMD and NE2000 setup options for 3.5. Check 3.51 independently.
[IBM NT4 Server notes](https://www.ibm.com/support/pages/node/839016)
identify AMDPCN.SYS on CD for a specific board. These leads do not
prove PCI installation across versions or NT4 Workstation.
[Oracle's virtual NIC guidance](https://docs.oracle.com/en/virtualization/virtualbox/7.1/user/networkingdetails.html)
also distinguishes the XP and Vista Intel models.

## S3 Selection and architecture

1. Keep one stable RTL8139 for M2. It has the strongest installed evidence
   across the three current disks and a Windows 7 model match. No RunNet.
   Require fresh setup and packet tests before promising automatic install.
2. Prioritize a PCnet PCI study for 95 and 98 if those targets proceed.
   Check early NT against actual installation media first. Keep 82557C
   as an alternative only if one hardware model from 98 to 7 is required.
   That path needs a faithful board, SCB, CU/RU lists, EEPROM, PHY and
   interrupts. It still misses 95 and does not prove early NT.
3. Defer gigabit emulation until packet measurements identify a device
   bottleneck. Intel 1004 and 100E would split the target matrix. No
   adapter name or nominal link rate proves data-plane performance.

### Product choices

- Off means omit the PCI function and its resources at construction.
  Suitable for offline applications and mounted optical installation.
  Local loopback can still exist. Ordinary remote Winsock and LAN games
  need a network path. File exchange can be a separate product feature.
- Isolated remains the default. Link down models carrier loss on an
  enumerated device. Preserve the existing local peer and its DHCP
  policy only here. Do not export the XP NetBIOS workaround onto a LAN.
- Opt-in outbound NAT uses one stable guest NIC and the host route per
  new flow. Host Wi-Fi, Ethernet and VPN can change behind it. A route
  change may break existing flows. No layer-two discovery promise.
- Optional later per-interface mode enumerates selected host interfaces
  at power-on, zero to PCI resource capacity. Expose independent guest
  MACs, bindings and leases. Bind by stable interface identity, resolve
  live index and routes on change. No fallback to an unrelated interface
  on loss. Restore carrier on reconnect. Report excess devices before
  boot. Defer PCI hotplug. No host MAC cloning, copied PCI IDs, radio
  controls, exclusive assignment, bridging or VHD-based model selection.

### Fast path and proof

Board owns register and descriptor behavior. Machine owns DMA completion,
IRQ order and guest-visible state. Host transport owns sockets, route and
readiness. Reuse the existing service boundary. Async workers must never
retain guest pointers. Bound frame queues, signal on readiness, drain
within budget, cancel and quiesce before reset or destruction. Keep the
isolated path synchronous. Add a second backend only at actual demand.

In board/net.c each transmit currently yields the budget. machine/driver.c
services it before reentry. A synchronous peer can reuse the same packet.
Receive includes a header, FCS and up to two ring pieces. The bitwise
FCS costs 12,112 bit iterations for 1,514 input bytes. At a hypothetical
100 Mbit/s wire rate with 1,538 bytes per frame including gaps, this is
about 8,127 frames/s and 98 million bit iterations/s. Minimum frames
would need about 149 thousand packets/s. These are workload estimates.
There is no measured external throughput yet. Do not batch submissions
by delaying a single pending register or drop FCS to improve a score.

Measure exits, yields, DMA segments, CRC CPU, IRQs and queue depth per
delivered packet. Check independent RX without TX, four transmit slots,
masking, overflow, wrap, link loss, suspend, stale completion and resets.
Only then consider table CRC, descriptor batching or fewer wakeups.
Compare small and full frames, one-way and duplex TCP/UDP, DNS, loss,
p50/p95/p99 latency and CPU per MiB on controlled endpoints. Recheck
cold boot, early and settled shutdown, idle, handles and offline operation.
No emulator timing, source, ABI, media or product artifact changed.
The research slot was verified empty after disposal of temporary metadata
and probes. S1 through S3 finish selection only. T37 stays open.

## S4 to S9 joint delivery

Admission bdbb2f5484. Owner superseded S3 ranking. S4 selected PCI
8086:1229 rev 03 subsystem 005C1014. See the [Intel 8255x manual](https://www.intel.com/content/dam/doc/manual/8255x-10-100-mbps-ethernet-controller-software-dev-manual.pdf)
table 2, SCB, EEPROM, MDI and descriptor sections. Register behavior
reference only. The C-step ID alone cannot establish driver acceptance.
S5 implemented the controller in Board. S6 found automatic IBM 10/100
EtherJet PCI Adapter binding in existing x86 installed guests using
disposable Overlay, no OEM driver, helper installation or VHD change.
The isolated peer leased 10.0.2.15. 2000 received 10/10 echo replies,
XP and Vista each received 4/4. Vista reported ConfigManagerErrorCode 0.
Old absent adapters can remain in the guest inventory.

S7 introduced optional outbound IPv4 via the public libslirp 4.9.3 API
(BSD-3-Clause header, separate unmodified MSYS2 mingw64 runtime, package
SHA256 f695f6084c516374a483c167407d424acc41b33b4bd22133558e87239f9db058).
No third-party code, DLL or media committed. The initial development
build faulted with c0000005, fixed the missing socket registration,
notification and error callbacks. XP nslookup example.com resolved two
IPv4 addresses despite missing reverse name for the virtual DNS server.
DHCP supplies .2 gateway and .3 DNS. No inbound mappings.

S8 added explicit source address selection. XP saw two Intel adapters
with independent leases 10.0.2.15 and 10.0.3.15 and corresponding gateways.
One TCP/UDP route tested in this configuration. Two statically wired
slots, no hotplug, automatic host cloning or claim of VPN isolation.
The host stack still controls routes. The second egress and route loss
need independent coverage before promising transparent host mirroring.

S9 replaced the RTL implementation and moved the PCI, DMA denial,
split transmit, receive, IRQ, ARP, DHCP and firmware checks onto Intel.
The scope is the exercised Windows Ethernet subset, not an exhaustive
silicon conformance claim. No legacy 9x or Windows 7 runtime claim.

### Release observations

One RunOS Large run-46c4b00f-2a6b-4497-9057-8af03bd12baa against accepted
a33fc0641b. Publication run-45d3b17f-7a2a-466d-88da-ab4176544732.
Preview SHA256 3808e3030ee95f5b12610bd9c439a51bd74c8c5eb1823fa85fb6b17519822dbb.
30/30 including 21/21 integration, zero excluded. 47.814 s wall, prepare
4.775, build 11.957, candidates 0.389, preflight 0.009, discovery 0.072,
verified 2.819, publication 0.025, checkpoint 0.210, tests 24.234,
finish 3.321. EXE 856488 to 859851 bytes. No other product rebuilt.

Controlled Windows host endpoint on its own IPv4 address accepts traffic
only from the same address. Disposable x86 Winsock probe from the kit
checks 100 sequential UDP echoes of four-byte counters then receives
4194304 TCP bytes and checks each against 42. NAT, single NIC, no guest
install. Time inside guest using GetTickCount after connect, coarse ticks.
One pass per system after PnP, retain first result and investigate outliers.
Three second receive timeout. Require complete payload, 100 replies,
no Windows error or failed shutdown. Local sockets exercise real Windows
networking without claiming WAN or physical wire speed.

| Installed x86 guest | 100 UDP round trips (ms) | TCP ms | TCP MiB/s |
| --- | ---: | ---: | ---: |
| 2000 SP2 | 801 | 141 | 28.37 |
| XP SP3 | 831 | 110 | 36.36 |
| Vista RTM immediately after PnP | 735 | 140 | 28.57 |
| Vista same session settled | 266 | 109 | 36.70 |

Earlier Vista development before PnP returned 10051 twice. Do not treat
desktop visibility as carrier readiness. Development single-card results
(UDP ms / TCP ms) were 821/140, 832/110 and 234/109 respectively.
XP dual 821/110. Host echo and TCP sends corroborated. All three release
guests exited successfully on X. The temporary floppy and first-boot PnP
make these interactive sessions unsuitable for T36 boot comparisons.
No claim of improvement over RTL. Address changes, concurrent guests,
unattended install and sustained throughput remain follow-up tests.

### Cumulative review

1. Measured the actual integrated network path above. No predecessor
   forwarded TCP. Do not compare to isolated echo, claim sustained line
   rate, or assign the 8 ms samples to HLT. The host readiness event
   allows early wake without a new timer. No measured speedup claimed.
2. Manual C rule, one per function plus if, conditional loop, nondefault
   case, ternary and short circuit, Windows x64. Names omit component
   prefixes. New peak 17 in the controller for guest scatter and receive
   forms. Existing highest paths 43 to 47 for INI selection and executor
   service. New branches handle real adapter count, module ownership,
   command state and DMA errors. No second emulator or scheduler.

| File | Changed functions, old to new |
| --- | --- |
| net.c | reg 1→-, net_irq 2→-, net_reset 1→2, fcs 4→-, ring_mask 1→-, available_rx 1→-, receive 11→-, transmit 6→-, net_service 1→4, tx_summary 2→-, net_read 4→-, net_write 17→-, net_query 5→-, net_load 1→-, net_store 1→-, net_install 2→3 |
| net.c new | csr 1, interrupt 3, phy_reset 1, eeprom 8, mdi 10, fetch 1, put 1, ru_state 2, deliver 17, accept_frame 7, receive_frame 6, send 17, execute 12, commands 10, scb 15, intel_read 1, intel_write 16, intel_query 5, intel_load 2, intel_store 2 |
| pci.c and power.c | configuration 15→16, power_bind 9→10 |
| driver.c | reset_devices 4→6, run 43→47 |
| session.c | session 29→38, disconnect -→2, transport -→8 |
| config.c and main.c | disk_value 43→47, network -→16, start 33→33 |
| check.c and bar.c | verify_acpi 19→19, lease 10→8, net 9→3, check_bar 7→7, exchange -→5 |
| nat.c new | time 1, reply 3, add 4, events 6, service 5, send 1, close 2, register 1, unregister 1, notify 1, error 1, reset 2, open_v1 10 |

3. Board owns the guest SCB, PHY and DMA. The optional host transport
   owns sockets and borrows frame data through one interface. Machine
   closes links before wake destruction after a successful join.
4. Production +633/-161 lines, tests +51/-45 and packaging +19.
   Removed RTL registers and FCS loop. Guest lengths, bus authorization,
   host binding and module load are checked at their boundaries.
5. Product parses the choice. Machine composes the links. Board never
   imports Winsock or libslirp. No public ABI, shared or frozen edits.
6. Firmware and Machine integration fixtures cover corresponding AML,
   interrupt, descriptor and DMA contracts. No duplicate legacy NIC suite.
7. One cached RunOS delivery, discovery reused, no other App integration,
   no historical binary run. Timings and development failures above.
8. MMIO and port access share one SCB, both slots use the same paths.
   No guest agent, OS detection, VHD lookup or network stack in Core.

## T37 closure

S1–S3 committed as 7179b15551, 903bc80043, 995cb774a1 and 6393ce6c6e.
S4 admission bdbb2f5484. S4 through S9 share S9 P1 1aef1cc583, one
joint delivery and push receipt run-ccd3d86a-01e6-4f27-8c21-ec3340b65fa3.
The first handoff split the message into separate arguments. Retried
the identical reviewed tree with one message, no test replay. Reviewed
release, ownership and per-system evidence. Private RunOS only. Retired
RTL8139 after native traffic probes. Neither the default mode nor VHDs
enable external access. Test server stopped and task slot verified empty.
Six protected disks remain, O free 281.65 GiB. Keep runtime dependencies
locally with the preview. See [limits](../states/TODO.md).

## Archived admission snapshots

### M2 T37 S4 to S9 Intel network delivery

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S3 at 6393ce6c6e. |
| Admission And Approval | Owner selects Intel 82557C first and authorizes continuous implementation and one joint Windows acceptance after code completion. |
| Objective | S4 board selection, S5 controller, S6 native binding, S7 routed transport, S8 adapter mapping, S9 measurements and conditional retirement. |
| Non-goals | No guest network driver, VHD guessing, host adapter seizure or unrequested inbound exposure. |
| Reference Baseline | [Selection](M2-T37-network.md#s3-selection-and-architecture). |
| Candidate Proposal | [Network](../proposals/m2-network.md). |
| Files And ABI Surface | Private RunOS Board, Machine, host, product, corresponding tests, build, docs and preview. No frozen changes. P1 scope then split evidence, implementation and release by owner. |
| Applicable Rules | Same reading set as S1 including source policy, execution, architecture, coding, performance and verification. |
| Verification | Targeted development probes before joint RunOS Large. Three installed Overlay guests. |
| Expected Markers | Inbox driver, IP lease, DMA, IRQ, actual host transfers, timing and reset. |
| Asset Needs | Six existing media, no disk changes. Maintain 275 GiB free. |
| Reporting Requirements | Per-OS evidence, limitations, performance, size, eight gates and delivery. |
| Stop Conditions | Unsafe media, space or invalid delivery. Keep RTL until replacement proven. |
| Exit Criteria | Reliable native networking on 2000 SP2, XP SP3 and Vista RTM, measured performance, publication and remote verification. |
| Original Owner Request | 优先采用Intel 82557C，先整体code complete再统一验收一次。 |
| Similar-Issue Sweep | Driver revisions, reset, backpressure, link loss, route and instance isolation. |

### M2 T37 S1 to S3 Network selection

| Field | Required record |
| --- | --- |
| Identifier Mode | New S1 after T36 closure 9c076e0c04. Continuations S2 and S3 approved together, in order. |
| Admission And Approval | Owner authorizes research and architecture only through S3. Report before implementation. |
| Objective | S1 assess no NIC and Vista service timing. S2 inventory native driver matches by edition and bus. S3 choose a compatible fast path and define ownership. |
| Non-goals | No production changes, driver installation, forwarding, raw host disks, fallback by OS or VHD, or external connectivity. |
| Reference Baseline | [T36 closure](../history/M2-T36-vista.md#t36-closure), a33fc0641b technical release. |
| Candidate Proposal | [Network](../proposals/m2-network.md). |
| Files And ABI Surface | RunOS documents and temporary private observation only. No ABI or release inputs. P1 admit, evidence and selection by stage. |
| Applicable Rules | RunOS guide reading set, source and media policy, execution, documentation, architecture, coding, hardware, components and performance. |
| Verification | Reuse S27 and S49, visible Vista RTM Overlay without NIC if useful, inspect local media metadata read-only and compare data paths. Check docs, links, diff and remote. |
| Expected Markers | Separate driver match, installation and traffic. Distinguish no PCI device, link down, isolated and routed networks. |
| Asset Needs | Owner media. Existing 15 GiB Vista exception continues for read-only Overlay. No guest disk writes. O floor 275 GiB. |
| Reporting Requirements | Per-stage observations, time, uncertainty, decision, unresolved cells. No synthetic throughput claims. |
| Stop Conditions | Unsafe media, low space, unknown ownership, or implementation beyond design. |
| Exit Criteria | Findings for S1, reproducible family matrix for S2, ranked architecture and acceptance plan for S3. Keep T open. |
| Original Owner Request | 深入调研无网卡方案和各版本 Windows 原生网卡驱动覆盖，兼顾免驱、兼容性和性能，完成选型和架构设计后汇报。 |
| Similar-Issue Sweep | Legacy bus, disconnected adapters, multi-NIC routing, reset, service and shutdown effects. |

S1 closed on [zero-adapter evidence](M2-T37-network.md#s1-zero-adapters). Continue S2 driver inventory.

S2 closed on [driver matrix](M2-T37-network.md#s2-driver-matrix). Continue S3 architecture.

S3 closed on [network selection](M2-T37-network.md#s3-selection-and-architecture). Owner later approved S4–S9. See closure above.

## S10 persistent adapter

Corrective P1 840572de3c. Owner authorized one serial Direct boot per
installed disk, no backup. Used S9 release 3808e3030ee95f5b12610bd9c439a51bd74c8c5eb1823fa85fb6b17519822dbb
with isolated networking. Vista reported successful IBM 10/100 EtherJet
PCI Adapter installation. SP2 and XP reported that inbox name and DHCP
10.0.2.15. All closed normally through X with process status zero.
No installer media, DOS or product INI changes.

### Cold timings

Same binary, visible serial Overlay with one NAT adapter, no test floppy,
host GRMSXVOL_CN_DVD present. QPC seconds from CreateProcess to first
taskbar, visible Start in response to Ctrl+Esc, and X after 20 seconds
from taskbar. Inspected actual menu frames. Exit column measures X to
process exit, status zero throughout. One validated sample per OS.

| Guest | Taskbar | Start | X | Exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2000 SP2 PCscsi | 21.543 | 21.639 | 41.543 | 0.353 | 41.896 |
| XP SP3 PCscsi | 17.957 | 18.115 | 37.962 | 4.237 | 42.199 |
| Vista RTM LSI | 19.396 | 19.687 | 39.404 | 5.352 | 44.756 |

First Vista bar 20.678, X 40.707, exit 6.048. The detector caught
wallpaper at 20.775. Rejected that Start value and required the light
menu panel for the replacement observation. Relative to T36 S49 with
DVD, XP and Vista Start were 4.044 and 2.001 s slower and exit was
0.790 and 0.319 s faster. Different guest state, NIC and network path,
no paired control or performance attribution. SP2 short exit agrees
with the previous guest shutdown investigation.

### Network and persistence

Separate Overlay boots with the S9 test floppy method and an additional
Winsock IPv4 lookup for example.com. Single NAT, DHCP .15, gateway .2
and DNS .3 on 10.0.2.0/24. Vista showed the assigned address via ISATAP.
Windows reports the IBM name for the emulated Intel function. Host
observed 300 requests and three full sends. Each guest verified all 100
UDP counters and all 4194304 TCP bytes and resolved the name. Local
payload rate only. Guest milliseconds are coarse. Vista disk hashing
overlapped part of the SP2 network session. No WAN throughput claim.

| Guest | UDP ms | TCP ms | TCP MiB/s | DNS ms |
| --- | ---: | ---: | ---: | ---: |
| 2000 | 751 | 151 | 26.49 | 60 |
| XP | 811 | 121 | 33.06 | 40 |
| Vista | 734 | 125 | 32.00 | 47 |

Direct shutdown and post-Overlay SHA-256 matched per guest.

| Disk | Before Direct (prefix) | After Direct and Overlay |
| --- | --- | --- |
| 2000 | f71302df49f1 | d056cf0e27f6f81f4406b0b9648c44df69ec66834a5751a1ae069d497c78876d |
| XP | 2d8b9b0139d8 | 97514990acf29c5f1cf11881c67e51df0fef0142c9fca47c96664335f6b9cdb7 |
| Vista | 9cf3c18b3bd6 | 90640571d90499f0f35f4cc00530ef833ef66b9309854039e89b759e3d5162d5 |

### S10 closure

P2 1ba947df50 refreshes the exact SP2 test digest. Windows RunOS Large
run-0b043a92-3225-4cdf-bd20-4a69d25c5bfd passed 30/30, 21 integrations
included. Wall 49.749 s, build 6.972, tests 29.058, publication 0.023.
Published 45a31823511a9816a1b890c8a11352ae8b6990e317c6513c2d2d5bcd83512c8f.
Only seven bytes differ from the manually measured release, confined to
PE timestamp, checksum and Built on text. Both 859851 bytes. S9 review
stands, zero production line, API or complexity delta. One fixture literal
replaced with no duplicate tests or change to hash enforcement.
All processes exited, owned slot empty, six disks, O free 280.87 GiB.
S10 and T37 closed. Remaining scope in [TODO](../states/TODO.md).

### S10 admission

### M2 T37 S10 Persist the native adapter

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after 0688ce2f9d, latest numeric T, no successor admitted. |
| Admission And Approval | Owner requests Direct native binding on all three installed disks without backup. |
| Objective | Eliminate repeated PnP on disposable boots. Verify persistent drivers, NAT, cold Start and normal X exit. |
| Non-goals | No service tuning, production changes, setup disk edits or host attachments. |
| Reference Baseline | [S9 delivery](../history/M2-T37-network.md#t37-closure) and preview 3808e303. |
| Candidate Proposal | [Network](../proposals/m2-network.md). |
| Files And ABI Surface | Local disks, SP2 fixture digest and evidence only. No ABI change. P1 admit, P2 proof and input, P3 closure. |
| Applicable Rules | RunOS reading set, source policy, execution, architecture, performance and eight review gates. |
| Verification | Serial Direct and Overlay, hashes, affected RunOS delivery and actual remote. |
| Expected Markers | Intel identity, DHCP, host traffic, taskbar, Start, normal power off. |
| Asset Needs | Authorized three installed samples, six disks unchanged in count, 275 GiB floor. |
| Reporting Requirements | Record timing boundaries, hashes, failures, performance and size. |
| Stop Conditions | Wrong disk, unsafe space, write error or competing process. |
| Exit Criteria | Three persistent bindings, cold networking and timing evidence. |
| Original Owner Request | Direct 安装持久化，不备份，Overlay 复核联网和开关机。 |
| Similar-Issue Sweep | Guest setup and optical media state, rejected leases and stale test digest. |
