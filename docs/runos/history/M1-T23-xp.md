# M1 T23 Windows XP

## S1 media and boot

| Field | Contract |
| --- | --- |
| Identifier Mode | New M1 T23 S1 after T22 S1 P4. |
| Admission And Approval | Owner approved XP draft, 4 GiB, screenshots and media limits. |
| Objective | Verify media and space, isolate source, boot DOS and start original text Setup. |
| Non-goals | No host installer, optical drive, additional controller or protected material in Git. |
| Reference Baseline | 463ecbc86 and T19 transfer. |
| Candidate Proposal | [XP](../proposals/m1-xp.md). |
| Files And ABI Surface | RunOS media policy, storage fixtures and corresponding test consumers. No production ABI planned. |
| Applicable Rules | Guide reading set, shared execution, documents, coding, architecture and source policy. |
| Verification | Original XP in guest, RunOS only integration, unchanged preview hash if applicable. |
| Expected Markers | GRTMPVOL_EN, two FAT copies agree, original WINNT, text Setup. |
| Asset Needs | One local 4 GiB fixed XP VHD in assets/runos. Keep both Win2000 disks intact. |
| Reporting Requirements | Screens without secrets, timing, free space, failure and cleanup records. |
| Stop Conditions | Projected free space at or below 250 GiB, unexpected media or data loss. |
| Exit Criteria | Verified staging and Setup entry, preserved source, delivery checks. |
| Original Owner Request | Execute XP per draft. Two disks maximum per Windows version. |
| Similar-Issue Sweep | All RunOS test VHD producers, cleanup and disk ownership. |

RunOS owns build/t23 for scripts and logs only, 64 MiB. Retire scratch
after evidence. Stop on no progress for ten minutes, inspect before retry.
Keep one working disk across restarts. S2 GUI and drivers, S3 applications,
DMA, LBA48, restart, cold persistence, S5 and performance handoff.

### S1 interrupt delivery extension

The owner's standing authorization for non-frozen shared fixes applies.
The owner requires interactive WINNT without switches. The release stopped
at the source prompt on two attempts. During the first investigation an
explicit source command was typed and cleared with Escape before execution.
Repeat with the normal interactive command. No Setup step may be bypassed.

Add Shared x86-core-whp executor interrupt delivery, matching Machine test
and manifests to this packet. No change to the public ABI, Soft, firmware,
guest code, other App code or frozen components. RunOS uses native LAPIC
with legacy PIC before OS takeover. NXVM, MyOB300 and MyPC110 WHP keep
the non-LAPIC register set. Check IF, interrupt shadow, NMI, pending
delivery, reset and single acknowledgement. Run the affected shared
checks and builds, only RunOS App integration and real XP. Keep separate
RunOS governance, Shared fix, RunOS storage fixtures, affected publication
by owner and evidence commits. Preserve T22 PIC and ACPI behavior.
