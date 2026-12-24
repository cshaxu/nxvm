# Vista installation

Use [display gates](../etc/display-firmware.md#vista-and-windows-7) and [media policy](../etc/operations/policy/source-policy.md#local-test-disks).

### M2 T36 S1 Vista installation

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T35 closed at 7e69bf0bf6. |
| Admission And Approval | Owner directed visible Vista installation after T612 S3. Only vista.vhd under the approved media root is added, 15 GiB, no other disk writes. |
| Objective | Boot original DVD on LSI, complete normal offline x86 Setup on a blank fixed disk, eject installer and cold boot to interactive inbox desktop. Identify actual edition and service level. |
| Non-goals | No unattended switches, product keys in records, x64, host disk attachment, other install targets or SP2 claims from RTM. |
| Reference Baseline | T612 S3 23bc5bcc57 preview and T35 handback. |
| Candidate Proposal | [Vista installation](../states/QUEUE.md). |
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
