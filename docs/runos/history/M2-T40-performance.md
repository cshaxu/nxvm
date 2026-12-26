# M2 T40 Windows 7 performance

## S1 Single-VP attribution

P1 495c15ba59 after T39 S4 P3 3d2206b104. Reused the 20 GiB T39 S3
installed disk in Overlay, visible desktop, 1 GiB, one VP, LSI, USB,
optical, floppy then disk boot order, no host optical device or floppy.
One Intel NIC in NAT mode. RunVBE and RunGuest at 664x521, RunCOM.
No guest settings changed. T615 preview SHA-256
e26220b324a6334ce081ea8e4d51ae7ffbfc453d8ca91c6a7ff92c96f0f62127.
No historical rerun. Host load uncontrolled, 13.78 GiB free RAM during
preparation. Process IO includes host file reads. Sampling by PrintWindow
about every 108 ms, with longer intervals when posting keys.
Cumulative process CPU in seconds, QPC wall from launch.

| Observation | Wall | CPU | Process bytes read |
| --- | ---: | ---: | ---: |
| First captured window | 2.766 | 0.891 | 4332681 |
| Read plateau begins | 8.915 | 6.453 | 440493253 |
| Last identical sample | 12.693 | 10.234 | 440493253 |
| Logo after window gap | 14.936 | 12.500 | 445228229 |
| Welcome | 17.120 | 14.703 | 480711877 |
| Taskbar | 21.571 | 18.953 | 506201285 |
| Start visible | 22.235 | 19.625 | 507151557 |
| Just before X | 41.655 | 24.188 | 525640901 |
| Process signaled | 52.734 | 27.906 | - |

Start sent at 22.005 s. First visible frame within 230 ms including
key sequencing and sampling. Thumbnail review confirmed it before
the detector retried at 24.073. Dismissal and desktop verified.
X to exit 11.079 s after 20.085 s dwell. The observer did not read
the process exit code on this sample. Compared with T39 S3 the bar
was 1.722 s later, Start 1.087 s later and exit 0.433 s shorter.
Different observer and pre-window delay preclude a regression claim.
The 3.778 s read plateau consumed 3.781 CPU seconds. Do not call
that disk wait or assume that all CPU time is removable.

### Guest and WHP cross-checks

A separate release Overlay reported Windows Diagnostics-Performance
event 100 at 07:27:04, boot start 23:25:21 UTC, system instance 3.
Main path 12.953 s, post boot 12.700 s. OS loader 1.482 s, driver
initialization 1.890 s, devices 2.620 s, prefetch 312430592 bytes in
1.962 s, system PnP 1.868 s, Explorer 2.553 s. These overlap and
use Windows time origins. Do not subtract them from the release run.
Normal user event access failed. Read the channel in the elevated
guest console. No ecache Parameters key found. Prefetcher and
Superfetch values both 3. WMI confirmed one logical processor.

