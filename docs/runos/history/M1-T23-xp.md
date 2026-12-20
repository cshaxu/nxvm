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

### S1 media and hardware observations

The approved SP3 English VL CD matched the proposal SHA-256, GRTMPVOL_EN
and WIN51IP.SP3. One 4294967296-byte fixed payload plus footer.
MS-DOS 6.22 and SMARTDRV, FAT16 at sector 63, 204 translated cylinders
of 255 heads and 63 sectors. Both FATs identical before boot. All 7057
files (612240757 bytes) staged below C:\XP. Guest entered I386 and ran
WINNT with no switches. No host Setup or boot menu override.

The processor repeatedly returned cancellation at F000:BDE8 with
IF set after STI/HLT. Enter did not cause another port 60 read.
Releasing only HaltSuspend together with the accepted interrupt gave
vector 9 and two port reads, then normal copying. One Enter again at
DOS completion initiated Setup restart. Cold boot retained both options.
Keep the local APIC disabled profile's register set unchanged.

Text Setup then stopped twice at 7E/C0000005, EIP 8019F998. The guest
exception context contained ECX 400h at RDMSR (machine-check bank 0).
Extend Shared delivery to native APIC CPUID consistency. A local WHP
probe rejected the mask before ProcessorCount with 80070057. After count
the leaf 1 EDX changed from 078BFBFF to 078BBB7F. Only MCE and MCA
were cleared. No invented MSR results. Guest code checks APIC retained
and both bits absent. On the same media automatic hardware detection
then reached Welcome. Enter, owner-authorized F8, keep C: (1600 MB FAT,
341 MB free), choose the 2494 MB unpartitioned space. Setup created
D: (2487 MB) and started its default full NTFS format.

### S1 acceptance

D: full NTFS format reached 100%, disk check and file copy completed.
Setup restarted itself, displayed the XP logo and entered graphical
Setup on the same disk. Frames 1660/1763, 2226, 2294, 2314 and 2356
from the instrumented WHP build. This proves takeover, not release
desktop qualification. Retain the live installation for S2.

Windows build run-7da2f0d0-c3f3-4a27-bfe4-8b9733db0af5 53.623 s,
publish run-98d455bc-93db-442a-a1a1-8d40f7459efc 8.861 s,
test run-f4a7c068-38a6-484b-b8db-dcd6713033db 50.970 s.
Passed affected checks and 21 RunOS integrations, no other App
integration. P3 Shared and P4 RunOS delivered separately. P5 refreshed
three WHP consumers. P6 preview SHA-256
3bca3992d9b90e9a47b242bbc6d160eb388a44353c2d5a2f49513000a9bdf51f.

Review: no duplicate interrupt retries or synthetic completion, no
product logic in Core, one accepted interrupt update and an explicit
feature mask. No added model dispatch. Matched Machine regression and
RunOS product fixtures. 113.454 s total phased acceptance. Coordinator
retains active build/t23 control and observations through guest exit.
Only assets/runos holds VHDs. Initial free space 249.33 GiB, recovered
to 254.73 before allocation and 251.68 during GUI Setup.

## S2 graphical installation

| Field | Contract |
| --- | --- |
| Identifier Mode | Continue M1 T23 S2 after 54b7a7090. |
| Admission And Approval | Same owner XP approval and no switches. |
| Objective | Observe graphical Setup, first desktop and native device identity. |
| Non-goals | No unattended answers, guest patches or separate installation. |
| Reference Baseline | S1 P6 release and live S1 installation. |
| Candidate Proposal | [XP](../proposals/m1-xp.md). |
| Files And ABI Surface | Local guest only, evidence and status. No ABI change. |
| Applicable Rules | S1 reading set and current owner storage limits. |
| Verification | Interactive screenshots and guest device inspection. Reuse unchanged S1 delivery. |
| Expected Markers | Setup completion, shell and ACPI identity. |
| Asset Needs | Same single 4 GiB XP disk. No additional disk. |
| Reporting Requirements | Omit credentials. Record GUI transitions, failures and timings. |
| Stop Conditions | S1 space and progress constraints, changed media or missing desktop. |
| Exit Criteria | Real desktop and hardware inventory, working preview for S3. |
| Original Owner Request | Normal installation without skipping steps. |
| Similar-Issue Sweep | Inspect guest drivers, disk and processor at handoff. |

