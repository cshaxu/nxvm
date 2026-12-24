# M2 T36 Vista installation

## S1 observed installation

Admission 54bd2afb18. Owner approved using the available Chinese x86 DVD,
Ultimate, accepted its license and requested no key with activation deferred.
The earlier session ended at edition selection. Before starting again,
the fixed disk still had a blank first sector. Only the additional 15 GiB
vista.vhd was used. No host disk attachment or other guest disk changes.

- Used the T612 S3 preview from 23bc5bcc57, 832921 bytes, SHA-256
  2dbe0302f31d76d001a251174ebd9c38288380051f1a83a592167cb98dec5106.
  Normal visible Default desktop, standard keyboard interaction, no Setup
  switches. Separate local INI with LSI and usb,cdrom,fdd,hdd. Read-only
  Windows DVD attachment, fixed disk Direct. Daily INI unchanged.
- Custom Setup saw one unallocated 15.0 GB disk. Automatic partition,
  copy, expansion, features, updates, restart, completion, first user
  runos (no password, offline), default computer name and time zone,
  performance assessment, desktop and Start menu passed. No additional
  drivers or guest tools. Winver confirmed Vista Ultimate 6.0 build 6000.
- Welcome Center showed 1 GB and Standard VGA. Display Settings showed
  Generic PnP Monitor, 800x600 at 32 bits. The slider also offered
  1024x768 at 32 bits. Canceled without applying. WMI reported the adapter
  name without mode details. No proof of DWM or a specific theme.
- Guest shutdown returned process code 0. The holder released its mount.
  Verified zero optical drives before launching a fresh RunOS with the
  same order and only the installed disk, now Overlay. Observed the
  desktop by 31.4 s and an interactive Start menu by 41.7 s including
  external observation delays. These are upper bounds, not performance
  benchmarks. Subsequent Device Manager and command prompt launches
  on that boot were not confirmed. Window close ended RunOS with code 0.
  SHA-256 before and after cold boot was
  26d7d9ef4dd61debdb9b8b4ece7e7f12bd2693d1dfcb2fa0a58c2981a9ce56d0.
- No production, test, ABI or binary delta. Reuse T612 S3 Windows
  verification for unchanged inputs. No extra build. Released all
  installation processes and 7729584 temporary bytes, verified empty
  slot and six authorized files. Last free space check 279.02 GiB.