The old shutdown record described an earlier session. After restarting
in that same Overlay, waited for the new event pair at 07:30:15.
Event 200 (shutdown start 23:28:25 UTC) recorded 9.954 s incl. 7.795 s
user session. Event 201 attributed 6.828 s to taskhost.exe version
6.1.7600.16385, including 5.328 s degradation. These intervals nest.
Afterwards a separate settled X showed Task Host Window at +5.75 s,
exit zero at +10.483 s. The timed sample showed a blocking program
from 46.952 to 48.248 s, not legible at thumbnail size. The
[Microsoft Task Host advisory](https://support.microsoft.com/en-gb/topic/there-is-a-delay-when-you-shut-down-restart-or-log-off-a-computer-that-is-running-windows-7-or-windows-server-2008-r2-2c3fa06c-a9a9-5d09-605a-0cca6cdecd5b)
describes a matching message-processing symptom. No proof of the
specific defect or blocking subtask. No forced exit or system update.

A privately linked WHP observer reproduced the read plateau at
7.775 to 11.614 s after launch. From first VP entry +7.0357 to
+10.5707 s, calls consumed 3.3909 of 3.5350 s, TotalRuntime delta
3.2935 s, HypervisorRuntime 0.0338 s and I/O intercept time 0.0054 s.
848 returns included 620 cancellations and 227 port exits. No new
memory exits, sampled IDE or PCI port counts. These counters overlap.
This is predominantly in-VP work, not a reason to widen DMA batches.
Diagnostic taskbar 19.299 s, X 39.300 s, exit zero 50.431 s.

A second diagnostic recorded the in-memory module name for the
current instruction at roughly 250 ms intervals without updating
guest page bits. At +7.7845 through +11.5729 s from first VP entry,
14 of 16 samples fell in rdyboost.pdb (base 88208000), one each in
halmacpi.pdb and ntkrpamp.pdb. Process reads remained at 440520183
bytes from launch +8.5665 to +12.5675 s. These clocks have different
origins. Sample share is not a duration estimate or a compression
proof. Select boot caching for the next Overlay experiment. Retain
the earlier I/O-heavy interval for WHP and IDE review. Attribute
shutdown to Task Host at process level only.

No production or test edits, release refresh, disk writes to the base
image or claims of product improvement. The temporary slot belonged
to RunOS under build/current/runos/t40/slot-0. No concurrent release
tests. Retain the technical baseline from T615 for this record change.
Module diagnostic taskbar 20.991 s and exit zero 52.121 s.
Slot verified empty. S1 complete.

### M2 T40 S1 Windows 7 performance attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | New T40 S1 after T39 S4 P3 3d2206b104. |
| Admission And Approval | Owner accepts the proposed Windows 7 performance task after T39. P1 admit, P2 evidence. |
| Objective | Trace boot and shutdown, distinguish CPU, device and guest waits. |
| Non-goals | No changes to installed guests, SMP, display stack, activation or timing policy. |
| Reference Baseline | [T39 S3](../history/M2-T39-win7.md#s3-installed-baseline). |
| Candidate Proposal | [Performance](M2-T40-performance-proposal.md). |
| Files And ABI Surface | RunOS records and temporary diagnostics only. No public changes. |
| Applicable Rules | RunOS reading set, execution, source policy, documentation, performance and cleanup. |
| Verification | Visible release, measured Start and X, separate guest diagnostics, document checks and remote. |
| Expected Markers | Process-relative timings, working input, exit zero and ranked costs with confidence. |
| Asset Needs | Win7 RTM x86 installed image in Overlay, LSI, one VP and NAT, no optical or floppy. |
| Reporting Requirements | Retain misses, distinguish overlaps, driver identity and workload. |
| Stop Conditions | Media conflict, unknown ownership, O below 275 GiB. |
| Exit Criteria | Trace measured intervals, mark unknowns and select the next intervention from evidence. |
| Original Owner Request | 好 继续 |
| Similar-Issue Sweep | Review Vista and XP analogues without changing either. |

## S2 Volatile boot-cache selection

P1 8b07342f6b. Private diagnostic linked from the RunOS graph, same
disk, hardware, NAT and boot configuration as S1. No installed change.
Runtime and map samples are diagnostics. Session restart times start
with Enter on the guest restart command, not process creation. The
last captured window before reset is an approximation. Do not
subtract these from cold boot measurements.

### EnablePrefetcher

The Parameters key under rdyboost had only ReadyBootPlanAge among
DWORDs. Changed the existing EnablePrefetcher from 3 to 1 and read
it back. Left EnableSuperfetch at 3. Restart. The final old window
at 12.096 s disappeared at 12.187 s. New taskbar 27.314 s, Start
input 27.756 s and visible menu 27.978 s. Process reads at the first
missing frame and taskbar were 706556308 and 1082892692 bytes.
The original startup had 18 rdyboost observations. The extended
watch after starting the shutdown had 17. Sampling spans differ.
The hotspot remains. X sent 47.411 s, exit zero at 59.028 s,
11.616 s for shutdown. Discarded the change at exit.

### UseReadyBoot

Fresh Overlay with original prefetch settings. Tested only the
Vista-style DWORD UseReadyBoot set to 0 under rdyboost Parameters.
Read it back before restart. This value was absent on the disk.
Writing it does not imply the driver supports it. Old window present
15.102 s, missing 15.203 s, taskbar 31.450 s, input 31.886 s and
verified Start 32.131 s. Process reads 639673138 and 1015699250
bytes at window loss and taskbar. Original startup sampled rdyboost
16 times, extended watch 14 times after restarting. The same image
offset range remained active. No evidence to recommend either setting.
X at 51.513 s and exit zero at 63.047 s, 11.534 s shutdown.

S2 complete. No product changes or measured gain. Discarded both
trials and verified the temporary slot empty. Keep the installed
configuration. T40 remains open on prefetch and actual I/O cost,
user-session shutdown, interactive response and final qualification.
Neither reboot result substitutes for the S1 cold observation.

### M2 T40 S2 Windows 7 ReadyBoot

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S1 attribution](../history/M2-T40-performance.md#s1-single-vp-attribution). |
| Admission And Approval | Owner accepts the proposed Windows 7 performance task after T39. P1 admit, P2 evidence. |
| Objective | Test cache cost in disposable Overlay. Preserve normal boot and services. |
| Non-goals | No persistent changes to installed guests, SMP, display stack, activation or timing policy. |
| Reference Baseline | [T39 S3](../history/M2-T39-win7.md#s3-installed-baseline). |
| Candidate Proposal | [Performance](M2-T40-performance-proposal.md). |
| Files And ABI Surface | RunOS records, temporary diagnostics only. RunOS owns build/current/runos/t40/slot-0, 128 MiB, 10 min per trial, stop on 120 s stall, clear after use. No public changes. |
| Applicable Rules | RunOS reading set, execution, source policy, documentation, performance and cleanup. |
| Verification | Separate restart from cold launch, measure boot, input and shutdown, document checks and remote. |
| Expected Markers | Process-relative timings, working input, exit zero and ranked costs with confidence. |
| Asset Needs | Win7 RTM x86 installed image in Overlay, LSI, one VP and NAT, no optical or floppy. |
| Reporting Requirements | Retain misses, distinguish overlaps, driver identity and workload. |
| Stop Conditions | Media conflict, unknown ownership, O below 275 GiB. |
| Exit Criteria | Determine whether a guest-only option warrants cold validation. Distinguish product costs. |
| Original Owner Request | 好 继续 |
| Similar-Issue Sweep | Review Vista and XP analogues without changing either. |

## S3 Windows 7 SP1 in-place servicing

P1 a9ef1508f4 after S2 P2 5a1bb03286. The owner authorized an in-place
Direct update of the installed Windows 7 Ultimate x86 disk only. Previous
RTM acceptance stands. The product, HAL selection, service policy, drivers
and preview were not manually retuned. No reinstall, backup, activation
or change to the user's INI. Use the serviced installation for later
measurements. This is a guest baseline change, not an emulator speedup.

### Servicing

Used the x86 [Microsoft Update Catalog package](https://www.catalog.update.microsoft.com/Search.aspx?q=KB976932)
and its [servicing update](https://www.catalog.update.microsoft.com/Search.aspx?q=KB2533552).
Both SHA-1 values matched the catalog download names. SHA-256 of both
packages matched on readback through the Windows optical device.

| Input | Bytes | SHA-256 |
| --- | ---: | --- |
| KB2533552 x86 | 4266799 | 8e10ad0aa6096fefd18d385ec7bff399a197ca87257fe5c87c68fd6f80ea1138 |
| KB976932 x86 | 563934504 | e5449839955a22fc4dd596291aff1433b998f9797e1c784232226aba1f8abd97 |
| RTM win7.vhd | 21474836992 | 013a9ad4a6bc8c974b7f6e7b7376efcbd56ff641dba2bfe665dc09d8191c47db |
| SP1 win7.vhd | 21474836992 | 7e589502ed55067b21aa468f5c059b3674b99e78726432d060d13b329e4791d5 |

Visible desktop, isolated NIC. Guest free space 14520561664 bytes.
WUSA completed KB2533552 without requesting a restart. The completion
dialog retained focus. A focus change briefly opened the browser offline.
Closed it. Ran the Microsoft-verified service pack in the guest with
automatic restart. Released the read-only disc during configuration
after installer exit. Windows reported SP1 installed after restart.
A capture missed a window transition. The Direct process exited zero.
Checked winver after a separate cold start, Ultimate 6.1 build 7601 SP1.

### Cold observation

Same T615 release SHA-256 as S1. Overlay, no mounted optical device
or floppy, single VP, 1 GiB, Intel NAT, LSI, normal graphics and
664x521 adaptive desktop. Host available RAM 13.73 GiB at launch.
Uncontrolled host load. Roughly 110 ms visible-window sampling,
including a gap before the desktop. CPU and file reads are cumulative
process counters. Times start immediately before process creation.

| Observation | Wall s | CPU s | Process bytes read |
| --- | ---: | ---: | ---: |
| First captured window | 1.709 | 0.828 | 2169993 |
| Start of long read plateau | 7.921 | 6.594 | 386098373 |
| Last identical sample | 11.447 | 10.094 | 386098373 |
| Logo sampled | 14.750 | 13.453 | 416482501 |
| Welcome sampled | 17.168 | 15.859 | 455144645 |
| Taskbar | 21.013 | 19.500 | 478315717 |
| Start visible | 21.676 | 19.797 | 478545093 |
| Just before X | 41.116 | 24.063 | 496317637 |
| Process signaled | 44.501 | 25.609 | - |

Ctrl+Esc at 21.460 s. Thumbnail confirmed Start within 216 ms including
key delivery and sampling. Sent X at 41.122 s after 20.109 s taskbar
dwell. Exit zero after 3.380 s. Against the historical S1 observation
the menu was 0.559 s earlier and shutdown 7.699 s shorter. This single
sample no longer shows the old long Task Host delay. No per-service or
specific fix attribution from this comparison. Startup still misses
ten seconds by 11.676 s. First window arrived 1.057 s earlier but
window-to-menu took 0.498 s longer. CPU to Start increased about
0.172 s. The plateau still occupied 3.526 wall and 3.500 CPU seconds.
Do not extrapolate a repeatable startup improvement or call it I/O wait.

Separate untimed Overlay for functional checks. WMI returned no PnP
entities with nonzero or null problem codes. E100B, usbser COM3 and
RunVBE each reported zero. COM3 status responded. NAT obtained
10.0.2.15 and gateway 10.0.2.2. Both ordinary and TCP DNS lookups
of example.com succeeded. WMI display properties were empty. The
Windows resolution panel verified RunVBE 1280x649 maximized and
664x521 restored. Both Overlay processes exited zero. Verified identical
installed SHA-256 before the first and after the second Overlay.

### Disposition

The first downloads and temporary optical image used the host system
temporary directory. The owner required Z-only storage during servicing.
Deleted both downloads and, after releasing the optical handle, the
image and directory. Verified absence. Switched subsequent captures,
test package and timing data to the designated media volume. Deleted
the owned temporary slot there, leaving only seven authorized disks.
Build slot verified empty. Final O free 276.47 GiB.
[Media policy](../etc/operations/policy/source-policy.md) now requires
Z-only storage for both Vista and Windows 7. No binary committed.

S3 complete with this evidence and documentation delivery. Production
and test LOC deltas zero. Reused preview, no compile, link or release
changes. T40 remains open for startup costs and final qualification.

### M2 T40 S3 Windows 7 SP1 in-place update

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S2](../history/M2-T40-performance.md#s2-volatile-boot-cache-selection). |
| Admission And Approval | Owner authorized Direct servicing of the installed Windows 7 disk. P1 admit, P2 record results. |
| Objective | Apply Microsoft x86 SP1 and verify persistence, desktop, networking and shutdown. |
| Non-goals | No reinstall, other guest changes, activation, service tuning, SMP or product changes. |
| Reference Baseline | T39 installed RTM and [T40 measurements](../history/M2-T40-performance.md). |
| Candidate Proposal | [Performance](M2-T40-performance-proposal.md). |
| Files And ABI Surface | RunOS docs and local guest only. No ABI change. RunOS owns build/current/runos/t40/slot-0 for temporary probes and preview, 64 MiB, plus disposable external update media up to 1.2 GiB outside the repository. Clean after use. |
| Applicable Rules | RunOS reading set, execution, source policy, documentation, performance and cleanup. |
| Verification | Check Microsoft packages, guest disk, build, drivers, mode change, NAT, timing, clean shutdown, before/after digest, docs and remote. |
| Expected Markers | Windows 7 Ultimate x86 7601, interactive Start, zero device errors and normal exit. |
| Asset Needs | Sole win7.vhd, Direct offline servicing then Overlay with LSI, one VP, one NAT adapter, no DVD or floppy. |
| Reporting Requirements | Separate SP1 guest results from emulator changes and cold start from restarts. Preserve RTM results. |
| Stop Conditions | Wrong media, unsafe space or servicing error. Maintain 275 GiB free on O. Investigate stalled progress without interrupting servicing. |
| Exit Criteria | Verify persistent SP1 by cold boot, account for misses and release media. |
| Original Owner Request | 好 你给我direct升级 |
| Similar-Issue Sweep | Check the previously observed Task Host delay and startup read plateau on the updated image. |

## S4 SP1 startup attribution

P1 136d270500. Diagnostic link from the S3 release graph with temporary
WHP, IDE and VHD counters. Same installed guest, visible 664x521 desktop,
one VP, 1 GiB, LSI, NAT, Overlay and no mounted media. QPC at 10 MHz.
Take the Start thumbnail following Ctrl+Esc as the interaction endpoint.

| Cold observation | Process time s |
| --- | ---: |
| First VP entry | 1.089 |
| LBA 0 | 1.288 |
| First IDE DMA | 4.417 |
| Taskbar | 20.823 |
| Ctrl+Esc | 21.253 |
| Visible Start | 21.485 |

CPU at Start 20.125 s, read bytes 478545093. Instrumentation and
host scheduling differ from S3. No speedup credit. In the first
20.118 s after VP entry, 172960 native returns included 150340 I/O,
20002 memory and 2505 cancellations. VP calls took 14.375 s including
guest work. WHP hypervisor runtime 1.459 s included 0.955 s I/O.
Exit completion 248 ms, flush 12 ms, successful continuation 1536 ms
(560919), unsuccessful 42 ms, probe 96 ms. Other intervals include
device service, scheduling, interrupts and time publication. Do not
add overlapping intervals.

* 4.108–8.113 s had 76243 native I/O exits, 1263 ms VP calls including
  594 ms hypervisor time, 560 ms I/O and 687 ms of separate successful
  continuation. The DMA port classifier missed the assigned C060 range.
  Use the IDE trace for actual transfers. By 11.536 s the controller
  had serviced 6855 reads of 258775040 bytes in 1280 ms, including
  1109 ms in medium fills and 42 ms in PRD work.
* 8.113–11.139 s had 2887 ms VP calls, 2826 ms runtime, 33 ms
  hypervisor, under 5 ms I/O. 53 of 55 exit samples resolved to
  rdyboost.pdb. Exit samples identify the active path without estimating
  CPU shares. ReadyBoost Operational event 1015 recorded 6842 prefetch
  reads, 258670592 bytes, 2019240 microseconds, 8556 cache hits and
  127706624 hit bytes. This matches the read burst preceding the S3
  plateau to within 104448 bytes.
* Deleted just the current BootPlan value in the disposable guest.
  After a normal restart event 1015 recorded zero prefetch and hits
  with 10460 demand reads, 190841856 bytes. No rdyboost sample
  during startup. Restart request to first window gap 5.147 s, taskbar
  17.642 s and menu 18.314 s. Across 4.828–17.872 s VP calls took
  8935 ms and successful continuation 1463 ms. Windows rebuilt the
  plan, so clearing one value is temporary. Do not treat warm restart
  as process-to-menu time.
* WinSAT formal completed in 172.63 s in the same Overlay. Reported
  203.20 MB/s sequential, 42.47 MB/s random, DiskScore 6.9 and
  assessment state 1. After restart the plan still ran. Event 1015
  showed 6599 reads, 239964160 bytes and 1737729 microseconds, with
  rdyboost samples concentrated from roughly +9.5 to +12.3 s.
  Gap at +4.557, taskbar +16.408, input +16.842. Changes in guest
  state and host speed confound these timings.

S4 attribution delivered. No product, tests, ABI, baseline or release
change. Transfer the live diagnostic Overlay, package and temporary
probes to S5 to check the cache policy on the same boot chain, then
exit, verify disk hash and delete the owned files. Existing guest data
and preview remain outside the temporary slot. Four document checks,
RunOS structure, diff and actual remote required for both deliveries.

### M2 T40 S4 SP1 startup attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S3](../history/M2-T40-performance.md#s3-windows-7-sp1-in-place-servicing). |
| Admission And Approval | Owner after a02443021f approved S4 onward through ten seconds. Reuse historical observations, no prior version or control run, one integrated acceptance after implementation. |
| Objective | Rank SP1 startup costs by stage. Distinguish actual guest execution from host I/O, WHP and device overhead. |
| Non-goals | No persistent guest edits, extra processors, alternate firmware, loss of networking, forced waits or skipped animation. |
| Reference Baseline | [SP1 cold boot](../history/M2-T40-performance.md#cold-observation), 21.676 s to visible Start, 3.380 s settled exit. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). P1 admit, P2 findings and next action. |
| Files And ABI Surface | RunOS records and transient diagnostics on the dedicated media volume in .test-t40-s4. 200 MiB, one guest at a time, 120 s boot observation, clear on exit. No ABI change. |
| Applicable Rules | Reading set, source policy, documentation, execution, performance, ownership and cleanup. No imported code. |
| Verification | Overlay, visible window, stage timings and sampled WHP counters. Distinguish restart and cold boot. Review source, hash, docs, diff and remote. |
| Expected Markers | Active modules, wall, CPU, read and exit contributions, desktop input and clean power off. |
| Asset Needs | Serviced Windows 7 Ultimate x86, one VP, 1 GiB, LSI, one NAT adapter, no mounted media. |
| Reporting Requirements | Identify measured and inferred costs, contention, reversible options, evidence gaps and next step. |
| Stop Conditions | Wrong media, ownership conflict, O space approaching 275 GiB, stalled guest, or unsafe persistent change. |
| Exit Criteria | Identify measurable candidates without attributing all VP time to exits, preserve the released preview. |
| Original Owner Request | 好 按照你的建议 自行设定目标连续执行到10秒开机 |
| Similar-Issue Sweep | Check earlier ReadyBoot, PCI, IDE, timer and desktop investigations against this guest. |

## S5 Windows 7 boot cache

S5 P1 20d595d418. S4 guest exited normally after the command line
was misquoted and the old desktop received an input during recovery.
Two invalid attempts lacked any restart. Excluded both. Require actual
window loss before accepting a restart. S5 fresh Overlay from the same
installed disk, no WinSAT changes inherited. Temporary instrumentation
extended to startup markers, GPA refresh and bus master ports C060–C06F.

| SP1 cold observation | Time since process creation (s) |
| --- | ---: |
| Product main | 0.374 |
| Machine create | 0.378 |
| Create partition | 0.398 |
| First VP | 0.574 |
| First disk I/O | 0.792 |
| First DMA | 3.785 |
| Bar | 18.581 |
| Send | 19.025 |
| Menu frame | 19.348 |

17 mapping refreshes through 22 s, 266 ms total including 95 ms
scanning and 134 ms initial populate. From 3.586–7.086, 76091
native I/O, including 47643 bus master and 27142 task file. VP
1529 ms, hypervisor 659 ms including I/O 623 ms, successful
continuation 781 ms. Same 6855 reads, 258775040 bytes, 11776
fills including PIO, 409 ms service including 222 ms fills and
44 ms PRD. The S4 1280 ms service time did not reproduce. The
speed difference predates any policy change.

In-guest trials, same Windows process with normal guest restarts.
From the restart command to the first window gap and to the first
visible Start thumbnail respectively. A gap is observable, not a new
process boundary. At the initial Ctrl+Esc the first sample showed only
a raised Start button at 19.240 s. Used the next visible menu instead.

| Settings | First gap | Taskbar | Start | Gap to menu |
| --- | ---: | ---: | ---: | ---: |
| EnableSuperfetch 1, existing plan | 5.543 | 23.376 | 24.022 | 18.479 |
| Same, removed BootPlan | 5.498 | 18.265 | 18.960 | 13.462 |
| Both prefetch values 1, removed BootPlan | 6.375 | 17.926 | 18.601 | 12.226 |

First restart still showed concentrated rdyboost activity 11.580–15.254 s.
On the second, no such samples. Event 1015 recorded 10477 demand reads
and 189230080 bytes, zero prefetch and hits. SysMain remained running.
A new plan appeared again after login. For the third restart also set
EnablePrefetcher to 1, keeping application prefetch. No rdyboost samples
to Start. Different host load and evolving guest state preclude credit
for a specific delta between restarts.

Both values at 1 still produced a plan at 09:01:01 after event
1015 recorded zero prefetch and 193266176 demand bytes. Restored
both to 3 in Overlay, temporarily set only ReadyBoot Autologger
Start to zero and deleted the old plan once more for diagnosis.
9.514 s gap, 21.224 s taskbar, 21.906 s menu, 12.391 s gap to
menu. No rdyboost plateau, 8541 DMA reads across sampled buckets,
291 ms IDE service. Still a new plan at 09:04:05. SysMain running.
These trials rule out relying on any of these settings to prevent
relearning. All policy changes discarded on normal Overlay exit.

Event 1015 on that third restart recorded zero prefetched bytes
and 193266176 demand bytes. No service shutdown or permanent
setting change. The diagnostic trial left the S3 SHA-256 unchanged.
Direct authorization then limited the installed disk edit to clearing
the one BootPlan value after checking that Windows finished learning.
No backup or other guest edits. Launched the unchanged T615 preview
using a temporary INI on the guest media volume. Direct taskbar 23.526,
Ctrl+Esc 23.946, Start 24.144 s. This maintenance session used the
original plan. SysMain running, LastBootPlanUserTime 09:08:31, checked
the exact key and confirmed deletion once, queried absent and closed
the window. Process exit zero. Only the private test INI was returned
to Overlay. New Windows 7 SP1 SHA-256
672d81ae98ed72961db682e9de284384e18222ecf630194b11ec528e799058e3.
Following Direct activity can generate a new plan. This optimization
belongs to the prepared image and lasts across Overlay cold launches
from this state only. It changes no emulator behaviour.

### Release check after the one-time change

Unmodified S3 preview and one VP configuration, 11.11 GiB free at
launch, QPC from process creation. Host busy around 24% before and
32% sampled during startup. Normal visible desktop, no isolation.
No additional warmup or control. Timings include sampling error.

| Sample | Wall s | CPU s | Process bytes read |
| --- | ---: | ---: | ---: |
| First window | 1.710 | 1.016 | 4377719 |
| Animated logo | 7.527 | 6.750 | 129148083 |
| Welcome sampled | 12.328 | 11.375 | 265585843 |
| Taskbar | 15.167 | - | - |
| Ctrl+Esc | 15.614 | - | - |
| Visible menu | 15.925 | 14.953 | 341250227 |
| Before X | 35.228 | 18.484 | 382410931 |
| Exit zero | 39.415 | 20.891 | - |

Frame 130 at 15.811 still lacked a menu. Frame 131 confirmed both
panes, response bounded by 311 ms including input and sampling.
At a 20.067 s dwell X at 35.234 to exit took 4.182 s, 0.802 s
slower than the S3 sample. Track shutdown under comparable load.
Menu improved by 5.751 s (26.5%), CPU by 4.844 s and process reads by
137294866 bytes against S3. No claim for a specific share beyond
the measured plateau. Normal guest state also advanced during Direct.
Still 5.925 s over target. Hash before and after Overlay matched.

No repository source, test or ABI change. No new preview. Removed
the temporary guest slot after both processes exited. Seven disks
retained. O free 276.19 GiB. Hand off loader, device, execution and
desktop work to the next stage. S5 closed with this record, T40 open.

### M2 T40 S5 Windows 7 boot cache

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S4](../history/M2-T40-performance.md#s4-sp1-startup-attribution). |
| Admission And Approval | Owner after a02443021f approved S4 onward through ten seconds. Reuse historical observations, no prior version or control run, one integrated acceptance after implementation. |
| Objective | Validate boot-only prefetch control across restarts. Preserve application prefetch and running services. |
| Non-goals | No persistent guest edits without further authorization, extra processors, alternate firmware, loss of networking, forced waits or skipped animation. |
| Reference Baseline | [SP1 cold boot](../history/M2-T40-performance.md#cold-observation), 21.676 s to visible Start, 3.380 s settled exit. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). P1 admit, P2 measured policy decision and handoff. |
| Files And ABI Surface | RunOS records and transient diagnostics on the dedicated media volume in .test-t40-s4. 200 MiB, one guest at a time, 120 s boot observation, inherited from S4, verify hash and clear on exit. No ABI change. |
| Applicable Rules | Reading set, source policy, documentation, execution, performance, ownership and cleanup. No imported code. |
| Verification | Overlay, visible window, stage timings and sampled WHP counters. Distinguish restart and cold boot. Review source, hash, docs, diff and remote. |
| Expected Markers | Event 1015, BootPlan persistence, startup cost, input and clean power off. |
| Asset Needs | Serviced Windows 7 Ultimate x86, one VP, 1 GiB, LSI, one NAT adapter, no mounted media. |
| Reporting Requirements | Identify measured and inferred costs, contention, reversible options, evidence gaps and next step. |
| Stop Conditions | Wrong media, ownership conflict, O space approaching 275 GiB, stalled guest, or unsafe persistent change. |
| Exit Criteria | Prove whether the guest can avoid redundant boot prefetch. Separate diagnostic results from any persistent qualification. |
| Original Owner Request | 好 按照你的建议 自行设定目标连续执行到10秒开机 |
| Similar-Issue Sweep | Check earlier ReadyBoot, PCI, IDE, timer and desktop investigations against this guest. |

## S6 Device and VP service

S6 P1 523fb3425e. Same installed disk and protocol as S5. After
the one-time cleanup all boots use Overlay. Measurements from private
diagnostic executables are separate from the official preview.
Times in seconds from just before CreateProcess. QPC 10 MHz.

Initial cost trace. Product main 0.797, Machine create 0.802,
partition 1.300, first VP 1.570, first LBA 1.821 and first DMA
5.016. Taskbar 13.858, Ctrl+Esc 14.307, button only at 14.524,
visible menu 14.635. X 33.947, exit 37.891, code zero. Not a
release improvement. 17 mapping refreshes through +22 s, 355.3 ms
including 234.3 ms population and 90.3 ms scanning.

| Cumulative interval | ms | Relation |
| --- | ---: | --- |
| Machine calls through 14.426 (10660) | 11712 | Owner thread |
| Timer arm and drain | 57 | Separate from Machine |
| Settle, network, IDE, USB, frame | 13, 33, 1080, 11, 211 | Separate from Machine |
| Partition time resume and suspend | 412 | Inside Machine |
| Time publication | 447 | Inside Machine, 344 ms early |
| WHP run through 14.597 | 8397 | Includes guest instructions and waiting |
| WHP runtime, hypervisor, I/O | 7577, 1131, 713 | Overlapping counters |
| Continuation hits and misses | 1285, 33 | Outside VP, inside Machine |
| Address translations (93191) | 527 | Nested in continuation |
| Complete, flush and diagnostic sampling | 228, 9, 55 | Inside Machine |

Storage through 14.198. 8418 DMA reads, 146573824 bytes. 181 writes.
1054 ms service includes 31 ms PRD and 939 ms fills. 388464 sectors
read including PIO, 10146 fills fetched 649344 sectors. Time varies
substantially with host conditions. The 474751 completed continuations
by 4.573 s include sequences starting at firmware task file access.
They are not all reads of a single port.

### S6 Results and limits

A 256 KiB aligned check uses the first page loan and the established
whole-span RAM, mask, alias, provider, parity and write tests. Otherwise
walk one page. No retained pointers or new revision state. Tests cover
first loan, six runs, partial pages, observers and changing the mask.
Scan time across 17 refreshes dropped to 5.869, 4.221 and 4.046 ms
on the next three observations. Do not credit population to this change.
The three scans of the new implementation cost 93–96% less.

The first trace of disk addresses reached a visible menu at 19.004 s,
18.172 CPU seconds. Bar 18.220, input 18.668, X 38.324, exit 42.398.
Host busy sampled 98% after the menu. Kept for request analysis only.
Through 18.920 s, 378932 read sectors including PIO, 9736 window
fills, 623104 sectors requested from the medium. Replaying the same
ordered accesses with 8-sector windows would need 48518 fills, while
32 sectors would need 15070. Starting small then growing on sequential
reads gave 13073. Even 32 recent windows would still need 8684.
No simulated time saving or new cache. Retain the current window.

Real-mode grant trace. A 3F6h origin executed 452854 further
transfers over 9533 grants, 6187 reached the old 63-transfer cap.
Some were IDE status, data and timer operations. 102185 REP word input
calls, zero PAE walks in the real-mode path. No claim based on the
raw real-mode step field, which is not reset on grant entry. First
VP 1.249, bar 15.215, input 15.666, visible Start 15.981 at 15.063
CPU seconds. Guest inspection after the menu, normal exit 195.107.
Win7 reported pciide and atapi running, intelide stopped, DHCP
10.0.2.15 gateway 10.0.2.2. Event 100 instance 5 gave loader 2169,
main 8095, driver init 3759, system PnP 3741, SMSS 1183, critical
services 1022, Explorer 1055, post boot 13400 ms. Zero prefetched
bytes. Overlapping guest counters with different endpoints from QPC.
No matching event 1xx naming a slow device on this boot.

For conventional real-mode DX streams use the existing scalar budget,
1023 at most. Machine still owns every transfer, deadline, event and
interrupt check. No opcode, port or firmware special case. Remain
bounded on status loops. The test checks deferred register publication,
one completion per access and final cursor. Also applies to other
eligible WHP users. Keep the existing SMI and timed-poll exclusions.

Result, same firmware and disk. 3365 grants at 3F6h, none capped.
6168 fewer native origins and 6168 more software transfers (459022).
Same 102185 REP calls. 660.6 to 638.8 ms for the continuation work
from that origin. Full-lifetime totals for these firmware observations.
Host busy 24% before launch. Main 0.824, partition 0.846, first VP
1.175, bar 14.920, input 15.351, Start 15.562 at 15.078 CPU seconds,
X 34.952, exit 39.022. IDE service to 15.544 cost 380 ms versus
1272 in the preceding instrumented sample. Do not attribute end-to-end
changes to the grant limit alone. Gap 5.562 s in this diagnostic.
Overlay SHA-256 matched S5. Unchanged published EXE. No additional
persistent guest edit. All four observations exited normally.

Independent read-only review of Base routing and WHP grant semantics.
RunOS App code delta zero. Shared C lines before the joint gate
+12/-2 production, +67/-1 tests, excluding Manifests. Test and
release obligations carried into the single integrated acceptance.
After an external space fluctuation to 274.77 GiB, paused repository
writes until space recovered. Reclaimed 834 spent release staging
links in successful runs older than a day through clear_build. Verified
journal digests and reachable Git objects, excluded live receivers.
Preserved receipts and caches. O free 277.12 GiB on completion.
All private diagnostics removed after the owner processes exited.

## S7 Fixed VHD identification

Private link includes S6 and per-disk ATA nominal rotation reporting.
The fixed virtual disk has no mechanical head. Pass that property from
the RunOS provider through the board to the ATA task file. No change
to unrelated drives, no benchmarking override or TRIM capability.
Word 217 is independent of DMA, LBA and negotiated transfer mode.
Exercise both states with DMA plus existing PIO cases. Direct uses the
existing disposable extended-address firmware path. Overlay uses a
read-only in-guest query and a disposable test disk for reset and power.

Two Overlay diagnostics with a temporary probe floppy. First menu
16.030 s. The first probe returned 6. WMI's 41929650 CHS sectors
are not the raw device length. Exited at 73.307 s. The revised probe
checked the running guest system volume, storage length, seek penalty
and ATA pass-through separately. System extent on disk zero, length
20971520 KiB, ATA sectors 41943040. Word 217 was 1, 169 and TRIM bit
zero. Seek descriptor version and size both 12, IncursSeekPenalty false.
Boot's taskbar at 11.999, Ctrl+Esc 12.420, Start 12.616 at 12.359
CPU seconds, 344859113 process read bytes. Normal exit 298.515 s
after inspection. No elapsed-time credit for these two probes.

The Win7 scheduled defrag selection listed no eligible volumes while
the main view contained the system and reserved volumes plus A.
No change to the schedule. DiskScore zero. Event 100 instance 5,
loader 1246, main 7158, driver init 3172, system PnP 3152, Explorer
1118 ms. No prefetch bytes. The OS created a boot plan and Trace6.fx.
The seek descriptor and maintenance policy alone do not establish
ReadyBoot policy. Removed the kit before S8. Reuse the isolated slot
with the same candidate and the unmodified S5 disk for S8.

## S8 SP1 learning

Same private S7 link with no kit, one VP, NAT and no optical device.
No host settings, base disk edits, guest registry edits or service changes.
Cold bar 14.644, input 15.083, Start 15.496 s, CPU 15.219 s,
343310457 read bytes. The first two frames after input showed only
the button. WinSAT state 3, disk score 0. Event 1015 record 14 at
01:52:26 UTC reported 10533 demand reads, about 190 MB, zero
prefetch and zero hits. LastBootPlanUserTime 09:52:26 local and
BootPlan present before guest restart.

Normal restart within the same Overlay. From submitting restart,
window gap 5.181, bar 21.914, input 22.340, visible menu 22.530 s.
From first gap to menu 17.350 s, 18.078 CPU s and 388803584
process read bytes. Event 1015 record 16 at 01:54:11 UTC reported
10438 reads, 188297216 demand bytes, 6565 prefetch reads,
235982848 bytes, 1858595 us, 9638 hits, about 144 MB.
Hit bytes are not additional physical reads. Do not add elapsed
times or attribute the entire gap to prefetch. Word 217 together
with the seek response did not prevent consumption of this plan.

WinSAT first formal attempt failed after 8.66 s in the media phase
with 0x8007000d. No valid result or score. One malformed command
retried. No active kernel trace found on inspection. Ran formal again
without changing services or forcing an assessment value.

Second attempt 169.36 s, guest assessment state 1, DiskScore 6.8.
Sequential 189.38 and random 36.51 MB/s. SysMain running.
The automation approval service lost connectivity before the next
restart command. That guest exited normally, 678.509 s from launch.
The assessment belonged only to that Overlay. Installed hash matched
S5. Owner then authorized a released Direct login on the installed SP1
disk for normal Windows learning and formal assessment followed by
an Overlay cold check. No further deletion of a plan, manual policy,
host attachment or duplicate disk.

### S6 through S8 joint Windows qualification

Run b3ccd6bf-6b45-4b60-90a4-abf03ed67269 from 523fb3425e,
accepted base af6915e1a7. Publication d01d6dd0-55d9-48f7-bd59-a091ac09762b.
One full impacted delivery, 326.574 s. Prepare 5.278, build 225.613,
candidates 1.191, preflight 0.011, discovery 1.902, verification
2.912, publication 0.372, checkpoint 0.164, tests 86.316, finish
2.813 s. 13 configuration reuses, 665 C compilation steps, 68 static
links, 570 executable links across affected Windows trees. Include
build-only integration support. 58 executed batches, 1034 actual
(1011 units, two checks and 21 RunOS integrations). 39 equivalent
cross-width results support 1073 total, no old run substituted.
No other product integrations. No test failure. All ten pinned
trees match c7660ab136. MyNES unchanged.

| P | Scope | Pushed |
| --- | --- | --- |
| S6 P2 | Shared RAM mapping and WHP continuation | e686c80d0b |
| S7 P1 | Shared per-disk property | 46291b46de |
| S7 P2 | NXVM, My5160, My5170, MyOB300, MyPC110, 13 EXEs | bfc57c3e9e |
| S7 P3 | MyRaidenII two widths | afe6429c34 |
| S7 P4 | RunOS media, both firmware paths and WHP preview | 154490874b |

Preview 0.1.0018, 872765 bytes (+512), SHA-256
4d90830dfbebff1a325e1be0526b0d08008502aa0f8436a4764776ffb64b1bf6.
Release input and receiver verified, review and remote checked per P.
Other draft changes to proposal and queue excluded from code deliveries.

### Released learning and cold measurement

Normal desktop, existing serviced Win7 x86 SP1, one VP, 1 GiB,
664x521, LSI, NAT, no physical or virtual host optical drive,
no floppy. Same released EXE, firmware and adjacent network DLLs
on the media volume. No change to the owner's manual INI.
No old build or artificial warm-up.

* One authorized Direct login from the S5 disk. Taskbar 14.443 s,
  Ctrl+Esc 14.883, Start 15.098, CPU 14.000, read bytes 333726387.
  NAT 10.0.2.15, gateway 10.0.2.2 replied. Event 1015 at 10:12:36
  local, 10075 demand reads and 182860800 bytes. No hits or prefetch.
  New BootPlan time 10:12:37. WinSAT formal in 180.94 s, assessment
  state 1, 6.9, 206.08 MB/s sequential, 45.64 MB/s random, SysMain
  running. System assessment for learning only, concurrent Git review
  excluded from timing. No registry edits, other service settings,
  backup, reinstallation or additional plan removal. X, exit zero at
  371.845 s. Returned only the temporary INI to Overlay. SHA-256
  895b76f3fadd833ce91a8d253c8d093ceaee097fca0315f14f46ed0adc4c80f7.
* Overlay release cold launch. Pre-launch host busy 17%, free RAM
  10157809664 bytes. First window 1.422 s, 252972145 process read
  bytes by 6.787 s. Between 9.437 and 14.746, 4448256 additional
  bytes and 5.422 CPU seconds. Do not equate this with disk wait.
  Normal animation, taskbar 19.081 s, Ctrl+Esc 19.521, Start frame
  169 at 19.748 (226 ms after send including sampling), CPU 18.938,
  398826609 bytes. Dismissed. X 39.110 after 20.029 s, exit zero
  43.195, total CPU 23.469, shutdown 4.085. 29.739 to 38.451 s
  desktop CPU 0.672 s (7.71% of a core, includes background work).

### Learned-plan attribution

Another Overlay launch for the Windows events, 22% host busy,
9735499776 bytes free. Taskbar 17.636 s, Ctrl+Esc 18.058,
visible Start 18.270, CPU 18.172, process reads 403616702.
Between 6.457 and 11.905 s reads rose from 362488766 to
365638590 with 5.469 CPU seconds. Separate extended observation.
The guest still reported DiskScore 6.9, state 1, SysMain automatic
and running, and the 10:12:37 plan. At 10:22:31 LastBootPlanUserTime
advanced in the overlay. Rebooted there without changing policy.

| Windows event 100, ms | Direct 5 | Overlay 6 | Restart 7 |
| --- | ---: | ---: | ---: |
| MainPathBootTime | 8088 | 12055 | 11661 |
| OSLoaderDuration | 1447 | 1301 | 1238 |
| BootPNPInitDuration | 117 | 5044 | 5156 |
| BootDevicesInitTime | 86 | 5019 | 5133 |
| BootDriverInitTime | 3504 | 3003 | 2859 |
| BootPrefetchInitTime | 0 | 1682 | 1667 |
| SystemPNPInitDuration | 3473 | 2978 | 2837 |
| BootExplorerInitTime | 1196 | 1211 | 1050 |

Windows timings overlap and have their own start and end events.
The 4.927 s rise in BootPNP coincides with a read burst and a
CPU-heavy interval. It cannot all be attributed to device I/O.
Explorer differs by only 15 ms between the cold records.
Event 1015 at 10:22:30 shows 10577 demand reads (187016192 bytes),
9667 hits (144626688 bytes), 6512 prefetch reads (234397696 bytes)
in 1682139 us. At 10:27:39 the next learned plan still ran,
10055 demand, 9739 hits, 6437 prefetch (231993344 bytes)
in 1667004 us. Neither a nonrotating ATA report nor this assessment
eliminated ReadyBoot during these observations.

Restart command to first window gap 4.203 s, taskbar 19.770,
Ctrl+Esc 20.176, visible menu 20.371, including previous shutdown.
The window gap is not a process start. Guest closed normally via X
at process age 445.636 s. The installed SHA-256 and last-write time
matched the Direct result after both Overlay observations. Verified
process exit, removed the private slot, seven media unchanged from
the start of Overlay. Repository Ninja, ccache and receipts retained.
O free 277.48 GiB.

The released loaded-plan result of 19.748 s is 1.928 s faster
than S3's 21.676 s, 3.823 s slower than the temporary S5 case and
9.748 s over target. Settled shutdown is 0.705 s longer than S3,
0.097 shorter than S5. Different learned state, host load and
observed variation preclude assigning those differences to the
code alone. S6 technical changes, S7 disk identity and S8 learning
measurement delivered. Performance qualification remains open.

### S6 through S8 scope review

Against 523fb3425e through 154490874b, production +20/-5, tests
+108/-9 excluding manifests and artifacts. RunOS alone +2/-1
and +28/-0 respectively. Manual C decision method from CODING.
Media query and HDC board query 1 to 1 each. ATA identify 12 to 13
for the optional rotation word. Base map_next 10 to 15 for a proven
aligned multi-page span and its boundaries. WHP store_next 38 to
39 for the grant bound. No bypass of Machine ownership. Test fixture
query 5 to 5, identify capability 20 to 22, DMA identify 4 to 8,
DMA 9 to 9, mapping_runs new 10, its main 13 to 14, real outputs
26 to 31. New cases distinguish mapped boundaries, both IDENTIFY
paths and exact completion and interruption of real-mode grants.

ATA media flows from the product through existing board and
chip contracts with no OS detection, new callbacks or reverse edge.
Both disk modes use the same identify path. Legacy controllers
retain unspecified rotation. Memory grants retain the existing
failure and cleanup paths. One proof for plain RAM with page
fallback, no cached permission across transfers. Existing matched
units and firmware tests extended in place. Joint build, test and
publication above covered affected consumers once. No claim for a
clean installation or the T-wide final audit.

## S6 through S8 briefs

### M2 T40 S6 Win7 device and VP service

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S5](../history/M2-T40-performance.md#s5-windows-7-boot-cache). |
| Admission And Approval | Owner after a02443021f approved S4 onward through ten seconds. Reuse historical observations, no prior version or control run, one integrated acceptance after implementation. |
| Objective | Reduce measured costs after removal of the old guest plan. Attribute WHP transitions, address proofs, published time and controller work independently. |
| Non-goals | No more Direct edits, no frozen or shared ABI edits, extra processors, alternate firmware, loss of networking, forced waits or skipped animation. |
| Reference Baseline | [SP1 cold boot](../history/M2-T40-performance.md#cold-observation), S5 15.925 s to visible Start, 4.182 s settled exit. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). P1 admit, targeted profiling and implementation by owner, integrated evidence after code completion. |
| Files And ABI Surface | RunOS App and corresponding tests, Shared nonfrozen x86-core-whp and x86-core-base and matching tests where proven. RunOS records and transient diagnostics on the dedicated media volume in .test-t40-s4. 200 MiB, one guest at a time, 120 s boot observation, stable slot reused after cleanup, verify hash and clear on exit. No ABI change. |
| Applicable Rules | Reading set, source policy, documentation, execution, performance, architecture, coding, T40 proposal, ownership and cleanup. No imported code. |
| Verification | Overlay, visible window, stage timings and sampled WHP counters. Distinguish restart and cold boot. Review source, hash, docs, diff and remote. |
| Expected Markers | Cold menu, processor and port costs, guest work and real shutdown. Verify unchanged behaviour and gate affected scope once code is complete. |
| Asset Needs | Serviced Windows 7 Ultimate x86, one VP, 1 GiB, LSI, one NAT adapter, no mounted media. |
| Reporting Requirements | Identify measured and inferred costs, contention, reversible options, evidence gaps and next step. |
| Stop Conditions | Wrong media, ownership conflict, O space approaching 275 GiB, stalled guest, or unsafe persistent change. |
| Exit Criteria | Establish attainable savings and retain only correct measured improvements. Continue T40 through the ten-second target. |
| Original Owner Request | 好 按照你的建议 自行设定目标连续执行到10秒开机 |
| Similar-Issue Sweep | Check earlier ReadyBoot, PCI, IDE, timer and desktop investigations against this guest. |

### S6 assignments

Main owns the App, WHP timing and the one private guest slot, all Git
and gates. Firstvp owns only Base machine/memory.c and its corresponding
memory_routes_smoke.c and manifests, reading the existing routing and
mapping contracts. Diskcost inspects the App VHD, IDE and frozen medium
contract read-only. No helper outputs or tests. Join before qualification
with independent read-only review outside the change, five-minute checks,
one graph writer, up to eight build jobs, exclusive installed guest.
Stop on overlap or API change. Base affects all x86 consumers including
RunOS, NXVM and historical PCs. WHP reaches WHP products. Apply actual
impact after review and retain only RunOS integrations.

### M2 T40 S7 Virtual disk identification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation following [S6](../history/M2-T40-performance.md#s6-device-and-vp-service), joint final gate pending. |
| Admission And Approval | Owner after a02443021f approved S4 onward through ten seconds. Reuse historical observations, no prior version or control run, one integrated acceptance after implementation. |
| Objective | Check ATA IDENTIFY and the installed storage stack. Advertise non-rotating virtual media per disk and verify the actual Windows response and boot behavior. |
| Non-goals | No more Direct edits, no frozen edits, TRIM, host physical disk access, extra processors, alternate firmware, loss of networking, forced waits or skipped animation. |
| Reference Baseline | [SP1 cold boot](../history/M2-T40-performance.md#cold-observation), S5 15.925 s to visible Start, 4.182 s settled exit. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). Admit and implement with S6 pending changes. Disjoint Shared and RunOS delivery after combined qualification. |
| Files And ABI Surface | RunOS board media, integration firmware, Shared nxvm-hardware media and HDC interfaces, chip and related tests, manifests. New medium property defaults to unknown for all existing consumers. RunOS records and transient diagnostics on the dedicated media volume in .test-t40-s4. 200 MiB, one guest at a time, 120 s boot observation, stable slot reused after cleanup, verify hash and clear on exit. Rebuild media interface consumers, no Machine or disk format change. |
| Applicable Rules | Reading set, source policy, documentation, execution, performance, architecture, coding, T40 proposal, ownership and cleanup. No imported code. |
| Verification | Overlay on installed system. Device IOCTL and ATA identity plus independent evidence. Test both modes on disposable fixture. RunOS integration only. Review source, hash, docs, diff and remote. |
| Expected Markers | Cold menu and X, disk seek classification or explicit lack of proof. Verify unchanged behaviour and gate affected scope once code is complete. |
| Asset Needs | Serviced Windows 7 Ultimate x86, one VP, 1 GiB, LSI, one NAT adapter, no mounted media. |
| Reporting Requirements | Identify measured and inferred costs, contention, reversible options, evidence gaps and next step. |
| Stop Conditions | Wrong media, ownership conflict, O space approaching 275 GiB, stalled guest, or unsafe persistent change. |
| Exit Criteria | Prove declared media properties with no change to other disk types. Keep Windows learning in scope. Continue T40 through the ten-second target. |
| Original Owner Request | 好 按照你的建议 自行设定目标连续执行到10秒开机 |
| Similar-Issue Sweep | Inspect both drives and all HDC consumers, current and legacy ATA modes, unsupported queries and media lease behavior. |

### M2 T40 S8 Windows learning

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation following S7. Joint acceptance pending. |
| Admission And Approval | Owner after a02443021f approved S4 onward through ten seconds. Reuse historical observations, no prior version or control run, one integrated acceptance after implementation. |
| Objective | Measure whether the OS learns and uses a boot plan on a medium identified without seek cost. Separate restart diagnostics from cold performance. |
| Non-goals | No Direct edits beyond one authorized Windows learning session, no frozen edits, TRIM, host physical disk access, extra processors, alternate firmware, loss of networking, forced waits or skipped animation. |
| Reference Baseline | [SP1 cold boot](../history/M2-T40-performance.md#cold-observation), S5 15.925 s to visible Start, 4.182 s settled exit. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). Add evidence to the integrated delivery. |
| Files And ABI Surface | S7 candidate and approved disposable slot. Owner authorized one released Direct login with natural learning and formal WinSAT on the installed SP1 disk, then Overlay cold verification. No plan deletion, backup or service change. No additional product or ABI change. |
| Applicable Rules | Reading set, source policy, documentation, execution, performance, architecture, coding, T40 proposal, ownership and cleanup. No imported code. |
| Verification | Observe unmodified service behavior, ReadyBoost, disk assessment, QPC, CPU, input and shutdown. Preserve S6 and S7 obligations. |
| Expected Markers | Recorded learning and measured consumption, documented attribution limits. No credit for a temporary plan reset. |
| Asset Needs | Serviced Windows 7 Ultimate x86, one VP, 1 GiB, LSI, one NAT adapter, no mounted media. |
| Reporting Requirements | Identify measured and inferred costs, contention, reversible options, evidence gaps and next step. |
| Stop Conditions | Wrong media, ownership conflict, O space approaching 275 GiB, stalled guest, or unsafe persistent change. |
| Exit Criteria | Trace policy and cost on the installed system. Keep ordinary cold boot performance and persistent learning qualification open. |
| Original Owner Request | 好 按照你的建议 自行设定目标连续执行到10秒开机 |
| Similar-Issue Sweep | Compare S4 and S5, distinguish identity from disk performance and learning. |

## S9 Installed guest prequalification

P1 982e783501. RAM sensitivity check only. Same learned disk,
SP1, single VP, no mounted DVD, one Intel NAT, LSI, normal graphics,
Overlay. No other guest, Direct or separate VHD. Temporary private
link of board, DMA boundary and banner from the qualified RunOS
graph. Initial forced header in main.c obscured a Windows declaration,
so applied the override only to both board objects. Strict compile
then passed. RAM ends at 0x7fffffff, CMOS high word 0x7f00, PCI
still begins at 0x80000000. WMI visible 2096756 KiB, SysMain running.

* 24% host busy, 9964347392 bytes free before launch. First window
  1.816 s, bar 16.479, input 16.909, visible Start 17.113 (frame
  144, CPU 16.219, 398763466 process read bytes). No extra reads
  between 9.179 and 12.097, CPU rose from 7.953 to 11.063 s.
* ReadyBoost event 1015 at 10:34:11, 10365 demand reads and 9604
  hits. The same plan read 234397696 bytes in 6512 prefetch reads,
  1991261 us. Windows event 100 main path 8998 ms, loader 1595,
  BootPNP 2731, device init 2714, driver init 2824, system PNP 2806,
  Explorer 1304. BootPNP 2313 ms shorter than S8's event sample
  even with 309 ms longer prefetch. Overlap precludes subtraction
  as a measurement of compression time. Different host conditions
  and one observation. No conclusion that all 2313 ms are causal.
* X after inspection, normal exit at 131.986 s. Installed hash and
  last write matched S8. Still 7.113 s over target on different
  hardware. No change to the default, release or 1 GiB requirements.

### CPU attribution on the learned disk

Cleared the RAM probe. One 1 GiB Overlay with private WHP QPC and
processor counter observation. Header spellings fixed before launch.
One sample per 100 ms after VP return. 14% busy before launch,
10564825088 bytes free, taskbar 18.647, Ctrl+Esc 19.066,
Start 19.293 at 17.641 CPU, 398882243 process bytes read. X 38.666,
exit zero 42.612, elapsed close 3.946. No release credit.

| Interval s | Calls | WHP call ms | Runtime ms | Hypervisor ms | I/O count | I/O ms | LP changes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.395–4.024 | 40762 | 1484 | 1207 | 320 | 31774 | 114 | 292 |
| 4.024–9.075 | 72993 | 2314 | 1879 | 672 | 72698 | 545 | 2562 |
| 9.075–14.359 | 3427 | 5028 | 4940 | 65 | 2320 | 21 | 179 |
| 14.359–19.262 | 22083 | 4316 | 3974 | 192 | 9851 | 58 | 341 |
| All deltas | 139265 | 13141 | 12000 | 1249 | 116643 | 738 | 3374 |

Counter sets overlap. The 5.284 s interval includes 5.028 s inside
VP calls and only 65 ms hypervisor time. Even removing all outside-VP
work would leave 13.141 s of VP calls, prior to any interaction of
those costs. The earlier storage window has 2737 ms outside calls.
LP changes compare the logical processor returning from consecutive
VP calls on this host. They do not establish where all intervening
work ran. Of 13.141 s, about 12.900 s returned on LPs 0 through 7,
all class 1. Most transitions happened in the storage interval.

Single-thread placement experiment only in the temporary executable.
No previous binary or control run. After 90 s waiting for host load,
13% busy and 9845170176 bytes free. Selected current processor 5 on
the first return and restricted just this diagnostic thread for its
remaining lifetime. From 0.655 to 18.157 s, 139016 calls, 14084 ms
inside WHP, Runtime 12102 ms, Hypervisor 1470 ms, 116265 I/O
intercepts and 683 ms I/O. No further observed location changes.
Taskbar 17.645, input 18.059, menu 18.243, CPU 18.219, process reads
398881803. X 37.664, exit zero 42.168 s, shutdown 4.504 s.

The first observed VP return preceded the previous sample's by
740 ms before the placement intervention. Return-to-menu difference
about 310 ms. CPU to menu rose 578 ms and shutdown was longer.
Insufficient evidence for hard placement. Discarded the candidate.
The ordinary profile has a large in-VP workload. Do not extrapolate
a ten-second result from cutting exit counts or moving threads.
Follow the high I/O interval and separate guest computation before
altering machine selection.

Verified exit and the S8 image SHA-256 and last-write time. Removed
only the owned slot on the media volume. Seven VHDs remain. O free
277.01 GiB, no change to build caches. Both processor probes and the
board experiment used existing qualification objects plus temporary
replacements. No shipped code, tests, product size, ABI or release
changes. All ten pinned trees match. S9 P2 records diagnostics only.
The installed base remains serviced SP1. Neither setup nor a qualifying
ten-second launch has been demonstrated in this stage.

### S9 P3 Configurable memory

Owner approved more RAM for Windows 7 after the S8 learning
review. The new [machine] key memory_mib accepts 1024 (default)
and 2048. The latter ends immediately before PCI MMIO. No detection
by image name, OS or SCSI selection. Machine creation and CMOS take
the same size. The PCI bus obtains the installed bound once from
Machine for DMA. Reset retains it. Legacy firmware checks the 2 GiB
E801 and E820 results, ACPI covers the default 1 GiB. Invalid,
duplicate and malformed settings rejected. No frozen edits or new
public ABI. Production +28/-16, tests +17/-7. EXE +512 bytes.

* First qualification 2a401b49-f2a6-4faf-8144-d96e3d972615
  in 55.121 s failed control ATAPI DMA. Second 56b570af-d799-48c0-844d-fb627ab34f80
  in 37.521 s reached its SCSI assertion. Both test buses bypassed
  PCI install. Initialized the same bound and kept both assertions.
* fefba4c6-be3d-49d4-afdb-cf5aa916c15e passed in 40.814 s.
  13% host busy, released a79d08404c at 2048 MiB with the S8
  learned SP1 disk in Overlay, one VP, LSI, Intel NAT, no optical
  or floppy media, normal desktop. Bar 15.376, Ctrl+Esc 15.823,
  Start 16.054 s, CPU 14.969, 398595027 process read bytes.
  No reads between 8.213 and 11.072. X 35.469, exit zero 39.879,
  shutdown 4.410 s. Installed digest unchanged.
* Review 87764c26 rejected the pending output list as a pending
  commit. Verified clean parent and receiver identity, restored only
  the generated receiver to HEAD and repeated affected qualification.
  No receipt edits. Follow up the overlapping pending fields in
  impact.js and handoff.js separately. Run 6fcd5d20-258e-40bb-b1ab-a94f2e18fa21
  passed 30 checks including all 21 RunOS integrations in 44.230 s
  (7.055 build, 24.973 tests). Review 94334cb9. Initial commit failed
  on split CMD message arguments, retried the same review with one
  message argument. Baseline c6f20f630c verified on master.
* Final 873277-byte preview SHA-256
  88e0710297f83f7bc5b1953174492e78ef401d0d1e83de44e41f6266c5232c87.
  Same 2048 MiB protocol, host busy 24%. Taskbar 13.905 s,
  Ctrl+Esc 14.350, menu 14.582 at 13.047 CPU seconds and
  398876752 process read bytes. X 33.978, exit zero 37.737,
  shutdown 3.759. Installed SHA-256 unchanged. No edits to the
  manual Vista INI. Private slot removed. O free 277.07 GiB.
  Two builds with the same code differ by 1.472 s. Both faster
  than S8 at similar read volume. No isolated causal estimate.
  Fastest observed release remains 4.582 s above target.

### S9 disposition

P5 ea9ba6affd permits 2 and 4 GiB for NT 6.x. Owner advanced to S10.
Close S9 on measured SP1 and the 2 GiB delivery. Carry the ten-second
goal and clean-install decision to T40. No new installation authorized.

### M2 T40 S9 Learned startup before clean qualification

P4 after c6f20f630c. [2048 MiB release](#s9-p3-configurable-memory) 14.582 s to Start. [Private observations](#s9-installed-guest-prequalification) completed. T40 open. No clean target authorized. Preserve the S8 disk.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S8 P1 d2eac845a8. T40 open. |
| Admission And Approval | Owner requested ten seconds and authorized reversible Overlay investigations. Owner approved the 2 GiB release option and [2 GiB or 4 GiB testing for NT 6.x](../design/PERFORMANCE.md#nt-6x-memory-profiles). No new installation authorized. |
| Objective | Resolve the measured [BootPNP interval](#learned-plan-attribution) before qualification. Test sensitivity to RAM with one temporary 2 GiB link at the PCI boundary. Report 1 GiB and 2 GiB separately. |
| Non-goals | No Direct, backup, plan or service edits, extra processor, boot switch, old binary, media change or bypass of normal guest work. |
| Reference Baseline | S8 installed SP1, 19.748 s cold, 4.085 s settled shutdown. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). P1 scope, P2 measurement. Keep fresh install, learned and unlearned gate pending explicit target authorization. |
| Files And ABI Surface | RunOS documents. Disposable board and PCI transfer object links, private WHP processor-counter and thread-location observation with one temporary VP-thread placement experiment on the default profile, observer and INI under the media volume's .test-t40-s4 only. Owner after ba91264fa5 permits more Win7 RAM. P3 implemented optional 2048 MiB in app-runos Product, Machine, Board, matching tests and preview. Retain 1024 default and PCI boundary. No shared ABI change. P4 evidence. |
| Applicable Rules | Reading set, source policy, documentation, execution, performance, architecture, coding, T40 proposal, ownership and hygiene. |
| Verification | RunOS full affected delivery with config, CMOS and DMA checks. QPC, taskbar, Start, process CPU and reads, guest RAM, Windows events, X and exit. Verify disk hash and remove slot after process exit. Document checks and actual remote. |
| Expected Markers | Windows-visible RAM, prefetch and timing change or absence thereof. Do not credit hardware experiments as release gains. |
| Asset Needs | Same serviced installed disk Overlay, Intel NAT, LSI, one VP, normal display, no mounted media. One slot under 200 MiB, no new VHD. |
| Reporting Requirements | Separate overlapping timings and inference. Report gaps, uncertainty, process exit and retained state. |
| Stop Conditions | Unexpected asset, low memory, unsafe persistent change, O approaching 275 GiB, failed launch, or authority required to replace media. |
| Exit Criteria | Identify actionable costs. Keep actual release and ten-second requirements open until measured. |
| Original Owner Request | 好 按照你的建议 自行设定目标连续执行到10秒开机 |
| Similar-Issue Sweep | S4 and S8 guest plan, S7 hardware classification and T36 Vista caching. |

## S10 Windows 7 memory layout

P1 54c0aeacff admitted S10. P2 6b04ecf046 delivered the optional 4096 MiB
profile. Reserve the upper 512 MiB address space for devices and firmware,
back 3584 MiB below it, and leave the 1024 default and 2048 choice intact.
Windows reported 3669620 KiB visible, 1536 MiB more than S9. No PnP error
was reported and the NAT gateway replied.

One RunOS delivery run-186f542c-4f51-4006-8bac-63c6ba4ff2e7 passed 31
checks including all 22 integrations in 61.183 s (build 24.565, tests
24.769). Preview SHA-256
522ef7312b6333d0d177e70bf6a41400328dfa667a30a511a7767ede567cf8b7.
Both cold starts used that preview and the S8 SP1 Overlay with one VP,
Intel NAT, LSI and no optical media. QPC seconds from process launch,
first sampled open Start menu after Ctrl+Esc, CPU and process read bytes
at that frame.

| Purpose | Taskbar | Key | Start | CPU | Read bytes | X to exit |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Settled shutdown | 14.873 | 15.296 | 15.507 | 14.016 | 403664968 | 4.423 |
| Inspect guest | 12.474 | 12.880 | 13.075 | 12.891 | 398882005 | Untimed |

X at 34.947 s, exit at 39.370 s. Both exited zero. Inspection event 100
reported 2121 ms device init, 2136 ms boot PnP and 1664 ms prefetch.
These overlap. Event 1015 retained the same 6512 reads and 234397696
prefetch bytes. The faster observation beats S9 by 1.507 s but the
settled run overlaps its range and shutdown exceeds 3.759–4.410 s.
No consistent speedup established. Keep T40 open for ten seconds.

Review kept configuration in Product, the size conversion in Machine,
BAR bounds in Board and PCI reporting in firmware. No new dispatch,
duplicate checks, timing changes or shared ABI. Production +35/-11,
tests +26/-20. Existing and new BIOS checks cover boot and reset.
Verified the unchanged S8 VHD digest after exit, removed the complete
owned slot and retained caches and receipts. O free 276.64 GiB.

### M2 T40 S10 Windows 7 memory layout

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S9 P5 ea9ba6affd. |
| Admission And Approval | Owner approved the 4 GiB layout, Win7 verification and one joint acceptance. |
| Objective | Expose more usable RAM below PCI for a 4096 MiB x86 board. Keep existing profiles, timing and optimizations. |
| Non-goals | No new VHD, Direct, guest tuning, automatic OS selection, high-memory remap or old binary control. |
| Reference Baseline | [S9](#s9-p3-configurable-memory), 14.582 and 16.054 seconds. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). P1 admit, P2 implementation and release, P3 evidence. |
| Files And ABI Surface | RunOS Product, Board, Machine, firmware, tests, preview and documents. Private interfaces only. |
| Applicable Rules | Task reading set, execution, coding, architecture, source policy, documentation, performance and media hygiene. |
| Verification | One affected Windows delivery after code completion. RunOS integrations only. Verify PCI and CMOS, BIOS and ACPI, DMA bounds, visible RAM and interactive cold boot through normal exit. |
| Expected Markers | Guest RAM above 2 GiB, no device overlap, responsive Start and normal exit. |
| Asset Needs | S8 SP1 Overlay, one VP, NAT, LSI, no mounted media, normal desktop. Private media-volume slot .test-t40-s4, 200 MiB, one live guest. Clear after exit and verify disk. |
| Reporting Requirements | Distinguish installed, reserved and usable RAM. Report CPU, wall and shutdown, changes and uncertainty. |
| Stop Conditions | Wrong media, unsafe address overlap, stalled guest, low memory or O approaching 275 GiB. |
| Exit Criteria | Ship verified memory choice and report timings. Keep T40 open if above ten seconds. |
| Original Owner Request | 完成4GB内存布局改造，用Win7实测实际可用内存和开关机性能。 |
| Similar-Issue Sweep | Both legacy and ACPI boot paths, DMA and display relocation, older sizes. |

## T40 closure

S11 P1 4b6ad424e1 admitted review. S11 P2 closes T40 by owner decision
on S10 P2 6b04ecf046 and P3 4b2b705827. No new admission. The owner
accepts the missed ten-second challenge and defers the clean-install
pair. Neither a clean SP1 qualification nor a ten-second result is claimed.
The S5 deleted-plan result cannot qualify. Retain the learned S8 disk.

### Eight review gates

1. Performance, accepted with debt. S1 and S2 used RTM. Compare SP1
   separately after S3. Learned Start times were S8 19.748 s (1 GiB),
   S9 16.054 and 14.582 s (2 GiB), S10 15.507 and 13.075 s (4 GiB).
   S10 host busy samples before launch were 15% and 14%. Its best
   missed by 3.075 s. S10 settled exit 4.423 s was 0.664 s slower
   than S9 best, near S9 4.410 s. No shutdown gain or persistent
   regression established. Preserve the S10 event data and sample spread.
2. Complexity, reviewed below. No new loop in startup configuration.
3. Boundaries, pass. Product parses memory, Machine creates backing,
   Board owns BAR and DMA limits, firmware publishes that layout.
   ATA media reports rotation independently of DMA. No OS inference.
4. Simplicity, pass. Git diff --numstat 3d2206b104 to 4b2b705827
   over tracked src and test excluding manifests, binaries and docs
   gives 25 production paths +79/-28 (net +51), 12 test paths
   +147/-32 (net +115), including CMake and assembly. RunOS alone
   +61/-24 and +67/-23. Growth covers bounded RAM spans, disk
   identity, memory choices and assertions on each boundary.
5. Dependencies, pass. Board to hardware, WHP to Base, and product
   to Machine remain one-way. No changes to the ten pinned trees.
6. Correspondence, pass. Memory routes, WHP store, taskfile, firmware,
   resource and lease tests track their owners. Both S9 fixture failures
   were fixed by matching PCI initialization. No assertion removed.
7. Efficiency, pass. Rechecked successful receipts b3ccd6bf (1073,
   including 39 equivalent), 6fcd5d20 (30) and 186f542c (31).
   Their 326.574, 44.230 and 61.183 s cover different scopes.
   S9 records the extra delivery after review rejection. S10 included
   all 22 RunOS integrations. No extra execution in S11. Preview digest
   matched S10. No new assets, binaries or temporary workspaces.
8. Symmetry, pass. Both disk modes use one ATA path. PCI decode and DMA
   share installed size. Legacy and ACPI checks keep reset coverage.
   The expanded ACPI profile checks the upper aperture through SeaBIOS.

### Changed C functions

Same Windows source review on both revisions. One per function plus
if, loop conditions, non-default cases, ternaries and short circuits,
excluding comments and literals. Changed C scores sum to 422 then 474
(388 then 439 decisions, one new function). Peak 47 to 56 in disk_value
for duplicate, syntax and allowed memory values in the INI dispatcher.
Board adds BAR overlap and PCI size query failure. Machine selects
backing and aperture. S8 explains shared rotation, span and grant bounds.
Test increases check profile selection, maps, capabilities and interruption.

| Function | Before | After |
| --- | ---: | ---: |
| app_runos_board_available | 12 | 13 |
| app_runos_board_display_install | 6 | 6 |
| app_runos_board_query | 1 | 1 |
| app_runos_board_net_install | 3 | 3 |
| app_runos_board_ohci_install | 5 | 5 |
| app_runos_board_install_mpt | 4 | 4 |
| app_runos_board_pc_create | 12 | 12 |
| app_runos_board_pci_install | 7 | 8 |
| app_runos_board_authorize | 15 | 15 |
| app_runos_firmware_acpi_dsdt | 8 | 8 |
| app_runos_machine_create | 2 | 3 |
| app_runos_machine_session | 43 | 44 |
| app_runos_product_disk_value | 47 | 56 |
| app_runos_product_config_disk | 3 | 3 |
| app_runos_product_start | 35 | 35 |
| nxvm_hardware_board_base_hdc_query | 1 | 1 |
| nxvm_hardware_chips_hdc_identify | 12 | 13 |
| x86_core_base_machine_memory_map_next | 10 | 15 |
| x86_core_whp_store_next | 38 | 39 |
| app_runos_test_board_check_memory | 4 | 5 |
| app_runos_test_integration_firmware_boot | 5 | 5 |
| app_runos_test_integration_firmware_verify_pci_resources | 9 | 10 |
| app_runos_test_integration_firmware_verify_acpi | 16 | 16 |
| test/app-runos/integration/firmware/check.c main | 15 | 22 |
| app_runos_test_integration_firmware_serial_reset | 2 | 3 |
| app_runos_test_integration_machine_check_write_turn | 6 | 6 |
| app_runos_test_integration_machine_check_scsi | 7 | 7 |
| app_runos_test_integration_machine_exercise | 17 | 17 |
| nxvm_hardware_test_chips_hdc_fixture_query | 5 | 5 |
| nxvm_hardware_test_chips_hdc_fixture_identify_capability | 20 | 22 |
| nxvm_hardware_test_chips_hdc_fixture_dma_identify | 4 | 8 |
| nxvm_hardware_test_chips_hdc_fixture_dma | 9 | 9 |
| test/x86-core-base/machine/memory_routes_smoke.c main | 13 | 14 |
| x86_core_base_test_machine_mapping_runs | new | 10 |
| x86_core_whp_test_real_outputs | 26 | 31 |

### M2 T40 S11 Integrated closure audit

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S10 P3 4b2b705827. |
| Admission And Approval | Owner accepts the timing gap and existing evidence for T40 closure. |
| Objective | Audit T40 against 3d2206b104, reconcile planning drafts with delivery and assign remaining work. |
| Non-goals | No code, build, VM launch, clean install, disk edit or next admission. |
| Reference Baseline | [S10](#s10-windows-7-memory-layout) and S6 through S9 records. |
| Candidate Proposal | [Windows 7 performance](M2-T40-performance-proposal.md). P1 admit, P2 audit and archive. |
| Files And ABI Surface | RunOS records only. No ABI or preview change. |
| Applicable Rules | Reading set, execution, documentation, coding gates, performance and media rules. |
| Verification | Review cumulative changes, receipts, release digest, links, document gates, RunOS check, diff and actual remote. |
| Expected Markers | Keep the missed target visible and delegate NT6 measurements to the dual VP candidate. |
| Asset Needs | Existing records and preview only. |
| Reporting Requirements | Eight findings, size, times, failures and carryover. |
| Stop Conditions | Unreconciled evidence, unintended changes or failed verification. |
| Exit Criteria | Document owner disposition without certifying ten seconds or a fresh install. |
| Original Owner Request | 好，请你做好S11综合审计收口。 |
| Similar-Issue Sweep | Check proposal index, roadmap, queue and outstanding debt. |
