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

### S3 acceptance

Release 55436a24a followed the earlier RunVid 1.1 Device Manager
installation (9271), restart and 800x600x32 desktop (9420, 9451).
Win+R no longer stops the machine. Unsupported Windows keys remain
unmapped. Ctrl+Esc, R and Notepad worked. After the input failure
XP started in 640x480x4 despite RunVid running at PCI 0:3.0. Saved
"runos xp t23 526" in D:\T23.TXT, shut down via S5 and read it back
in a new process (13113). D: free 1211969536 bytes. The 4 GiB guest
cannot address the LBA28 boundary. Separately runos.lease exercised
0x0fffffff and 0x10000000 and verified the next sector write. Do not
infer XP large-disk support from the fixture or DMA mode.

RunVid 1.2 reports one fixed monitor without DDC. Device Manager
15424/15443 verified detection and version. This alone did not switch
modes. The temporary Overlay inventory showed RunOS primary and
800x600x32 at 60 Hz plus two VGA modes (21099). No change from the
discarded class/compatibility experiments. In XP Display Properties,
Settings, Advanced, Adapter, List All Modes, selecting true color led
to a real BAR control write (21309). Removed the inventory tool after
detachment and verified the FAT changes. No forced registry setting.
Direct selection 23174/23181, S5 23212 and fresh process using
3f1aad073 retained the setting (25063, 25089). These are local frame
references, no guest content in Git. First sample to observed desktop
128.81 s including boot menu and concurrent tool activity. Not a
controlled performance comparison.
Desktop sample 25091-25107, 2.939 CPU s over 23.195 s (12.67%
of one core just after login). Above 2% challenge. Transfer settled
idle, startup and input latency to paired performance. Shutdown 25126,
ACPI S5, Machine stopped, zero exit.

Input build and publish 57.941/7.112 s. Test 40.611 s failed guest-pci
before input. Resume 18.105 s. Monitor package build and publish
27.873/7.310 s. Test 37.175 s failed guest-qualify before DOS date.
Both VP status 5 reason 7 like T22, cause remains open. Retain failures
run-1a5acbd4-bb2d-4735-9850-85b2ec40f963 and
run-d058e5a8-0a76-42a6-8659-c69256a90a71. Each unchanged resume
ran only one failed and three pending batches. Final 18.201 s receipt
run-7ab9bb24-c926-4cce-b9a9-777b1527ff65, 21 RunOS integrations, none
excluded, no other App integrations. Native driver and INF byte-identical
to installed package. No new SP2 driver installation claimed.

Review: keep unsupported keys at the input boundary, monitor enumeration
in the guest miniport and execution fixes in WHP. No duplicate CPU or
guest path, new dependency or public ABI. Single monitor branch, existing
mapper and matched package and input checks. Preserve old assertions.
Frozen trees match 312e4595. All T23 processes exited. Retired build/t23
and spent fixture and release scratch, retaining receipts, local screens,
metrics and diagnostic logs for performance handoff. Over 279 GiB free
at shutdown. Only xp.vhd added, no host install, disk or key in Git.

## S4 XP performance correction

| Field | Contract |
| --- | --- |
| Identifier Mode | Corrective after 0bd4770e0, latest closed numeric T, no successor admitted. |
| Admission And Approval | Owner reopens T23 to address slow XP startup and high initial desktop CPU. |
| Objective | Attribute XP exits and waits, correct measured overhead and verify the release. |
| Non-goals | No paired SP2 campaign, new hardware, guest edits or timer shortcuts. |
| Reference Baseline | S3 cold 128.81 s including menu and early desktop 12.67% of a core. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) and [performance](../design/PERFORMANCE.md). |
| Files And ABI Surface | RunOS, implicated unfrozen Shared paths and matched tests only. No planned ABI changes. |
| Applicable Rules | Product reading set, execution, coding, architecture, documentation and source policy. |
| Verification | Affected Windows builds and units, only RunOS integration, frozen trees, real release. |
| Expected Markers | Unaltered menu, logo, 800x600 desktop, measured idle, controls and exit. |
| Asset Needs | Existing xp.vhd Overlay, ACPI. Coordinator build/t23 scratch under 64 MiB, retire after exit. |
| Reporting Requirements | Phase times, exit mix, CPU, failures, preview hash and remote. |
| Stop Conditions | Projected free below 275 GiB, wrong disk, ten minutes stalled, unverified behavior. |
| Exit Criteria | Measured benefit, preserved behavior, honest remaining gaps and reviewed delivery. |
| Original Owner Request | Reopen this task for performance. |
| Similar-Issue Sweep | Active and halted paths, display handoff, reset, input and interrupt ordering. |

P1 admission, measured fix and matched coverage by owner, release and audit.

### S4 measurements and disposition

The native LAPIC guest produced no HLT exits in the sampled DMA burst.
In one-second buckets at the logo the VP returned 55-62 cancellations
and 64-70 IDE PRD register accesses. The 1 ms service ceiling did not
bound host dispatch latency. BM START could leave the guest waiting
for an IRQ whose transfer was pending outside the current Machine run.
PIO inter-sector service (100 us) does not govern that DMA path.

A temporary high-resolution VP timer produced about 615 cancellations
per second and late desktop samples above 15% of a core. Rejected.
A separate early-return probe reached a sampled desktop at 78.26 s
from first frame, with zero DMA faults. Neither probe is release timing.

Shared 324dcd679 adds an executor-thread budget yield to Base. Both
backends finish the service operation and honor existing stop precedence.
Soft retains pending retirement waits. Reset the per-Machine flag at run
entry. No extra cancellation, reset, port read or change in guest time.
RunOS a5fd0eb70 requests it on the START rising edge only. The existing
paused PRD, memory authorization, staging, IRQ and error owners stay
intact. An early START with no command keeps the old pending path.
No new polling, execution branch in consumers or controller-specific
logic in Core. One linked consumer checks two OUT boundaries and HLT
on Soft x86 and x64 and WHP x64. Existing RunOS DMA coverage retained.

Release 219dfc7cd, SHA-256
4736f1016dd1b874b54921cc9ca5a777b314b9d41278f2489b8e5cb1c53bb5fa.
Private desktop, ACPI, existing 4 GiB XP Overlay, no arguments. No
parallel build or tests. Time from process creation, first observed
text 1.505 s, VGA 38.020 s, linear 55.937 s, green Start button
92.402 s (30059, visually checked). Original menu included. First
text to desktop 90.897 s versus S3 128.813 s. S3 was Direct with
concurrent tools and manual observation. One sample, no causal ratio
or median. No claim of improved idle. First 24.36 s at desktop 30.92%
versus S3 early 12.67%. From 30-60 s 12.50%, 60-90 s 7.41% of one
logical CPU. Transfer launch background activity, native idle wake
cost and the unmet 2% target to paired performance. Pause/quit OK,
guest 207.798 s, host active 207.805 s, IDE DMA 82408960 bytes in,
11284480 out, no faults.

Build run-e9f754af-cdff-43bd-b5ca-ed7e3c6bb346 709.658 s,
publish run-7eb3ff99-fa18-43a6-bd4a-d1662ce0152a 7.753 s,
test run-816cc5ab-9920-4271-ac21-9f4fab61f19c 181.248 s.
Windows both widths, 17 releases plus preview, all selected checks
and 21 RunOS integrations passed first time. Excluded 143 unrelated
integrations. Frozen trees match 312e4595. All processes exited.
Retired 69094070 bytes of S4 scratch including build/t23. Keep local
metrics for performance handoff. No new disk, O: remained above the
275 GiB floor at all checks. T23 correction closed. M1 remains open.

## S5 XP startup

| Field | Contract |
| --- | --- |
| Identifier Mode | Corrective after edb938b61, last numeric task with no successor admitted. |
| Admission And Approval | Owner requests 20 s XP boot. |
| Objective | Measure from XP selection to visible taskbar and confirm usable desktop within 20 s. |
| Non-goals | No boot menu edits, guest service suppression, snapshots or modified Setup. |
| Reference Baseline | S4 published 92.402 s including 30 s menu. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) and [performance](../design/PERFORMANCE.md). |
| Files And ABI Surface | RunOS and measured non-frozen shared execution paths, matching checks. No planned ABI change. |
| Applicable Rules | S4 reading set, product governance, coding, architecture, execution and source policy. |
| Verification | Real XP, affected Windows coverage, RunOS-only integration and frozen pin. |
| Expected Markers | Menu, logo, login, desktop and keyboard response, clock and DMA integrity. |
| Asset Needs | Existing XP Overlay ACPI. Coordinator retires build/t23 scratch under 64 MiB after exit. |
| Reporting Requirements | Report time boundaries, space, coverage and measured limits. |
| Stop Conditions | Projected O: below 275 GiB, wrong media, no progress for ten minutes. |
| Exit Criteria | 20 s measured release, preserved checks, delivery and audit. |
| Original Owner Request | Continue to 20 seconds. |
| Similar-Issue Sweep | Native execution, port and memory, time and storage. |

P1 admission, measured correction with tests by owner, delivery, evidence.

### S5 native APIC cost

Diagnostic only at 5649fc795. Private desktop, original xp.vhd Overlay,
RunVid, ACPI Uniprocessor PC, normal boot. Count WHP runtime, intercept
and APIC sets on VP 0 once per second at a returned exit. No menu edits.
The first probe saw elevated nested intercepts. The second separated
their time from total hypervisor time and correlated APIC counters.

| Observation | From launch | From Enter |
| --- | ---: | ---: |
| Enter at sample 32003 | 5.995 s | 0 |
| First 640x480 sample 32007 | 12.140 s | 6.145 s |
| First 800x600 sample 32017 | 28.013 s | 22.018 s |
| First visible taskbar 32040 | 63.239 s | 57.244 s |

Samples spaced about 1.5 s. The counter window (VP log
rows 6 through 63, delta 57.031 s) near selection through desktop
recorded 32.227 s hypervisor time including 30.439 s nested intercepts
and 1.261 s I/O instructions. 9,324,389 nested intercepts, 9,188,329 APIC
MMIO accesses and 9,156,451 TPR accesses. These counters overlap.
They are not additional RunOS exits. From row 28 to 63 alone, 22.629 s
of nested intercepts and 7,028,491 TPR accesses. No per-register time
is available. Even subtracting all nested time leaves roughly 27 s
at this workload. Early VP exits include BIOS PIO, planar graphics
and PCI enumeration. Retain the documented SP2 100 us PIO constraint.

