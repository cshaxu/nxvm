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
