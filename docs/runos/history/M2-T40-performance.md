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
| Candidate Proposal | [Performance](../proposals/m2-win7-performance.md). |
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
| Candidate Proposal | [Performance](../proposals/m2-win7-performance.md). |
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
| Candidate Proposal | [Performance](../proposals/m2-win7-performance.md). |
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
| Candidate Proposal | [Windows 7 performance](../proposals/m2-win7-performance.md). P1 admit, P2 findings and next action. |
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
| Candidate Proposal | [Windows 7 performance](../proposals/m2-win7-performance.md). P1 admit, P2 measured policy decision and handoff. |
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