S1 passes the authorized RTM installation and independent boot.
T36 remains open for SP2, recovery and the [display gates](../etc/display-firmware.md#vista-and-windows-7).
The automatic desktop resolution missed the minimum. No SP2 claim.

### M2 T36 S1 Vista installation

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T35 closed at 7e69bf0bf6. |
| Admission And Approval | Owner directed visible Vista installation after T612 S3. Only vista.vhd under the approved media root is added, 15 GiB, no other disk writes. |
| Objective | Boot original DVD on LSI, complete normal offline x86 Setup on a blank fixed disk, eject installer and cold boot to interactive inbox desktop. Identify actual edition and service level. |
| Non-goals | No unattended switches, product keys in records, x64, host disk attachment, other install targets or SP2 claims from RTM. |
| Reference Baseline | T612 S3 23bc5bcc57 preview and T35 handback. |
| Candidate Proposal | [Vista installation](../proposals/m2-vista.md). |
| Files And ABI Surface | RunOS validation, media policy and evidence. No ABI change planned. P1 admission, separate corrective deliveries if required, then evidence. |
| Applicable Rules | Guide reading set, execution, documentation, architecture, coding, source policy and display firmware gates. |
| Verification | Reuse unchanged Windows qualification. Visible x86 setup, inbox desktop, input, current mode, shutdown and detached cold boot. Verify changed inputs by scope. |
| Expected Markers | Setup sees one blank 15 GiB disk and DVD. Desktop and Start menu after independent boot. |
| Asset Needs | Five protected disks plus authorized sixth Vista experiment in Direct. Windows read-only DVD mount. Keep 275 GiB free on O drive. |
| Reporting Requirements | Visible steps, guest errors, actual media build, clock, size and delivery scope. |
| Stop Conditions | Unknown media, license decision, unapproved writes, space, corruption or lost ownership. |
| Exit Criteria | Document actual install and independent boot. Keep unmet SP2 or display requirements explicit. |
| Original Owner Request | 使用现有介质在获准的 15 GB 实验盘上实际安装 Vista，独立启动进入桌面。 |
| Similar-Issue Sweep | Confirm LSI handoff, BIOS disk order, reboot, ACPI and no changes to the five existing disks. |

## S2 Vista RTM RunVBE and RunGuest

Admission 5ea32bf60b. Same visible host desktop, preview and hardware as
S1. Only vista.vhd. Overlay first. PnPUtil imported the package but
automatic selection left Standard VGA active. The compatible list included
RunVBE. Select RunVBE Display Adapter explicitly in Device Manager after
staging with `pnputil -a A:\runvbe.inf` in an elevated guest prompt.
The local x86 package has no publisher signature. Confirmed its prompt
in the guest. Place RunGuest.exe in the current user's Startup folder.
No host driver, policy change, ISO or activation.

The Overlay check compared both files with the guest floppy and confirmed
the retired hint and 824x616 before and after maximizing. S1 disk hash
unchanged. Installed in Direct and removed the floppy. On cold login the
desktop followed a resize to 960x610. Vista Display Settings confirmed
1280x649 at 32 bpp maximized. Restoring and resizing to 664x521 worked.

Without resizing, the initial desktop could still be cropped. The login
helper was running and the registry held 0x02090298 (664x521). Restarting
the helper alone fixed the mode. Overlay instrumentation recorded one
ChangeDisplaySettingsW failure (-1) at 12437 guest ms, still 800x600
at 17562 ms. This establishes rejection, not a specific internal Windows
cause. Retire the diagnostic package. On this transient login failure
only, leave the existing stop, registry and mailslot waits armed for one
two-second retry. A new message takes precedence. No periodic wakeups.

P2 c8a6730c38. Patched Overlay boot fit 664x521 untouched, maximize and
restore passed the 824x616 file and notification check. Replaced only
RunGuest in Direct. Guest fc /b matched. Final helper SHA-256
463268ae4cfc019996cc2bddffd60d01930267bdee011fdbd4df0b32829c937e.
Standalone release kit rebuilt without check.exe. Unchanged driver SHA-256
c2a7d0403648ed0ef66df3ac8bcd8a4c388248ab1c3c1c3fc3bbb172dd5dd474.

Windows run-81dafb34-cf64-4f7b-8f8d-ec669c9724d2, scope from 8fa1052ed6,
30 passed including all 21 RunOS integrations, 46.954 s including build
11.303 s and tests 24.546 s. Preview fcf675975a35ed8dc9c445b326a34912f44186e8a193dc892180c4e5af37273f.
Final published Overlay cold boot without floppy fit 664x521 automatically.
Maximized Display Settings showed 1280x649x32. Restore and Start worked.
Vista warned that some pinned items cannot fit at this height. Window
close shut down cleanly, exit 0. No throughput or latency benchmark.
Initial delivery review lacked staging. Corrected index and passed review
without repeating tests.

Quality review: the observed failure justifies bounded recovery. Only
RunGuest owns login behavior. No duplicated resize path, public type,
platform dependency or cross-layer change. One flag in the existing
event loop, explained at use. No idle timer or added threads. Existing
guest check for both files and mode, distinct from host tests. +12/-3 C
lines, preview still 832921 bytes. Cleared 8325697 scratch bytes and
verified empty slot. 279.02 GiB free. No frozen edits. Daily INI untouched.

S2 closes the RTM add-on test only. T36 stays open for inbox display,
recovery and SP2 qualification. No WDDM, Aero or other edition claim.

### M2 T36 S2 Vista adaptive display

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S1 at 19b6dca264. |
| Admission And Approval | Owner requests Vista drivers and automatic resolution on the visible desktop. |
| Objective | Qualify RunVBE and RunGuest installation, resize and persistent login on Vista RTM x86. |
| Non-goals | No SP2 claim, WDDM, other disk writes or activation. |
| Reference Baseline | S1 inbox 800x600x32 and T612 S3 preview. |
| Candidate Proposal | [Vista installation](../states/QUEUE.md). |
| Files And ABI Surface | RunOS guest package and evidence. P1 admission, corrections if necessary, then results. No host ABI planned. |
| Applicable Rules | Guide reading set, execution, documentation, architecture, coding, source policy and display firmware gates. |
| Verification | Overlay first. Verify driver, Startup helper, arbitrary resize, maximize, restore, shutdown and persistent cold boot. Reuse unchanged product gates. |
| Expected Markers | Real guest mode tracks committed window size and verified package files. |
| Asset Needs | Only the approved Vista disk, add-on floppy and 275 GiB free on O. |
| Reporting Requirements | Screens, mode dimensions, delays, build scope and limitations. |
| Stop Conditions | Unapproved media, space, unknown driver origin or data loss risk. |
| Exit Criteria | Record actual compatibility and remaining display limits. |
| Original Owner Request | 继续啊 搞定驱动 自动分辨率 这些 |
| Similar-Issue Sweep | Check notification permissions, session login and standard VGA fallback. |
