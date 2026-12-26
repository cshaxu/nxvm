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
