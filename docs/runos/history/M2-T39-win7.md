# M2 T39 Windows 7 RTM x86

## S1 Direct installation

P1 5aba03ef27 after T38 S8 59eeb45dcf. Owner moved dual vCPU to
the queue tail, selected Windows 7 Ultimate RTM x86, accepted the
licence and requested a blank key. [Scope](../proposals/m2-win7.md).
No dual-VP admission. No processor or other production changes.

- Original owner-provided X15-65907 Chinese x86 disc, Windows read-only
  optical mount GRMCULFRER_CN_DVD, one CD-ROM. No direct file-stream
  access. Visible desktop, T38 preview SHA-256
  42d5ae796f2db337160c5c7b1f8b232d254e8fa747e8f64610098bd5c1be6c28.
  Local adjacent INI, no arguments, one VP, 1 GiB, ACPI, LSI,
  usb,cdrom,fdd,hdd, isolated Intel NIC. Daily configuration unchanged.
- Verified media junction, no existing win7.vhd. Native creation returned
  access denied without creating the target. Created the fixed image
  exclusively with a standard fixed footer, 21474836992 bytes total.
  Only this virtual disk was attached to the guest. No host attachment,
  other disk writes, backup or staging.
- Normal Simplified Chinese Setup, Ultimate licence, Custom, one 20.0 GB
  unallocated Disk 0. Default partitioning, copy, expand, features and
  updates. Approximately 234 seconds from confirming disk selection to
  first restart prompt including observation overhead. Not a cold boot
  measurement. No storage driver injection or unattended switches.
- Saw the native boot animation, registry setup, completion and video
  assessment. The owner interacted during first-run settings. No account
  credentials collected. Capture gaps across window replacement excluded.
- Reached a working desktop and opened Start. Winver showed Ultimate
  6.1 build 7600. Display control panel reported the Standard VGA
  Graphics Adapter, Generic PnP Monitor and 800x600 automatically.
  This misses the 1024x768 inbox gate. No resolution intervention,
  RunVBE or RunGuest. Color depth, DWM, recovery and network performance
  are not established by these observations.
- First-session window close to process exit 11641 ms, code zero.
  This includes first installation state and DVD. It is not a benchmark.
  The temporary Windows mount holder then released its handle and the
  host reported zero optical drives.
- A fresh process with the same controller and boot order, isolated
  network, no DVD and only win7.vhd in Overlay booted through the
  graphical logo and Welcome to the inbox desktop. Ctrl+Esc showed
  Start within 33 seconds of the external launch request including
  manual sampling delays. Not a NAT performance measurement. The
  device manager showed a warning on USB Serial. WMI identified Standard
  VGA but left CurrentBitsPerPixel empty. No automatic readiness claim.
  X to exit 11719 ms, code zero. Before and after Overlay SHA-256
  d27ae87529da0137d17b824a269136bdf6e8b64948f184e7af234e45b946149f.

S1 installation and independent boot passed. Retain inbox limitations
for S2. No production, ABI, release or test input changes. No build
or performance comparison. Both guest processes and the mount holder
exited. Seven named disks retained, no additional copies. Slot verified
empty. Check documentation and remote independently of pending roadmap
edits from another session.

## Archived packet

