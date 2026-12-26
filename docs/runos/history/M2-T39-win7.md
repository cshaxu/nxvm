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