P1 admission, P2 findings. Carry forward S1 controls until normal
shutdown. S3 owns release cold boot, driver, applications, persistence,
DMA and addressing evidence. No unrelated integrations.

### S2 observations

Graphical Setup ran uninterrupted from text takeover. Locale, owner,
accepted local key (not captured), computer name, blank password and
Pacific time. No switches or answer file. Frames under O:/tmp/runos-xp-
with suffix .png. Host elapsed between observed frames, including guest
UI and interaction. Not release speed. Start menu items 3525, register
components 3735, saving settings 4116, removing temporary files 4761.
Registration to settings 544 s, settings to cleanup 921 s. Automatic
restart, XP Professional and MS-DOS on the original 30 s boot menu.
XP logo 4835. Inactive Display Settings required Alt+Tab then Enter.
Welcome 4975, themes, Messenger, desktop update and Outlook Express,
Explorer 5088, responsive Start and Run 5098/5107. About 364 s from
logo to first desktop with first-use setup and manual focus delay.

Device Manager 5166/5191/5217/5249: ACPI Uniprocessor PC, AMD Ryzen
AI 9 HX 370, Microsoft ACPI-Compliant System and fixed feature button,
PCI bus, standard dual channel PCI IDE, primary device 0 Multi-Word
DMA Mode 2. IRQ 1 keyboard, 8 clock, 9 ACPI, 12 mouse, 14 IDE.
These identify APIC HAL and SCI assignment, not an injected SCI test.
PM timer reads B008. Only Video Controller lacked a driver. VGA 640x480.
Turn Off 5266, shutdown 5293, monitor ACPI S5 power off, Machine stopped,
process returned zero. One Direct disk, no forced termination. Release
hash rechecked against S1. No production changes. Reuse S1 receipts.
S3 retains coordinator controls through final release checks.

## S3 release and persistence

| Field | Contract |
| --- | --- |
| Identifier Mode | Continue T23 S3 after f0cc5cab7. |
| Admission And Approval | Owner XP draft and same disk budget. |
| Objective | Release boot, install RunVid through XP, exercise apps, storage, restart and shutdown. |
| Non-goals | No guest modifications to automate Setup. No large XP disk. |
| Reference Baseline | S1 preview and receipts, S2 installed disk. |
| Candidate Proposal | [XP](../proposals/m1-xp.md). |
| Files And ABI Surface | Evidence, status, queue, offline guest C driver files. No ABI edit. |
| Applicable Rules | S1 rules, storage and guest constraints. |
| Verification | Release EXE, original guest, actual DMA and separate extended sector fixture. |
| Expected Markers | Working display, saved data after cold boot, normal shutdown. |
| Asset Needs | One fixed XP VHD. No host access while attached. |
| Reporting Requirements | Screens, mode, resource evidence, timings, limitations and cleanup. |
| Stop Conditions | S1 conditions, wrong disk, missing driver or lost writes. |
| Exit Criteria | Complete XP qualification and review, preview and remote verified. |
| Original Owner Request | Run the normal installation and provide screenshots. |
| Similar-Issue Sweep | Driver, power and disk across boot boundaries. |

P1 admission, P2 evidence and review. Keep RunOS-only integration
and reuse unchanged S1 delivery if hashes agree.

### S3 input correction

The release installed RunVid and restarted into 800x600x32. After
Display Properties, sending left Windows plus R lost the window during
the chord and the monitor reported Machine error. Preserve the failure.
E0 5B exceeds the mapper's 58h limit. Unlike the NXVM input consumer,
RunOS propagated unsupported mapping to the execution clock. Extend S3
to RunOS board input and the existing window VER integration. An absent
key produces no bytes. Preserve scan-set lookup and hardware errors.
No new key layout, Shared edit or ABI change. P2 correction, P3 refreshed
preview, P4 evidence after full RunOS and actual desktop checks.

### S3 storage amendment

The owner raised the O: free-space floor during S3. From this point
use 275 GiB instead of the earlier S1 limit. Observed 299671683072
bytes available (279.09 GiB), one fixed XP disk and both SP2 disks.
No second XP allocation. Use Overlay for isolated hardware diagnostics.