### M2 T39 S1 Windows 7 RTM installation

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T38 S8 P2 59eeb45dcf. No SMP admission. |
| Admission And Approval | Owner selects Windows 7 Ultimate RTM x86, visible desktop, accepts license, no key. |
| Objective | Normal offline Setup on a new fixed 20 GiB win7.vhd in Direct mode, then detached cold boot. |
| Non-goals | No SP1, SMP, guest tools before inbox evidence, unattended overrides, other disk writes or activation. |
| Reference Baseline | [Vista](../history/M2-T36-vista.md), [T34](../history/M2-T34-boot.md), T38 preview. |
| Candidate Proposal | [Windows 7](../proposals/m2-win7.md). |
| Files And ABI Surface | P1 packet, queue, media and design. P2 installation observations. No ABI change planned. |
| Applicable Rules | RunOS reading set, execution, documentation, source policy, architecture, coding, UI and performance. |
| Verification | Visible original DVD through host optical device, LSI, single VP, normal reboots, inbox desktop, shutdown and detached boot. |
| Expected Markers | Setup disk, build, desktop, Start, S5, cold timing. |
| Asset Needs | Only new win7.vhd writable, mounted DVD read-only. No backups. |
| Reporting Requirements | Capture stages, report failures, measured time and limitations. |
| Stop Conditions | Ambiguous target, data loss risk, O free space below 275 GiB or unsupported media. |
| Exit Criteria | Installed interactive RTM and boot without DVD. Retain display and recovery checks for qualification. |
| Original Owner Request | Run Windows 7 RTM in Direct first. Move optional SMP to the queue tail. |
| Similar-Issue Sweep | Review T34 storage handoff, T36 display, reboot and power. |

## S2 driver and recovery observations

P1 e58054271d. Same preview as S1. One VP, 1 GiB, LSI, no DVD,
one NAT adapter and a temporary diagnostic floppy. Overlay only.
No installation persisted in this sample.

- Before add-ons, 83 present devices, one code 28 on USB VID 5255
  PID 0007 instance COM3. Inbox Standard VGA, 800x600x32, pitch 3200,
  RGB masks 00ff0000/0000ff00/000000ff, theme active, composition off.
  10 modes including 1024x768x32. Reported 1 Hz is a placeholder.
  Automatic 1024x768 minimum not met. No attribution to EDID, firmware
  or shell without request traces. No WDDM or Glass claim.
- First diagnostic installer required a missing UCRT. Rebuilt the local
  helper with system imports only. Network location and compatibility
  prompts interfered with focus, one premature shutdown. Recovered in
  disposable overlays. Confirmed both publisher prompts normally.
- RunVBE and RunGuest after reboot: 664x521x32 pitch 2656, maximized
  1280x649x32 pitch 5120. Five standard 32-bit modes from 640x480
  through 1920x1080 plus dynamic mode. Same RGB masks. 86 present,
  zero problems or unknown status. RunCOM INF binds Microsoft usbser,
  installation DLL requests the available matching number. Verified
  COM3 with mode, not a serial data pass-through test.
- Inbox E100B, IBM 10/100 EtherJet PCI Adapter, DHCP 10.0.2.15/24,
  gateway 10.0.2.2. Both ordinary and forced TCP nslookup via
  10.0.2.3 returned A records for example.com.
- Advanced startup menu in Overlay, selected low-resolution video.
  Interactive 640x480x32 pitch 2560, 87 present, no problems.
  Removed temporary menu option and rebooted normally. RunVBE back
  at 664x521x32, COM3 and network intact. Window close to exit 0
  took 12.640 s including shutdown. Not the S3 timing run.

### M2 T39 S2 devices, display and recovery