Both probes exited with status zero by monitor. Target missed before
input qualification. No production change, release claim or acceptance.

### S5 hardware selection

The owner authorizes hardware variations to improve measured performance
and compatibility. Prefer the existing x86-core and x86-nxvm components,
including 8259 routing. Keep the APIC installation, existing defaults and
other machines usable. Select by supported hardware capabilities, never
by detecting a guest name in the Core. Keep ACPI power, clock, PCI and
DMA functional and check native input, restart, desktop and shutdown.
First test the alternative Microsoft ACPI PIC HAL offered by XP Device
Manager in a disposable Overlay. This identifies the HAL cost separately
from changing the board. No guest binary patches, forced HAL, unattended
installation or substitution of a reset for cold boot. A separate normal
installation requires room for 4 GiB above the 275 GiB reserve. Use only
assets/runos for disks, at most two XP images and two Windows 2000 images.

### S5 single-board HAL observation

No host rebuild. In the S4 release on the existing ACPI board, use
Device Manager, Computer, ACPI Uniprocessor PC, Update Driver, local
choice, Show compatible hardware, Advanced Configuration and Power
Interface (ACPI) PC. XP itself offered the signed PIC HAL. See the
[KB 309283 archive](https://ftp.zx.net.nz/pub/mirror/ftp.microsoft.com/MISC/KB/en-us/309/283.HTM).
Use neither Standard PC nor a forced driver.

XP Overlay, 33071 original, 33130 compatible selection, 33145 install,
33172 restart. From queued Enter to first green taskbar sample about
18.2 s (33205). XP enumerated devices and requested another restart.
After that restart, 640x480 at 4.8 s, 800x600 at 14.0 s, taskbar at
17.2 s (33260). Ctrl+Esc sent at 16.8 s, Start visible in 33262
at 20.2 s. Device Manager confirmed ACPI PC at 33279. Guest Turn Off,
ACPI S5 power off, Machine stopped, monitor quit and process exit 0.
About 1.5 s sampling, times estimated from command and sample clocks.
These are resets within the same VM, not a persisted cold start or
proof of sub-20 s input response. No new board, firmware, APIC switch,
VHD or host production change required for this observation. Original
XP media unchanged. No assumption about other Windows versions.

### S5 persisted configuration and acceptance

After the Overlay proof the owner authorized in-place changes to verified
installations without backups, superseding retention of the original XP
HAL. Only the existing XP disk changed. No copied media, no user INI
edit, no new machine type. In Direct mode XP installed the same compatible
HAL (34079, 34094). Its first restart took about 21.4 s to the taskbar.
Device discovery required another restart (34163), about 19.2 s to the
taskbar. Normal Turn Off, S5, monitor quit, process exit 0.

Start a fresh release process on that persisted disk in Overlay with
[machine] acpi=on. No resume, menu timeout edit or Setup parameter.
Sample client pixels and process age. Send Enter at sample 35003 and
Ctrl+Esc on the first green taskbar. Detect the open menu by its white
application pane and confirm the rendered menu visually at 35190.

| Event | Sample | Process seconds | Seconds from selection |
| --- | ---: | ---: | ---: |
| XP menu Enter | 35003 | 6.022 | 0 |
| VGA 640x480 | 35047 | 10.881 | 4.859 |
| RunVid 800x600 | 35125 | 19.542 | 13.520 |
| Taskbar | 35147 | 22.043 | 16.021 |
| Start menu visible | 35148 | 22.248 | 16.226 |

One cold VM launch with host caches intact. Approximate 0.1 s sampling,
0.205 s between the last two samples including key delivery. No latency
percentile or 20 s end-to-end claim. Device Manager confirmed ACPI PC
and primary IDE Multi-Word DMA Mode 2 (35251, 35276). Clock advanced
from 12:05 to 12:06. Closed the open property dialog on shutdown warning.
ACPI S5 confirmed, monitor quit, exit 0. No claim for other installations.

The selection goal passed on the published S4 executable, SHA-256
4736f1016dd1b874b54921cc9ca5a777b314b9d41278f2489b8e5cb1c53bb5fa.
Reuse S4 Windows acceptance unchanged. No diff from 219dfc7cd in src,
test, tools, cmake or tracked assets. Eight frozen trees verified against
312e4595. No new production logic, ABI, layering, complexity, duplicate
test or build. Four documentation checks, RunOS check and diff required.
Retire controller scratch after exit. Keep the measurements and selected
screenshots outside build. T23 closed, no successor admitted.

## S6 ten second XP desktop

| Field | Contract |
| --- | --- |
| Identifier Mode | Corrective after 848ebe606, no successor admitted. |
| Admission And Approval | Owner requests a ten second interactive XP desktop. |
| Objective | At most 10 s from XP menu selection through visible Start menu on a cold VM. Also report process age. |
| Non-goals | No snapshots, boot menu edits, disabled services, hidden graphics, Setup shortcuts or automatic selection in the product. |
| Reference Baseline | S5 taskbar 16.021 s, Start 16.226 s, process 22.248 s. |
| Candidate Proposal | [XP](../proposals/m1-xp.md), [performance](../design/PERFORMANCE.md). |
| Files And ABI Surface | Measured App or non-frozen Shared paths with matching tests. No planned ABI change. |
| Applicable Rules | S5 reading set, execution, governance, architecture, coding and source policy. |
| Verification | Targeted diagnosis then affected Windows acceptance, RunOS-only integration, release cold boot, frozen identities. |
| Expected Markers | Menu, VGA, RunVid, taskbar, input, DMA, clock and S5. |
| Asset Needs | Existing PIC XP disk in Overlay. RunOS owns build/t23 under 64 MiB through process exit. No backup. |
| Reporting Requirements | Separate phases, sampled costs, result and residual limits. |
| Stop Conditions | O: projected below 275 GiB, wrong disk or stalled guest for ten minutes. |
| Exit Criteria | Cold release meets target and checks pass. |
| Original Owner Request | Continue to ten seconds. |
| Similar-Issue Sweep | PIO, VGA, PCI, interrupt delivery, storage and host execution. |

P1 admission, P2 profile, measured fixes and tests by owner, publication
and evidence. Preserve existing timing and device contracts.

### S6 diagnosis and implementation scope

VP counter probe, original XP in Overlay. Initial half-second bins
12-20 contained 25850 data reads, 54138 status and 27608 alternate
status exits. Bins 21-26 included 59815 low memory exits and 37734
graphics-index exits. Bins 27-30 included 19685 PCI address exits,
19720 master and 19374 slave mask accesses. These are phase samples,
not independent wall costs. XP SP3 used PAE (CR4 20h then 6B8h).
A private PAE walk prototype increased logo cost. Reject it. A scalar
port candidate reached taskbar at 12.875 s vs 11.849 s with the prior
combination. Reject it and fixed host processor placement. Probe 43000
exited 1 before VP logging, cause unresolved. A missed instrumentation
edit was corrected separately. No coverage credited for that run.

BIOS uses 67 F3 6D, ES:EDI and 256 words. Polled timing alone reduced
status reads with little elapsed gain. With direct real-mode REP input
dispatch, full operand callbacks and immediate scheduling of polled
read service, the combined probe 44000 reached VGA at 2.100 s, linear
at 9.965 s and taskbar at 11.849 s. This includes process QoS and a
PAE speculation backoff experiment. No individual speedup inferred.
No 10 s or production claim.

Under standing approval extend to Shared WHP executor and tests, HDC
and board service configuration and matching tests, manifests and
affected Windows releases. Retain supported instructions and delegate
other forms to the SDK. Preserve ATA IRQ and write timing. Only RunOS
opts in for polled PIO reads. Preserve Soft, frozen trees and other
products. No other App integration. Use a process scheduling preference,
never hard-coded CPU placement. Keep separate delivery by owner.

### S6 owner media amendment

Owner requires exactly five persistent samples under assets/runos and
retirement of all other RunOS VHDs. Interrupt host tuning at the probe
boundary. Keep unfinished WHP changes separate. RunOS owns local sample
migration, matching integration paths, guide and local test disk policy.
Shared owns the recovery media identity and its tool guidance. Keep the
installation source separate from the installed OS. Reference only the
canonical local inputs. No backups, no tracked images, no change to other
App fixtures or frozen trees. Verify content and provenance before removal,
guest boot, Direct isolation, Overlay and cleanup. Include changed tests
and recovery proof in S6 qualification. Keep the 275 GiB floor.

### S6 five-disk execution record

See the [mandatory local inventory](../etc/operations/policy/source-policy.md#local-test-disks).
Renamed both Windows 2000 samples and the installed XP sample in place.
Preserved the installed Windows 2000 selection and Overlay. Retired
the detached T13 external GUI boot disk after its digest matched.
Excluded VHDL source files. No disk backups or tracked guest content.

The new 4 GiB fixed XP setup disk contains DOS 6.22, HIMEM, SMARTDRV
and the approved installation source (7057 files, 612240757 bytes).
Readback matched. SHA-256 after Overlay:
400b724e607dec3a23c51aac34bc8a05192a6c4c548f17b6796eefe45aed63a2.
Both setup guests reached DOS and listed I386/WINNT.EXE under their
respective source directories. Neither started installation.

Targeted Windows checks with the existing release graph: two empty
CTest selections earned no credit. Enumerated the RunOS directory and
ran tests 12 through 20. All nine passed in 60.61 s including native
DOS, Direct persistence, graphics, PCI, linear, qualification, SP2
login, VHD and lease. Owner and partial recovery checks passed. An
inventory overlapped lease cleanup and saw an expired fixture. After
exit only the five named VHDs remained across repos.hobby, assets
and tmp on O:. Removed 10662277 bytes of test scratch. Free space
279.6 GiB. No production or ten-second claim. Keep the test and
recovery changes for combined S6 technical delivery by owner.

### S6 graphical boot amendment

Owner now requires both installed guests to show their original graphical
startup and reach an interactive desktop within ten seconds of RunOS
process creation. Supersedes selection-relative timing and the preceding
menu edit exclusion. No resume or suppression of guest services. Include
logon and report any manual delay separately. Preserve the existing
Windows 2000 credentials and login check.

Verified BOOT.INI changes in Overlay, then wrote and read back only the
corresponding sector of each detached installed disk under exclusive
access. Both default Windows entries now have timeout 00. DOS entries
remain. Removed /NOGUIBOOT from Windows 2000. XP retains /noexecute=optin.
Setup media unchanged. Current installed SHA-256:

- Windows 2000 20d59a0b5983364adb160e20b5c4ff9af12cd57c31d1441ca8046e1707582ee8
- XP 9095f5b96d29b3b0b3316968f9b2817330b8592f7b6aea97fa0b24408d49ca71

Diagnostic Overlay process ages, no selection keystroke: XP 48021 VGA
4.542 s, 48097 linear 13.048 s, 48115 taskbar 15.110 s and 48116 Start
15.293 s. Windows 2000 49038 VGA 5.813 s, 49085 progress visible,
49117 linear 14.538 s, 49185 login and 49320 desktop after manual entry.
No unattended desktop timing inferred. Neither meets ten seconds.

Updated the local SP2 check to observe hard disk boot, growing VGA bar
and the original login digest instead of waiting for an absent menu.
Existing product passed runos.guest-sp2 in 22.48 s including both disk
hashes and process teardown. Keep this targeted result separate from
the pending combined S6 release and the performance objective.

### S6 Windows 2000 automatic logon

Owner authorized password removal and automatic logon for the local
Windows 2000 test guest. Supersedes the preceding interactive login
requirement. Changed the local account through Windows Security and
enabled automatic sign-in in Users and Passwords. Clean guest shutdown
to safe power-off before detach. Only win2k_installed.vhd changed.
Keep this isolated test machine offline. New SHA-256:
bb582799308fe6fbe14364bcb612d62017d4e3c8d968e60909138ff954dcceeb.

A fresh published RunOS process with Overlay and no login input reached
640x480 at 6.683 s, 800x600 at 15.014 s and the Start button at 19.562 s
(sample 51148). Desktop visible at 51174. Confirmed Ctrl+Esc opened the
Start menu at 51273 after manual observation. No ten-second claim.

The targeted runos.guest-sp2 passed in 25.80 s including pre/post disk
identity, VGA progress, desktop icons and Start at 800x600, pause and
exit. Pin the stable left 96 columns excluding the animated panel and
clock. Include changed test files in the combined S6 technical gate.

### S6 second candidate scope and targeted evidence

Retain the five canonical media and graphical startup. Extend the WHP
work to the real-mode interrupt-masked immediate input loop. Each read
still completes through Machine. Bound continuations, return to the VP
at unsupported instructions and defer failed PAE probes only. The SP2
8042 loop made 131072 genuine reads. Its observed interval fell from
about 1515 to 94 ms. Preserve existing PIC and historical board timing.
The legacy RunOS board without ACPI exposes the shared drive-less SMC
controller so reset produces IRQ6 and four sense replies. Tracing 3F2
to the next driver access showed a 4000 ms timeout without the response
and 15 ms with it. No floppy image or additional drive.
Include the 32 KiB disk read window with write invalidation and the
host execution-speed preference. No fixed processor selection.

Candidate 61000/62000, process creation through Windows taskbar and
Ctrl+Esc on isolated desktops in Overlay, seconds. XP VGA 3.260, linear
10.358, button 12.233, menu 12.438. SP2 VGA 4.944, linear 9.154, button
13.708, pressed 13.913, menu signature 14.135. Earlier SP2 automatic
logon button 19.562. These are individual development observations,
not release timings. Both exceed ten seconds. Targeted executor,
Machine (including a full 256-word real-mode sector and polling across
budgets), HDC task file, RunOS resources and VHD passed. Combined
technical delivery follows by owner. Do not close on a taskbar alone.

### S6 published checkpoint, still above target

P8 bb21668ea recovery, P9 eac750413 media tests, P10 dfa90828e WHP,
P11 347c56f8d ATA, P12 ba4ed4232 RunOS. P13-P16 f21287738, 703dc18a4,
1b4827847 and 6790e96d8 published 17 formal files and the preview.
Windows build run-92cb3828-b097-4cd9-b4b3-5df6555328d2 324.885 s,
publish run-9b68204e-0fe9-4e82-97ce-9629c429f1bf 8.713 s,
test run-5573fcad-9bf0-4eab-a0b8-a9b94bd4b8be 183.658 s. RunOS
depth, 1414 coverage entries, 1332 JUnit cases in 97 reports, all
21 selected integrations RunOS. Eight frozen trees unchanged.
Preview SHA256 dd585924a88dd58c267890e6f7a25e6b9171bbb6611066f11b461222a1ac3192.

One serial cold process per installed Overlay after tests exited.
Time from process creation via GetProcessTimes to the first sampled
window state in seconds, about 0.1 s sample spacing, not a median.
Detect the bottom-left button, send Ctrl+Esc, confirm menu by pixels.
Capture numbers are observation identifiers, not retained disk copies.

| Guest | VGA | Linear | Button | Menu | DMA read bytes | Faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP 63000 | 3.556 | 11.103 | 12.989 | 13.196 | 84168704 | 0 |
| SP2 64000 | 4.388 | 8.600 | 13.141 | 13.682 | 40038912 | 0 |

XP needs 3.196 s less total. The 7.547 s VGA-to-linear interval
includes storage and PCI as well as graphics. SP2 needs 3.682 s less.
Its 5.082 s linear-to-menu phase alone exceeds the remaining 1.400 s
allowance. Attribute loader and shell delays separately before further
changes. No guest time acceleration, service removal or invisible boot.
Do not claim S6 closure or a ten-second result.

### S6 handoff

The owner extended T23 after P17. Close the S6 delivery boundary with
the performance gap explicitly carried forward, not accepted as met.

## S7 PAE continuation

| Field | Contract |
| --- | --- |
| Identifier Mode | Continuation after S6 P17 4eea1e0d9. |
| Admission And Approval | Owner requests PAE continuation and hardware waits before a single combined release. |
| Objective | Identify the active PAE instruction forms and safely reduce actual VP exits. |
| Non-goals | No firmware edits, DEP changes, snapshots, guest clock scaling, service suppression or skipped I/O. |
| Reference Baseline | S6 13.196 s XP, 13.682 s SP2. No control runs. |
| Candidate Proposal | [XP](../proposals/m1-xp.md), [performance](../design/PERFORMANCE.md). |
| Files And ABI Surface | Non-frozen Shared WHP, matching tests and manifests. No public ABI change planned. |
| Applicable Rules | S6 reading set, governance, architecture, coding, execution and five-disk policy. |
| Verification | Focused checks then one combined Windows gate at code complete, RunOS integrations only. |
| Expected Markers | Translation permissions and invalidation, exact transfers, interrupt boundaries, real graphical boot and input. |
| Asset Needs | Canonical installed disks in Overlay. RunOS owns build/t23 under 64 MiB until probes exit. |
| Reporting Requirements | Actual guest checkpoints and remaining delays. |
| Stop Conditions | Wrong media, O: projected below 275 GiB, ten minute guest stall or semantic regression. |
| Exit Criteria | Account for PAE path and verify retained changes. T23 stays open until both menus respond within 10 s from process creation. |
| Original Owner Request | Preserve animation, optimize both guests, combine acceptance after implementation. |
| Similar-Issue Sweep | Non-PAE, page boundaries, address width, DMA, flags and unsupported forms. |

P1 admission, targeted probes then code and tests by owner. S8 isolates
hardware waits. Carry all implementations into one final qualification
and publish by owner. Do not claim timing from uninstrumented estimates.

### S7 development handoff

The XP VGA helper issued 86619 native writes from one site (65000).
The initial PAE snapshot alone had zero successes in 8059 attempts.
The temporary miss probe first failed compilation due to newline escaping,
then identified a locked stack OR and an indirect near call after return.
Model the aligned supervisor-stack operation only at the first instruction
with a conditional atomic commit after page proofs. Use existing ALU and
stack semantics. Snapshot full 64-bit entries, retain WHP permissions and
stop at a changed entry. The 71000 diagnostic recorded 31580 residual
native writes at that site but a slower 14.421 s menu. Short continuations
did not amortize translation. Back off unsuccessful and short PAE chains.
75000 recorded 43765 completions in 45799 sampled PAE attempts. VGA
3.820, linear 10.639, button 12.504 and menu 12.706 s. Targeted store
test passed including failed indirect call rollback and 2 MiB pages.
Carry the uncommitted implementation to the combined acceptance per
owner instruction. No release or ten-second claim.

## S8 hardware waits

| Field | Contract |
| --- | --- |
| Identifier Mode | Continuation of T23 after S7 development. |
| Admission And Approval | Owner approved combined delivery and hardware wait investigation. |
| Objective | Attribute quiet intervals and device costs on both graphical cold boots. |
| Non-goals | Do not alter guest time, firmware, services, installed boot configuration or animation. |
| Reference Baseline | S6 P17 and S7 observations only. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) and S7 scope. |
| Files And ABI Surface | RunOS, non-frozen Shared and corresponding tests. No planned ABI change. |
| Applicable Rules | S7 reading set and S6 five-disk amendment. |
| Verification | Focused probes before combined Windows gate, RunOS integrations only. |
| Expected Markers | VGA, RunVid, interactive Start menu, DMA, input and timing. |
| Asset Needs | Same two installed Overlays, same temporary allocation as S7. |
| Reporting Requirements | Distinguish real device waits from guest idle and host cost. |
| Stop Conditions | S7 media and space limits, ten minute stall, or correctness regression. |
| Exit Criteria | Account for material waits and verify fixes. Retain both ten second targets. |
| Original Owner Request | Continue to both desktops with normal graphics and one final gate. |
| Similar-Issue Sweep | ATA, PCI, PIC, RTC, 8042, FDC and HLT. |

P1 admission then targeted work, combined qualification and owner delivery.

### S8 P2 sector and wait evidence

Owner approved a host-only PIO and adjacent port implementation.
No Option ROM, guest driver or firmware change. Extend the S8 surface
to one additive optional Machine port binding and an internal executor
plan callback. Keep the Soft and WHP public contract identical. The
ordinary read provider stays mandatory. Rebuild affected consumers.

XP Overlay 89000 observed BAR4 at C000h, PCI command 0103h and 1416
READ SECTORS commands before the first C8h command. Counted 26392
string reads and 29412 regular plus 26392 alternate status reads.
These are exits, not independent elapsed costs. In 91000 the first
26000 real input requests included 25997 complete RAM sector copies.
Scalar fallback retained three. Start menu appeared at 11.235 s.
After resuming to the next IN DX, 93000 saw 2857 alternate status
exits including writes. Start menu at 10.748 s. XP 97000 suppressed
the paired PIC write exits but reached menu at 11.376 s. Discard
eager short-chain probing and the immediate output extension.

Preserve failed 99000. Machine error after the last early sample
at 1.346 s, no window samples. The observer could quit with status
zero. Require positive render evidence and reject monitor errors.
The cause is unresolved. Narrowed candidate 101000 with diagnostic
failure logging reached VGA 2.620, linear 8.983, Start 10.951 and
menu 11.168 s. This does not clear the failed observation.

SP2 Overlay 94000 reached VGA 4.236, linear 8.651 and menu 13.751 s.
100000 reached VGA 4.150, linear 8.451 and menu 13.673 s. The loader
spent about two seconds polling before graphics. Previous samples
showed the F8 prompt. After display takeover there was a distinct
idle interval with about 100 halts per second, next to no disk I/O
and a disabled login dialog. The secondary channel probe gap was
0.969 s and 0.985 s with changed absent-device reads. Discard that
trial. No clock change, skipped input or service suppression.

Store, port map and HDC task file development tests passed after
correcting the HDC suite invocation. The standalone HDC target did
not exist and invoking the suite without a case returned 2. The
first continuation histogram generator failed to parse, corrected
for 96000. No release, new baseline or ten-second pass. Carry all
source changes forward for combined acceptance. Keep side proposals
separate.

### S8 P3 XP continuation and boot thread observations

Development only. Merged indirect register CALL and PUSH with the
existing memory operand completion. The stack change remains tentative
until a supported transfer. Preserve the completed REP INSW cursor on
a failed next instruction and use it directly on success. No new guest
code or timer policy. Store and WHP Machine development tests passed
after fixing a const mismatch and fixture setup. A diagnostic variable
collision was corrected before sampling. Interrupted probe 105000 has
no result. Discard the 107000 probe policy (11.264 s).

| Overlay | VGA | Linear | Button | Open menu | DMA faults |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP 115000 | 2.413 | 7.065 | 9.072 | 9.278 | 0 |
| XP 127000 | 2.240 | 6.023 | 7.963 | 8.172 | 0 |
| SP2 132000 | 4.222 | 8.340 | 12.705 | 13.255 | 0 |

Seconds from process creation, same Ctrl+Esc criteria as S6. Separate
observations, no isolated attribution. 117000 counted 10584 memory
exits and 271447 port exits. 119000 observed real indexed VGA pixels
but the fade only reached RGB 242424 hex. In 123000 vector 30h arrived
48 to 50 times per half second through most of the fade. In 125000
the palette writer waited about 80 ms, then was ready from guest
630 to 1311 ms and again 1402 to 2313 ms while other threads ran.
Do not brighten the palette or advance guest time to fake animation.
XP logo visible but dim. Full progress movement remains unconfirmed.

128000 and instrumented 130000 inherited XP acpi=on by mistake.
Menu 22.443 and 22.609 s. These are wrong-profile observations.
The legacy SP2 installation relies on the S6 drive-less controller.
132000 used the actual hand-test INI with only the path resolved.
Never carry the other guest's machine section between probes.

SP2 loader observations at 31B61E, 31B63C, 31B656 and 31B7D9 show
a BIOS tick based three-second deadline overlapping loading, with a
one-second correction when expired. F8 visibility is not an additive
fixed sleep. Three login gaps measured 1.833, 1.832 and 1.822 s with
183, 183 and 182 halts. This shows idle time, not which service or
timer is responsible. No guest logon, boot option or disk edits.
Keep S8 open. Both the ten-second SP2 requirement and combined
qualification remain outstanding.

### Joint delivery register before S9

S6 P17 4eea1e0d9 retained its independent published evidence above.
Both guests missed ten seconds. Do not replace those results with
newer timings. S7 P1 c4752f0a0 covers PAE admission. S8 P1 842f749dd
records the S7 development handoff. S8 P2 fe985b46e and P3 6713d0cdd
record sector, wait and XP observations. Development is handed to S9.
S7 PAE and S8 port implementation, corresponding tests and owner
commits await joint acceptance with S9. Neither has a release pass.

## S9 interactive boot qualification

| Field | Contract |
| --- | --- |
| Identifier Mode | T23 continuation after S8 development. |
| Admission And Approval | Owner approved joint S7 through S9 delivery with separate conclusions. |
| Objective | Resolve remaining SP2 delays and verify both released guests within ten seconds each. |
| Non-goals | No ROM, driver, guest time, services, boot flags or animation changes. |
| Reference Baseline | S6 release and S7 through S8 development evidence above. |
| Candidate Proposal | [XP](../proposals/m1-xp.md) with the ten-second amendment. |
| Files And ABI Surface | Existing S7 and S8 surface, corresponding tests and RunOS records. |
| Applicable Rules | S7 reading set, five-slot rule and S8 limits. |
| Verification | Targeted development then one cumulative Windows Large gate. Only RunOS integrations. |
| Expected Markers | Correct per-disk machine, original graphical boot, DMA fault count, menu response. |
| Asset Needs | Use existing installed Overlays, no copies. Keep O: above 275 GiB and S7 limits. |
| Reporting Requirements | Map component commits and accepted build, publish and test receipts to each S. |
| Stop Conditions | S8 correctness, media, free-space and guest limits. |
| Exit Criteria | Both released cold processes reach an interactive Start menu within ten seconds each. |
| Original Owner Request | Continue XP execution optimization and investigate SP2 concurrently. |
| Similar-Issue Sweep | Distinguish HAL profiles, timer deadlines, device probes and service waits. |

P1 admission, then targeted fixes and joint owner deliveries, final
receipt mapping and status reconciliation. No archival rerun.

### S9 P2 scope correction and development measurements

P1 6f1a73eb0 omitted the existing S9 mouse and pacing work from its
brief. Include host input queue, PS/2, IRQ12, guest cursor, frame
capture and presentation. Audit fixed-phase deadlines without bursts,
halted wake policy, slow movement, reversals, dragging and scrolling
after idle and under load. Keep deltas, button order, capture/release,
pause, resume, mode changes and device timing. Measure changing frames,
spacing, p50/p95/p99 visible latency, drops, static publications, idle
CPU and wakes on both guests. Target 60 FPS and p95 at most 20 ms.
No substituted host cursor. Evaluate 120 Hz only with evidence.
Include RunOS machine and matched tests in the joint gate.

134000 observed secondary control writes at 5219 and 6204 ms on
the legacy SP2 profile. During login, 9250 through 11000 ms had
about 25 halts per 250 ms. Two disk writes at 10063 and 11063 ms.
All times in this paragraph relative to first VP service. 136000
measured 665 ms of continuation work in six quarter-second buckets
near 6.3 to 7.8 s. The outer interval counter includes double
counting across halted returns. Do not use it for wall attribution.

After short port speculation misses, defer probes for protected
guests independently of memory speculation. Keep real mode and
actual device operations. Store and WHP Machine probes passed.
Uninstrumented development measurements, same S6 criteria:

| Guest | VGA | Linear | Button | Menu | DMA read bytes | Faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SP2 138000 | 4.136 | 7.871 | 11.986 | 12.419 | 40038912 | 0 |
| XP 139000 | 1.905 | 6.118 | 8.113 | 8.321 | 84164608 | 0 |

140000 missed the timer layout. 142000 identified a recurring timer.
144000 found one svchost thread with successive guest deadlines 5796,
6798 and 7799 ms. Last idle sample at 7420 ms preceded the third
deadline. A Winlogon timeout at 9947 ms also exceeded the idle gap.
No causal service attribution or guest modification. SP2 remains
2.419 seconds over target. No final acceptance or preview refresh.

### S9 P3 input and frame evidence

Td S8 a64e3b0fd and 3f3a9b419 reviewed the pacing amendment and
queued the four WHP workstreams before native device support.
Technical scope includes concurrent Machine budget yield on Soft and
WHP, using the same existing function signature, plus matched tests
and private RunOS input, display and wake handling. Soft still waits
for retirement. WHP protects VP publication and cancellation. Drain
the RunOS deadline before a halt, reset, pause or later slice.

Independent desktop, same installed Overlays. Inject relative motion
at the Emulator input queue. No host cursor substitution. Observe
IRQ12 assertions, changed scanouts and actual window pixels within
the central 480 by 260 region. Ignore first capture for latency.
39 isolated inputs spaced about 100 ms then 180 alternating-direction
inputs in three seconds. Time to first changed pixels is a proxy
for visible response. It excludes hardware and host raw input and
cannot by itself distinguish unrelated guest paint or establish
final cursor coordinates. No runs credited as release measurements.

| Sample | Queue p95 ms | Last IRQ12 p95 ms | Changed frame p95 ms | Window p50 / p95 / p99 ms | Changed frames / s |
| --- | ---: | ---: | ---: | --- | ---: |
| XP 147 | 15.636 | 17.032 | 37.894 | 28.879 / 41.538 / 42.772 | 50.33 |
| XP 157 | 0.422 | 1.736 | 13.236 | 6.834 / 15.528 / 22.233 | 59.33 |
| SP2 158 | 0.125 | 0.619 | 7.499 | 8.676 / 10.134 / 11.562 | 60 |

157 and 158 each delivered 220 inputs and 660 IRQ12 assertions.
No changed scanout after 7.2 s through 8.2 s. Changing window
intervals p50/p95/p99 were 16.731/19.389/33.043 ms (XP) and
16.722/18.369/19.245 (SP2). No 120 Hz or hardware cursor claim.
Do not count frame coalescing as proof of either lost or lossless input.

The first observer link needed the Unicode entry point. Discard
single cancellation 149 and process timer resolution 151. Local
diagnostic 153 motivated an input-only short service interval.
155 still contained diagnostic kicks, excluded. Verified removal
before 157 and 158. The input changes use the existing
Machine budget and the RunOS wake timer. The schedule follows a
fixed phase and skips missed slots. No catch-up publications.

Windows x64 focused checks passed for scanout, WHP store, actual
Machine overlapping yield with resume and no repeated OUT, and the
same Machine contract linked to Soft and WHP. Pending drag, scroll,
load, pause and wake audit, the remaining SP2 boot gap, graphics
checks and the single joint acceptance. No release credit.

### S9 P4 interaction and timer attribution

Development overlays with the S9 input path. XP 159000 issued the
final Ctrl+Esc during selection. Replace the probe's fixed delay with
a release-frame barrier. SP2 162000 clicked the overlapping Getting
Started page. Leave that guest setting intact and move to the visible
left margin. In XP 161000 and SP2 163000, open Notepad via Run, maximize,
enter 64 lines, Page Up, hold the left button across 30 relative moves,
release and inspect selection. Both retained the highlighted range,
then opened Start and exited. No file save, no wheel claim. These
deliberately delayed menu checks cannot qualify cold boot.

SP2 164000 supplemented port-exit sampling with read-only process
thread-list traversal. The probe tracked 160 thread addresses across
11 observed processes during the gap. Last idle sample at guest 8452 ms
preceded observed service and Winlogon deadlines of 8921 and 11399 ms.
Neither deadline explains the return to activity. Sampling omits some
threads and dispatcher objects. Keep the gap unresolved. No change
to guest timers, configuration or disk, no ten-second claim.

### S9 P5 stopped-motion and boot probes

165000 XP and 166000 SP2 used two equal and opposite input events.
After each event allow 400 ms, then sleep the observer for 3.5 s.
Process CPU includes background guest work. Count returns through
the two-event wait with no cancellation task and linear scanout
attempts/publications. No polling the window during these intervals.

| Guest | Wall ms | CPU ms | Wait returns | Scans | Published |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP | 3503.535 | 140.625 | 0 | 208 | 2 |
| XP | 3502.308 | 296.875 | 0 | 208 | 1 |
| SP2 | 3514.701 | 109.375 | 351 | 211 | 1 |
| SP2 | 3501.886 | 140.625 | 350 | 210 | 0 |

Together 6.24% and 3.56% of one logical CPU respectively. Not steady
idle or a count of every wake. No conclusion about redundant updates
from counters alone. The two-percent challenge is not demonstrated.

167000 and 169000 armed the one-shot even without input. Graphical
Ctrl+Esc at 13.000 s and 8.710 s respectively. SP2 still returned
75 waiting results per quarter second in most of the login gap.
XP still showed a dim original logo. No production extension.
A separate console invocation with a version argument entered
console mode and exited before graphics. Exclude from measurements.

168000 widened DWORD write speculation in a diagnostic only. At
9000 native CF8 seeds the counter recorded 21976 completed follow-on
operands including other ports. The menu took 13.332 s with zero
DMA faults. No boot gain established. Keep production probing bounded.
No candidate from these probes selected for the joint gate.

### S9 P6 secondary ATA detection and WinMM startup

Owner decision: accept real guest wall-clock waits, fix emulated
hardware causes. Keep raw end-to-end times including both. Development
only, using the owner-supplied SP2 OEM installation above. Local
read-only observation of operating system code and timer state for
diagnosis. No guest code imported, patched or redistributed.

- 171000: last secondary selects at guest 2093 ms. Kernel I/O timer due
  3062 ms, renewed accesses at 3064 ms. 172000 identified the ATAPI
  timer callback. 174000 observed its outstanding probe state (2 then 1)
  on the unwired channel. The shared port map returns zero for no reader.
  SP2 ATAPI.SYS at relative 5538h distinguishes FFh/FEh from a responding
  status. Zero enters the retry path at 5583h (STATUS_RETRY). Timer
  routine 619Ch resumes that state via 611Ah. No missing disk IRQ.
- Model pull-ups only on RunOS secondary task file 170h through 177h
  and alternate status 376h. No new drive, IRQ, guest-specific test in
  production, shared default or primary DMA change. Prototype 175000
  secondary accesses 2072 to 2093 ms. Integrated probe 176000 2173 to
  2193 ms with no next-second retry. Keep the functional regression in
  the existing PCI guest sequence across resets.
- 174000 placed the waiting thread at Winlogon return 0100A7D0h.
  175000 confirmed WINMM PlaySoundW return 77573E16h. Its 30000 ms
  event limit did not expire. The separate notification thread waits
  for messages after RegisterDeviceNotificationW returns no handle.
  USER32 uses SETUPAPI CMP_RegisterNotification and maps a generic
  failure to 1066, also observed on this thread. WINMM sets a 3000 ms
  window timer at relative 32F3h and retries on WM_TIMER. Success
  initializes multimedia and signals the event at 3358h.
- 176000: no event at guest 4346 ms. At 4366 ms event present, both
  registrations absent, worker in GetMessage, last error 1066. Main
  thread waiting in PlaySoundW at 5317 ms. Still no registrations
  at 7350 ms. Winlogon resumed disk access at 7370 ms, both registrations
  present and worker error clear at 7380 ms. Thus the idle tail overlaps
  a guest retry, not an independent fixed 1.83 s sleep. The underlying
  first registration error is nonspecific. No evidence of a sound device
  IRQ wait. No service, driver, sound, animation or clock modifications.

Incremental x64 build and resources passed. CTest selection first found
no tests, then reported a stale Node executable (Not Run). Invoked
the registered windows.cjs pci entry with current Node and unchanged
arguments. Six PCI CHECKED results across Overlay and Direct on a
disposable DOS fixture including CF9 and host resets. Resolve the cached
runtime at joint qualification. Uninstrumented 179000 reached VGA
3.893 s, linear 6.910 s, button 11.167 s and interactive menu 11.595 s
from process creation, zero DMA faults. SP2 Overlay digest matched
before and after. No ten-second or released-preview claim.

### S9 joint acceptance

The owner accepted the SP2 native notification retry documented in P6.
This changes only the SP2 exit criterion above. Keep the complete wall
time and disclose the miss. XP still requires ten seconds. No changes
to Windows, firmware, animation, automatic login or guest clock for this gate.

| Stage | Evidence and disposition |
| --- | --- |
| S6 | P8 through P16 as recorded above, P17 4eea1e0d9. Published above target on both systems. Superseded, no retroactive pass. |
| S7 | P1 c4752f0a0 and handoff 842f749dd. PAE continuation and tests shipped in S9 P7 b945dc6e4. Accepted by the joint gate below. |
| S8 | P1 842f749dd, P2 fe985b46e, P3 6713d0cdd. Sector I/O in S9 P7 and HDC P8 c7b150996, secondary detection in P9 6ad1ce943. Accepted by the same gate. |
| S9 | P1 6f1a73eb0, P2 10363a488, P3 dcf381a71, P4 c20ca9220, P5 aaf859b43, P6 bf6cdb915. Core yield P7 and RunOS presentation, wake and IDE P9. Accepted with SP2 exception. |

Release commits P10 NXVM 8848e19aa (13), P11 MyRaidenII 83c6bc236 (2),
P12 RunOS f9212241d (1). MyNES pair unaffected. Matrix remains 17 plus
preview. Owner-specific review and verified master push for P7 through P12.
Released runos.exe SHA-256
651e2959499399418b068712f20d4884dc8be257e3877d0036fbac316ca79c24.

One Windows RunOS Large delivery shared by S7, S8 and S9. Refreshed
stale Node paths. Build run-70054d9f-4812-4c39-b3fb-899003c07e4e failed
after 627.998 s on a positional executor test plan. Use named fields.
Build run-dacb0490-08ed-47c3-b5a6-2905853f3342 failed after 402.576 s
on missing frame timing in the control check. Link the existing scanout
objects. Both failures preceded publication and testing. Retained logs
and reused successful Ninja outputs.

- Build run-abd055b1-e832-4e56-b1bd-f9251cb4c76b 78.072 s.
- Publish run-4d084aa3-d6dd-4f44-aa2d-881226018a77 7.955 s.
- Test run-969a76f5-91be-4990-81fb-be1b98d1dc32 117.002 s.
  1045 selections, 1014 actual cases across 54 JUnit reports, 31 mapped
  equivalents. No failures or skips. All 21 integrations were RunOS,
  including PCI, growing SP2 boot bar, control and lease. No other App
  integrations. No archival rerun.

One cold start per installed Overlay, serial after test exit, no arguments
to RunOS. XP ACPI enabled. Restored the original SP2 INI. VHD digests
as recorded above and executable digest verified before and after.
Process creation to first observed frame in seconds, about 100 ms
sampling. Send Ctrl+Esc on Start button detection and verify open menu
pixels. The saved SP2 transition frame was solid green, so animation
evidence comes from guest-sp2. XP capture shows the dim logo.

| Guest and observation | VGA | Linear | Button | Menu | DMA read bytes | Faults |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| XP SP3 181000 | 2.579 | 6.810 | 8.838 | 9.030 | 84176896 | 0 |
| Windows 2000 SP2 180000 | 4.667 | 7.659 | 11.677 | 12.115 | 40038912 | 0 |

Relative to S6 these observations improved by 4.166 and 1.567 seconds.
XP passed. SP2 missed by 2.115 s. Do not attribute that entire excess
to the retry or subtract it. The initial registration error remains
nonspecific. No median or steady-state guarantee.

Seven-point review: retain necessary mapping and transaction checks.
Keep processor execution in Core, disk transfer in HDC and timing policy
in RunOS. Share the existing scanout implementation. Bound continuation
and preserve scalar exits. Use named test fields for readable dependencies.
Report wall times above and retain P3-P5 interaction limits (XP 59.33,
SP2 60 changing frames/s, p95 15.528 and 10.134 ms, respective post-motion
CPU 6.24% and 3.56%, not steady idle). Matching tests share one gate.
Keep sustained pacing, idle and device costs in the queued performance
work. Eight Git trees matched SoftPC 312e4595. Removed 59 scratch files
(15624693 bytes). No build VHD. RunOS retains small timing logs and CSV
for the paired review, then reassesses retention. T23 closed. M1 open.

### S10 build dependency correction

Corrective after b81f62ae7, approved by owner. Admission f41dedf93.
No successor admitted. Keep S9 joint boot evidence and SP2 decision.
S10 changes declarations, includes, build edges and manifests only.
No executable C logic, CPU model, timing, data layout or calling convention
change. Source clients of budget yield, word input and HDC word helpers
must now include the corresponding optional interface directly.

S9 historical build receipts 70054d9f, dacb0490 and abd055b1 above
showed 452 of 459 distinct first two x64 object paths depending on the
Machine port header. Of 411 retry links, 403 were first attempts.
391 of the 395 successful new checks carried a Base variant.
Inclusion alone does not establish why Ninja rebuilt a file. No historical
rebuild, artificial input mutation, warmup or control run.

#### Dependency audit

The scalar port, port map and both HDC headers match the S6 source
again. Existing generic Machine operations stay in the main header.
The optional word callback goes to port_words_interface.h and the map
operations to port_map_words_interface.h. Only actual callers use
yield_interface.h. HDC chip and board each own their hdc_words_interface.h.
All new public declarations remain in the shared contract inventory
where applicable. Both x64 backends still consume one machine_contract.c.obj.

Ninja compiler dependencies after migration, main release graphs only.
Counts refer to objects in the graph with valid recorded dependencies,
not elapsed time or necessarily distinct source files. Some probes
include implementation sources and the contract inventory includes every
public operation. Those are true consumers.

| Interface | x64 | x86 |
| --- | ---: | ---: |
| Scalar Machine ports | 524 | 464 |
| Optional word input | 12 | 8 |
| Word map | 8 | 5 |
| Machine | 509 | 451 |
| Budget yield | 7 | 3 |
| Board HDC / word input | 85 / 5 | 85 / 5 |
| Chip HDC / word input | 18 / 5 | 20 / 5 |
| Runtime / executor | 58 / 85 | 52 / 62 |

Real storage, atomic state and executor plan users retain layout
dependencies. Changing the plan itself still propagates. Before migration
the port header appeared on 524 / 468 objects. The table measures
future declaration fan-out, not actual savings on this migration.

The header target carries Base includes and types without pulling in
Machine code. The Soft ownership verifier restricts CPU and FPU edges
accordingly. Per ABI, 121 of 123 CPU checks, three decoder inventories,
one FPU check and six Base math checks lost the archive edge.
The CPU contract and V30 native checks call the profile name function
and still link Base. All 123 CPU test objects per ABI lack Machine
header dependencies. Ninja EXE targets linked with Base went from
427 to 296 on x64 and 394 to 263 on x86. The remaining links include
trained Soft and untrained WHP consumers. This removes 131 potential
relinks per ABI on a Base-only archive change, not 131 tests.

#### One Windows delivery

S10 build run-4d9e933d-a958-49fb-81d9-8402897ac5bb 955.457 s,
publish run-16c32859-77a9-4820-abfb-4e71dfd0eebd 14.184 s,
test run-e58fb01b-ee50-42e3-9410-2af55aa82152 163.305 s.
Selection digest identical to S9. 54 JUnit reports, 1014 actual,
31 equivalent, 1045 total, no skips or failures. 21 RunOS integrations,
no other App integrations. Port map, HDC task file, dual backend
contract linkage, control and SP2 growing bar through desktop passed.
Keep the RunOS-only integration restriction. No claim of rerunning
the separate WHP integration suite.

Main graph action counts by Ninja output directory. Each cell lists
object compilations / static archives / EXE links / repeated EXE links
included in the third count. Root includes mixed generated targets and
legacy product and test paths. Independent package checks retain their
own graphs. These counts do not measure cache misses.

| Directory | x64 | x86 |
| --- | --- | --- |
| x86-core-base | 11/2/13/0 | 8/1/13/0 |
| x86-core-soft | 208/4/180/0 | 209/4/180/0 |
| x86-core-whp | 14/1/10/0 | 0/0/0/0 |
| x86-nxvm | 216/10/96/0 | 216/10/96/0 |
| Root | 121/13/91/3 | 113/12/78/3 |
| app-myraidenii | 18/3/16/1 | 18/3/16/1 |
| app-mypc110 | 37/5/16/1 | 35/4/15/1 |
| app-myob300 | 9/3/3/1 | 8/2/3/1 |
| app-runos | 33/0/10/0 | 0/0/0/0 |
| Total | 667/41/435/6 | 607/36/401/6 |

The migration changed broad headers and compile include order.
Affected tests relinked once to remove old library inputs. The 12
repeated compilations and links are main entries and products for
NXVM, 5160, 5170, OB300, PC110 and RaidenII on both ABIs under the
existing timestamp proof. No repeated test EXE links. No speedup
claim for this build. Remaining whole-machine LTO costs are real.

XP local preflight found a different INI. Kept it untouched and used
an isolated copy of the identical preview and firmware, ACPI on.
Removed an obsolete harness argument rejected before guest launch.
Verified VGA, 800x600 Start button, Ctrl+Esc menu pixels, pause,
exit and zero DMA faults. Both guest checks used canonical installed
Overlays with unchanged hashes. No new boot benchmark. No VHD copies.

P2 Shared 5d7f52287, P3 RunOS d18bb86e9, P4 NXVM 5954eb896,
P5 MyRaidenII 58828e455 and P6 preview 47319285d pushed with remote
readback. MyNES pair unchanged. Matrix 17 plus preview. Preview SHA-256
637117baa7085321fd913619d9477ca3574aa653076c544de66d15c743dac65a.
All eight trees matched 312e4595. Removed 2964538 bytes of scratch
including the isolated preview, helper and raw frame. Keep Ninja and
ccache and retain S10 logs with the T23 receipts for paired review.
No new runtime checks, branches, duplicate implementations or clock
changes. Direct owner interfaces and matching tests retain S9 behavior.
T23 closed after S10. M1 remains open.

### S11 common default board

Corrective after 06073069d. Admission 87eb44c47 and Shared scope
3c131594e. Owner requested changing only fixed_disk0 between the three
existing local guests. No detection by filename, media edits, HAL
switch, firmware replacement or boot bypass. The previous no-section
default omitted ACPI and APIC. This was inconsistent with the XP
installation. The reported earlier failure was not separately reproduced.

The default enables ACPI and keeps cascaded PIC alongside the native
local APIC and board I/O APIC. The mandatory host capability owns the
FEE00000 page. Retain MADT PCAT_COMPAT, processor 0, FEC00000,
IRQ0 to INTIN2, and active-low level SCI on IRQ9. The optional ACPI
off setting only controls the fixed power device and firmware tables.
Media-backed plans have a drive-less SMC controller on IRQ6 and DMA2
with readable DOR independent of power. The diskless probe has no
media registry and cannot register a controller. No floppy is inserted.

Initial RunOS build e27d56b2 (23.114 s), publish 962c8f17 (7.608 s)
and failed test c089acc8 (37.132 s). DOS reached MASKED HLT but
reported halted=0. With local APIC, WHP can suspend inside the VP
without a HLT exit. Read HaltSuspend with the existing state snapshot
only for native APIC, retaining the original three-register path
elsewhere. No new VP calls, IRQ scheduling changes or fake halt exit.
Keep the DOS masked halt checks, FDC select readback, reset and SCI
through S5 checks. The firmware probe observes UART completion under
native APIC even with ACPI disabled.

P2 changed HEAD after the first publication. The pending receipt
required the same HEAD, so the tool conservatively expanded the
cached build, release and unit checks. RunOS integration only.
Build run-dc810f43-cf47-4579-bc69-90704cdf9de8 47.364 s,
publish run-54be25ed-93b2-4afd-8db7-a3971f107b5f 11.462 s,
test run-a6eb8329-34f0-4bb4-b358-90754ee58fa9 157.299 s.
97 reports, 1332 actual, 82 equivalent, 1414 total. Zero skips or
failures. 21 RunOS integrations and no other App integrations.
Preview SHA-256
e8ce974c5cfd1b27d8bc6cb0868dad52934d284cb80e41a9af4a53df38f1fd06.

Serial no-argument launches from one isolated release directory. Same
ROMs and Overlay, only fixed_disk0 changed, no machine section.
All three canonical VHD hashes unchanged. DOS 5 prompt, mouse, VER,
CLS, CAM, CAF, CAD, CAP, quit and zero DMA faults. Graphical Windows
cold starts below use process creation through Ctrl+Esc menu pixels.

| Installed guest | VGA s | Linear s | Button s | Menu s | S9 menu s |
| --- | ---: | ---: | ---: | ---: | ---: |
| Windows 2000 SP2 | 4.580 | 8.149 | 14.462 | 14.971 | 12.115 |
| Windows XP SP3 | 3.608 | 9.028 | 11.541 | 11.826 | 9.030 |

SP2 reached the safe power-off screen, zero DMA faults. XP reached
Turn Off and Windows is shutting down. The temporary observer continued
polling the vanished graphics window, missed console readback and
timed out. Its failure path terminated the child. No claim of confirmed
XP S5 or clean XP exit in this sample. The automated SCI/S5 probe passed.

Owner granted a one-time bypass of the pending lower-load performance
recheck and XP S5 readback. The observer was corrected locally but no
second guest was launched. Host load samples around and after shutdown
ranged up to 94 percent. This does not prove causation. SP2 was 2.856 s
slower and XP 2.796 s slower than S9. Preserve both observations, the
S9 native WinMM exception and the original targets. Confirm XP S5
and assess the differences in the queued paired performance review.
No general exemption or change to automated gates.

Seven-point audit: no guest selector or new dispatch, no redundant
validation, controller wiring belongs to the board, status observation
to WHP. A single register read preserves low branch cost. Matched
existing firmware and product fixtures, retained all assertions, and
recorded timing and failure evidence above. Removed 15610142 bytes of
temporary checks and frames. Keep small logs with the delivery receipts
until paired review. No disk copies or changes to the local INI.

P3 Shared c59664efa, P4 RunOS 050701214, P5 NXVM bac442694,
P6 MyNES 3d3a85882, P7 MyRaidenII 7ccfba0cd and P8 preview 5d5ffaa67
pushed and verified. 17 formal releases and one preview. Frozen trees
unchanged. T23 closed with the one-time exception. M1 stays open.

### S12 boot and shutdown timing

Corrective P1 f98def556 after S11. Measurement only on the unchanged
S11 SHA-256 above. Same two firmware files, default board, no parameters,
private desktops, serial Overlay and both installed hashes checked before
and after each launch. No historical build, driver, disk or HAL change.
The observer used GetTickCount64 from immediately before CreateProcess,
GetProcessTimes for process CPU, roughly 20 ms polling plus screen read
cost and sampled screenshots. Millisecond values are observations, not
millisecond accuracy. Start means a visible menu in response to Ctrl+Esc.
Shutdown starts at the final Enter or Turn Off key, excluding dialog time.
SP2 ends on the safe power-off image. XP ends on the ACPI S5 machine
stop message, independent of the window. Monitor quit is separate.

The first two button detectors used pressed pixels, delaying input until
18 s. Exclude those boot times (SP2 18.344, XP 18.094). Their shutdown
data remain useful. XP reached S5 in 7.781 s with 3.422 CPU s and quit
in 78 ms. SP2 returned to VGA in 37.562 s with 3.938 CPU s. Black at
37.859 s and safe at 39.890 s bound the end. A second SP2 attempt saw
Start at 14.172 s but the first chord did not open it. Manual retry at
33.406 s gave an upper bound only. Following the longer desktop and
dialog dwell, Enter at 62.391 s to VGA 26.062 s, safe 26.984 s, CPU
4.047 s, quit 94 ms. Do not average different preconditions.

| Guest | VGA s | Linear s | Button s | Menu s | Confirm s | Endpoint s | Shutdown s | Shutdown CPU s | Quit to exit s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP SP3 | 2.953 | 7.594 | 9.453 | 9.484 | 12.422 | 20.344 | 7.922 | 3.219 | 0.047 |
| 2000 SP2 | 4.453 | 8.063 | 11.047 | 11.594 | 48.719 | 86.985 | 38.266 | 4.969 | 0.094 |

Through Endpoint the columns are elapsed from launch. On XP the
shutdown screen appeared by +2.141 s (2.079 CPU s), leaving 5.781 s
and 1.140 CPU s to S5. Both XP shutdown samples confirmed Machine
stopped and normal quit. On SP2, Ctrl+Esc at 11.188 and 11.578 s showed
the menu during desktop paint. Welcome took focus and the initial
automated sequence did not reach confirmation. Reopened shutdown from
the menu, verified the dialog and timed the actual Enter at 48.719 s.
Menu response is not desktop quiescence. XP met ten seconds here.
SP2 missed, retaining the S9 native wait disposition. These individual
samples cannot establish a sustained change versus S9 or S11.

SP2 was saving at +0.719 s and shutting down by +1.250 s. VGA returned
at +37.313 s (4.016 CPU s). Final paint took 0.953 s. Only the animated
strip changed between consecutive 800x600 samples over most of the first
slow shutdown. No SP2 DMA faults. Safe screen means manual power-off,
not S5. All five observer sessions verified unchanged hashes and zero
process exit. Use the actual console and pixels, not the generic native
fixture success labels from the disposable observer.

Prioritize the long interval before SP2 VGA return. Correlate guest
wait sites and timers with HLT residency, IRQ completion, IDE requests
and retries. Process CPU cannot distinguish guest timeouts from delayed
emulation or host scheduling. For XP profile the busy first two seconds
separately from the later wait. No time scaling, forced exit, or guessed
service or driver changes. No product build or ABI change. Reused the
same release and preserved the acceptance checks. Removed 403085388
temporary bytes. RunOS retains small timings and two contact sheets in
the local T23 evidence directory until paired review. T23 closed, M1 open.

### S13 shutdown attribution and power-off

Corrective after S12, P1 b3af71b73. The original installed SP2 disk
loads hal.dll from hal.dll according to WINNT/REPAIR/SETUP.LOG.
Its HAL SHA-256 starts ad863d1b51d6. NTAPM.SYS is present, NTAPM
start 3, no ACPI.SYS in the installed drivers directory. This is
different from the separate [T22 installation](M1-T22-acpi.md#s1-takeover-evidence)
which selected halaacpi.dll and reached S5. ACPI tables alone do not
convert this earlier installation. The SP2 Power Options APM tab offers
Enable Advanced Power Management support. It starts unchecked.

Private Desktop and Overlay only. No VHD copies, guest binary edits,
persistent guest settings, guest driver substitution or ROM edits.
All tests below used the same installed SP2 digest as S12. Keep the
release setting unchanged. Do not enable APM on this image with the
current release. Temporary instrumentation and a PCI discovery probe
are excluded from production and from release performance claims.

- A. With the S11 release, enabling APM in the guest changed the last
  screen from safe power-off to a stale VGA logo. No S5. Monitor quit.
- B. A diagnostic accepting a type-zero request on the existing PM
  block saw no control write. The guest halted at 0100:BFEC in the
  firmware loop. No DMA faults. The pinned image uses CS:6AE4 as
  the PM1 control port, skips OUT when zero and halts in either case.
  See [SeaBIOS APM](https://raw.githubusercontent.com/coreboot/seabios/rel-1.16.3/src/apm.c)
  and [PCI setup](https://raw.githubusercontent.com/coreboot/seabios/rel-1.16.3/src/fw/pciinit.c).
- C. A diagnostic PCI function exposed PIIX4 PM discovery at slot 4.
  SeaBIOS programmed 40h=601h, 80h=1, 90h=701h, D2h=9 and IRQ9.
  Leaving the existing block at B000h did not supply the expected
  timer. Firmware stopped progressing at 0008:F013C. The boot probe
  timed out with 1460 and terminated this disposable process.
- D. Aligning the PM block and FADT at 600h made the timer reachable.
  F6AE4h now contained 604h. With APM enabled in Power Options, the
  guest shutdown invoked a real 2000h write to 604h. Diagnostic type
  zero acceptance stopped the machine at 88.750 s after confirmation
  at 56.766 s. Monitor quit ended at 88.828 s, exit 0. This proves
  APM to firmware to board power-off without a reinstall. The monitor
  reports ACPI S5 because both routes end at PM1, not because this HAL
  adopted ACPI. Power-off still took 31.984 s.
- E/F. On the original board, normal shutdown without APM from
  33.219 to 74.109 s and 37.953 to 77.922 s. Non-invasive diagnostic
  samples of guest thread waits on the owning VP thread. The latter
  run showed CSRSS waiting for services.exe thread 81350CA0h with
  a 20000 ms wait argument. Winlogon was waiting on IPC. At one-second
  intervals the service thread repeatedly showed NtDelayExecution
  (-500 ms relative) returning through 0100DCDAh in SERVICES.EXE.
  The installed SP2 binary polls service state there after dispatching
  shutdown controls. It compares elapsed ticks against 30000 ms for
  a still-running service, or the wait hint (default 20000 ms) for
  stop pending. The image has WaitToKillServiceTimeout=20000 and
  ClearPageFileAtShutdown=0. These are different waits. No basis to
  shorten them globally. No service, registry or clock change.
- G. The first list probe used the wrong stack offset on the suspended
  system call. No service name was inferred from that probe.
- H. Confirm at 37.328 s, safe at 77.172 s. In 35 successive
  snapshots spanning 34.266 s, the services.exe shutdown list showed
  exactly one of 12 entries not stopped. NtmsSvc was STOP_PENDING with
  a 50000 ms hint. The other eleven were stopped. The svchost thread
  with NTMSSVC.DLL return 761D1901h was sampled in one-second waits.
  This explains the dominant delay without claiming the entire hint
  expires. The original SYSTEM ControlSet001 lists Removable Storage
  automatic, hosted by svchost with RpcSs dependency. No IRQ, rendering
  or VHD optimization can directly remove that service wait.
- I. Combined proof on the same diagnostic board as D. Enabled APM,
  set Removable Storage to Manual through Services, applied it and
  used normal Restart in the same Overlay. No force stop. The first
  restart already returned to firmware within eight seconds after a
  longer session, so service lifetime also matters. On the next desktop
  select Shut down. Enter 153.562 s, PM1 604h=2000h, S5 157.390 s,
  quit 157.390 s, exit zero 157.469 s. Shutdown 3.828 s, process CPU
  1.016 s, cleanup 79 ms. This is a single combined demonstration,
  not a guaranteed saving or an unchanged-release measurement. The
  application did not rewrite the service start type. Restoring the
  original launch discards both guest settings. Manual start can
  affect removable-storage clients and needs a guest policy decision.
- J. XP on the original ACPI layout with diagnostic sampling. Start
  menu 8.781 s, confirm 11.703 s, S5 19.313 s (7.610 s elapsed,
  3.625 CPU s), exit 19.406 s. Actual PM1 write B004h=3401h. The first
  2.094 s consumed 2.078 CPU s. Later samples alternated HAL idle and
  DMA traffic, including a write burst from 4941824 to 9278976 total
  bytes. Profile that busy interval and device completions separately.
  Do not infer the SP2 service delay on XP or attribute idle samples
  to a particular driver without a wait trace. XP five seconds remains
  open. Neither diagnostic timing supersedes S12.

Production boundary. The probe only exercised firmware discovery,
not full PIIX4 behavior. Do not ship an identity stub or recognize
a BIOS address, static image or halted CPU as power-off. A production
implementation would need coherent PCI PM configuration, timer and
decode ownership, resource reservations, AML, reset, explicit ACPI
off behavior, SMBus scope and normal plug-and-play qualification across
guests. Retain ordinary ACPI S5. An ACPI installation as in T22 remains
the proven alternative. No switch of the primary guest or release.

Seven gates reviewed. No product, frozen tree, test or ABI changes,
no permanent guest edits. Temporary observer only. Both installed
file hashes matched before and after every session including C.
Removed 430490372 bytes of scratch after process exit. RunOS keeps
small timing logs, selected counters and one local contact sheet until
paired review. S13 investigation closed. M1 open.

### S14 automatic service shutdown

Corrective P1 18363b516 following S13. Keep Removable Storage automatic
on the unmodified SP2 guest. The manual-start experiment in S13 was
diagnostic only and is withdrawn as a recommendation. No guest change,
service intervention, hardware change, clock scaling or disk copy.

The S13 stack contained the data address 762281F8h, not a return site.
The return at 761D1901h is in the installed NTMSSVC.DLL
(SHA-256 2164d378f958a7b3ed8af973e2b1175efe5b25a6f5e452c453806a5b6d00bd20).
This path creates RsmDelayStartEvent, queries Control/NTMS DelayStart,
defaults to 45000 ms on query failure, reports a hint 5000 ms larger
and calls WaitForSingleObject with a 1000 ms timeout between checks
of GetTickCount. The installed ControlSet001 Control/NTMS key has no
DelayStart value. The S13 50000 ms hint therefore fits this startup
path. It does not establish a fixed 50 s timeout starting at shutdown.
On the unchanged S11 release, kept the machine running until 90 s
from launch before opening Start. Confirmation 93.250 s, back to
VGA 102.484 s, safe screen 103.515 s, monitor exit 103.625 s.
10.265 s from confirmation, 2.797 CPU s. This is a settled observation,
not a workaround or a measurement of service readiness.

A separate diagnostic read the SP2 shared time page via the same
low tick count and multiplier used by the installed GetTickCount,
plus the two timer locals from the service wait. It sampled on the
owning executor thread every 500 host ms. The live wait used 45000 ms
and started at guest tick 3985 ms. At 29.000 and 65.000 s on the
observer interval clock, guest ticks were 16633 and 36372 ms.
Only 19.739 guest seconds elapsed in 36 host seconds. At the end the
service was still sampled in the wait with less than 45 guest seconds
elapsed since its start. Do not attribute the full shutdown to expiry
of that timer. Confirmation 29.234 s to safe 67.594 s took 38.360 s.
The monitor reported 66.725 machine seconds in 66.727 active seconds.
That ratio does not measure Windows timer delivery.

Single observations with the same automatic service, sampling guest
tick advance from observer seconds 15 to 45. CPU is process time from
confirmation to the safe screen. All three confirmed around 29.23 s.

| Diagnostic | Guest seconds in 30 s | Confirm to safe | CPU seconds |
| --- | ---: | ---: | ---: |
| Existing wake policy | 16.684 | 38.360 | 5.281 |
| High-resolution wake at VP service budget | 19.468 | 33.328 | 5.391 |
| Arm the existing 1 ms wake on every VP entry | 29.973 | 21.765 | 5.796 |

The last probe also consumed 10.796 CPU seconds by the button at
26.016 s versus 9.546 at 26.015 s on the existing policy. These
measurements support investigating late timer delivery independently
of the service. They do not locate a lost edge or justify a permanent
1 ms wake. Trace PIT, PIC and VP service together before selecting a
deadline. Keep the real guest timeout and avoid edits to NtmsSvc.

The current fixed VHD does not mirror host removable drives. Test
actual media arrival, removal and service behavior with M4 devices.
All four serial Overlay sessions ended at the safe screen, not S5.
Monitor quit succeeded. SP2 SHA-256 remained
bb582799308fe6fbe14364bcb612d62017d4e3c8d968e60909138ff954dcceeb.
Removed 235887575 temporary bytes after exit. Retained four compact
timing logs under build/t23 for RunOS timer follow-up until superseded.
No production or release change.

### S15 guest clock delivery

Corrective P1 e8ab8b523, implementation and regression P2 7b9e67663,
preview P3 7d4b6a4cb. After advancing one device edge, the old heartbeat
left the 10 ms maximum wait in place even for a closer successor.
Busy execution also used the high resolution wake only during mouse
motion. Reobserve the next deadline after advancing and use it to
bound busy VP execution on capable hosts. Leave a VP entry between
overdue edges, drain callbacks before reuse and retain the older host
fallback. No new timer, shared API, clock scaling or service change.
The control integration covers multiple due periods, one advancement
and a short wake. No interrupt counter proves an individual lost edge.

On SP2 the private observer sampled guest ticks 11075 to 41069 ms over
host seconds 15 to 45 (29.994 s, S14 16.684 s). Shutdown took 21.704 s
and 4.187 CPU s. The exact guest tick read is diagnostic only.

| Release Overlay | Menu from launch | Confirm | Endpoint | Shutdown | Shutdown CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| SP2 safe halt | 12.438 | 29.188 | 51.079 | 21.891 | 4.359 |
| XP S5 | 9.313 | 12.250 | 16.969 | 4.719 | 2.687 |

Seconds, single samples. SP2 reopened Start for early shutdown near
the S14 confirmation time. The S14 instrumented 38.360 s observation
and S12 release 38.266 s used different instrumentation or dwell.
SP2 still exceeds ten seconds with accepted native startup waits.
Removable Storage stays automatic. Safe halt still needs manual exit.
XP first reached S5 in 3.969 s after confirmation at 21.031 s. Reject
its boot measurement because the observer missed the button gradient
and sent Ctrl+Esc late. Corrected the pixel location for the XP row.
Both boots kept graphics enabled. No change to either disk hash.
No claim of lower idle CPU or a general shutdown guarantee.

RunOS App Large run-38a0cd45-0a85-4b23-8715-84bb526d41db passed in
59.690 s including 15.500 build and 29.098 tests, 21 integrations,
none excluded within RunOS. Publication run-f035daa8-b499-4109-95f8-3d96046f6a6a,
SHA-256 991693e2a0cd761d6651c5792674b2cc4ae3d9f39f11b69e49e4a35c4860fc97.
First P2 handoff rejected before commit. Passed message as one argument
on the same review. Removed 47 probe files (29149364 bytes) after exit.
Keep compact S15 timing and handoff logs in build/t23 for RunOS until
paired performance review. No other App, frozen or guest inputs changed.

### S16 APM power-off

Corrective P1 7fdd8f2e7. Preserve guest settings, HAL, firmware,
animation and shutdown UI. Only explicit hardware power requests
stop the machine. The endpoint does not infer power from HLT,
execution address, activity or displayed pixels.

The media board with power enabled supplies the PIIX4 PM subset at
00:04.0. PMBASE is fixed at 0601h (I/O), PMIOSE at 80h is cleared on
PCI reset and set by SeaBIOS. The reserved window, FADT, event and
control registers, PM timer and SCI9 now agree. There is no SMBus
host or SMBus decode. Diskless firmware retains fixed decode. With
acpi=off there is no PM function. No change to the AML S5 type.
PM1 SLP_EN with type zero is the firmware APM convention, type five
the ACPI path. The monitor names the request, not the detected OS.

RunOS App Large run-336baddb-3c7a-4607-8506-8e221a5aa0c7 took
48.341 s including 7.233 build and 27.037 tests. All 21 integrations
selected. Publication run-b7659cda-02e2-462a-81ef-15c5fa39356d,
SHA-256 d77bb881223b8062af9f91cadcdf6a08a7ddae22f6e2c12ebde53aceeabb8b6f.
The first run ea68f4ad expected absent slot 4 in DOS. Check PM identity,
base and decode there, retaining the absent slot check at 5. Resume
f5d18f75 rejected changed assembly input and required the new build.
The lease test exercised actual INT 15h APM connect, negotiate and
power-off through unmodified firmware and separately CF9, SCI and S5.

This intermediate binary reached SP2 menu 12.390, confirm 29.219,
safe 50.937 (21.718 s), XP menu 8.734, confirm 11.672 and S5 16.922
(5.250 s). Review 638a0cf4 stopped before commit. The impact field
pending was an output path list but handoff expected a parent commit.
No receipt edits. Restored only the verified preview from HEAD and
requalified through delivery.cmd app runos with a new timestamp.

Final RunOS Large run-dbc8b449-9d37-4c52-90aa-3414df81e3c8 passed
in 54.535 s (8.782 build, 29.194 tests, 21 integrations, zero omitted).
Publication run-9b05f388-3467-4037-a449-de453fd93e99 SHA-256
b148c63efe2cda5c70ff8d3d0affce82c8628906d83586133f9b4fc488bf806f.

P2 8695873b4 and P3 825f6e247 delivered the implementation and preview.
Installed media on the final preview, graphical Overlay, seconds from
process launch. SP2 button 12.078. Initial menu interaction missed
during Getting Started. Retry showed the menu at 44.000 but its
44.938 frame was not a shutdown confirmation. Discard that marker.
Reopened Start, verified Shut down selected at 76.938 and confirmed
at 92.125. VGA 93.453, safe screen 94.438, exit 94.547. The 2.313 s
settled interval is not early shutdown or automatic power-off.
XP menu 10.016 (16 ms over the boot target), confirmation 12.953,
ACPI S5 Machine stopped 17.797, exit 17.860. Shutdown 4.844 s.
No boot trend inferred. Both VHD hashes matched before and after.
Removed 46 scratch files (36082289 bytes). Retain compact timings and
delivery logs under build/t23 for RunOS through paired review.

Blocked on installed SP2 automatic power-off. Its Standard PC installation
has NT APM disabled as observed in S13. Both sessions ended at the safe
screen without a supported PM stop. Do not enable the guest option even
temporarily without a change in owner direction. The BIOS fixture proves
the board path, not a power request from this installation. XP S5 passed.

#### S16 installed disk maintenance

Owner superseded the unchanged-SP2 restriction after P4. P5 662e1e5b2
authorized updating the installed disk in place. The released PM board
was already qualified. With Direct and the SP2 digest from S14, opened
Power Options, checked Enable Advanced Power Management support and
applied it through Windows. Used the existing NT APM support. No external
driver, service tuning, HAL replacement, backup or setup media change.
A normal Shut down confirmed 93.765 s after launch produced APM power off
and Machine stopped at 95.031 s (1.266 s after a long dwell). Exit 0.
New SHA-256 d91ff6f8edad49f739bac0979cc70f900f9305551bc2e114c7777fdbea8e1fea.
Only the digest changes in the SP2 integration. Both hash checks remain.

RunOS Large run-9282e4c8-7119-484d-bba9-ad19a08b25ca passed in
49.346 s including 8.699 build and 27.215 tests, 21 integrations selected.
Publication run-4071e933-3a73-459b-89cc-2b29f0a5be5f SHA-256
2111e5be9be6ac448d48d75fb17396818b0d7621fac6bfaf786cd031ffd097b9.

P6 f9d0766bc pins the new disk, P7 d4e1b6a57 publishes the preview.
Serial Overlay cold boots from that preview, no guest intervention:
SP2 Start deliberately opened at 26 s. Confirm at 29.187 s to APM
Machine stopped at 49.906 s (20.719 s, 3.719 CPU s). Exit 49.968 s.
XP Start menu 8.578 s. Confirm 11.515 s to ACPI S5 Machine stopped
at 16.296 s (4.781 s, 2.797 CPU s). Exit 16.359 s. Both returned 0.
Both disk hashes unchanged across cold verification. Early SP2 shutdown
still has startup-related latency. Do not infer a speedup from the long
dwell. Both use genuine power requests. This resolves the P4 blocker.

Seven gates: no added runtime branches or duplicate validation for media
maintenance. Board owns power and reset, firmware and DOS probes exercise
distinct requests, Windows tests retain before/after integrity checks.
No shared change or unrelated integration. Removed 36 temporary files
(29572648 bytes). Keep small timing and receipt logs for RunOS paired
review. Five local disks only. S16 and T23 closed. M1 remains open.