Identifier Mode: Continuation after [S1](../history/M2-T39-win7.md) P2
52a352cc14. Owner requests the remaining Windows 7 RTM driver, desktop,
network, recovery and performance work. P1 admit. P2 record native and
enhanced evidence and remaining limits. Follow the [proposal](../proposals/m2-win7.md),
reading set, execution, source policy, coding, architecture, UI,
performance and [display gates](../etc/display-firmware.md#vista-and-windows-7).
Use single VP, LSI and the existing installed disk. Record inbox mode
and device errors before changes. Test matching RunCOM and RunVBE with
RunGuest in Overlay first. Verify actual device assignment, modes, input,
network and recovery. Keep driver consent, no signing bypass or WDDM
claim. Persist verified driver updates only with authority. Stop on
media conflict, space below 275 GiB or data risk. Preserve failures.
No optimization, SMP or other guest changes. No ABI change planned.
Coordinator owns the visible guest and commits. Independent helpers
prepare display diagnostics, network checks and S3 timing in private
slots without running guests. S3 retains the no-disc NAT baseline.

## S3 installed baseline

P1 296a0f45df. Owner authorized only the installed Windows 7 disk,
without a backup. Installed the S2 add-ons in Direct with normal
publisher prompts and current user startup. Selected Public for this
NAT connection only. Focus briefly opened IE during installation.
Closed it, confirmed the installation result and exited via X (11.766 s).
No signing, activation or boot policy change. No other VHD attached.

Preview and hardware as in S1 with one NAT NIC, Overlay, no mounted
optical or floppy, normal visible desktop. QPC from process creation,
10 MHz. Taskbar to X scheduled at 20 seconds. Host CPU is summed
process time, not wall time. No historical executable run.

| Checkpoint | Wall seconds | Host CPU seconds |
| --- | ---: | ---: |
| Window | 0.897 | 0.766 |
| Taskbar | 19.849 | 21.422 |
| Start visible | 21.148 | 22.906 |
| Dismissed | 21.549 | 23.063 |
| X | 39.856 | 29.969 |
| Exit 0 | 51.368 | 35.484 |

X to exit 11.512 s. The first frame with a taskbar still had a black
background. First trial bar 20.402 s, one immediate Ctrl+Esc did not
produce a verified menu, X to exit 11.729 s. Kept the failed observation.
Repeated only this measurement with the background present for input.
Ctrl+Esc at 19.950 and 20.966 s, visible menu at 21.148 s is an upper
bound including retry, not precise Explorer readiness. Reviewed all
four captures at 664x521. No claim of a ten-second boot, latency
percentile, GPU acceleration or sustained performance improvement.

After timing, separate cold Overlay with diagnostic floppy confirmed
RunVBE, usbser COM3, E100B and DHCP again, 86 present and zero errors.
One capture had no window extent during startup. Retried after desktop.
Exit 0 in 11.954 s. Installed SHA-256 after Direct and Overlay checks:
013a9ad4a6bc8c974b7f6e7b7376efcbd56ff641dba2bfe665dc09d8191c47db.

S2 and S3 affect records and local test media only. No new production
guards, layer, duplicate implementation, branches, public definitions
or source/test drift. Reused the published Windows build, measured the
actual guest and kept failed observations. No release rebuild or other
App runs. Three slots verified empty, 276.18 GiB free. S3 baseline
complete. Keep T39 open on the inbox automatic mode gate, exact
theme and request trace evidence. No changes to concurrent planning.

### M2 T39 S3 cold desktop and shutdown baseline

Identifier Mode: Continuation after [S2](../history/M2-T39-win7.md#s2-driver-and-recovery-observations)
P2 00dfc67c5a. Owner requests Windows 7 RTM performance qualification.
P1 admit, P2 record. Apply the S2 reading set and [performance rules](../design/PERFORMANCE.md).
Use the installed disk, single VP, no DVD or floppy and one NAT adapter.
Only persist verified add-ons with permission. Measure process to taskbar,
Start, dismissal, close and exit on the visible desktop in Overlay.
Review screenshots, CPU time, storage and unfinished display criteria.
No tuning, production or ABI change. Stop on ambiguous ownership,
media conflict or O free space below 275 GiB. Require documentation
governance, diff and remote verification. Preserve other drafts.

## S4 Inbox mode selection

P1 0dce81c3f5. The original Direct desktop from S1/S2 remains an
800x600 failure. Do not count the enhanced S3 desktop or a resolution
selected by hand as an inbox pass.

### Existing installation

On the T615 build in volatile Overlay, removed only the RunVBE
display package via Device Manager, confirmed the prompt and rebooted.
Standard VGA, 800x600x32, nominal 1 Hz. The user theme key ended in
Ease of Access Themes/basic.theme and ThemeManager reported ThemeActive
1, Aero.msstyles, NormalColor, NormalSize and 96 DPI. The standalone
theme API probe returned empty fields. This is repeat evidence, not
a retroactive observation of the first session or Glass.

The RUN0001 monitor contained a valid 640x480 preferred detailed
timing (2518, flags 0A, checksum zero). Resizing and restarting yielded
a 1024x768 timing (6500) without changing the 800x600 desktop. A
larger host rectangle did not guarantee a larger timing at detection.
Normal close returned zero after 11.437 s.

### Diagnostic only

In a separate local executable the unarmed viewport read returned
zero, selecting the existing firmware 1024x768 default. No mode was
removed. The live armed path remained intact. Repeating package
removal gave two RUN0001 records, 640x480 and 1024x768, both checksum
zero. Standard VGA stayed at 800x600x32 across another reboot.
One capture had zero extent during transition. Close returned zero
in 12.422 s. Thus a new preferred timing alone does not override this
installation's desktop. That cannot distinguish retained settings
from first-run policy.

### Clean Setup with 1024x768 preferred

Two attempts to catch the optical key prompt booted the installed
system instead. Both ended normally. Exclude their 26 register samples.
To avoid partitioning an existing disk, the diagnostic opened the
authorized fixed image in Overlay, took its validated size, closed
that handle and used an empty volatile medium of that size. No extra
VHD. Same original Windows optical device, ordinary offline prompts,
isolated NIC, no software injection, no answer file or display edits.
The diagnostic floppy contained only a read-only inventory utility
run after login. Setup showed one unallocated 20 GB disk.

No BAR1+12 low-byte read through the first restart prompt. One at
board tick 57528927324 during completion and one at 11356448389
after reset through first login. Both zero. These are not elapsed
times. The firmware uses this read for VBE 4F15 block zero and a
private register-mode query. No RunVBE or RunGuest installed.
The trace measures preferred-size reads, not all INT 10h calls.
The only monitor was RUN0001, EDID 1024x768 clock 6500, flags 0A,
checksum zero. First interactive desktop Standard VGA 800x600x32,
reported 1 Hz, basic.theme, ThemeActive 1, Aero.msstyles NormalColor
NormalSize, DPI 96. Initial Start search opened Action Center, then
the inventory succeeded. No matching resolution or displaysettings
entry found by text search of Panther logs.

Only after recording failure, inspected the two resolution choices.
The original driver actually displayed the 1024x768 confirmation
dialog. Capture missed one transition. Let the timeout revert it
and measured 800x600x32 again. This excludes a missing usable mode,
a stale installed profile and a low preferred timing as sufficient
explanations. It does not identify which Windows component chose
the initial mode. Vista S1 had the same low automatic selection.

Window close to exit zero 12.437 s including installation state.
Not a performance baseline. Original S3 SHA-256 unchanged, optical
handle closed, no CD-ROM remaining, slot verified empty. Removed both
diagnostic changes and rebuilt the private target from clean sources.
No change to product size, layers, ownership, definitions, complexity,
test registration, published bits or timing policy. No duplicate
release run.

T39 stays open. An automatic 1024x768 first desktop and subsequent
cold start are unproven. Do not hide 800x600, patch the guest, force
Setup policy or substitute RunVBE. A full trace distinguishing the
mode selected at OOBE from the later shell and an inbox accelerated
adapter feasibility review are separate from claiming success.

### M2 T39 S4 inbox display evidence

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S3 f537c2ed69 and NXVM T615 dedeaa6ce3. |
| Admission And Approval | Owner retains inbox display gate. P1 resume and investigate, then evidence and any warranted repair. |
| Objective | Explain Standard VGA first mode and qualify real theme and DDC. |
| Non-goals | No manual resolution as first boot proof, no guest policy override, WDDM or tuning. |
| Reference Baseline | [Installed RTM](../history/M2-T39-win7.md) and T615 Windows release. |
| Candidate Proposal | [Windows 7](../proposals/m2-win7.md). |
| Files And ABI Surface | Diagnostics outside products first. No planned ABI change. |
| Applicable Rules | RunOS guide, execution, documentation, code, architecture, display, media and performance. |
| Verification | [Inbox gates](../etc/display-firmware.md#vista-and-windows-7), original media and overlay only. |
| Expected Markers | Actual mode and EDID, driver and theme, no forced display. |
| Asset Needs | Installed Windows 7 and authorized original media. |
| Reporting Requirements | Separate original Setup, repeat and enhanced displays. |
| Stop Conditions | Media risk, O free below 275 GiB or missing authority. |
| Exit Criteria | Explain or fix low resolution. Retain any failing T gate. |
| Original Owner Request | 保持原门槛，T39 继续排查 |
| Similar-Issue Sweep | Compare Vista, host viewport recommendation, mode list and shell. |

S4 P2 [clean Setup findings](../history/M2-T39-win7.md#s4-inbox-mode-selection).
The 1024x768 EDID trial still selected 800x600. Keep T39 open.

## T39 closure

S4 P3 closes T39 after P2 aba454ce27. The owner approved splitting
the [NT6 display criteria](../etc/display-firmware.md#vista-and-windows-7)
after reviewing the clean Setup result. This supersedes the open
disposition above. The original automatic 1024x768 criterion failed.
No code was changed to simulate a pass. No new Vista qualification.

| Check | Evidence and disposition |
| --- | --- |
| Installation and independent boot | S1 passed on the original x86 RTM Ultimate DVD and then without optical media. |
| Automatic desktop | S1, S2 and S4 passed the revised 800x600x32 minimum. Basic theme and style verified in S4. |
| Manual mode | S2 enumerated 1024x768x32. S4 displayed the 1024x768 confirmation and reverted on timeout. No separate bit-depth sample during that dialog. |
| Enhanced desktop and devices | S2 and S3 passed with RunVBE, RunGuest and RunCOM. Inbox USB serial code 28 required binding. Window and maximize results belong to the enhanced path. |
| Network and recovery | S2 passed DHCP, DNS over UDP and TCP, low resolution and return to normal. No Safe Mode or throughput claim. |
| Timing and power | S3 established a baseline only. S4 confirmed normal exit. No new speed claim. |

Keep the [automatic mode limitation](../states/TODO.md). Record the
first interactive desktop before applying any changes in future trials.
WDDM, host GPU rendering and Glass remain roadmap work.

### Eight review gates

Compared T39 S1 through S3 from 59eeb45dcf to f537c2ed69 and S4 from
dedeaa6ce3 through this delivery. The intervening [NXVM T615](../../nxvm/history/M5-T615-softpc-refresh.md)
is separately owned. All four planned T39 stages have evidence.

1. Performance baseline accepted. S3 measured 19.849 s to taskbar,
   21.148 s to Start including retry and 11.512 s from X to exit.
   Preserve the first missed menu and both shutdown samples.
2. Complexity unchanged. No retained function changes, no decisions
   added and no changed-function maximum to report.
3. Ownership passes. Product display rules, status, proposal and
   observations stay in RunOS. No media or tool code delivered.
4. Simplicity passes. Production and test LOC deltas both zero.
   Removed diagnostic hooks. No new checks or duplicate mode policy.
5. Dependencies unchanged. No new header, ABI, platform or guest
   dependency. S2 distinguishes inbox support from optional packages.
6. Test correspondence unchanged. No new executable path or missing
   matching unit. Real media observations stay separate from CTest.
7. Efficiency passes. Reused S1 through S4 and the T615 delivery.
   No new test selection or publication for documentation. S4 records
   two missed DVD prompts and a capture gap. No failed attempt counted
   as a successful observation.
8. Symmetry passes. Vista and Windows 7 use the same criteria with
   independent evidence. No OS-specific branch or type moved into
   shared components. Preserve the T615 preview SHA-256
   e26220b324a6334ce081ea8e4d51ae7ffbfc453d8ca91c6a7ff92c96f0f62127.
