# M2 T36 Vista installation

## T36 closure

Owner accepted the measured performance and explicitly requested reuse of
existing evidence. S49 P5 closes S49, the joint S3/S4/S5 holds and T36
after P3 a33fc0641b and P4 0dee73d9b2. No new technical inputs or test
runs. This final disposition supersedes provisional holds below. The
[proposal](M2-T36-vista-proposal.md) and [open debt](../states/TODO.md)
retain the original scope and misses. M2 remains open.

- S1/S2: Vista Ultimate x86 RTM 6000 offline Setup, detached boot,
  inbox 800x600x32 desktop and optional adaptive stack observed.
  S36 covers low-resolution recovery only. SP2 was explicitly removed
  from Vista scope. No other edition, WDDM or Aero qualification.
- S3/S4/S5: accept startup, shutdown and desktop as measured, without
  XP parity. S30 observed 83.1/101.1 ms menu, 169.8–237.2 ms resize
  to taskbar and 4.10% of one core idle in diagnostics. S47 fixed the
  login retry in Overlay. No claim of persistent guest deployment.
- S6–S26: retain measured WHP and board improvements with local versus
  integrated scope as recorded. S27–S46: retain isolated NIC, startup,
  scheduling, clock, cache and shutdown findings. S47–S49: keep the
  installed XP devices and the isolated-link DHCP correction. Refer to
  [release observations](#s49-release-and-outstanding-startup-budget).
  Transfer misses to TODO and network-specific checks to the queue.
  No other T admitted.

### Eight findings

1. Performance accepted with debt. S20, S26, S30, S36 and S47–49
   separate release, diagnostic, cold and restart observations.
   Neither host media variation nor guest ReadyBoot tuning is a WHP gain.
2. Complexity reviewed with residual risk. The [inventory](#t36-decision-inventory)
   covers 174 changed C function revisions, summed scores 2212 to 2436
   across changes including additions and removals. Highest operand dispatch 81 to 85.
   PAE permissions, opcode forms, DMA and lease routing require distinct
   choices. Keep decoding with WHP, not duplicated in Machine. Equipment
   setup and tests add cases. Revisit high dispatch complexity with the
   next decoder change.
3. Cohesion accepted. Board owns descriptor state, IRQ and peer.
   Machine drains pending work. The addon owns interactive desktop
   notification. S21/S22 move shared product behavior out of local paths.
4. Simplicity accepted. Per-commit Git numstat from 7e69bf0bf6 to
   0dee73d9b2, non-merge M2 T36 subjects only, excludes concurrent
   T613, docs, manifests and release binaries. RunOS source +754/−403
   (+351), WHP +308/−192 (+116). RunOS tests +306/−92 (+214),
   WHP tests +222/−34 (+188), tools and build +57/−16 (+41).
   Growth pays for Ethernet, bounded execution, guest display and tests.
   S49 parses external options once at the peer. S47 reuses bounded wait.
5. Dependencies accepted. Product consumes Lib INI at composition only.
   Board uses existing DMA and PIC. No guest service hooks, host sockets
   in NIC, Soft fallback, or backend branch in consumers.
6. Ownership accepted. Existing store, scanout, PCI and receive-ring
   fixtures exercise their corresponding paths. S49 extended the same
   lease check. Keep S24–26 failure records even after successful resume.
7. Efficiency accepted. Reuse earlier affected Windows gates and the
   S49 30/30 gate (21 integrations, 42.474 s). Review-only index retry
   did not rerun tests. No additional release or skipped case claimed.
8. Symmetry accepted. S24–26 preserve permission and ordering checks
   before cost decisions. NIC reset drops pending work. Only isolated
   DHCP varies by requested capability. No parallel lifecycle or new
   public ABI required by S49.

Reviewed Current, Queue, task sequence, proposal transfer, remaining debt
and release receipts. No new performance claim at archival delivery.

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
| Candidate Proposal | [Vista installation](../history/M2-T36-vista-proposal.md). |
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

## S3 through S5 Vista performance investigation

Admission 8842d231f3. Owner requires both cold startup and window-close
exit no slower than XP. Independent gates. No comparison run. Visible
normal desktop, 1 GiB Vista Ultimate x86 RTM, installed disk Overlay,
LSI, no guest service, HAL or timeout changes. Prior measurements on
S2 were 19.367 s to taskbar, 17.987 s from close to exit, 2.340% idle,
70.37 ms first menu response, 220.50 ms median resize. XP measured
7.127 s, 3.966 s, 9.365%, 31 ms and 72.6 ms respectively.

### S3 close

Diagnostic builds only. At about 60 s after launch the button was
acknowledged in the same host clock sample as injection. Two trials
spent 19.297 and 18.437 s before S5, then about 266 and 250 ms in
teardown. An older guest Diagnostics-Performance event 200 recorded
18891 ms, including 6293 ms user session, 11148 ms system session
(5218 preshutdown, 5581 services) and 1448 ms kernel. These are
different executions. No per-service attribution. Late close after
several minutes saw 4312 ms to S5. After a driver installation reboot
the diagnostic saw 27641 ms. Never credit extra dwell as acceleration.
RunGuest now admits synchronous User32 messages during event waits.
Preserve the single bounded login retry. No attribution of guest
service delays to the helper.

### S4 startup

About 260 MiB of VHD reads cost 232.5 ms in the instrumented storage
calls in the first 23 s. Separate early 20 s trace with installer
floppy saw 397095 port exits, at least 291539 PM timer reads at one
kernel site. The VP intervals ending in port exits include guest
execution. These counts do not imply equivalent recoverable time.
An earlier guest event 100 reported 12583 ms main path, 7204 ms
device initialization and 4208 ms prefetch. Intervals can overlap.

### S5 viewport and guest evidence

Old trace showed a 94 to 125 ms gap between leaving linear scanout and
programming the next geometry. A reset reloaded 4096 font bytes through
individual VGA MMIO exits. RunVBE 5.2 still performs a real mode 3 reset
first. On this adapter only, it can reveal the independent VGA plane when
BIOS still reports mode 3 with 80 columns under linear scanout. Generic
VBE retains the full reset. Host sends the first committed viewport
immediately and coalesces further changes for one frame.

Overlay reboot diagnostic: all six reset pairs within the same coarse
clock tick, taskbar samples 116.01, 110.25, 126.36, 109.62, 124.25,
106.77 ms. Published Overlay after package installation and reboot:
Viewport PASS at 824x616 (both files matched, hint retired). Menu
21.45 ms, escape 30.36 ms. Resize 947.38, 314.49, 133.60, 115.12,
131.21, 115.08 ms. Late close 5.981 s. Outliers retained. No cold
boot credit for a reboot.

Owner approved only the display driver for persistence. Direct guest
PnPUtil staged and installed oem2.inf, fc /b matched RunVBE.sys
4de42370c7be4999f65ea9229260dd6bf89e2390a52c28592edbc31f9de0db90.
Clean power off. No backup. RunGuest candidate
1d61e433725d0fa2919512f09d78b94985b2c8065a5ba22680fcb5aed4660021
tested only in Overlay. The Direct helper remains S2. During installation
a capture selected a pseudo console. Filtered by process and RunOS title,
verified LibKvmWindow. No product window change.

### Published measurements

Windows RunOS qualification run-0fc639f7-fd7c-43be-a032-dc4e8c77eda2,
38.967 s total, build 4.801 s, tests 23.464 s, 30 checks including
21 RunOS integrations, publication run-acbf1db1-8d6c-42b5-a1c9-4eb900b85cbf.
Preview d9b9c1a6b80c9e681450ef317b4bbbea3c1191ec3512f3b406a7e2fe67da542b.
No control run, no other product integration or new guest media.

Observe the taskbar from process creation by matching at least 145 of
195 sampled pixels against the settled taskbar. This is NOT proof of
interactivity at that exact instant. After 40 s measure process CPU for
8 s, Ctrl+Esc, Esc, six 800x600 / 664x521 changes then WM_CLOSE around
60 s. Exit code zero for both. No guest service tuning.

| Installed state | Bar s | Close s | Idle one core | Menu first / settled ms | Escape ms | Resize ms |
| --- | ---: | ---: | ---: | --- | ---: | --- |
| S2 files | 21.621 | 19.714 | 3.515% | 99.58 / 333.11 | 35.82 | 208.99, 233.06, 229.23, 230.95, 214.70, 247.22 |
| RunVBE 5.2 | 26.237 | 23.472 | 2.734% | 78.90 / 330.92 | 33.45 | 129.01, 125.01, 116.00, 114.42, 112.96, 115.77 |

Ninja seen on the host after the second run, subsequent host utilization
71.1%, 67.0% and later 99.4%. Keep the samples, do not infer causality.
One performance recovery only, no other build. Before launch 9.2% host
busy and no Ninja, CTest or cc1. Observed 32% and 22% during boot.
Taskbar 24.161 s, X to exit 22.008 s, total 81.836 s including scheduled
observation, exit zero. Idle 2.342%, menu 92.60 / 342.09 ms, escape
34.32 ms. Resize 135.14, 105.95, 162.91, 105.57, 137.67, 114.86 ms
(median 125.00). Faster resize, no XP parity or whole-system gain.
Keep S3–S5 open. Identify the owners of session and service waits
and separate device initialization from guest work before more tuning.

### Interim review of bbd6be47ae

1. Performance gate open as above, including the 80 ms resize,
   30 ms menu and 2% idle challenges.
2. Viewport dispatch drops a branch and replaces delayed first delivery
   with leading notification. Additional decisions for mode eligibility,
   message delivery and bounded retry require final cumulative review.
3. Miniport owns reset, user session owns message dispatch, Machine owns
   pacing. No public ABI or frozen input changes.
4. Production C +44/-16, tests +4/-2. Preview unchanged at 832921 bytes.
   Only PCI hint-capable hardware uses the retained plane. BIOS mode
   report alone does not verify arbitrary external writes to VGA state.
5. No dependencies from common code to App or guest to host implementation.
6. Existing scanout test covers leading, burst and expired deadlines.
   Real guest probe verifies package and dimensions separately.
7. One impact-selected Windows run. No second suite. Two scratch slots
   in sequence released 17259563 and 21762242 bytes. Empty slot verified,
   O free 276.59 GiB. Persistent build caches retained.
8. Keep ordinary VBE fallback. NT5 driver deployment and equivalence
   after external legacy VGA register changes have not been tested.

### S3 P4 Vista RTM attribution, S4 timing input

The owner authorized in-guest diagnostics. All changes were confined to
one-session overlays on the installed Vista disk. No permanent service,
network, driver, timeout or shutdown policy change. Visible desktop,
diagnostic executables, no historical build rerun. These observations do
not replace the release gate or establish XP parity.

Vista Diagnostics-Performance event 200, milliseconds. Normal guest
restart requests reproduce the stall without host window close. The
pre-shutdown and ordinary service columns are **inside** the system span.

| Sample | Total | User | System | Pre-shutdown | Services | Kernel |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First early | 21065 | 1396 | 18348 | 16761 | 1561 | 1320 |
| Second early | 15822 | 1288 | 13039 | 11450 | 1566 | 1494 |
| Early with observer | 30296 | 1291 | 27742 | 26156 | 1560 | 1261 |
| Later restart | 3326 | 1332 | 1212 | 109 | 1068 | 780 |

The third trace starts at 03:30:51.868 UTC. ShutdownCKCL puts Explorer
exit at 50241 ms and DWM exit at 50851 ms in the guest trace. A new
service host starts at 73977 ms. The demand observer configured for
automatic startup is only created at 74160 ms. Its first usable sample
already shows gpsvc stopping. That service stops 2875 ms later. Another
service host and SearchIndexer start during shutdown. A 21 s host window
inside the gap consumed 609 ms of process CPU, 16 KiB read, 244 KiB
written and about 1 ms of IDE service. VP intervals ending halted account
for 19755 ms. This is an exit-state classification, not an idle timer.

The observer ran as LocalService, accepted ordinary shutdown only and
did not see the start of the stall. Returned it to demand start.
BootCKCL on a boot allowed to finish showed PolicyAgent, WerSvc and
SearchIndexer processes at 72022, 72198 and 72267 ms, identified by
process ID and service listing. A logon CMD sampled active services
16 times with four-second waits. LanmanWorkstation was the only visible
start-pending service through samples 1 to 9, checkpoint 1 initially,
wait hint 90000 ms. Sample 10 showed running and the newly active
PolicyAgent, W32Time and WSearch. No network adapter reported by getmac.
The wait hint is not the measured delay. Start backlog overlapping early
shutdown is the leading explanation. Neither a specific blocking call
inside Workstation nor causation by missing network hardware is proven.
Do not attribute the entire gap to gpsvc, DNS, updates or host power
delivery. Input retries during desktop interaction were not latency tests.

Final late WM_CLOSE button and acknowledgement at host tick 49655109,
power off 49659343, 4234 ms to S5, exit zero. Different endpoint and
dwell from X to process exit. No early shutdown improvement claimed.

S4 diagnostic first 24813 ms from host launch, 23562 ms process CPU,
380201 KiB reads. IDE service 761 ms includes 489 ms disk read.
Continuation probe and whp_store_next intervals 4468 ms with 660004
completions. 345274 native PM port exits with 2071 ms to VP re-entry,
including 70 ms register writes. High port exits 38972 with 3553 ms to
re-entry. Continuations and device time overlap these intervals. VP
time includes real guest execution. No additive savings estimate.
Separate useful continued transfers from decode, translation and misses
before changing execution policy.

No production or test code delta. Retained previous qualification.
Observer and captures discarded after normal exit. Final scratch cleanup
7634761 bytes, slot verified empty, O free 286.70 GiB. S3 to S5 open.

## S6 isolated WHP continuation evidence

Local branch based on d50abd0661. Admission f84e29d13b and Shared
454a353582. S3 through S5 remain open. No publication or merge here.

One normal visible Vista Overlay cold boot reached the Ultimate desktop
with RunVBE. WM_CLOSE led to normal exit 0. Use the existing fine trace
at 2ec5c65123 and the same process-age cutoff (24.813 s). Both sample
instruction detail one in 32 probe calls and time translations inline.
The older coarse 4468 ms interval is a different observation. Do not
subtract these measurements from it or infer taskbar or shutdown parity.

| Counter | Existing diagnostic | S6 diagnostic |
| --- | ---: | ---: |
| Continuation including empty gate, ms | 3392.133 | 2732.238 |
| WHP translations | 341352 | 179374 |
| Translation time, ms | 1986.311 | 1431.084 |
| Register time, ms | 38.709 | 35.631 |
| Device time, ms | 99.028 | 94.091 |
| Attempted scalar steps | 14436189 | 11879592 |
| Failed probes, overlapping ms | 21258 / 907.823 | 10551 / 394.183 |
| Completed continuations | 674028 | 615116 |
| Native exits | 489031 | 501402 |
| VP interval / post-exit interval, ms | 16144 / 7435 | 17632 / 5833 |

At 608h IP 81bb41c0 failures fell from 12043 to 2690 and walks
from 108175 to 24870. IDE status IP 81bb41aa at C022h then C122h
hashes to the same set 11. It now gives expensive work back to WHP
(40292 to 536 continuations). IDE IP 81bb4230 retained 77412 transfers
in 9736 exits against 78182 in 9810. Group by observed origin and IP,
not the old fixed DMA counter. IDE origins C02x then C12x and 1F0-1F7
at 81bb prefixes had 67523 then 106125 exits and 4204.5 then 3600.0 ms
combined VP and post intervals. These intervals include guest execution.

### S6 scope review

1. Aggregate probe cost per completed continuation fell from 5.03 to
   4.44 us. Mean translation rose from 5.82 to 7.98 us and the IDE
   long chain rose from 668 to 955 ms. The PCI CF8 chain also slowed.
   Different request counts, ports and host costs limit attribution.
   No claim of cheaper individual WHP calls or faster end-to-end boot.
2. Manual C branch counts per coding rules for changed functions follow.
   translate new 2, prove 17 to 15, select_origin new 5, whp_store_observe
   42 to 40, scalar_transfer 65 to 66, price_grant 5 unchanged,
   whp_store_next 48 to 49, x86_core_executor_reset 7 unchanged.
   Production decisions across them 178 to 181. Selection needs a second
   way and failed work must be counted within a fresh grant. Tests
   immediate_ports 23 to 25 and port_budget 30 to 32 cover retry and cost.
3. Private store owns both ways and counts. Executor resets hints.
4. Production C and header +49/-27, test C +7/-1. Both permission
   attempts share a counted translation. No extra permission cache.
5. No include, link, callback or public ABI change. No port-specific policy.
6. Windows x64 Release WHP CTest 11/11 once in 2.82 s, including contract,
   store, mapping, cleanup and deadline. Manifests 11 and 10 entries match.
7. Initial configuration lacked optional headless tool and profile root.
   Scoped out unrelated headless products, supplied existing test profiles
   and ignored firmware inputs before compiling. Waited for Ninja before
   boot. Removed 3164599 scratch bytes, verified empty slot and removed
   local firmware inputs. O free 283.44 GiB. Retain isolated Ninja cache.
8. Legacy reuse, PAE permissions, real-mode budgets, Machine arbitration
   and fallback remain with their original owners. The two-way policy
   affects speculation only. Main retains the joint release gate.

## S7 through S11 joint local qualification

S7 d57794a712 admission and ed9236fd83 scalar routing. S8
3e9601131f fetch locality. S9 1d22689a45 transaction locality.
S10 84b0a3af48 cost decisions. S11 validates these together on
runos/t36-s6-whp. No merge, push or publication. Main retains S3
through S5 and final qualification.

S7 avoids effective-address work on register forms and routes MOV
before unrelated ModR/M families. S8 checks a short page tail before
asking WHP to prove the following page. Secondary fetch reuse ends at
the next transaction. Ordinary WHP register reads here cannot establish
the hidden PAE PDPTEs across VP execution. The nested VM state in the
SDK does not supply this guarantee. Keep cross-entry PAE proofs fresh.
S9 scopes the last operand page to the same speculative segment and
forwards an exact newest store. Partial overlaps keep ordered forwarding.
Keep the committed register snapshot for rollback. S10 charges one
unit per walk and per 64 steps against three units per two saved exits.
Expensive cold PAE misses retry after 127 through 4095 entries. The
decision uses observed work, not a per-step host clock or guest identity.

### S11 measurements

One visible Vista Ultimate Overlay boot reached the RunVBE desktop,
WM_CLOSE and exit 0. Same instrumented window from process creation,
24.813 s, as S6. No control, warmup or extra boot.

| Counter | S6 | S11 |
| --- | ---: | ---: |
| Continuations including empty gate, ms | 2732.238 | 1951.863 |
| Completed transfers | 615116 | 606952 |
| Attempted scalar steps | 11879592 | 11661322 |
| Residual ns per attempted step | 96.75 | 78.16 |
| Aggregate us per completion | 4.442 | 3.216 |
| WHP translations | 179374 | 116690 |
| Translation ms | 1431.084 | 898.342 |
| Registers / devices / empty gate, ms | 35.631 / 94.091 / 22.089 | 30.844 / 88.932 / 22.277 |
| Failed probes / overlapping ms | 10551 / 394.183 | 6837 / 45.931 |
| Native exits | 501402 | 506750 |
| VP / post-exit ms | 17631.561 / 5832.620 | 16276.358 / 6260.393 |

### S11 eight local findings

1. The failed-work challenge of 100 ms passed. Residual cost (subtract
   translation, register, device and empty intervals) includes observer
   and transaction work. The 50 ns, 60000 translations and 1000 ms
   challenges remain open. Syntax hits fell from 98.18% to 97.11%.
   PM 608h at 81bb41c0 fell from 2690 failures to 89 and 270.433 to
   9.306 ms failed time. PCI CF8 at 81bb4230 grew from 10229 to 17297
   exits but VP plus post fell from 572.620 to 252.444 ms.
   IDE C124 at 81bb4230 kept 77201 versus 77412 continued transfers.
   Its software time fell from 955.097 to 918.486 ms but post excluding
   continuation rose from 1251.456 to 2588.891 ms. This interval includes
   Machine yield, board IDE DMA service and host scheduling. No subdivision
   or causal attribution is available. Other build activity was observed
   after the cutoff. No end-to-end gain claimed. Follow up at set_command
   and runos_ide_service before signing off whole-machine performance.
2. Coding-rule branch counts versus S6. operand_op 81 to 85 (peak,
   direct MOV, operand selection), layout 11 to 10, whp_scalar_decode
   new 2, whp_scalar_step 26 to 27, resolve 12 to 13, staged_value 8 to
   11, covers new 3, operand_page 7 to 5, route_memory 19 to 22,
   decode_next 7 to 9, scalar_transfer 66 unchanged, price_grant 5
   to 12 (miss class and saturation), whp_store_next 49 to 48,
   probe_delay 4 and whp_store_observe 40 unchanged. Production decisions 322 to 342.
   Additional tests
   cover reaches and rollback. calculations 4 unchanged, overlap 7
   to 9, port_budget 32 to 46.
3. Scalar owns decoding and operands. Store owns page cursors, proof
   lifetime, commit and cost. No extra module or thread.
4. Production C and headers +88/-45, test +46/-1. Only exact writes
   bypass merging. Existing decoded forms and Base arithmetic remain.
5. Private WHP only. No new dependency, public ABI or App changes.
6. Windows x64 Release WHP 11/11 once, 2.59 s. New cases cover MOV
   widths, page tail, split rollback, capped retries and recovery.
7. Incremental Ninja log ends at 8.716 s. Manifest checks 11 + 10.
   Fixed a temporary timer name collision before starting the guest.
   Removed 3172706 diagnostic bytes and local firmware inputs. Empty
   lease slot verified. O free 282.80 GiB. Preserve Ninja cache.
8. Soft and WHP consumers unchanged. No PAE proof across VP re-entry,
   no suppressed device read, timer modification or relaxed guest test.

## S14 installed-system evidence

Local S12 admission 34ee19f3fd, Shared S12 a27ca57133 and RunOS S13
ab4fce87b8 on the isolated branch off babea143d3. The S14 evidence commit
records the combined run. No main-tree build, release or integration claim.

### Changes and checks

1. S12 shares PAE backing addresses within one grant only. Re-read entries
   and retain WHP authorization. A different CR3 at the same IP is tested.
2. S13 validates every PRD before merging adjacent ordinary RAM spans.
   Preserve table snapshot and the 64 KiB rule per original descriptor.
   Cover DMA overwriting a subsequent descriptor. No device clock changes.
3. Reuse existing translation and DMA owners. No new public API, worker,
   timer or decision table. S11 long IDE chains and the additional time
   outside the executor do not justify changing the S10 price thresholds.
4. Production C +27/-6 (RunOS +9/-1), tests +32/-2. Decision-count
   complexity estimate for snapshot_pae 7 to 14, prove 15 unchanged,
   describe 13 to 15. Extra branches restrict reuse to verified addresses.
5. No frozen changes or Soft dependency. WHP manifests verified 11 + 10.
6. One Windows x64 Release build after code completion, 26 Ninja actions
   ending at 10.386 s. WHP 11/11 in 2.65 s, RunOS bar and service 2/2
   in 2.14 s. Local executable 831247 bytes, SHA-256
   c7842480e822bedc318975ca7338afea325d7be62c8648a377babb09ce6bae5c.
7. Serial visible desktop, installed disks in Overlay, PCscsi for NT5
   and LSI for Vista. No guest changes, historical binary or control run.
   Confirmed Start visually after Ctrl+Esc, dismissed with Escape, sent
   WM_CLOSE after 8 s from menu on NT5 or at 60 s from launch on Vista.
   All exited normally with code zero.
8. Removed 3760189 temporary bytes and local firmware copies. Lease
   returned clean. O free 282.46 GiB. Retain incremental build cache.

### Measurements

Seconds from creation except shutdown (X to exit). Total includes waits.

| Boot order and guest | Taskbar | Start | X | Shutdown | Total | CPU s | Host % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Default SP2 | 18.369 | 18.407 | 26.416 | 0.350 | 26.766 | 16.313 | 22.53 |
| Default XP | 12.262 | 12.285 | 20.358 | 4.859 | 25.218 | 17.672 | 20.08 |
| Default Vista | 25.917 | 26.403 | 60.057 | 25.432 | 85.488 | 33.078 | 17.32 |
| HDD first SP2 | 12.900 | 12.931 | 20.946 | 0.465 | 21.411 | 11.719 | 8.42 |
| HDD first XP | 6.927 | 7.021 | 15.069 | 7.821 | 22.890 | 13.641 | 7.84 |
| HDD first Vista | 20.524 | 20.738 | 60.040 | 20.373 | 80.413 | 27.344 | 47.12 |

Mounted boot DVD affected initial timings. Recovered disk startup using
the same binary and HDD priority in the slot. Start differences include
boot order and load. Optical device left untouched.

Against T30 S2, SP2 Start and shutdown rose 0.475 and 0.290 s. XP Start
fell 0.670 s but shutdown rose 2.856 s. During XP shutdown process reads
rose by 3568 calls and 86457344 bytes, CPU by 5.250 s. The initial XP
shutdown used 1566 calls, 28460032 bytes and 2.953 CPU s. Process totals
cannot identify the guest service, VHD traffic or cost per instruction.
Vista taskbar and shutdown fell 3.637 and 1.635 s against S5. S5 also
exercised resizing. T30 used different desktop observation. These are
single samples with different workloads. No per-stage speedup inferred.
Hold performance approval pending attribution of NT5 differences.

### S14 XP shutdown attribution

One diagnostic XP Overlay boot after waiting for concurrent work.
Only the slot-local VHD object logged sector numbers and QPC timestamps
in memory. Same HDD-first order, visible desktop, X eight seconds after
Start. No release replacement or control group. Taskbar 6.951 s, Start
7.379 s, X 15.426 s, normal exit 20.654 s. The 5.228 s shutdown includes
diagnostic dump overhead. Do not substitute this for Release performance.

* X to exit used 3.016 process CPU seconds and 1568 process reads
  (28496896 bytes). Guest VHD reads covered 30014 sectors, 28871 distinct,
  with 13770 writes. All 604 read window fills returned in 28.085 ms
  combined (0.54% of shutdown). This excludes guest computation, virtual
  controller processing, writes and time outside the backing read call.
* Read-only NTFS extent lookup on the logical volume at sector 3277323,
  4096-byte clusters, maps cluster 126971 for 4897 clusters to
  WINDOWS/Driver Cache/i386/sp3.cab. Exclude sectors written in Overlay
  from file attribution. This access began 400 ms BEFORE X, read 13952
  sectors before and 17408 after X (58.0% of shutdown read sectors),
  ending at X +502 ms. Its 272 post-X fills took 11.137 ms.
  Update-related DLL and database reads also occurred. Sector positions
  alone cannot identify a service or prove a shutdown dependency.
* The scan overlaps X. Process reads are not guest request volume.
  Neither the previous 7.821 s sample nor the T30 measurements contain
  sector timelines. The additional 2.856 s remains unattributed.
  No further cache or policy change justified from this trace. Keep
  performance approval open. Removed 7290311 bytes including raw trace
  after aggregation. Empty slot confirmed. O free 282.38 GiB.

## S15 XP shutdown attribution

Isolated admission 640f6d0de3. Two distinct XP Overlay scenarios on
one temporary instrumented build, no old binary or service changes.
Visible desktop, hard disk first, real Start and Escape, WM_CLOSE,
ACPI power button, S5 and exit 0. Early X at menu +8 s. Settled X at
menu +30 s or later after five consecutive intervals (~1 s each) under
0.15 process CPU seconds and 256 KiB of process reads. Observed seven.
Host load 17.81% and 12.37% respectively.

| Exclusive wall time in ms | Early | Settled |
| --- | ---: | ---: |
| Close marker to machine button | 182.377 | 0.594 |
| WHvRunVirtualProcessor residence | 3779.937 | 3612.784 |
| Completed software continuations | 468.406 | 209.942 |
| Incomplete probes | 5.501 | 2.169 |
| Native exit handler | 24.369 | 8.824 |
| Remaining Machine work | 367.992 | 225.248 |
| IDE service including empty calls | 58.253 | 27.239 |
| Explicit driver halted waits | 0 | 0 |
| Other driver and outer work before S5 | 74.837 | 72.907 |
| S5 observation to process exit including trace dump | ~206 | ~193 |
| Total X to exit | 5167.5 | 4352.3 |

QPC on the serialized machine thread. Machine residual subtracts VP,
software and exit handler from Machine run. Outer residual subtracts
Machine, wait and IDE service from button to observed S5. Initial
marker includes observer logging and window dispatch. VP time includes
entry, exit and blocking. Total process CPU 3.078 and 1.281 seconds
cannot measure guest compute or identify individual services. No
explicit HLT exit does not rule out in-VP waits.

Native exits 52089 / 23288, including 49132 / 21623 I/O, 41 / 6
MMIO and 1501 / 1074 canceled. Completed chains counted per transfer
54085 / 23834 at 8.66 / 8.81 us. Incomplete probes 4866 / 2108.
Grouping completed software time by last native port (not necessarily
the next instruction's port), PIC 21h and IDE 1F1h/1F6h account for
410.937 / 196.079 ms. PM timer 608h had 6272 / 3267 native exits,
2.545 / 1.520 ms handler time. IDE active services 2806 / 1223.
Process reads during shutdown 34087936 / 9502720 bytes.

Early work volume increased with similar per-transfer cost. No evidence
to retune failed probes or PM timing. VP residence still dominates.
The S14 7.821 s Release sample lacked this trace. Do not attribute its
extra time to any particular guest service or close the NT5 performance
hold. S15 diagnostic scope complete. No production or test source delta.
Removed 2135415 bytes, empty slot confirmed, O free 282.26 GiB.

## S15 main integration

Owner requested the 17 committed S6 through S15 parts ending at
2ec1248ed5 in order on 7b8402d58e. Replayed through 5e3266715c.
Compared subjects and all 13 paths. Only the WHP source manifest differs
from the side snapshot, retaining the main unprofiled CMake hash.
Verified both WHP manifests. No uncommitted side inputs taken.

P4 and P5 correct integration preconditions. Windows Medium
run-de81cf78-3491-4e83-a808-9d48953b3b2e failed guest DOS, PCI and
SP2. A host DVD booted first and PCscsi occupied slot 6. A separate
diskless POST probe booted the DVD as well. Keep host media untouched.
Disk fixtures explicitly boot HDD first. PCI checks an absent slot or
the precise controller identity and class, and checks empty slot 7.
The two diskless GNU probes link production objects with empty optical
discovery. The standalone POST probe passed both keyboard and reset
passes. Production and disk guests retain real optical discovery.

P6 through P9 published 18 Windows receivers through 11f9840e89.
Medium run-133d950c-2cab-4c78-89b5-3a881455a942 passed in 131.027 s
(build 24.680, tests 91.246). Publication run-48166bf9-1081-4e03-b812-afa333c02344.
The active packet selected 1415 unit, 38 check and 21 integration
registrations. Replayed the equivalence partition and matched all
1386 expected executions to JUnit with zero failures or skips.
88 equivalent registrations shared evidence. All 21 registered RunOS
integrations executed individually for WHP, IDE and guest regression.
No other App integrations or Linux builds. Verified all candidate and
installed digests. RunOS preview SHA-256
aed5cdbd2e2484a53317a3e7f24ad9d8d734cc757f230dd072d38b359f18f885.

This is main integration evidence only. S3 through S5, the NT5 performance
hold and Vista SP2 remain open. No fresh XP or Vista timing claim.

## S16 through S20 execution balance

Local branch only, rebased as recorded in the [plan](../history/M2-T36-vista-proposal.md#post-s15-execution-plan).
Admission 3bd7923162. The review uses the original S11, S14 and S15
records. No control run, preheat or guest configuration change.

### S16 history ownership

Two ways still share each of 64 origin sets. The old separate 64-slot
tail hash could lose an unrelated hint or carry an old occupant's hint
into a replacement. Keep one terminal IP, accumulator and delay per
origin, invalidated on replacement. A third colliding port exercises
eviction. This favors isolation over retaining several tails for one
origin. No expansion of scalar layout or legacy translation tables.
In the first 24.781 s of the Vista trace, 377 origin insertions included
255 replacements, 122 into unused entries. Replacement alone proves
neither subsequent reuse nor lost time. No evidence to enlarge these
tables. Exact conflict penalties for layout and translation remain
unmeasured. Keep S12 PAE proofs within a grant.

### S17 cost attribution

One slot-local Vista diagnostic from the qualified sources, visible,
HDD first, Overlay. QPC around calls, totals sampled at roughly 100 ms.
At 24.781 s, 542322 VP calls including 537008 port and 2192 memory
exits. All times below in ms. Machine run 21456.7 contains:

- VP residence 16548.1 including guest computation, waits and crossings.
- Native completion 226.9, successful continuation 1979.5 for 626401
  transfers (3.16 us each), incomplete probes 57.2 for 7168 attempts.
- Residual 2645.0 includes Machine bookkeeping, synchronization and
  other work. The 118077 translations (964.8) overlap continuation.
- Outside Machine, active IDE services 2127.0, remainder 1197.3
  including start, scheduling and waits.

S11 recorded 1952 ms of continuation and 898 ms translation at
24.813 s. No matched speedup claim. New instrumentation includes
observer cost. The trace reached the bar at 26.069 s. No direct
measurement of the transition alone or individual register operations.

### S18 bounded return policy

Only PAE scalar I/O uses the new prefix price. A completion earns 96
step units, a walk costs 64 and a step costs one, preserving the S10
ratio without rounding down. Save the best positive prefix. A suffix
loss exceeding one walk teaches a return point at the matching IP and
remaining grant. Retry after 31 matches, withdraw when later transfers
repay the cost. Whole-grant backoff stays separate. No clock read per
instruction, OS test, new thread, decoder or public ABI. Do not charge
guest VP residence as transition overhead. No measured basis to extend
this heuristic to MMIO, real mode or legacy paging.

Vista generated zero new cuts in this trace. The fixture exercises
loss, retry and phase change. XP exercised the policy in production
code under instrumentation. The last sample before X (15.688 s)
counted 8096 learned returns, another 3677 through the final sample
at 20.766 s. These are decisions, not a count of avoided instructions
or saved exits. No controlled timing benefit established.

### S19 storage and shutdown boundaries

For 9775 Vista DMA starts through 24.781 s, command yield to first
service entry summed to 368.8 ms. That entry to next VP call summed
to 2579.6 ms **including** service. These are overlapping handoff
windows, not additional losses. The 10006 active services include
multi-phase writes. IRQ assertion and delivery were not individually
timed. No basis to remove the required write slice, PRD authorization
or delivery checks. Leave the S13 contiguous path in place. Do not
attribute the entire post interval to IDE.

XP diagnostic X at 15.771 s reached the Machine power-button call
4.13 ms later. Exit 5.240 s after X, process CPU delta 3.109 s.
15.688 to 20.766 s sample boundaries enclosed 57511 VP calls
(54448 I/O, 35 memory), 3842.6 ms VP residence, 52338 completions
in 488.4 ms (9.33 us each), 4646 probes in 6.2 ms and 119.9 ms active
IDE service. Translation 376.2 ms overlaps execution. This does not
reproduce the slow Release sample. Vista diagnostic 59.953 to
84.766 s included 23031.1 ms VP residence, 191.1 ms completed software
work and 180.5 ms active IDE service. Neither proves a networking
cause. Prior LanmanWorkstation pending observations and absent NIC
remain a hypothesis. No guest services changed.

### S20 installed systems and joint gate

Installed guests, visible desktop, HDD first, Overlay. Ctrl+Esc on
taskbar detection, observed Start pixels and reviewed captures. Timings
are process-to-event and X-to-process-exit seconds. All exit codes zero.
Observation windows differ. Do not compare early with later as savings.

| System | Bar | Start | X at | Exit after X | Process CPU to exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| Win2000 | 12.630 | 12.697 | 20.714 | 0.309 | 11.031 |
| XP | 7.782 | 7.860 | 15.868 | 8.942 | 16.031 |
| Vista | 24.998 | 25.025 | 60.001 | 23.804 | 40.719 |
| Win2000 desktop | 12.503 | 12.535 | 38.424 | 0.366 | 12.984 |
| XP desktop | 7.902 | 7.974 | 38.459 | 4.415 | 17.375 |
| Vista early, contended | 22.559 | 22.777 | 30.792 | 46.295 | 31.375 |
| Vista desktop | 23.205 | 23.236 | 55.643 | 26.450 | 32.563 |

First three used publication run-12488c51-4f5f-48aa-9f23-e24dc2c257d2.
The final four used 91a2f3223c. Comparing PE sections found only two
changed bytes of the build time in .rdata. No controls. The 46.295 s
sample overlapped other CTest and VM processes, host busy 73.1% up to
X. Exclude from performance conclusions. Host overlap in first three
unmeasured. Neither later Vista close guarantees startup backlog drained.

| Desktop | Host busy before idle | Six-second process CPU, one core | Menu ms | To 960x610 and back ms |
| --- | ---: | ---: | ---: | --- |
| Win2000 | 48.5% | 6.51% | 26.50 | 66.30 / 58.48 |
| XP | 27.6% | 8.07% | 15.83 | 64.82 / 89.33 |
| Vista | 22.9% | 3.90% | 64.47 | 150.09 / 126.82 |

Sample at 30 s for NT5, 47 s Vista. Measure first visible menu change
and resized taskbar plus painted far edge, not full frame latency or
p95. NT5 returned to 664x521, Vista to 1280x720. Restored window
content visually checked. S14 Start differences for the first three
are -0.234, +0.839 and +4.287 s. XP early close exceeds S14 by 1.121 s.
No parity, no established sustained speedup and no attribution of
cross-build differences to the new policy.

### S20 review and disposition

1. Performance hold. S16 to S20 implementation and functional evidence
   are local. S3 through S5 remain open. Do not promote to master as a
   performance win. Reconcile comparable host load and guest readiness
   first. See [remaining work](../states/TODO.md).
2. C lexical decisions per coding rules, same release paths. begin_store
   49 to 49, reset 7 to 7, store_next 48 to 47, price_grant 12 to 14
   to protect a profitable prefix during cooldown. New work 1 and
   price_prefix 5 for peak, loss and recovery. Changed production
   functions total 112 to 117 decisions excluding entry points, maximum
   score 49. Test immediate_ports 25 to 27 for collision, port_budget
   50 unchanged, new prefix 9.
3. Origin owns the terminal hint. Existing reset clears it. Shared
   implementation and tests 6dee23fcf9. No new public types.
4. Production C/H +50/-29, WHP smoke +38/-2, RunOS tests +33/-10.
   RunOS production +0/-0. No new polling or instrumentation shipped.
5. No changed link edges or frozen trees. No App knowledge in Core.
6. Tests 3c663bb465. Initial compiler failure fixed a duplicate test
   insertion. Restored the worktree media junction. Mounted bootable
   media changed DOS, PCI and SP2 assumptions. Specify HDD first,
   check optional PCscsi identity and class plus empty slot 7, include
   reset power probes. Separate diskless monitor and POST staging with
   required firmware. A real bootable DVD precludes No bootable device.
   Temporarily detached it for the gate and reattached the same image.
7. Changed fixture bindings rejected test-only recovery. Failed runs
   dd9ef3c4, 040c7ac0, d6f30c4c, 55834e12 and b813f938 retained.
   Final run-c4c0d1f7-606f-488a-9049-c81942d7b0cd took 43.846 s,
   including 6.762 build, 0.326 discovery, 0.092 publication and
   23.969 tests. 13 unit, 1 check, 21 RunOS integration, no other
   App integration. Four WHP releases 68dccc888f and 91a2f3223c.
   No claim that failed attempts cost zero. Removed 80529812 scratch
   bytes, verified empty slot, 281.34 GiB free. All six VHD modification
   times unchanged.
8. Existing instruction, interrupt, paging and device approval remain
   authoritative. Replay never substitutes for an operand. Other modes
   retain existing policies. Future work must distinguish wait inside a
   VP from cost that a continuation can avoid.

## S21 Standard PC hotkeys and display

Owner approved a single frozen KVM implementation and accepted ordinary
Window placement changes. S21 closes independently of earlier T36 holds.
Base 4fb82e505b. All 426 files in ten shared trees match SoftPC ab197a78
and 810fb1c7, including 1714b9d1. No import or upstream edit required.

### Display decision

ca10773a1a qualified the SeaVGABIOS nine-dot raster. 72101a1530 retained
a Window during graphics handoff. e26e6b037c separated interface and
fullscreen controls. The old switch-display event changed an atomic
Machine preference and forced an 80 by 25 raster. It could not select
the KVM surface for other text modes. The new path is as follows.

- Console or Window → KVM Base → Emulator Session → KVM Session for
  interface, fullscreen and release. Remaining PC actions → Product
  callback → IBM PC Hotkey dispatch → Machine or Monitor.
- Verified VGA ROM → Machine assembly → Board glyph configuration.
  VGA snapshot → Hardware Adapter or linear scanout → Emulator Session
  → KVM Session → Console or Window. No reverse selection query.
- A adopted. Real text returns to Console when selected. Graphics force
  Window. With Window selected the Monitor is live in Console. CAF
  requires a Window event. KVM alone remembers fullscreen.
- B rejected. BAR1+12 armed enables viewport interrupts. Neither that
  flag nor RunVBE reset guarantees another graphics frame. An isolated
  retrace experiment timed out after six text frames. No attribution
  to the algorithm from that timeout alone. No hold or timer shipped.
- C retains the existing unsupported-register retry and frame exchange.
  No suppression of valid text. D unnecessary under the revised goal.
  The shared text frame has 8-dot cells. 80 by 25 is 640 by 400.
  The old ninth column, including C0–DF line extension, is gone. A
  future exact VGA contract would need cell width and ninth-dot data.
  Palette, character mapping, glyph banks, height, cursor spans and
  phase follow Hardware Adapter input. There is no new guest font or
  blink emulation. Dirty comparison stays in KVM Window.

### Isolated Windows 2000 SP2 comparison

Used the installed disk in Overlay, private desktop and identical
instrumentation at capture return. No early CAI in the default launch.
The counts cover produced frames through the probe, including desktop
qualification. They do not count host paints. Window events below stop
at the 25 second natural observation before test resizing. Final probe
preceded the layering correction. The formal guest-sp2 check separately
checks the delivered composition.

| Observation | Old | Direct text with firmware | Initial fullscreen routing probe |
| --- | --- | --- | --- |
| Frames produced | 196 | 188 | 252 |
| Create / destroy | 2 / 1 | 3 / 2 | 1 / 0 |
| Last HWND | 01200b96 | 028a08b8 | 006c0b3e |
| Client | 664 by 521 | 664 by 521 | 1280 by 720 |
| Bounds | 300,56–980,616 | 300,56–980,616 | 0,0–1280,720 |
| Focus / capture at sample | Window / none | Window / none | Window / Window |
| Final guest raster | 800 by 600 | 800 by 600 | 1280 by 720 |

Both default runs lost early maximization. At the later handoff old
frames 186–188 were VGA graphics, 720 by 400 graphics, then linear.
New frames 178–180 were VGA graphics, text, then linear. Window 028908b8
was replaced by 028a08b8. Both default paths passed the workspace image
check. Initial fullscreen retained one window through text frame 244.
No Console focus in samples. No assertion of flicker absence between
samples. SP2 SHA-256 before and after matched the fixture pin. No XP
or Vista trial, persistent disk writes or Linux product builds.

### Eight gates

1. Performance. Removed the per-frame 720 by 400 expansion and all
   interface atomics. x64 engine size 3792 → 3784 bytes. Static snapshot
   storage stays allocated. ROM glyphs use existing board storage.
   Product now borrows a stack context. No RSS or speedup claim.
2. Complexity. Changed C/H files only. Physical lines, function
   definitions and lexical complexity (one per function plus if, for,
   while, case, conditional, logical AND and OR after stripping literals
   and comments) were 1570/70/416 → 1528/71/399 production and
   851/37/350 → 896/38/370 tests. Capture 31 → 24. Production peak 44
   unchanged. Native switch probe 31 → 37 for expanded transitions.
3. Ownership. Kept the independent Monitor, power and close callbacks.
   Product seeds launch options once. Machine composes firmware and Board.
4. Simplification. Removed the local registry, help definitions,
   pause routing, software raster, indexed selection key and Window cache.
   Retained linear retirement and generation tracking.
5. Dependencies. Actual compilation graph and GNU map include
   hotkey_policy.c.obj and hotkey.c.obj without PC Entry, Command,
   Floppy or x86-debug. The RunOS governance check enforces extraction.
6. Tests. IFMPDT order, extension conflict, pause and both injection
   sequences use shared tests. Native DOS covers IFIFIF, static text
   restoration, fullscreen capture, CAM, focus loss, painted Ver, pause
   and resume, CAD and initial fullscreen. No independent physical
   keyboard or exhaustive custom font matrix claimed.
7. Execution. First native probe found an empty font. Applied the ROM
   as board input. Formal run-3103b1aa-5b4a-460b-8be0-275f00b9ba33
   rejected a direct Product to Firmware edge. Corrected in Machine.
   Run-74f88a78-4a51-4e6d-a962-7e3b80f32998 failed the native probe
   after resume. Restored and detached test keyboard state before
   posting the release event. Three focused repetitions passed.
   Final delivery.cmd full under the active RunOS scope passed in
   115.206 s (11.865 build, 90.486 tests), CMake 4.4.1.
   Run run-b165ac14-4997-4e94-bada-f94f1d64b605 reconciled 1415 unit,
   38 check and 21 RunOS integration registrations to 1387 XML cases
   plus 87 non-integration equivalents. No errors, failures or skips.
   Excluded 145 foreign integrations by rule. No unrestricted claim.
8. Symmetry. Exact diskless binding follows firmware preparation.
   Shared fixture impact expanded publication to 18 Windows artifacts.
   Verified installed SHA-256 against candidates for publication
   run-b88b6491-132f-4a11-96cc-e4817bf075c9. RunOS digest
   ab20e95d65fb135173a0f3ea29e5ab5210e64f0d8df337422f4d49a3ecc3c2e2.
   P1 83d13e4426, P2 5a9d36eb11, P3 22628604e7, P4 b736bc9832,
   P5 2834b46536 pushed and verified. Removed 505 scratch files
   (23882510 bytes). Managed standalone slots empty. Six authorized
   disks remain. 280.90 GiB free after cleanup.

### Admission snapshot

### M2 T36 S21 Standard PC controls and display

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue T36 after S20. Prior performance holds remain open. |
| Admission And Approval | Owner requested investigation and correction at 4fb82e505b. Owner prioritized frozen shared behavior and waived normal Window maximization. |
| Objective | Replace local controls with IFMPDT and give KVM Session exclusive display selection. |
| Non-goals | No upstream forks, guest writes, Linux builds or altered shutdown policy. |
| Reference Baseline | RunOS 4fb82e505b and read-only SoftPC ab197a78 including 1714b9d1. |
| Candidate Proposal | [Display](../proposals/m2-display.md). |
| Files And ABI Surface | runos product, machine, native and link checks. Keep shared interfaces unchanged. |
| Applicable Rules | RunOS guide reading set, shared rules, UI, performance and local disk policy. |
| Verification | Isolated native DOS and NT5 Overlay comparisons before merge. Windows delivery full once complete. |
| Expected Markers | IFMPDT registry and help, 640 by 400 text and cursor, retained fullscreen preference and valid text return. |
| Asset Needs | Authorized local disks, Overlay only, 275 GiB free floor. |
| Reporting Requirements | History, dependencies, eight gates, before and after counts, capture and window evidence. |
| Stop Conditions | Missing shared capability, guest regression, unexpected writes or insufficient space block integration. |
| Exit Criteria | Real guest and native parity, tested publication, reviewed commit and remote. |
| Original Owner Request | RunOS 显示架构整改及完整复用公共 IBM PC Hotkey。 |
| Similar-Issue Sweep | Both backends, redirected output, display caches, scanout, pause, close and power. |

## S22 Shared services

Closed on Windows. T36 and previous performance holds remain open.
Reviewed and pushed P1 3d6c84c2b9, P2 c41adc6d3b, P3 7c563adb06,
P4 bcbf5d5319 and P5 87d03db07f. See the [proposal](../proposals/m2-reuse.md).

### S22 eight checks

1. Performance. Startup uses bounded temporary buffers and one extra
   ROM copy per image. No new per-frame work. Keep the heartbeat's
   cached counter frequency. No measured speed or memory claim.
2. Complexity. Using S21 lexical counting on the four changed production C
   files, lines/functions/complexity went 944/49/336 to 894/46/316.
   Peak 45 to 44. Two test C files went 1084/48/395 to 1094/49/395.
3. Ownership. Lib owns INI syntax, path construction, mandatory file reads,
   SHA-256 and native test timing. RunOS owns field policy and boot order.
   Only a missing optional file permits defaults. Keep one Windows open
   decision because Storage merges absence and other open failures.
4. Simplification. Removed local tokenization, path joining, both BCrypt
   lifecycles and production placeholder callbacks. Retain pipe output,
   power policy and startup help because Window status assumes a Window.
5. Dependencies. Product alone gains INI access with four lower-layer
   denials. Snapshot restrictions remain. Ten pinned directories unchanged
   from 21c25011eb. WHP product link check passed.
6. Test symmetry. CPU-only control overrides capture after verifying the real
   binding. Lease rejects short, long and modified ROM copies, broken quotes,
   duplicate sections, rooted or drive-relative paths, NUL and hash comments.
   Semicolon comments and quoted values follow Lib. Literal hash and
   semicolon in disk paths, BOM, overlay, ACPI S5 and APM passed.
7. Delivery. One Windows full run e04f3e3f-1868-4688-aa9b-578aaa66a1be
   took 158.802 seconds including 47.157 build and 98.250 tests.
   1415 unit, 38 checks and 21 RunOS integrations registered.
   87 equivalent entries shared execution. All 1387 scheduled XML cases
   matched with no failures or skips. Excluded 145 unrelated integrations
   under the RunOS packet. No Linux build.
8. Consistency. Shared product and fixture objects, Lib contracts and
   existing test names retained. Both sides of all 18 publication hashes
   matched. RunOS 0.1.0018 SHA-256
   ea6dffe37a5596cbe3adddb733f69eb706873ba47ae4179143e8281a5fde24c9.
   Six local disks remained present and free space stayed above the floor
   at both checks.

### S22 admission snapshot

### M2 T36 S22 Reuse shared services

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue T36 after S21. Preserve earlier holds. |
| Admission And Approval | Owner approved implementation and joint delivery at 21c25011eb. |
| Objective | Remove duplicate RunOS services while preserving product behavior. |
| Non-goals | No shared component edits, guest writes or Linux builds. |
| Reference Baseline | S21 and the pinned ten source and test directories. |
| Candidate Proposal | [Reuse](../proposals/m2-reuse.md). |
| Files And ABI Surface | RunOS product, firmware, machine, fixtures, shared header checks and affected Windows releases. |
| Applicable Rules | RunOS guide reading set, shared rules, UI, performance and local disk policy. |
| Verification | Static checks then one joint Windows full delivery after code completion. |
| Expected Markers | Configuration rejection and startup, ROM validation, machine control and native integration pass. |
| Asset Needs | Existing authorized media only, Overlay and 275 GiB free floor. |
| Reporting Requirements | Eight quality checks, frozen diff, publication and remote evidence. |
| Stop Conditions | Lost product semantics, unsafe writes or insufficient space. |
| Exit Criteria | Verified Windows release and regression, reviewed commits, push and clean tree. |
| Original Owner Request | Freeze ten directories and remove RunOS duplication while preserving product policies. |
| Similar-Issue Sweep | Audit optional files, paths, hashes, clock, driver binding and presentation. |

## S23 Storage and Monitor verification

At 4bb598af39 the owner approved adapting Product to the frozen contracts.
[Scope](../proposals/m2-reuse.md#s23-product-policy). Earlier holds remain open.

1. Performance. Only startup reads and presentation setup changed. No new
   frame work. App delivery 0ba34979-032c-4788-84a9-f32ff6ebc442 took
   37.384 s including 4.907 build, 0.022 publication and 23.142 tests.
   No guest speed claim.
2. Complexity. Removed the local reader, help row loop and unreachable
   controller fallback. Product +39/-68 lines and tests +9/-3.
3. Ownership. Lib reads both files. Product checks absence of the optional
   kit with Windows file attributes. A read failure after detection fails
   startup. An explicit INI selects SCSI even for diskless boot.
4. Simplification. One Monitor status buffer serves manual switch through
   startup detail and automatic graphics through the status frame.
5. Dependencies. Product uses existing public APIs. No edits to any pinned
   source or test tree, shared tools, board or machine.
6. Test symmetry. Lease checks missing INI and bad kit. Native tests check
   title, banner and Monitor help. First run e0247354-d5e7-4781-b338-3551838c50f3
   missed startup detail and exceeded the reset limit at 1066.244 ms.
   Restored detail using Monitor output. Reset passed unchanged below
   1000 ms. The first timing outlier remains unattributed.
7. Delivery. All 8 unit, 1 check and 21 integration cases passed without
   skips. Only RunOS was selected. Test slots retained only CTest files.
8. Consistency. RunOS 0.1.0018 is 848628 bytes, down 533. Published SHA-256
   13f0560d6747e5a4928e8d781de10755a8a96e5c61c1a061a675c0cbccb9adba.

Accepted P1 f36004667e after Windows App delivery and remote verification
e71c5b36-2c32-442d-b458-d42fef0a471b. An earlier passing delivery
83eb936a-51b4-460b-a32e-51b32ad8ca43 could not advance Git review.
The impact output list and the unpublished parent use the same pending
field. Restored only the generated EXE to its parent before fresh App
delivery. Shared tooling unchanged. Earlier T36 holds remain open.

### S23 admission snapshot

### M2 T36 S23 Storage and Monitor policy

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue T36 after S22 at 4bb598af39. Preserve previous holds. |
| Admission And Approval | Owner approved adapting RunOS semantics to frozen public contracts. |
| Objective | Use Lib Storage for configuration and kit reads and Monitor for window presentation. |
| Non-goals | No edits to shared components, hardware or guest media. |
| Reference Baseline | S22 and the pinned ten directories. |
| Candidate Proposal | [Reuse](../proposals/m2-reuse.md). |
| Files And ABI Surface | RunOS Product, corresponding integration fixtures and user documentation. No ABI change. |
| Applicable Rules | RunOS guide reading set, shared rules, UI, performance and local disk policy. |
| Verification | One Windows App delivery after code completion, RunOS integration only. |
| Expected Markers | Missing INI rejected, diskless configured start, optional kit, standard titles and window status. |
| Asset Needs | Existing authorized media only, Overlay and 275 GiB free floor. |
| Reporting Requirements | Eight checks, code size, timing, frozen diff, publication and Git evidence. |
| Stop Conditions | Unrelated impact, lost controls, unsafe writes or insufficient space. |
| Exit Criteria | P1 product, fixtures and evidence with verified release and remote. P2 governance closure. |
| Original Owner Request | Keep shared components frozen and use common Monitor formatting. |
| Similar-Issue Sweep | Check both adjacent files and every window matcher and startup assertion. |

## S24 through S26 WHP decisions

S24 P1 e0f82e37e3 admitted a single shared implementation window.
The owner subsequently required individual performance attribution
before one Windows gate. No historical executable ran. All stages
used the same installed disks in serial Overlay on the visible desktop.
No networking or changes to the guest, VHD or persistent profiles.

### Measurement and attribution

Private counters were compiled into the current x64 Release objects
for the three affected WHP translation units. The S24 snapshot included
the new cache identity (including stream identity), without a cold veto,
with prior grant pricing. S25 added cold classification, a possible
terminal veto and earlier stream retries. S26 removed the unused veto
and priced protected scalar work across endpoints and paging modes.
QPC brackets store_next, including its nested operations. VP calls include
other return reasons, not just device exits. CPU totals below are process
CPU, not VP wall time. Probes are diagnostic, not release builds.

Start means visible Start menu response to Ctrl+Esc after the taskbar.
Close means WM_CLOSE to normal process exit, requested eight seconds
after Start or at 60 seconds from launch for Vista. Times in seconds.
S20 is historical publication context with the same nominal milestones,
not a controlled comparison. One valid sample per cell. No claim of
statistical improvement.

| Stage | System | Bar | Start | Close at | Close | CPU | VP calls | Continuation ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| S24 | SP2 | 12.661 | 12.692 | 20.701 | 0.424 | 11.234 | 144657 | 1432 |
| S24 | XP | 7.000 | 7.083 | 15.094 | 8.866 | 13.969 | 256292 | 2194 |
| S24 | Vista | 25.225 | 25.275 | 60.012 | 23.694 | 30.172 | 655264 | 2010 |
| S25 | SP2 | 12.627 | 12.674 | 20.676 | 0.424 | 11.375 | 147390 | 1483 |
| S25 | XP | 8.441 | 8.640 | 16.646 | 5.074 | 14.078 | 230953 | 2470 |
| S25 | Vista | 25.889 | 26.236 | 60.010 | 23.418 | 37.969 | 924121 | 2294 |
| S26 | SP2 | 13.452 | 13.504 | 21.518 | 0.373 | 12.172 | 150738 | 1375 |
| S26 | XP | 7.339 | 7.389 | 15.394 | 8.023 | 14.672 | 254432 | 2252 |
| S26 | Vista | 22.954 | 22.988 | 60.002 | 21.615 | 40.375 | 655555 | 1901 |

S24 separates instruction and endpoint identities, retains two exact
ways per set, folds high IP bits and shares a memory history across
adjacent pixels. The previous shared REP and memory delays could
suppress unrelated sites. A deterministic test puts three port identities
in contention, then exercises REP and adjacent and distinct apertures.
S24 origin misses / observations were 406/131789, 458/241871 and
490/641345. Replacements of nonempty entries were 280, 331 and 363.
Layout hits / attempts were 16851874/17705222, 8754361/9002245 and
12657951/12846229. Replacement is not proof of harmful conflict.
No matched historical count of lost probes or subtracted conflict time
exists. Relative to S20, Start changed by -0.005, -0.777 and +0.250 s.

S25 recognized VGA stores, indexed copies and string I/O as streams.
The short retry path ran only 12, 1 and 2 times. A speculative check
for HLT, IRET or INT3 beyond the exiting instruction never fired and
was removed. Start changes from S24 were -0.018, +1.557 and +0.961 s.
XP closed 3.792 s sooner but spent 276 ms more in continuation across
the run. The different guest work and close timing do not establish
a repeatable gain or a cause of the XP variance.

S26 uses successful transfer count, attempted software steps and
fresh walks as a cost proxy. It cannot price arbitrary VP residence
as saved exit time. The ratio is inherited from the PAE model.
It applies to protected scalar continuations including legacy paging
and MMIO. Real mode, short pairs and dedicated copies retain separate
bounds. A costly suffix yields at the best committed point. Penalty
saturates and retries. No history survives executor reset.
Grants reaching the scorer were 36474/25843/5218, of which 36/78/218
started at MMIO. Learned cuts numbered 3151/14135/0. Penalty updates
were 615/1119/1373. Successful continuations were 1317478/573210/643602
of 1335742/596975/651684 attempts. Compared with S25, continuation
fell 7.3/8.8/17.1 percent, while VP calls changed +3348/+23479/-268566.
XP continuation still cost 58 ms more than S24. Vista Start and Close
improved by 3.248 and 1.803 seconds from S25, but CPU rose by 2.406 s.
Zero Vista tail cuts rule out attributing that gain to tail cuts.
XP close varied by seconds even with similar total CPU. SP2 Start
rose 830 ms despite lower measured continuation. These are unmatched
single-run observations, not proof of sustained improvement or parity.
Keep existing timing holds and network investigation separate.

Two S24 captures timed out at 50 s due to DPI and occlusion. Both
exited normally. Only failed captures were replaced. SP2 used logical
window pixels and subsequent captures used PrintWindow client pixels.
The S25 temporary counter needed braces under strict warnings. Fixture
work exposed shared scheduling across independent cases, then a reset
that discarded the learned port pair. Separate register seeding keeps
pair learning and permission checks intact. A new MMIO assertion
initially expected profit, but measured 21 steps plus three walks
cost 213 units for two exits worth 192. Assert the one-probe loss.

### Joint verification and eight checks

1. Performance. See the three independent snapshots above. No parity
   signoff. No speculative instruction boundary test remains.
2. Complexity. Release C source, one plus decisions, ternaries and
   short-circuit operators, before e01b44f8ad to S26. Production:
   select_origin 5 to 5, probe_delay removed (4), store_observe 40 to
   42 for stream classification, scalar_transfer 66 to 64, price_grant
   14 to 20 for separate miss, stream and repayment cases, terminal
   added 5, store_next 47 to 38, executor_reset 7 unchanged. Decode
   layout changes only its hash. Test seed 2 unchanged, register_seed
   added 1, immediate_ports 27 to 25, paired_ports 10 unchanged,
   scalar 24 to 25 for measured loss, port_budget 50 unchanged,
   origin_context added 5 and main 15 unchanged.
3. Cohesion. Decode owns syntax, store owns selection and local learning,
   executor clears histories. No new files or persisted policy.
4. Simplicity. Shared C and headers +95/-83, tests +89/-28 excluding
   manifests. RunOS App source and tests unchanged. One delay per origin
   replaces three routes. The caller still owns safe entry, retirement,
   bounds, device commit and propagation of failures.
5. Dependency direction. No new imports, links or public types. No App
   policy in the Core. No change to frozen roots, Soft or guest media.
6. Ownership. Store smoke covers port collisions and replacement, memory
   regions, stream identity, active interrupts,
   costly tails, permissions and recovery. The gate ran 13 units, one
   check and all 21 RunOS integrations. Other App integrations excluded.
7. Efficiency. One delivery run-e669957a-d1da-48f0-8861-ebbc0c2f38f3
   took 89.944 s including build 29.195 and publication 0.090.
   Publication run-be45511f-d475-4112-bc23-68bac1f0e50f refreshed four
   x64 receivers. Control saw Machine error, graphics reported status 5
   at FFFFFFF0, PCI missed DOS after CF9. Unchanged resume
   run-663bab55-248b-44ff-9672-d8fbc326c172 took 20.771 s, reused 30
   passes and ran three failures plus two pending cases. No relaxed
   timeouts. Track intermittent failures in [TODO](../states/TODO.md).
   Diagnostic counters initially failed strict indentation. Scratch
   removed 18571484 bytes, empty slot verified, over 282 GiB free.
8. Symmetry. Port and memory hints share an origin and protected scalar
   budget. The architectural pair fast path, bounded real mode and
   proved copies keep their own retirement rules. No address permission
   or data reuse on an origin hit. No added timer, thread or polling.

Shared S26 P1 569d47bfcb, NXVM P2 b58b3661b3 and RunOS P3 f5f15c975a were pushed in order. RunOS PE 848628 to 848116 bytes. The first P2 review referenced the pre-P1 receipt and was refused. Continuing from the verified P1 push receipt preserved the exact delivery chain.

### Admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S23 e01b44f8ad on master. |
| Admission And Approval | Owner approved joint implementation and one Windows acceptance after code completion. |
| Objective | S24 isolate conflict histories and improve indexing. S25 choose cold probes by access context. S26 learn profitable continuation length and retry from this boot. |
| Non-goals | No networking, guest changes, new threads, cross-VP PAE permission reuse, persistent profiles or control group. |
| Reference Baseline | [S20](../history/M2-T36-vista.md#s20-installed-systems-and-joint-gate) and S23. Prior holds remain open. |
| Candidate Proposal | [Vista execution plan](../history/M2-T36-vista-proposal.md#post-s15-execution-plan). |
| Files And ABI Surface | WHP private store, scalar decoding, reset, corresponding tests and manifests. No public ABI. S24 P1 brief, Shared changes by stage, affected publications by owner and joint evidence. |
| Applicable Rules | RunOS guide reading set, shared execution, architecture, coding and documentation, local media and performance rules. |
| Verification | Windows affected products and units, RunOS integrations only. Serial visible installed Overlay cold Start, input and X to exit on all three. |
| Expected Markers | High-bit diffusion, conflicting sites, phase changes, retry, no crossed device, paging, interrupt or reset boundaries. |
| Asset Needs | Installed Win2000 SP2, XP SP3 and Vista RTM. Preserve 275 GiB free on O. |
| Reporting Requirements | Costs, VM exits, policy use, code size, gate time, eight checks and limits. |
| Stop Conditions | Incorrect retirement, unsafe media, failed verification, unexplained sustained regression. |
| Exit Criteria | Prove isolation and bounded choices with actual feedback, prove installed interaction and disclose misses separately from parity. |
| Original Owner Request | 先 Cache 再场景预判和启动内学习，整体完成后统一验收，三系统实测。 |
| Similar-Issue Sweep | Port, string, memory, real and protected modes, page proof, changing code, replacement and cooldown. |

## S27 isolated Ethernet

See the [board contract](../design/ARCHITECTURE.md#isolated-ethernet).

S27 P1 e2f32508e3. The Realtek RTL8139C(L) data sheet rev 1.6,
register table and transmit summary, informed the device interface.
No code, driver or binaries were imported. Default ACPI only. This is
an isolated DHCP, ARP and echo peer, not transparent host networking.
The fixed locally administered MAC and private address are scoped to a
single Machine. No host NIC enumeration or host route is involved.

### Service attribution

S3 saw Workstation pending during shutdown and PolicyAgent and other
services starting afterwards. S26 exited 21.615 s after X at 60 s.
On first detection an earlier probe still took 23.135 s after X at 60 s.
NetBT, MRxSmb and browser driver presence alone did not clear the wait.
The first Vista driver probe assigned itself 169.254 and ping failed.
Corrected PHY offsets, the autoload bit, transmit summary and DMA
service boundary. SP2 had stalled after one echo and XP polled 50h.
Both now complete four echo exchanges. SP2 Getting Started partly
obscured CMD, so also checked four matched 74-byte requests and replies.
XP showed four replies and zero loss. Both used Overlay.

With the corrected model on first Vista detection the service queried
at about 36 s was START_PENDING (snapshot at 77.634 s). No NIC register
access until 79.437 s. First two DHCP exchanges completed by 79.547 s.
The next service query showed RUNNING. Windows identified RTL8139/810x,
got 10.0.2.15 and received four replies without loss. X at 118 s took
5.357 s. Under standing Vista disk authorization let the inbox driver
bind permanently after this Overlay pass. Four replies again, X at
118 s took 5.527 s. Neither late close counts as a performance win.

On the bound disk in Overlay the first register access came at 12.047 s,
DHCP reply at 14.937 s, Workstation and PolicyAgent RUNNING by 35.010
and 37.472 s. Two replies, X at 60.010 s to exit 5.647 s. This places
the large wait before a usable network binding and in service startup
overlapping early shutdown. A newly exposed device alone did not help.
No guest service, shutdown policy or time modification. This does not
identify a private Windows wait function or isolate DHCP from link
availability. First installation lost to Overlay can repeat the delay.

### Installed preview

P2 33b70b786d. SHA-256 d8117eda38f91a05560c00fa2d136ca06639281dc91d91831914820bdb46ba42.
Seconds from process creation except X to exit. CPU is total process CPU.
Serial visible Windows desktop, Overlay, no old executable.

| Guest | Start | X | X to exit | End | CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| SP2 | 12.181 | 20.191 | 2.988 | 23.179 | 10.516 |
| XP | 6.976 | 14.990 | 5.618 | 20.608 | 10.828 |
| Vista | ambiguous | 60.007 | 6.420 | 66.427 | 31.313 |
| Vista menu correction | by 25.456 | 60.014 | 6.113 | 66.126 | 31.547 |

Vista Welcome Center obscured the first 22.337 s difference marker.
A width-based retry missed the still-small desktop and timed out at
50 s, guest exited normally. Waited until 25 s before sending Ctrl+Esc
at 25.156 s. Screenshot confirmed menu at 25.456 and entries 620 ms
later. Upper bound only. Both matched shutdown windows saved over
15 s from S26. SP2 was slower than 0.373 s at early close despite
0.283 s after the separate packet exercise at 49.294 s. First PnP
overlap possible, no steady-state conclusion. XP variance still open.
No S3-S5 parity signoff. Verified empty scratch slot, 282.37 GiB free.

### Eight checks

1. Serial installed tests and attribution above. No historical executable.
2. Manual C decisions per CODING including short-circuits, x64 Release.
   Across changed functions 106 to 202 decisions, max 44 to 43.
   Machine reset 5 to 3, run 44 to 43, session 29 to 30, power bind
   8 to 9. New reset_devices 4. Shared device reset removes duplicated
   branches. Installation, IRQ and TX service require new decisions.
   New board functions (app_runos_board_ omitted): reg 1, net_irq 2,
   net_reset 1, fcs 4, ring_mask 1, available_rx 1, receive 11,
   transmit 6, net_service 1, tx_summary 2, net_read 4, net_write 17,
   net_query 5, net_load 1, net_store 1, net_install 2. Register side
   effects and ring wrap require the dispatch and DMA checks. New peer
   protocol checks: checksum 3, discover 8, lease 11, echo 5, ipv4 12,
   peer 9. Firmware verify_acpi 19 unchanged, machine_check_bar 7
   unchanged, new machine_net 9 for observable device states.
3. Device owns registers and DMA. Private peer owns protocol replies.
4. Source including build +400/-15, tests +51/-3. PE 848116 to 855976
   bytes. No shared ABI, worker, polling or additional dependency.
5. Machine to board to existing PCI, PIC and Core interfaces only.
6. Added real PCI identification and AML routing to existing cases.
   Targeted bar passed including blocked master, reload, DMA and IRQ.
7. One Windows delivery run-015fe8c6-82fa-47e7-a1bc-9d1266b616d0
   took 77.141 s, build 31.634, publication 0.028, tests 31.429.
   Four slots, reused inventory. One check, eight units including links,
   21 RunOS integrations. No failures or other product rebuilds.
   Publication run-aa2bcfea-db06-4f10-982c-9d5f85cff07d.
8. Same register paths on both BARs, IRQ matches ACPI, CF9 and ordinary
   reset discard pending work. Frozen components unchanged.

### S27 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S26 8fc8d9d7ba. |
| Admission And Approval | Owner requests virtual Ethernet, Vista attribution and installed tests with one final gate. |
| Objective | Establish native guest adapter, real packet exchange with an isolated peer and correlate Workstation state with X to exit. |
| Non-goals | No bridge, host traffic, disabled services, guest timing edits, old executable or control group. |
| Reference Baseline | [S26](../history/M2-T36-vista.md#s24-through-s26-whp-decisions) and S3 guest trace. |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | RunOS board, machine, firmware, matching tests and build. P1 admission, P2 implementation and preview, P3 evidence. No shared ABI. |
| Applicable Rules | RunOS guide reading set, execution, architecture, coding, documentation, media and performance rules. |
| Verification | Targeted packet and reset checks then Windows RunOS delivery. Visible serial Overlay on SP2, XP and Vista. |
| Expected Markers | PnP, address, echo, service transition, Start and X to exit. |
| Asset Needs | Use existing media. After Overlay validates the adapter, persist only native Vista PnP under standing owner permission for the Vista disk. No backups. Preserve 275 GiB free. |
| Reporting Requirements | Eight gates, code size, timings and attribution limits. |
| Stop Conditions | Unsafe DMA, unauthorized media writes, broken guest or gate. |
| Exit Criteria | Three guest checks and evidence distinguishing network effects from service backlog. |
| Original Owner Request | 查清 Vista 网络服务与关机慢的根因，完成虚拟网卡实现。 |
| Similar-Issue Sweep | IRQ ownership, DMA bounds, cold and warm reset, link and guest discovery. |

## S28 Vista startup attribution

P1 04f4236ca4. Diagnostic x64 Release objects from the current tree,
installed Vista RTM in serial Overlay with S27 driver binding. No
production, test, asset or ABI changes. Retain S27 qualified preview
and RunOS gate. No old executable. All intervals below are wall time.
Use QPC before and after each WHvRunVirtualProcessor call. Charge the
gap until the next call to the preceding exit, including any yield,
wait and guest continuation. Bracket store_next inside that gap. Bucket
by call start and preceding return respectively, relative to first VP
entry, so boundary crossing calls can shift totals slightly. Exclude
process setup and teardown outside first and last VP calls.

| Seconds | Returns | VP ms | Between calls ms | Nested continuation ms |
| --- | ---: | ---: | ---: | ---: |
| 0–20 | 544767 | 15391.6 | 4612.8 | 1753.0 |
| 20–26 | 47077 | 5616.8 | 381.1 | 33.1 |
| 26–59 | 47749 | 31756.8 | 1240.9 | 32.8 |
| 59–end | 43691 | 4981.8 | 791.4 | 189.4 |

First 20 seconds: C224 (9844 exits) 1890.6 ms between calls, 823.3
inside continuation. PM timer 608h (369855) 706.0 ms between calls,
10.2 in continuation. The 9668.4 ms preceding those timer reads
includes guest execution. Other major gaps: canceled VP 472.8 ms,
3F6h 471.1 ms, 3C4h 392.7 ms and 379h 183.6 ms. At 25.042 s sent
Ctrl+Esc and saw Start at 25.110 s. X at 60.011 s, exit in 5.973 s.
Do not compare probe CPU with production CPU as instrumentation adds
work and service startup varies.

A deeper probe added QPC around Board ATA DMA service and its nested
IDE transfer, with timer reads grouped by low 16 RIP bits. A generated
declaration initially contained a literal newline escape, corrected
before execution. In the first 20 s, 548445 returns, VP 15573.0 ms,
outside 4427.4 ms, including 1678.7 ms continuation. ATA service across
all sites cost 522.9 ms including 52.6 ms IDE transfer. C224 alone:

| Portion between returns and next entry | ms |
| --- | ---: |
| store_next (78090 calls) | 806.8 |
| ATA service outside IDE transfer | 445.1 |
| IDE transfer including PRD checks and RAM | 50.9 |
| Other handling, scheduling and unassigned | 561.2 |
| Total after 9835 C224 exits | 1864.0 |

These are charged intervals, not register latencies. Do not add VP time
to savings. 366397 of 373400 timer returns clustered at RIP suffix
41C0h. This is a bucket, not proof of a unique instruction. That bucket
accounts for 682.9 ms between calls and only 9.8 ms in store_next.
Neither the 9639.2 ms of preceding VP execution nor the 3906.7 ms
ending in cancellations proves a wait or an avoidable exit cost.
X at 60.003 s to normal exit 6.743 s.

Prioritize distinguishing real PM timer delay loops from isolated
time queries and measuring native per-return cost. Then price PRD
submission continuation and separate remaining Machine work. Do not
change timer frequency, skip polls, infer a guest from RIP or cache
device reads. Even removing all 4.43 s outside WHP cannot establish
XP startup parity. No performance credit from instrumentation.
S3 to S5 remain open. No retained binary changes. Cleaned the private
slot after both processes exited and verified free space above 275 GiB.

### S28 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S27 and Td S2 at 853fe0d9b7. |
| Admission And Approval | Owner redirected T36 to Vista performance. |
| Objective | Locate recoverable cold boot costs on the bound Vista disk. |
| Non-goals | No host networking, service changes, old control or time distortion. |
| Reference Baseline | [S27](../history/M2-T36-vista.md#s27-isolated-ethernet). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Diagnostic objects in private slot, task evidence. No ABI or product change. P1 admission, P2 attribution. |
| Applicable Rules | S3 through S5 authorities, delivery, coding and media rules. |
| Verification | Visible Overlay from current sources. Separate VP intervals from subsequent host work. Keep published S27. |
| Expected Markers | Cold desktop, entry and exit costs, shutdown. |
| Asset Needs | Vista installed, 275 GiB O floor. |
| Reporting Requirements | Counts, timings, uncertainty, next actionable path. |
| Stop Conditions | Lost ownership, unsafe disk access or invalid timing. |
| Exit Criteria | Account for startup spans and prioritize by measured overhead. |
| Original Owner Request | 本T回来继续做性能任务，重点是解决vista。 |
| Similar-Issue Sweep | PIO, MMIO, waiting, grants and reset. |

## S29 Vista timer and IDE cost decision

P1 f3c2ec27e4. Owner selected Ultimate x86 RTM build 6000 for T36.
No Vista service pack gate or install. Preserve original observations,
recovery, default-mode and performance gates. Windows 2000 SP2 unchanged.

Visible Overlay, HDD first, bound NIC. Temporary x64 Release objects
only. Same first 20 VP seconds as S28. Clock 10 MHz. No old product.
First pass: 538847 returns including 366223 PM reads. 353296 PM reads
immediately followed another timer exit (no intervening VP exit).
120375 of those calls ran 5 to under 10 us and 77751 ran 10 to under
15 us. Consecutive exits do not prove a spin loop. Vista uses a platform
counter for [QPC](https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps).
Keep every timer read, rollover and interrupt visible. PM post-return
696.6 ms, VP ending there 9399.9 ms including guest computation.
At 60.008 s X to exit 5.681 s.

C224 first continuation 9786 successes in 711.1 ms, 35 steps and nine
WHP translations each. The remaining seven transfers required no new
translations in those samples. Three sampled submissions each touched
nine distinct 4 KiB frames. Keep the PAE hidden-root restriction.
Sampled path exit at 60.010 s took 5.940 s. Separate WHP counters at
20 s: runtime 12.110 s, hypervisor runtime 2.661 s, I/O intercept
time 2.289 s. Do not sum overlapping counters. Store invalidation
ended 9613 live C224 grants with 76586 completed transactions. X took
6.504 s. Corrected the diagnostic SDK struct spelling before execution.

Candidate priced interrupt-truncated scalar grants and raised walk
weight from 64 to 80. C224 post-return 1799.8 to 33.5 ms, but other
non-PM gaps reached 3142.3 ms and total VP returns reached 611962.
PM returns 362629. X at 60.003 s took 6.358 s. This moves work to
hardware without establishing better end-to-end time. Discarded the
candidate. No production delta or new public contract. Do not claim
parity or treat a narrower attribution bucket as speedup.

Private slot verified empty. Over 282 GiB free. Keep S27 preview.

### S29 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S28 59ae13fb0c. |
| Admission And Approval | Owner approves performance work through T36, per-stage installed measurements and one joint gate. Vista RTM only, no SP2 requirement. |
| Objective | Identify PM timer return patterns and IDE grant costs, remove demonstrated overhead. |
| Non-goals | No old control, guest clock distortion, service edits, host networking or guest-specific execution. |
| Reference Baseline | [S28](../history/M2-T36-vista.md#s28-vista-startup-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | RunOS machine, WHP execution and matched tests as supported by evidence. No public ABI. P1 admission, implementation by owner, joint publication and evidence. |
| Applicable Rules | S3 to S5 authorities, coding, execution, source and performance rules. |
| Verification | Visible installed Vista Overlay per S, then one affected Windows gate, RunOS integrations only and installed regression. |
| Expected Markers | Timer intervals, costs per grant, real Start, normal X to exit. |
| Asset Needs | Installed disks, O floor 275 GiB. |
| Reporting Requirements | Speed, attribution, eight checks, size and gate cost. |
| Stop Conditions | Unsafe speculation, clock changes, media risk, failed checkpoints. |
| Exit Criteria | Account for timer hot sites and IDE service cost, retain only supported optimizations. Preserve S3 through S5 gates. |
| Original Owner Request | 每个S实测性能归因，不跑对照组，统一验收。 |
| Similar-Issue Sweep | Read and write, halted and active, timer rollover, interrupt boundaries, NT5. |

## S29 supplemental PM timer attribution

The original 10 MHz trace spent 15.4800075 s inside 538847 VP calls
over 20 s. Consecutive 608h exits accounted for 353296 calls and
8.914007 s, excluding post-return handling. Other PM reads took
0.4858698 s, C224 took 0.0883925 s and other calls took 5.9917382 s.
Original consecutive call bins in 100 ns ticks:

| us | Count | Ticks |
| --- | ---: | ---: |
| under 5 | 0 | 0 |
| 5 to under 10 | 120375 | 10533237 |
| 10 to under 15 | 77751 | 9083824 |
| 15 to under 20 | 30773 | 5405668 |
| 20 to under 40 | 92936 | 27055588 |
| 40 to under 100 | 23341 | 12687987 |
| 100 to under 1000 | 7683 | 15889679 |
| at least 1000 | 437 | 8484087 |

That trace did not retain stacks. Two additional visible Vista RTM
Overlay traces collected new evidence, never an old binary comparison.
First measured the complete RIP histogram and sampled stacks. Second
resolved modules with guest PE and debug metadata and checked calls.
All 350719 and 347332 consecutive returns respectively had matching
adjacent RIPs. Their VP intervals totalled 8.952382 and 8.948371 s.
Complete PM RIP distribution including nonconsecutive returns:

| RIP | First | Second |
| --- | ---: | ---: |
| eb11c | 6201 | 5986 |
| 754d | 3 | 3 |
| 81bb41c0 | 357813 | 354416 |

The kernel IP is HAL.dll READ_PORT_ULONG+4 (IN EAX,DX then RET 4).
Read the stack top and bounded increasing EBP frames at first and every
512th occurrence per second and duration band (<10, 10-20, 20-40,
40-100 us), every 64th at 100 us and above. 814/848 and 813/849
samples had returns 81babae9 and 81bac056. Confirmed calls into
81bb41bc and 81babac0. Kernel return 8186f761 calls the HAL export
KeQueryPerformanceCounter at 81bac81a. The loaded image at 84fdb000
(size 25000 hex, ecache.pdb) includes calls via that same import at
84fe5855, 84fe55f5 and 84fe5109. Its dominant pair 84fde722/84fde787
(198/184 samples) calls through ESI around work, saves then subtracts
the results. The first site loads the same import. The indirect target
is inferred from control flow, not proved by the I/O exit's RSI field.
No private symbol names assumed.

Weight samples within each second and duration band by actual counts
and split its measured time by sampled ticks. Attribute to the return
at the end of an interval, not exclusive CPU time within that function.

| Second trace endpoint | Samples | Estimated calls | Estimated s |
| --- | ---: | ---: | ---: |
| ecache image | 519 | 223414 | 5.508 |
| kernel 8186f761 | 269 | 99640 | 3.058 |
| firmware | 13 | 4636 | 0.043 |
| other or unresolved | 48 | 19642 | 0.339 |

First estimates using the same addresses were 5.486/2.914/0.041/0.512 s.
Of 347 samples after at least 200 previous PM exits, 256 hit the pair.
Of 81 after one or two, 42 hit the kernel site. Of 147 long-tail
samples, 65 hit the kernel site. The 8631 calls at least 100 us took
2.508 s. This supports frequent elapsed-time measurements interleaved
with guest work. Neither wait duration nor guest compute can be recovered
exactly from endpoint sampling. No basis to skip reads, subtract the
whole interval or claim the original sample had identical callers.

[VP counters](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvgetvirtualprocessorcounters)
returned success for Runtime, Intercepts and Events at both endpoints.
One-second snapshots, second trace, 20 s delta: TotalRuntime 12.297 s,
HypervisorRuntime 2.659 s, 528874 I/O intercepts in 2.339 s, 29 halts,
0 page invalidations, 131737 CR, 80 MSR, 0 page fault intercepts,
15884 nested faults, 0 reported page fault/exception events and
13144 interrupts. VP thread kernel plus user time 19.313 s. First
trace totals 12.443, 2.582, 2.278 and 19.188 s respectively. The
thread was busy for most of both windows. Counters overlap and include
all ports. No direct accounting of descheduling per read or exact
removable VM transition cost. The first trace of S29 separately
measured 0.697 s of post-return PM work across all reads.

Vista [QPC policy](https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps)
selects a platform counter. The observed chain reaches the ACPI PM
timer in this configuration. No supported evidence that changing just
TSC capability bits selects a reliable TSC here. Preserve real reads
and deadlines. Reject guest-specific shortcuts.

## S30 scheduling and desktop measurements

P1 aa43822521. Same two instrumented builds from local release objects,
visible desktop, installed Vista RTM Overlay. No change to disk or
guest services. QPC scopes for the first 20 s from first cost marker:

| Scope | First ms | Second ms |
| --- | ---: | ---: |
| Explicit partition resume | 163.6 | 167.1 |
| Partition suspend | 501.3 | 512.2 |
| Deadline arm and listener | 65.3 | 70.0 |
| Drain | 59.0 | 57.1 |
| Settle | 20.7 | 20.1 |
| IDE service including idle checks | 537.7 | 542.7 |

16512 suspends, 10174 explicit resumes in the second window. Native
entry resumes directly. Software continuation and halted slices may
make no native entry. Removing suspension would charge host work to
the guest. Keep the 100 us write slice, early DMA yields, deadline
and drain across pause, reset and stop. The wake pair accounts for
under 0.7% of 20 s. No demonstrated case for a second scheduler.

Start requested deliberately after 25 s, first large menu change
83.1 and 101.1 ms later. Confirmed actual Start image in second run.
These are response probes, not earliest startup. X at 60.001/60.011 s
to exit zero 6.023/6.217 s. Second run 328.12 ms process CPU over
8002.87 ms at 35 s (4.10% of one core). Six changes alternating
800x600 and 664x521 took 169.8, 201.5, 201.5, 182.8, 237.2 and
192.5 ms to the taskbar marker. Confirmed wide desktop. This marker
does not certify last pixel latency. S3 through S5 remain open.

S29 supplement and S30 review: diagnostic scope only. No runtime
guards, dependency inversions, parallel implementations, added
production branches or naming changes. Recorded wall and CPU costs,
kept tests separate and avoided duplicate qualification. Preserved
ABI, resource ownership and clock contract. Zero RunOS source or
test lines changed. No speedup claimed. No release rebuild or tests
outside these probes. Retain S27 preview and joint gate for remaining
work. Cleaned owned temporary probes after exit. O above 282 GiB.

## S30 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S29 f06ff8078b. |
| Admission And Approval | Owner directs continuous Vista RTM performance work with per-stage measurement and one joint acceptance. |
| Objective | Separate wake and partition costs around DMA, evaluate idle, input and display completion. |
| Non-goals | No time distortion, HAL edits, network forwarding, old control or SP2 install. |
| Reference Baseline | [S29](../history/M2-T36-vista.md#s29-vista-timer-and-ide-cost-decision), S3 to S5. |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private diagnostics, RunOS Machine and corresponding tests if justified. No ABI change. P1 admission, changes by owner and evidence. |
| Applicable Rules | S3 to S5 authorities, execution, coding, display, performance and media rules. |
| Verification | Visible installed Vista Overlay and timing, one joint gate after implementation. |
| Expected Markers | Wake costs, CPU, menu, frame and normal X exit. |
| Asset Needs | Existing disks only, 275 GiB O floor. |
| Reporting Requirements | Costs, deltas, eight checks and limits. |
| Stop Conditions | Clock or timing regression, media risk, ownership conflict. |
| Exit Criteria | Attribute overhead and decide changes on real evidence. Preserve performance gates. |
| Original Owner Request | 聚焦 Vista，每个 S 实测与归因。 |
| Similar-Issue Sweep | Halt, writing, reset, stale callbacks, paused state. |

## S31 ReadyBoost attribution

P1 cbf5f8840d. Owner authorized service diagnosis on disposable Overlay.
One visible installed Vista RTM session with reset-aware S30 probe.
Initially EMDMgmt ran as a shared process and ecache as a kernel
driver. Changed only EMDMgmt startup to disabled in Overlay. After
a normal reboot the desktop returned and service queries confirmed
EMDMgmt stopped (1077) while ecache was running. No driver changes.

| First 20 s of VP execution | Initial | Reboot |
| --- | ---: | ---: |
| HAL PM returns | 345637 | 359459 |
| Consecutive PM returns | 338809 | 352132 |
| VP wall seconds in those calls | 8.988 | 8.905 |
| ecache endpoint samples | 507/835 | 509/856 |
| Estimated seconds to ecache sites | 5.472 | 5.439 |
| Estimated seconds to kernel QPC site | 3.071 | 3.041 |

Reused S30 strata and matching addresses across reset. The two dominant
ecache sites still accounted for 195 and 175 samples after reboot.
The user-mode service need not be running for this pattern. Neither
the 83 ms interval difference nor 33 ms endpoint difference proves
a gain. Keep the service. This does not isolate driver work from
normal guest work or measure the effect of changing a boot filter.
Screenshot observations established both desktops. The coarse bar
detector failed to timestamp them. No cold boot credit. X at about
154.85 s to normal process completion 5.12 s including observation
granularity. No old binary or permanent service edits.

Review: no new guards, dependency changes, duplicate implementation,
production complexity or readability delta. Measured workload with
the same probe across reset, separate from tests. No API, clock,
lifecycle or original disk changes. Zero source or test line changes,
no separate product build. Removed owned slot outputs after exit.
Keep the joint gate and performance holds.

## S31 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S30 8733b73c99. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Test whether stopping ReadyBoost service changes ecache callers on reboot. |
| Non-goals | No change to original disk, boot driver, clock or product configuration. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation and documentation only. P1 admit, P2 findings. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Confirm service state, reboot and measure on visible Vista RTM. |
| Expected Markers | Timer callers, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Vista installed disk Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Separate service impact from driver activity and preserve S3 through S5 gates. |
| Original Owner Request | Overlay 内允许临时服务诊断。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S32 Vista cache driver execution

P1 60298bd28f. Visible Vista Ultimate RTM x86 Overlay, S27 release
objects with private instrumentation only. No service changes or
comparison to an old executable. Used the owner-provided installed
system locally. No third-party implementation imported.

The driver times a compression operation, not a wait loop. At the
observed ecache image RVAs 3722 and 3787, a pair of performance
counter reads brackets a critical region, exclusive push lock,
internal block encoder and unlock. If output length is at least
input length the driver counts a rejection and bypasses the second
query. Otherwise it accumulates microseconds and byte counts.
This is consistent with Microsoft's [description of ecache](https://download.microsoft.com/documents/uk/technet/downloads/technetmagazine/24_32_inwinkernel_desfin.pdf).
It does not identify the cache hit rate or prove where every page
originated. [ReadyBoot](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/xperf/readyboot-analysis)
can cache boot reads in RAM. S31 separately excluded a running
ReadyBoost service as a prerequisite.

All 1369 sampled successful ends reported 4096 input bytes. Sum of
returned lengths 3022740, mean 2208 bytes (53.91%). Same caller RVA
cae1. Last observed successful input counter 367177728 bytes or
89643 pages, about 350.17 MiB. Last low time word 1109989 us.
These are snapshots, not an exact window delta. Do not infer disk
throughput or equate driver time to wall time.

Sampled roughly one in 128 PM returns with the next native
entry, first 20 s. Resolve stack top and bounded EBP chain. Require
the same SP and caller frame for block attribution. 355795 PM reads,
2608 sampled adjacent pairs and 118 broken by other exit reasons.
QPC surrounds only the next VP call. Counter deltas bracket that call
across reentry, so are indicative, not a per-instruction trace.
Each row below averaged exactly one I/O intercept per pair.

| Pair | Samples | VP wall us | TotalRuntime us | HypervisorRuntime us | I/O intercept us | Wall less total us |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Compression begin to successful end | 698 | 31.93 | 25.93 | 3.77 | 3.64 | 6.00 |
| Successful end to next begin | 673 | 13.52 | 7.14 | 3.96 | 3.62 | 6.38 |
| NT QPC site to itself | 435 | 42.61 | 35.91 | 3.97 | 3.68 | 6.69 |

All block pairs matched stack and frame. Only 33 NT pairs did.
The 18.41 us extra wall time on the first leg tracks 18.79 us extra
VP runtime with nearly unchanged interception. Under inclusive runtime
accounting the first leg has roughly 22.17 us of non-hypervisor work.
These [WHP counters](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvgetvirtualprocessorcounters)
are not additive. Wall remainder includes scheduling and boundary cost,
not proven removable overhead. No intervening native disk exit in the
paired intervals. Do not project pair means onto rejected blocks.

A separate light trace recorded 357354 adjacent native PM reads.
357206 guest dispatch deltas equalled the preceding published service
interval vs 8778 matching the current one (matches can overlap).
The port contract uses committed time at dispatch. WHP completes
the transfer before publishing its interval. Thus guest microsecond
statistics can primarily reflect the preceding leg. Do not give PM
its own clock or advance IRQs across uncommitted instructions.
VP calls total 9.135159 s in 9.744109 s between successive VP returns.
The previous tail, scheduling and entry contribute about 609 ms.
Current return to service recording totalled 141.684 ms. Endpoint
sets differ at run boundaries, so their difference is approximate.

First strict probe compile rejected an unused variable. Removed it.
Four distinct checks (pair counters, call path, block sizes, timing)
opened Start after 25 s, menu markers after 100.9/82.4/100.4/84.3 ms.
X at 60 s to exit zero 6.807/6.538/6.777/5.996 s. Diagnostic overhead
precludes acceptance credit. Eight checks: no new runtime checks,
layer changes, duplicates, production branches or readability changes.
Measured guest and host cost separately. No test duplication, ABI or
lifecycle change. Zero product and test lines. No speedup claimed.
Keep joint verification. Cleaned all private material after exit.

## S32 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S31 0734e8f68b. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Identify the work timed by ecache, partition guest, WHP and host costs and select safe optimizations. |
| Non-goals | No change to original disk, boot driver, clock or product configuration. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation and documentation only. P1 admit, P2 findings. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Sample call pairs, device activity, counters and timing on visible Vista RTM. |
| Expected Markers | Timer callers, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Vista installed disk Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Account for measured work with confidence limits and preserve S3 through S5 gates. |
| Original Owner Request | 查清 ecache.sys 的实际计算与虚拟化开销，每个 S 实测并归因。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S33 VP reentry cost

P1 1b7f80aa54. Visible installed Vista RTM Overlay with 11 QPC
boundaries across consecutive PM exits in the first 20 s. Corrected a
private probe declaration before execution. No old control or warmup.

| Stage after previous VP return | Same budget ms | Partition transition ms |
| --- | ---: | ---: |
| Deadline teardown, parity and observation | 49.0 | 0.46 |
| Exit completion and service end timestamp | 107.3 | 1.13 |
| Service conversion and result | 33.2 | 0.24 |
| Publish device time | 178.2 | 3.51 |
| Budget handoff and intervening host work | 18.3 | 133.26 |
| Bus checks and dispatch | 18.3 | 0.14 |
| Determine next deadline | 45.0 | 0.53 |
| Service start, management and map revision | 34.9 | 0.26 |
| Interrupt checks | 21.1 | 0.53 |
| Store continuation check and flush | 26.0 | 0.25 |
| Arm VP deadline and enter | 43.2 | 0.41 |

358630 same-budget pairs cost 574.42 ms. 1912 crossing partition
time transitions include application work. Intervening host work is
not all partition suspension. Probe overhead included. Do not subtract
different samples to price it. The largest normal stage advances the
clock, arbitration and devices. Deadline selection ahead of VP execution
cannot replace selection after I/O has changed device state. The live
deadline lock protects cancellation, while the partition clock must
stop for out-of-budget work. No safe redundant operation established.
Removing the entire measured gap would still miss XP parity.

Menu probe after 25 s took 101.9 ms, X at 60.012 s to exit zero
5.952 s. No cold-start credit. Eight checks: unchanged guards,
layering, implementation count, complexity and naming. Costs measured
without additional acceptance runs. Production, tests, ABI, lifetimes
and assets unchanged. Cleaned owned files after exit. Keep the S27
preview and defer joint acceptance until implementation completes.

## S33 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S32 40292a9173. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Partition reentry work between PM exits and remove demonstrated avoidable cost. |
| Non-goals | No changes to guest clock, device order or installed system. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | WHP execution and matched tests if justified. No ABI change. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure wake, device publication, interrupt and reentry stages on visible Vista RTM. |
| Expected Markers | Timer callers, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Vista installed disk Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Decide reentry changes with confidence limits and preserve S3 through S5 gates. |
| Original Owner Request | 查清 ecache.sys 的实际计算与虚拟化开销，每个 S 实测并归因。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S34 Vista boot prefetch attribution

P1 51fbfff13f. One disposable Vista Ultimate x86 RTM Overlay session,
two sequential reboots on visible desktop. SysMain initially running.
No old executable. Initial private launch command exceeded CMD length.
Split compilation and launch without dropping any checks. The first
UAC prompt needed reopening. Read settings back after changes.

| First 20 s from first VP entry | Initial | Boot prefetch bit cleared | Original prefetch, UseReadyBoot off |
| --- | ---: | ---: | ---: |
| EnablePrefetcher | 3 | 1 | 3 |
| EnableSuperfetch | 3 | 3 | 3 |
| HAL PM reads | 357584 | 362202 | 132232 |
| Consecutive PM | 350236 | 355640 | 125580 |
| Consecutive VP seconds | 8.837 | 8.782 | 5.803 |
| Encoder sites in sampled stacks | 378/853 | 384/847 | 0/428 |
| Whole VP I/O intercepts | 532064 | 541185 | 307471 |
| I/O intercept seconds | 2.295 | 2.219 | 1.491 |
| HypervisorRuntime seconds | 2.622 | 2.507 | 1.828 |

The installed Ecache parameters included a volume-specific binary plan,
memory cache size and UseReadyBoot=1. Changed that switch to 0 after
restoring EnablePrefetcher. The post-reboot query showed 0 with ecache
still RUNNING. S31 stopping the ReadyBoost service did not remove these
sites. The kernel ReadyBoot cache explains the compression work.
The last two windows differ by 229970 HAL reads, 2.980 s of consecutive
VP time and 0.728 s of I/O interception. These intervals overlap.
No claim that total boot improves by their sum or that savings persist
on different media. [ReadyBoot](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/xperf/readyboot-analysis)
is designed to trade RAM and computation for fewer slow reads.

Desktop returned after each reset. The fixed-size taskbar marker did
not reliably follow the changing window. No cold boot or menu credit.
X after extended inspection to normal process end about 5.47 s.
No product or test lines changed. No new checks, layers, duplicate
implementation, complexity or naming changes. Measured per-stage cost,
no duplicate acceptance. Original disk and ABI unchanged. Removed
private files after exit. No change to default product policy.

## S34 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S33 fde93b99c1. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Separate Vista boot prefetch from ordinary disk traffic and measure the effect on page compression. |
| Non-goals | No change to original disk, boot driver, clock or product configuration. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation and documentation only. P1 admit, P2 findings. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Inspect current policy and service state, reboot in Overlay and measure on visible Vista RTM. |
| Expected Markers | Timer callers, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Vista installed disk Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Classify cache contribution without permanent changes and preserve S3 through S5 gates. |
| Original Owner Request | Overlay 内允许临时诊断，每个 S 实测并归因。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S35 Vista ReadyBoot cold start

P1 d048d25d63. Owner approved setting only Ecache Parameters
UseReadyBoot to zero on the installed Vista disk, with rollback to one
without measured benefit. No backup. Matched the S27 installed preview
SHA-256 d8117eda38f91a05560c00fa2d136ca06639281dc91d91831914820bdb46ba42.
Visible Vista Ultimate RTM x86, LSI, HDD first and normal animation.

Direct launch showed the original DWORD 1. Set 0, read it back and
closed via X to exit zero in 5.132 s after extended interaction.
Do not use this launch for performance. DPI-aware capture received
996x781 for 664x521 valid pixels and missed the taskbar. One capture
reader also raced an in-progress write. Corrected private measurement
coordinates for the cold Overlay process. No guest display changes.

| Cold marker | Seconds from process creation | Process CPU s |
| --- | ---: | ---: |
| Taskbar image and Ctrl+Esc | 15.214 | 14.484 |
| Start panel visible | 15.798 | 15.063 |
| X | 60.045 | 23.875 |
| Exit zero | 65.880 | 25.797 |

Reviewed actual Start menu, initially blank program pane. Entries
painted by follow-up about 0.8 s later. Queried the DWORD again
after cold boot and confirmed zero. X to exit 5.835 s. Keep the
setting. S34 isolated the workload, this cold measurement beats
the S2 19.367 s taskbar by 4.153 s and S26 22.954 s by 7.740 s.
Different revisions and guest states preclude assigning those deltas
solely to this setting. S27 menu by 25.456 s was an upper bound.
S27 shutdown 6.113 s and total CPU 31.547 s at similar X timing
included different interaction. No controlled speedup or product
code gain claimed. XP targets missed by 8.087 and 1.869 s.
This guest setting is not an installer change or a RunOS default.

Review: no new guards, layering changes, parallel implementations,
branch or readability changes. Recorded performance, used existing
release and avoided duplicate suite runs. No product, ABI, test or
lifecycle changes. Release build cost zero. One installed Vista
setting retained. Verified process exit and cleared private slot.
O above 282 GiB. Other five disks unchanged by this task.

## S35 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S34 3903394be3. |
| Admission And Approval | Owner permits only UseReadyBoot=0 on installed Vista with rollback to 1 absent benefit. |
| Objective | Measure cold desktop benefit and distinguish guest configuration from product speed. |
| Non-goals | No other settings, disk copies, service or driver changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation and documentation only. P1 admit, P2 findings. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Verify original value and media, use Direct for persistence then visible Overlay cold boot with S27 preview. |
| Expected Markers | Taskbar and Start, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Installed Vista only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Verify persistence, compare historical performance and restore if ineffective. Retain S3 through S5 gates. |
| Original Owner Request | 允许原盘只改这一项，实测无收益就还原。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S36 Vista display recovery

P1 0d91cdd45f. S27 preview, normal visible desktop, Vista Ultimate
RTM x86 installed disk Overlay only. Initial F8 delivery did not catch
the boot menu. Normal taskbar 15.538 s at 14.406 CPU seconds, Start
panel 16.104 s at 14.969 CPU seconds, populated entries confirmed
about 800 ms later. Consistent with S35. No new control or old binary.

Enabled advanced options only in the disposable boot entry. Selected
the visible 640x480 low-resolution video choice from the Chinese menu.
Confirmed centered 640x480 image in the 664x521 area with margins,
taskbar, populated Start via Ctrl+Esc and Escape. Recovery stayed
low-resolution. No manual display change. Deleted the temporary boot
option, confirmed success, restarted and observed the normal desktop
fill the viewport. Restart command to normal taskbar about 19.715 s
including previous shutdown. Recovery selection to menu input 25.556 s
includes human observation. Neither duration counts as a cold boot.

Normal X 18.362 s after the restored taskbar took 12.921 s to exit
zero, including 2.031 CPU seconds. This follows two reboots and earlier
shutdown than S35. Retain the slow result. Neither a matched shutdown
comparison nor a demonstrated cause. No original disk writes. This
covers low-resolution display recovery, not Windows RE or Safe Mode.

No product guards, layers, duplication, complexity, naming, tests or
lifecycle changes. Measured timing, reused preview with no rebuild,
zero source and test delta. Removed private work after exit. Preserve
default inbox display and performance holds.

## S36 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S35 0aaf9e434b. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Verify visible low resolution startup and return to normal display. |
| Non-goals | No change to original disk, boot driver, clock or product configuration. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation and documentation only. P1 admit, P2 findings. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Use the guest recovery menu in disposable Overlay, inspect pixels and input, then resume normal boot. |
| Expected Markers | Recovery choice, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Vista installed disk Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Confirm recovery and normal mode without persistent changes. Preserve performance gates. |
| Original Owner Request | 持续执行 T36，每个 S 实测并归因。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S37 Post ReadyBoot startup attribution

P1 1caabe2fb5. Same private x64 release probe on XP then Vista RTM,
visible desktop, HDD first, PCscsi and LSI respectively, installed
Overlay only. No old version. Verified both Start images. Initial
window was 664x521. X 20 s after taskbar in each session.

| From process creation, s | XP | Vista |
| --- | ---: | ---: |
| First VP entry | 1.482 | 1.005 |
| First captured window | 2.178 | 1.423 |
| Taskbar | 7.389 | 15.303 |
| CPU to taskbar | 6.250 | 14.453 |
| Start panel | 7.438 | 15.804 |
| X | 27.438 | 35.353 |
| X to exit zero | 8.674 | 11.510 |
| Total process CPU | 16.359 | 22.938 |

Quarter second buckets from first VP. Nearest boundaries at 6.00 s
and 14.25 s, respectively +93 and -48 ms vs taskbar. Attribute
VP calls at entry and gaps at preceding exit. Counter snapshots at
bucket crossings. Not exact cutoffs, and counters overlap.

| Startup observation | XP | Vista |
| --- | ---: | ---: |
| Native returns | 140965 | 246118 |
| VP wall seconds | 3.870 | 10.675 |
| Intervening wall seconds | 2.132 | 3.575 |
| TotalRuntime seconds | 3.143 | 8.960 |
| HypervisorRuntime seconds | 0.824 | 1.484 |
| I/O intercept seconds | 0.748 | 1.173 |
| Nested page fault intercepts | 1783 | 17431 |
| Control register intercepts | 12556 | 125802 |

The 7.914 s taskbar gap is approximately -0.477 s before first VP,
+6.805 s in VP calls and +1.443 s between them, with about 0.14 s
boundary error. Under inclusive accounting about 5.16 s more VP
runtime outside the hypervisor. Guest workload and memory stalls are
not separable from that counter. Avoid calling all VP wall time guest
compute. Vista reached large-area painting at 13.467 s vs 6.355 s
by coarse 500 ms samples. Vista had 7402 C224 returns followed by
1.413 s outside VP, including 1.202 s between VP seconds 2.50 and
9.25. Canceled VP calls themselves spanned 4.590 s including normal
execution. First 20 s IDE service (different desktop exposure)
235/374 ms. The HDC dispatches records but the VHD has a 64-sector
read window and Overlay combines untouched pages. Measure actual
use before choosing a change. The Vista shutdown interval contains
about 9 s inside VP calls ending with cancellation, including blocked
time. No claim of shutdown regression from comparing with S35.

No production guards, layers, duplication, complexity or naming
delta. Recorded timing with matched instrumentation, no duplicated
suite. Zero product, test and ABI changes. Both VMs exited normally.
Removed owned files. Keep S27 preview and S3 through S5 holds.

## S37 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S36 af6bc0142f. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Separate the remaining Vista startup gap by VP, host work, device activity and desktop milestones. |
| Non-goals | No change to original disk, boot driver, clock or product configuration. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation and documentation only. P1 admit, P2 findings. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Serial installed XP and Vista Overlay on the visible desktop with identical current instrumentation. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 继续，距离 XP 还有 8 秒。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S38 Vista storage demand

P1 4d26971c33. Private release VHD instrumentation, Vista RTM
installed Overlay. Taskbar 15.668 s (14.594 CPU), Start 16.064 s,
X 35.695 s, normal exit 48.864 s (13.170 s shutdown). No old build.

| Phase | Read sectors | Fills | Fill ms | Write sectors | Write ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Startup | 333463 | 8465 | 202.94 | 10975 | 13.18 |
| Desktop | 65377 | 1693 | 48.54 | 6708 | 9.95 |
| Shutdown | 11707 | 252 | 9.40 | 16810 | 31.82 |

Of 541760 fetched sectors, 331640 distinct within their respective
64-sector fills were consumed. 102.60 MiB unused. Only 63 fills
took at least 100 us (11.11 ms combined). Counting requests on the
trace with initial 8 then sequential 64 yields 11912 calls and
213.82 MiB. Fixed 128 gives 6719 calls but 419.94 MiB. Neither
demonstrates a time saving. Preserve current window, invalidation
and exact-sector retry. Storage fill time cannot explain 8 seconds.

No changes to product, tests, ABI, layering, complexity, duplication,
checks or naming. Private measurement only, no repeated acceptance.
Removed owned scratch. S27 preview and S3 through S5 holds remain.

## S38 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S37 0caa9b8e2e. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Quantify VHD read amplification, backing access and demand lengths. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS storage and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista installed Overlay with release objects and audit for read and write correctness. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 继续，距离 XP 还有 8 秒。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S39 Vista VP residency

P1 a3736c0bbc. Visible RTM Overlay release-object diagnostics.
Process to taskbar, Start and X to normal exit in seconds. These are
different probes, not repeated product benchmarks.

| Probe | Bar | Start | Shutdown |
| --- | ---: | ---: | ---: |
| Residency | 15.852 | 16.333 | 12.995 |
| Kernel path | 15.956 | 16.486 | 12.918 |
| Stale probe after CMD length error, excluded | 16.317 | 16.713 | 12.749 |
| Service numbers | 15.354 | 15.557 | 12.995 |
| Caller | 16.238 | 16.286 | 10.828 |
| Wait arguments | 15.918 | 16.346 | 11.971 |

Every 64th return before VP 14.75 s sampled host processors 7/4/6
1427/1116/1063 times. No evidence for thread pinning. Every third
cancellation sampled kernel entry page 8188c 160/1047 times. EBP
chains from 818e7 and 819f5 converge at system service dispatch
8188c96a. CR3 alone is unsafe as a lasting process identity.
Discard the initial last-name attribution to svchost and apparent
profile calls from masked EAX. In the caller probe VP seconds 9-12
680/744 samples shared one address space. Its 157 captured thread
samples had one TID and the loaded image and stacks identify
LogonUI, authui and DUser, including USER32. In this interval VP
wall 2.552 s, total runtime 2.347 s including hypervisor 0.204 s,
post 0.447 s. Cancellation samples are biased, not CPU fractions.

At system service entry for NtWaitForMultipleObjects the dominant
site in the argument probe had 75 four-handle WaitAny observations
with a non-null zero timeout. Another 14 had two handles and zero
timeout. This is a polling path, not a blocking three-second sleep.
Shared interrupt time advanced 2.8975 s over 3.0044 s from VP
second 9. This neither proves the UI caused the whole delay nor
permits skipping calls, altering clocks or removing login graphics.

Private logs and binaries retired. No guards, layer changes,
duplication, complexity, naming, ABI, product or test deltas.
No suite repeated. S27 preview and S3 through S5 holds remain.

## S39 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S38 d3e1efb498. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Quantify VP residency, sampled instruction sites and host scheduling. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, VP execution and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista installed Overlay with release objects and audit for read and write correctness. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 继续，距离 XP 还有 8 秒。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S40 Vista startup memory

P1 48149e9ece. Fixed omitted driver object in private link before
launch. Vista installed Overlay, first allocation 759.322 ms after
creation. Zero-initialized 1 GiB allocation call 0.033 ms. One cold
reset clear 169.295 ms. Six WHP mappings 25.098 ms, population
120.269 ms. VP entered at 1101.092 ms. Taskbar 15.545 s, CPU
14.500 s, Start 16.178 s, X 35.595 s, normal exit 47.031 s.

A startup-only diagnostic ended before Machine session entry.
Main first marker at 761.815 ms, media probe at 765.907,
machine creation at 766.857, VHD open at 769.282, before session
at 769.366. Do not attribute pre-main cost of a newly linked probe
to release application logic. No evidence for removing a clear.
Physical writes before initial reset are possible via attachment.
Preserve first reset and population to avoid deferred page faults.

No product/test, ABI, validation, layering, naming, duplication or
complexity delta. No suite repeated. Removed private files. Keep S27
preview and S3 through S5 performance holds.

## S40 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S39 a56b53bae5. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Quantify RAM allocation, zeroing and mapping before first VP. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, Core memory initialization and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista installed Overlay with release objects and audit for read and write correctness. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 继续，距离 XP 还有 8 秒。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S41 Vista login waits and clock delivery

P1 2006a4b5f1. Visible installed RTM x86 Overlay. Local inspection
of the owner's Vista guest only. No imported code or media. Time
from process creation to taskbar, first menu change and X to normal
exit, seconds. Private probes are separate observations.

| Diagnostic | Bar | Menu | X to exit |
| --- | ---: | ---: | ---: |
| Call path | 17.495 | 17.775 | 10.135 |
| Live animation objects | 15.975 | 16.307 | 10.899 |
| RTC edge accounting | 16.066 | 16.566 | 10.897 |
| Scheduling prototype | 16.741 | 17.175 | 10.329 |

The first probe also spent 1.443 s in IDE service including idle
checks in its first 20 s. Do not compare it as a release benchmark.
AuthUI +32270 returns from MsgWaitForMultipleObjectsEx with an
infinite requested wait. DUser +845a takes the minimum callback
deadline. Its timer uses GetTickCount. The shorter wait at +848d
can expire and dispatch work at +84ca, then repeat without returning
to AuthUI. At +8962 the animation divides elapsed ticks by duration
and 1000. All 67 in-range samples had 0.5 seconds duration and zero
frame interval. Start ticks 7656, 8156, 8656, 9156, 9656 ms. First
to last sampled evaluation spanned VP 8.951 to 11.593 s. This explains
zero-time waits during five consecutive half-second intervals. It
does not establish that every iteration is on the boot critical path,
or that there is a fixed three-second sleep.

VP seconds 9 to 12 in the live-object probe included 2.442 s VP
wall (2.215 s total runtime, 0.243 s hypervisor), 0.558 s outside
and 2435 interrupts. Resume and suspend calls took about 97 ms
combined. These overlap the wall intervals. They are not a direct
measurement of lost guest clock time.

RTC diagnostic sampled across nearest canceled returns. In 3030.791
ms there were 2431 periodic edges at 1024 Hz and 42 at 64 Hz. 163
arrived with PF already set. The unmerged intervals predict 2871.094
ms and shared interrupt time advanced 2870.117 ms. The difference
is one fast tick. Reads of register C acknowledge the latched flags,
not an interrupt count. Across the fast phase 189/2751 edges merged.
Never queue replacement interrupts or advance beyond real time.

A VP slice can already cross a deadline before host settlement.
Remember the last valid device deadline per Machine. On crossing,
give the VP another opportunity instead of immediately advancing
to the following due edge. Reset clears the clock. The trial had
96/2642 merged fast edges (3.63%, previously 6.87%), 62 at host
settlement and 34 during execution. In 2997.392 ms the guest clock
advanced 2908.203 ms. This improves observed clock fidelity, not a
claim of repeatable startup gain. Execution can still exceed its
deadline and the guest can delay acknowledgement. Holding device
time until an IRQ is serviced would break masked interrupts.

### S41 qualification

P2 81ac620fc5, P3 57ceae13ce. RunOS 0.1.0018 preview SHA-256
5f35c318c8fffe602a99bc842f407e7ad112f4f6365f9031cc381465159cafa6.
App delivery run-c8f5e354-36c0-4d9e-addb-3c5cad8782f0 took 53.045 s
including build 15.915 s and tests 24.871 s, all 21 integrations.
First commit command failed argument/review validation before commit.
Reused reviewed tree with explicit argv. Accepted push receipt
run-d9f8ad17-f146-4411-8a1c-9a95d144c69d.

Same release bytes, serial installed Overlays. Visible menus confirmed.
Times in seconds, X about 20 s after taskbar, not a settled shutdown.

| System | Taskbar | CPU to bar | Start | X | X to exit zero |
| --- | ---: | ---: | ---: | ---: | ---: |
| Windows 2000 | 12.708 | 8.672 | 12.792 | 33.011 | 0.361 |
| XP | 7.462 | 6.375 | 7.543 | 27.521 | 6.101 |
| Vista RTM | 15.321 | 14.703 | 15.689 | 35.677 | 10.732 |

X measures process exit only. No claim that SP2 flushed all services
in 361 ms. Vista Start gap 8.146 s. Keep S3 through S5 open.

Review: no redundant guard or delivery, App-only dependency, one
clock owner, one new decision on settlement, named deadline in ticks,
measured intervals and costs, matched Machine boundary assertions,
no shared or guest interface change. Production +13/-1 lines, tests
+13. Removed owned probes, logs and captures after exit. Retain
qualification receipts and build caches. O free 282.31 GiB.

## S41 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S40 37a4183a6a. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Resolve LogonUI wait semantics, virtual time and interrupt costs. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS timing and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista installed Overlay with release objects and audit for login phase attribution, clocks and interrupt delivery. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 查清 LogonUI 轮询和虚拟化开销，逐 S 实测。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S42 RTC delivery latency

P1 7a251fd82f. Instrumented current release objects on the installed
RTM Overlay. Sampled timer arm, callback, VP returns, settlement,
periodic edges and actual PF read-clear in memory before writing
logs at exit. First event was settlement, not VP entry. All reported
intervals below are differences. 67269 records, below 120000 capacity.

2637 fast edges, 60 merged. Median edge to read-clear 83.4 us.
Of 35 execution merges, 33 shared a slice with the preceding edge.
32 followed a VP run over 1 ms ending within 100 us of the merge.
Median preceding recorded VP span 2.829 ms. Delayed callbacks were
observed but not proof that the timer alone caused every long run.
Of 25 host settlement merges, 20 followed budgets below 100 us.
Guest interrupt time rose 15391.602 ms in 15450.735 ms across the
sampled boot and desktop. Roughly 59 ms lost, consistent with 60
merged fast periods. No evidence of seconds of additional drift.

Private candidate extended a short post-edge wake to 100 us only
when at least that much Machine time remained. 67246 records,
50/2611 merged, 32 execution and 18 settlement. Two settlement
merges followed sub-100 us budgets. Net difference under 10 ms of
clock time, no demonstrated process speedup. Do not extend deadlines,
queue duplicate IRQs or add a special threshold to production.

| Vista from creation, s | Taskbar | Start | CPU to bar | X to exit zero |
| --- | ---: | ---: | ---: | ---: |
| Attribution | 14.752 | 15.133 | 14.109 | 11.719 |
| Wake candidate | 14.891 | 15.694 | 14.016 | 11.594 |

Visible desktop, X 20 s after bar. No historical run. Private link
and run only, retained S41 qualification. No product or test line,
ABI, guard, layer, complexity, duplication or naming changes. Removed
owned probes and records after exit. S3 through S5 remain open.

## S42 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S41 f85a07a7f1. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Attribute residual periodic edge merges to wake, VP and acknowledgement timing. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS timing and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista installed Overlay with release objects and audit for login phase attribution, clocks and interrupt delivery. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 继续查清并优化可避免的虚拟化开销，逐 S 实测。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S43 Power handoff attribution

P1 997775e52a. Current Release objects with QPC at button latch,
PM status acknowledgement and guest SLP_EN write. Visible serial
installed Overlays, normal boot, Ctrl+Esc at taskbar, X about 20 s
after bar. No old build. All three wrote type 5 (ACPI S5) and exited
zero. A guest S5 proves a power request, not internal flush policy.

| Diagnostic | Bar s | Start s | X s | X to latch ms | Latch to ACK ms | ACK to S5 ms | S5 to exit ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Win2000 | 11.774 | 11.824 | 31.895 | 0.560 | 0.221 | 201.100 | 159.619 |
| XP | 6.582 | 6.680 | 26.659 | 0.719 | 0.295 | 7406.682 | 185.404 |
| Vista | 15.043 | 15.493 | 35.105 | 1.153 | 0.149 | 12228.938 | 163.460 |

Confirms the short SP2 X interval is reproducible and guest-driven.
Vista vs XP X to exit gap 4.801 s. ACK to S5 difference 4.822 s.
The button and teardown do not account for the delay. Do not hide
it by changing dwell or stopping the VM at ACK.

Quarter-second VP buckets fully inside the shutdown interval:
XP 7 s, 6.105 s VP wall, 1.401 s total runtime. Vista 12 s, 11.182 s
VP wall, 0.985 s total runtime including 0.317 s hypervisor. Vista
VP seconds 38.25 to 42.25 each used only 18 to 21 ms total runtime
per second, with 68 to 72 interrupts. VP wall includes idle waiting.
The guest can still depend on an emulated device while idle. Do not
attribute the wait to a particular service without a live trace.

Private probe only. No new guards, layers, duplication, complexity,
names, ABI or production/test lines. S41 gate retained without rerun.
Owned files removed after normal exits. S3 through S5 remain open.

## S43 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S42 472f851394. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Separate button acknowledgement, guest power-off and host teardown on three systems. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS timing and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure SP2, Win2000, XP and Vista in installed Overlay with release objects and trace actual guest shutdown requests. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 继续查清并优化可避免的虚拟化开销，逐 S 实测。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S44 Vista shutdown wait attribution

P1 9fc935e509. Follow S43 with the installed Vista RTM Overlay on
the visible desktop. No historical build. Private QPC markers at
button, ACK and S5, guest service transitions, thread activity and
outgoing packet metadata. The temporary observer accepts neither
preshutdown nor shutdown. It and the diagnostic floppy are absent
from the release measurement. No original media changes.

### Which service

A late setup trial was unsuitable for early timing. One harness
returned STILL_ACTIVE before process completion. Wait for the
process handle before reading exit status. Ordinary enumeration
and even previously opened service queries return 1115 during
shutdown. A run with preopened process handles saw PolicyAgent,
licensing, spooler and Defender processes gone by X+1.79 s and
SearchIndexer by 2.45 s. The observer was alive past 8.54 s.

Subscribe before shutdown. Only gpsvc returned a successful
stopped notification at 1.425 s. Ordinary service callbacks with
error 1115 are timing clues, not proof of STOPPED. Search at
2.393 s, then IP Helper at 7.028 s. The service manager thread
woke roughly every half second until 7.14 s. Sending a separate
STOP to IP Helper before X put it in STOP_PENDING with a 30 s
hint. A longer diagnostic observed actual STOPPED 15.166 s
after STOP. Never count shifting that wait before X as a gain.

### Isolated LAN discovery

With no service intervention, Vista repeatedly queried ISATAP.
Two dual-stack LLMNR rounds, then at about 310 ms three NetBIOS
name queries at 750 ms spacing. The last rounds began at X-0.418,
+2.146 and +4.707 s. Last transmission +6.519 s, expected timeout
+7.269 s, IP Helper callback +7.289 s. Search exited at +2.378 s.
The apparent quiet interval was the tail of name discovery in
progress. X to exit 9.971 s, latch to S5 9.759 s. The original
S43 sample lacks packet traces so its exact split is unknowable.

A private suffix plus DNS diagnostic reached exit in 4.963 s.
Discard the responder. DHCP option 15 alone (runos.test) left one
observed LLMNR/NetBIOS train starting 10.078 s before X and no
ISATAP retry during shutdown. IP Helper callback +1.644 s, Search
gone +2.325 s, S5 +5.163 s from latch and exit +5.350 s from X.
No claim that all Vista lookups disappear. No host resolver,
gateway, server, traffic forwarding, special name reply or
service policy change. Revisit suffix ownership with future NAT.

### Release

Visible desktop, serial installed Overlays, normal graphical boot,
Ctrl+Esc at bar, X about 20 s after bar. All exited zero.

| System | Bar s | Start s | X s | X to exit s | Total s |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vista RTM | 15.197 | 15.712 | 35.231 | 5.548 | 40.778 |
| XP | 7.152 | 7.436 | 27.251 | 6.633 | 33.884 |
| Windows 2000 | 13.483 | 13.534 | 33.534 | 0.372 | 33.906 |

Vista X interval 6.846 s shorter than the S43 diagnostic,
not a controlled speedup. No startup gain claimed. All three
Start samples slower than S43 by 0.219/0.756/1.710 s respectively.
Different instrumentation and one sample each. Keep startup
variance and the T performance gate open.

P2 e175310221, P3 39c4557903. RunOS only,
run-318b1eca-507c-4157-b3da-e2ce2c3e9763, 30 cases including
21 integrations, 39.632 s wall (5.506 build, 22.824 tests).
Preview SHA-256
1915a37a8c882be58b2e6fcf5cdc5a7a88b328e6fe5e4b8c6633f5e550c8eada.

Review: no new defensive checks or production branches, DHCP
belongs to the private board peer, one shared lease option,
literal wire data with rationale, existing code and naming,
measured above, same BAR fixture checks offer and ACK via DMA
without rebuilding the peer, no ABI change or external dependency.
Production +3/-1, test +26, EXE unchanged in size. Owned slot
cleared and verified after exit, 282.25 GiB free.

## S44 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S43 76b14b7efb. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Identify the quiet interval between button acknowledgement and Vista S5, trace service and device dependencies. Retain justified optimizations only. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS timing and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista RTM in installed Overlay with release objects and trace actual guest shutdown requests. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 彻底查清 Vista 关机四秒等待，优化可避免开销并实测归因。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S45 Vista startup gap attribution

P1 bce156eb45. The S44 Start gap was 8.276 s. No trace in that
release sample can retrospectively identify each millisecond. Use
the same current Release objects with private host QPC, WHP runtime,
device scopes and periodic user image observations on both installed
Overlays. Visible desktop, normal animation and serial cold launches.
First frame reader sampled the bottom of a 680 by 560 rectangle past
the valid 521 rows. Exclude its late closes and missing menu markers.
Those first probes still show 3.968/10.678 s VP calls to approximate
desktop boundaries and 1.233/1.459 s successful software continuation
(XP/Vista). Corrected the capture and verified both Start images.

| Current diagnostic, seconds | XP | Vista | Difference |
| --- | ---: | ---: | ---: |
| Process to first VP | 1.113 | 1.008 | -0.105 |
| First sampled user image | 5.354 | 6.256 | 0.902 |
| First LogonUI observation | 6.106 | 7.405 | 1.299 |
| First Explorer observation | 6.272 | 9.125 | 2.853 |
| Taskbar | 7.209 | 14.254 | 7.045 |
| Process CPU to taskbar | 6.344 | 13.313 | 6.969 |
| Open Start | 7.311 | 14.490 | 7.179 |
| X after about 20 s at desktop | 27.262 | 34.309 | 7.047 |
| X to exit zero | 7.648 | 5.606 | -2.042 |

Image observations sample user-mode returns at most once per 8 ms.
They bound presence, not creation time or a CPU percentage. The
Explorer-to-bar interval differs by 4.192 s. Explorer and LogonUI
overlap. Vista second 10 had 64 LogonUI and 16 Explorer observations,
second 11 had 65 and 8 respectively. Second 13 had 35 SLsvc samples.
Do not turn these counts into a service delay.

### Non-overlapping time accounting

Nearest quarter-second windows from first VP (6.00 and 13.25 s).
Sum call durations separately from gaps. Difference successive WHP
runtime counters, treating HypervisorRuntime as included in TotalRuntime.
Do not add I/O counters on top. Rounding, first return and slice
boundaries limit precision.

| Seconds to taskbar | XP | Vista | Difference |
| --- | ---: | ---: | ---: |
| Before VP | 1.113 | 1.008 | -0.105 |
| TotalRuntime less hypervisor | 2.148 | 6.810 | 4.662 |
| HypervisorRuntime | 0.837 | 1.391 | 0.554 |
| VP wall less TotalRuntime | 0.730 | 1.538 | 0.808 |
| Between VP calls | 2.285 | 3.512 | 1.227 |
| Boundary correction | 0.096 | -0.005 | -0.101 |

The first runtime row includes stalls. VP wall residual can include
waiting, scheduling and transitions. It cannot be called pure exit
cost. 138245 vs 234771 returns. Vista's first 2.5 VP seconds on the
initial probe saw 133421 control register intercepts vs 9453 on XP,
yet VP calls there took 1.409 vs 1.573 s. Count alone is misleading.

Within the gaps, successful continuation 1233/1436 ms for
460475/615975 transfers (2.68/2.33 us), misses 17/37 ms,
partition resume and suspend 152/455 ms, deadline arm and drain
38/87 ms, settle 6/13 ms, IDE 151/254 ms, exit completion 62/137 ms,
store flush 30/14 ms, remainder including scheduling and observation
596/1079 ms. C224 led Vista gaps but includes continuation and DMA.
Retain S29 pricing, S38 read policy and fresh PAE checks.


### Guest attribution and candidate

Temporary Overlay diagnostics only. A read at guest 26.36 s
included 4.530 s Explorer CPU, already contaminated by post-desktop
work. Boot event 100 was still instance 4 at both 26 and 64 s,
so exclude its device timing. The first observer started too late
at guest tick 16.468 s. In a separate Overlay restart only the
observer joined the Base start group. Sampled process accounting
from guest tick 4.812 s every roughly 170 ms, writing after 19 s.
Never count the restart or extended dwell as release performance.

System already had 2.734 s CPU by guest second 6. LogonUI reached
2.280 s CPU (0.546 user and 1.734 kernel) at 10.171 s, consistent
with S41 active animation waits. Explorer had 0.827 s by 9 s and
did not advance through 11.546 s. SLsvc advanced from 0.015 s to
0.843 s between ticks 10.515 and 11.546 s. Explorer then resumed.
These are guest CPU charges, not additive host delays or proof of
a specific blocking dependency. Preserve login, services and clock.

A private candidate delayed explicit partition resume for ready
continuations until after interrupt handling. Native entry then
covered 7628 invalidated candidates. Only 411 explicit resumes
remained (7.710 ms), but suspension cost 388.993 ms. Bar 16.207 s,
Start 16.623 s, X 36.229 s and normal exit 41.170 s. No evidence
of end-to-end savings or equivalent APIC clock exposure. Discarded.
No causal regression claim from differing runs. S44 remains the
published preview. No parity claim or change to S3 through S5.

No retained production or test lines, new guards, dependencies,
layers, duplicate implementations, complexity, terminology or ABI.
Serial measurements above. Unchanged S44 EXE hash verified, reuse
the S44 gate without rerunning it. All observed VMs exited zero.
Only the owned slot cleaned and verified, six disks intact by
inventory, 282.23 GiB free. Startup attribution is bounded, not
complete per instruction. Keep the unresolved VP wall residual and
the interval from Explorer observation to first usable desktop open.

## S45 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S44 8a719026e4. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Partition the S44 8.276 s Vista vs XP Start gap. Optimize proven host costs while preserving shutdown gains. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS timing and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista RTM in installed Overlay with release objects and compare XP and Vista milestones and shutdown. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 彻底查清 Vista 启动比 XP 慢的八秒，保留已有收益，实测并优化。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S46 Vista login waits and VP residual

P1 2cb9ea0eb7. S44 release objects with private instrumentation,
installed XP SP3 and Vista RTM Overlays, visible serial runs. No old
binary or disk edits. Use process creation to taskbar and Start, then
X about 20 s after the bar until normal exit, seconds.

### Guest dependency evidence

Disposable service observer during an Overlay reboot only. Do not
use setup, restart or the extended dwell for release timing. First
automation missed setup after a mode change. First trace lost 907
events. The next guest trace from tick 4.921 s recorded 26305 context
switches with zero reported loss. No ReadyThread records. Correlation
of ALPC sends and receives by message ID with sampled thread owners
found no direct link among the three processes. Incomplete lifetime
coverage, possible ID reuse, unresolved wait-chain owners and indirect
signalling preclude ruling out all dependencies. A 2.274 s interval
off CPU for the first Explorer thread is not a measured RPC delay.

Separate stack observations resolved the system call return through
USER32 WaitMessage +12 in two Explorer threads (1652 and 1708).
Both sampled there at guest 7.578 s and again from 9.265 through
12.218 s, not necessarily continuously. Explorer first seen 6.687 s,
RunGuest already present 7.687 s. LogonUI accrued about 2.3 CPU s
through 10.5 s, consistent with S41. SLsvc accrued 827 CPU ms in
10.5 to 12 s while Explorer advanced 15 ms. Explorer accrued another
606 ms in 12 to 13 s. Half-second bins charge deltas when observed,
including gaps in the sampler. Both GUI threads were waiting for
messages before the SLsvc burst. This disproves a strictly sequential
startup model, not a possible later indirect dependency. Neither a
sender for the final desktop transition nor a service lock was
identified. Preserve authentication, animation and licensing.

### VP wall accounting

S45's 808 ms difference was an aggregate. At XP's 730 ms per
138245 returns the extra 96526 returns explain 510 ms arithmetically,
leaving 298 ms of mix and variation, not individually traceable.
Sampling adjacent pairs every 43 calls to rounded taskbar boundaries
gave XP/Vista 140492/231665 returns, VP wall 3956.7/9535.7 ms,
runtime 3179.9/8117.6 ms and residual 776.8/1418.1 ms. Median raw
call gaps 4.3/4.4 us, p90 6/6 and p99 33/32. Bar 7.297/14.190,
Start 7.394/14.396 and X to exit 7.549/5.631.

Full instrumentation reads counters around every call, perturbing the
workload (98.5/162.7 ms counter probes). Bar 8.692/13.842, Start
8.742/14.086 and X to exit 7.216/5.063. Sums in ms:

| Component | XP | Vista |
| --- | ---: | ---: |
| VP call wall | 5077.2 | 9149.4 |
| Runtime inside calls | 4035.0 | 7598.9 |
| Ordinary raw gaps (136722 / 228757) | 788.2 | 1271.5 |
| Cancel raw gaps (1043 / 2830) | 253.9 | 278.9 |
| Subtract runtime credited between calls | 334.4 | 375.5 |
| Net residual | 707.8 | 1174.9 |

Extra ordinary volume at XP cost +530.6, rate -47.3, cancellations
+25.0, outside credit -41.1. CPU changes overlap those rows and
account for 180.2/182.3 raw. WHP runtime also advanced between calls.
Neither residual nor attribution to the ending port measures pure
transition cost. No causal reassignment to the original 808 ms.


### RTC continuation

PM reads 11542/85431 had raw gaps 94.6/481.6 ms, RTC 6163/18514
32.8/150.7 ms. 79865 Vista PM returns at 81bb41c0. Preserve S29
through S32 clock and cache constraints. Private RTC trace (bar
16.153, Start 16.554, exit in 4.793) found protected word PUSHF,
POPF and a short jump between successive RTC operations. A private
pair prototype reached 15.387/15.985/5.530. Discarded the special
pair decoder. Use ordinary stack reads and writes in the existing
grant journal, accept a word POPF only when the flags are identical.
Otherwise WHP retains the instruction. No IP, OS or port-specific
path. Existing debug, flat supervisor, mapping, alias, event and
transaction boundaries remain.

Four HAL sites 81ba477a/4782/478c/4794 each returned 3111 times
in the exhaustive trace. Candidate port trace to bar saw
3163/83/98/90 (3434 total). Normalized by the first site the group
fell from 4 to 1.086 native returns, about 72.9% fewer. This is
local coverage, not a whole-system speedup. Candidate diagnostic
14.360/14.560/5.582. Different observation costs and endpoints
preclude claiming wall savings from these probes.

### Release and open questions

P2 Shared 19f52c2966, P3 NXVM aa16d94436, P4 RunOS 997af7d797.
Standalone WHP store test passed. One affected Windows full run
run-7fe82c38-efd9-45c6-a182-229651bffc48 passed 35 cases including
21 RunOS integrations. Wall 58.375 s, build 23.251 s, tests
22.814 s. Owner review correctly rejected the pre-P2 parent.
Continued from the verified push receipt without repeating tests.
Published SHA-256
d490614f883757848f25bf75c36e795bd97649684170b583c534d4a00999c99e.

| Release | Bar | Start | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP | 8.407 | 8.455 | 28.410 | 7.531 | 35.941 |
| Vista | 15.621 | 15.872 | 35.677 | 5.409 | 41.086 |

Both menus visually verified, normal exits zero. Compared to S44
Start +1.019/+0.160 s and X interval +0.898/-0.139 s.
Do not claim a global speedup or exclude regression from single
observations. Preserve the XP variance investigation, unresolved
indirect notification and host scheduling costs, and S3 to S5 gates.

Quality review: necessary same-flags boundary only, private WHP
ownership, shared decoder and journal reused, no new lifecycle or
dispatch layer, named operand action, timings above, matched test
covers word write and changed IF rollback, no public ABI or frozen
change. WHP C and header +8/-3, test +18, App source unchanged,
preview +512 bytes. All owned processes exited. Verified slot cleanup
67720251 bytes, 282.09 GiB free, six disks by inventory.

## S46 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S45 2675c15dc2. |
| Admission And Approval | Owner permits temporary service diagnosis inside disposable Vista Overlay. |
| Objective | Test the LogonUI, SLsvc and Explorer wait relationships and account for the S45 808 ms VP wall residual difference. Optimize proven host costs while preserving shutdown gains. |
| Non-goals | No original disk changes, write back, new cache layer or clock changes. |
| Reference Baseline | [S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private instrumentation, RunOS timing and matched tests if justified. No public ABI. P1 admit, changes by owner and evidence. |
| Applicable Rules | S3 through S5 authorities, execution, source and media rules. |
| Verification | Measure Vista RTM in installed Overlay with release objects and compare XP and Vista milestones and shutdown. |
| Expected Markers | Guest startup phases, desktop, X and exit. Never credit restart as cold boot. |
| Asset Needs | XP and Vista installed disks Overlay only. O floor 275 GiB. |
| Reporting Requirements | Timing, attribution, eight checks, code delta and limits. |
| Stop Conditions | Unsafe input, media risk or invalid observation. |
| Exit Criteria | Identify actionable causes with matched markers. Preserve performance gates. |
| Original Owner Request | 彻底查清 LogonUI、SLsvc 和 Explorer 等待依赖及 VP 内差额，保留已有收益，实测归因并优化。 |
| Similar-Issue Sweep | Startup, steady desktop and shutdown. |

## S47 Shell visibility and XP latency

P1 26db4e8c22. Visible Windows desktop, serial Overlay measurements.
S46 boot to Start was 8.455/15.872 s XP/Vista, X to exit 7.531/5.409.
No old binary rerun. Distinguish the following guest tick values from
process creation, particularly across reboots.

### Who makes the Vista desktop visible

A temporary service started an observer in the interactive session.
Out-of-context accessibility events provide origin thread and event
time, not just callback dispatch time. Match against thread ownership,
shell handles, input desktop name and guest pixels. Use sparse writes
to align with host frame captures. Winlogon and Explorer are separate
participants. The S46 WaitMessage sites need not unblock together.

* First observation: Shell_TrayWnd created at 6.890 guest seconds,
  shown at 7.125 by TID 1708. Progman appeared at 7.265 on TID 1652.
  EVENT_SYSTEM_DESKTOPSWITCH at 10.687, Default at 10.703.
* Next observation: tray show at 7.968. Desktop switch emitted at
  11.265 by winlogon.exe PID 516 TID 520. Default observed at 11.296,
  guest button pixels by 11.312. SLsvc still had only 15 CPU ms at
  11.703, reaching 827 ms by 12.687. Its later CPU burst cannot be a
  prerequisite for this switch. This does not exclude scheduling
  competition. Observer setup missing GDI linkage was excluded.
* Geometry pass: switch at 10.656, button on the 800x600 desktop at
  10.750. Taskbar was below the 664x521 client. Guest switched to
  664x521 by 12.781 and Button returned by 13.562. Host first
  positive frame 55.015 s after launch vs switch marker 52.176 s.
  The logged 680x521 host sample includes horizontal window borders.

### One login retry

The existing helper requested 664x521 at 10.468 s. Failure -1 at
10.546, desktop switch 10.640, retry 13.203, success 13.953.
This puts 2.563 s between the switch and the next request. The
two-second timeout is a lower bound on scheduled retry latency.
Register the desktop-switch hook before the first login request,
unhook immediately on success or after the one bounded wait.
Dispatch on the same thread. Keep stop and fresh size precedence
and the existing timeout for absent events. No polling, hidden
window, OS guess or change to persistent desktop settings.

With the event path, first rejection at 10.453, switch 10.562,
retry 10.625, success 11.343, Button 11.734. Failure to retry
2.657 to 0.172 s, switch to retry 2.563 to 0.063 s. These are
distinct Overlay diagnostic traces with instrumented writes, not
release speedups. Uninstrumented helper copied and verified inside
Overlay before normal restart. Host saw the fitted taskbar at
52.613 s in that process, X 69.482, exit 75.375. Do not label
reboot times cold launches. The default build slot had the older
helper, so explicitly cross-built the kit with runvbe.cmake in
the private slot. Windows GUI subsystem remains 5.00. The added
User32 imports are SetWinEventHook and UnhookWinEvent. No new
DLL, shared contract or VM device. SDK target exposes the event ID.
[WinEvent dispatch](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwineventhook).


### XP workload rather than an RTC assumption

Private release-object probes, no guest observer in the first run.
Initial probe compilation failed on misleading indentation and a
missing VHD object, corrected in the private build. No failed build
contributed timings. XP bar 7.201 s, Start 7.266 s, X 27.286 s,
exit 36.096 s. Zero visits to the new POPF comparison, 172 word
PUSHF candidates over the lifetime. 139053 VP calls to the rounded
bar vs 140492 in S46 sampling. VP wall 3788 ms, runtime 3110,
between calls 2212. Do not infer that every prior slow sample had
these costs. X to latch 0.696 ms, ACK another 0.224 ms, ACK to S5
8611 ms, S5 to exit 198 ms. Shutdown included about 7.436 s VP
wall vs 1.644 runtime with 1195 HLT intercepts. XP startup spread
predates the S46 change. No evidence of a new second in flags handling.

XP service enumeration stopped with error 1115 about 5.22 s after
X. Separate process observation found Explorer gone +2.263 s,
spoolsv gone +5.399 s, wuauclt gone +6.499 s, exit +8.085 s.
Services and System together gained around two CPU seconds near X.
Cancellation samples in 7515xxxx match the Cabinet.dll mapping
in services.exe, not proof of the owner of each individual sample.

Read-only partition extent lookup against actual VHD requests in a
separate launch without diagnostic floppy identified driver.cab
on the NTFS partition, not the FAT installation source. 7296 sectors
early and 107136 more (52.31 MiB) after VP second 22. Cold Start
7.146 s, X to exit 8.111 s. SetupAPI observation on another launch
showed installation of the PCI controllers, NIC and optical device.
Optical finished at guest 22.392 s. USB root hub selection at 22.782,
install files 24.755, copy 26.938, completion 27.339. Do not charge
the archive scan to the DVD. Extended dwell 44 s excluded.

Normal restart within one Overlay kept device installation state.
First boot 114432 driver.cab sectors, second boot zero. Post-restart
bar 69.416 s from process creation, Start 69.513, X 89.501, exit
94.539. X interval 5.038 s, same 20 s dwell, 3.073 s below the
8.111 s trace. Not a cold boot or a controlled assignment of all
3.073 s to one device. Repeated PnP work is real. Preserve devices,
normal driver selection, timeout and shutdown. Separate installed
state qualification from Overlay first discovery. No XP persistence
in this delivery. No claim about the exact extra 1.019 s in S46.

### Published outcomes

P2 25cd7ae02b. RunOS only run-403c2324-bed6-425b-9715-fd08ae9e9257
30 passed including all 21 integrations, 46.807 s wall (13.135 build,
22.699 tests). Preview hash
3ba7297ff9ce582be2007c05ceb0ae3366bb710f8a5aabec2eb714dbcae01ebd.
Installed disks unchanged, no floppy, so these measure the existing
guest helpers. Both Start frames inspected and both exits zero.

| OS | Bar | Start | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP | 6.908 | 7.006 | 26.954 | 7.530 | 34.484 |
| Vista | 14.312 | 14.478 | 34.369 | 5.576 | 39.945 |

Startup difference still 7.472 s. Keep T36 performance open.
Guest-only C +22/-6, host unchanged, EXE unchanged size 856488.
Review: single retry and no redundant checks, login state private
to helper, existing wait reused, one event callback, explicit ordering,
timings above, guest evidence separate from host suite, no public ABI
or frozen changes. Owned probes exited. Removed 61555710 bytes and
verified slot. O free 281.91 GiB. Retain only the current guest kit
in build/current/runos/runvbe for hand testing until superseded.
RunGuest SHA-256
9eb7567712abe76f2a4a06b6c6958ad41a8535eeb9ca5cdbc79942b72f3c5291.

## S47 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S46 5895b0623d. |
| Admission And Approval | Owner approves tracing the final shell transition and XP timing, with disposable Overlay observation. |
| Objective | Relate Vista taskbar creation and visibility to the input desktop and login processes. Attribute XP startup and shutdown variation, retain S46 and optimize proven costs. |
| Non-goals | No original disk, login, animation, clock or licensing changes. No old controls. |
| Reference Baseline | [S46](../history/M2-T36-vista.md#s46-vista-login-waits-and-vp-residual). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private measurement, RunOS or affected WHP path and corresponding tests if justified. No ABI change planned. P1 admission, owner fixes, evidence. |
| Applicable Rules | S3 through S5 reading set and source policy. |
| Verification | Serial installed XP and Vista RTM Overlay, measure cold launch and X separately. Reuse unchanged release gate. |
| Expected Markers | Taskbar, interactive Start, X and successful exit. Separate guest restart from release data. |
| Asset Needs | Installed disks read-only with Overlay, visible desktop, O floor 275 GiB. |
| Reporting Requirements | Attribute observed time, preserve negative evidence, review quality and size. |
| Stop Conditions | Unsafe input, low space, unknown ownership or regression. |
| Exit Criteria | Identify actionable costs, measure outcomes, record unresolved bounds without relaxing T36 gates. |
| Original Owner Request | 彻查 Explorer 桌面就绪消息与 XP 启停退化，保留已有收益并实测归因。 |
| Similar-Issue Sweep | Session switches, frame delivery, timers, I/O completion and S5. |

## S48 XP device persistence

Owner approved one normal XP SP3 Direct boot on the installed disk only.
No backup, service edits, policy changes or forced driver selections.
S47 published preview 3ba7297ff9ce and same PCscsi, HDD first, no floppy.
Admission f14e994618. Visible desktop. Direct reached Start at 7.254 s,
X at 57.272 s and exit at 61.155 s. Extended 50 s desktop dwell only
for installation, excluded from timed comparisons. Read-only inspection
of SetupAPI.log on the NTFS partition confirmed successful PCscsi,
RTL8139, packet scheduler, OHCI, DVD and USB root hub setup.
XP installed SHA-256 before and after Direct, respectively:

- e4105a9d606d4d167a96e6575fc952e4a5c75a953479c6ddfe1c50c2b818d875
- 2d8b9b0139d8e0bf81ea26163860c6b55ce311b33a3afc6819c53448467b0614

Cold release Overlay, Ctrl+Esc at taskbar and WM_CLOSE after 20 s on
desktop. Seconds from process creation, all exits zero.

| Observation | Bar | Start | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| S47 recorded | 6.908 | 7.006 | 26.954 | 7.530 | 34.484 |
| S48 persisted | 22.943 | 23.042 | 43.003 | 4.134 | 47.138 |
| S48 Welcome capture | 22.614 | 22.709 | 42.682 | 4.034 | 46.716 |

Shutdown down 3.396 s consistent with S47 cabinet work. Cold Start
up 16.036 s. Diagnostic capture reproduced the delay and showed XP
Welcome at 16 s, unchanged window dimensions. From 11.494 through
21.126 s process CPU advanced 1.328 s. No proof of one specific device
or service wait. Overall regression remains open. Trace login and network
timing before considering remedies. No request to revert installed devices.
Both Overlays left the post-Direct hash intact.

Review: media-only operation, unchanged code, layering, complexity,
API, tests, release size and ownership. Reuse S47 release suite.
No duplicate suite. Owned processes exited, removed 11216042 bytes
and checked slot, O free 281.87 GiB.

## S48 admission packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S47 f876c0e73e. |
| Admission And Approval | Owner authorizes XP Direct for normal device installation, no backup, followed by Overlay. |
| Objective | Persist XP PnP completion and check release cold startup and shutdown against S47. |
| Non-goals | No other disk, service, policy, login, animation, clock or licensing changes. No old controls. |
| Reference Baseline | [S47](../history/M2-T36-vista.md#s47-shell-visibility-and-xp-latency). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | XP installed medium and private diagnostics only. P1 admission, P2 evidence. No ABI or source change. |
| Applicable Rules | S3 through S5 reading set and source policy. |
| Verification | XP Direct training then installed XP Overlay, measure cold launch and X separately. Reuse unchanged release gate. |
| Expected Markers | Taskbar, interactive Start, X and successful exit. Separate guest restart from release data. |
| Asset Needs | XP installed disk only, visible desktop, O floor 275 GiB. |
| Reporting Requirements | Attribute observed time, preserve negative evidence, review quality and size. |
| Stop Conditions | Unsafe input, low space, unknown ownership or regression. |
| Exit Criteria | Identify actionable costs, measure outcomes, record unresolved bounds without relaxing T36 gates. |
| Original Owner Request | 允许 XP 正常完成即插即用安装并持久化。 |
| Similar-Issue Sweep | Session switches, frame delivery, timers, I/O completion and S5. |

## S49 XP Welcome attribution

Admission 50b0480fd7. S48 installed XP SP3, visible graphical cold
boot, PCscsi, Overlay, Ctrl+Esc on bar, X after 20 s from bar. All
processes exited zero. These are private diagnostics, not acceptance or
old-release controls. S48 measured 23.042 s Start and 4.134 s shutdown.

| Observation | Start s | X to exit s |
| --- | ---: | ---: |
| Transmit trace | 22.547 | 5.084 |
| Isolated DHCP diagnostic | 13.612 | 3.153 |
| With VP buckets | 11.499 | 4.025 |
| With port source trace | 13.673 | 4.063 |
| With PCscsi command trace | 11.488 | 4.068 |
| No host DVD, same diagnostic | 10.341 | 4.042 |
| With complete Ethernet register trace | 13.616 | 4.024 |

At 10.644 s the guest sent DHCPREQUEST and the isolated peer returned
a reply in the same transaction. ARP probes followed at 10.715, 10.844
and 11.846 s. Twelve UDP/137 broadcast registrations (flags 0x2910)
ran from 12.927 to 21.279 s about 750 ms apart, UDP/138 followed at
22.031 and the taskbar at 22.447. No network round trip to the host.
The private DHCP candidate kept the same suffix, address and isolation.
First request at 10.671, last probe at 11.882, no UDP/137, bar at
13.479. The 8.935 s Start difference matches the missing registration
train. The diagnostic applied only to disposable boots. XP advertised
MSFT 5.0 and requested option 43. Microsoft [MS-DHCPE 2.2.2.1](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-dhcpe/ef7676b1-5568-4afc-836a-7eca63a10a3a)
suboption 1 value 2 disables NetBIOS over TCP/IP on that interface.
That changes protocol availability and needs an explicit policy decision.
Do not infer that all ARP time is blocking. In one trace Start preceded
the last probe.

Earlier driver delays are distinct from Welcome. The installed Microsoft
RTL8139 driver read offset 5Ah, wrote 40h to 50h, immediately read
the normal bank, then made no adapter access for 2.009 s. Read-only
local import and call inspection confirms a 2,000,000 microsecond
NdisMSleep in initialization. This is consistent with a driver delay,
not a busy EEPROM. No guest code copied or changed.

With the host virtual DVD present, XP issued controller reset and bus
reset at 3.163 s. First selection at 6.306 s, no outstanding command
for 3.142 s. Local amsint driver inspection identified reset notification
to the port driver. This does not identify the exact kernel wait function.
Later TEST UNIT READY at 8.308 and 9.310 completed successfully in
about 1 ms each and continued periodically after login. Do not count
the intervening seconds as device service time. Without the host DVD
no PCscsi activity, DHCP at 7.176 instead of about 10.6 s. Original
virtual DVD restored read-only and mount verified. Do not hide attached
devices or accelerate guest clocks. No sum across unlike samples.
Historical S47 7.006 s preceded persistent hardware setup and remains
unrecovered. No host or addon source change, no new release claim.
Probes exited, 11,717,813 temporary bytes removed, slot verified empty.
O free 281.81 GiB. S49 remains open.

### S49 release and outstanding startup budget

After the owner directed continuation following the isolated DHCP
proposal, P3 a33fc0641b implemented it on that peer only. This affects
NetBIOS availability on that link, not the adapter identity. No guest
image, clock, service, policy file or firmware changes. The private
parser checks both class 60 (MSFT 5.0) and request list 55 (43).
Offer and ACK carry the vendor option only for matched clients. The
existing NIC ring test also checks both unmatched cases and suffix.
No claim of compatibility for other networks or untested clients.

RunOS full run-79c9a79d-cf86-4b13-a957-e543b7ee6594: 30 passed
including all 21 integrations, 42.474 s wall, 5.948 build, 24.755 tests.
Initial review rejected an empty index. Staged exactly six paths and
reviewed against the same receipt. Preview 856488 bytes, SHA-256
e7e9845e854025a9a212908d16540a2b1379d7c99ab3a2f755f6b3c90f6743c9.
RunOS C net +12, matching test net +7, no shared or ABI change.
One bounded option scan and existing reply buffer, no new worker,
dispatch layer or persistent state. Vendor policy stays with the peer.

Serial visible release cold boots with installed disks in Overlay,
real Start frames inspected, X after 20 s from bar. Seconds from
process creation except X to exit. All processes exited zero.

| Case | Bar | Start | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP PCscsi with DVD | 13.990 | 14.071 | 34.046 | 5.027 | 39.073 |
| XP after virtual DVD detach | 10.429 | 10.533 | 30.483 | 4.035 | 34.518 |
| Vista RTM LSI with DVD | 17.339 | 17.686 | 37.359 | 5.671 | 43.030 |

XP with media recovered 8.971 s from S48, consistent with the
registration trace. Shutdown was 0.893 s slower than S48, within
the observed diagnostic range but unresolved. After detach the drive
letter briefly remained visible without backing, then disappeared.
The original DVD was restored and verified before Vista. No inference
of exclusive device service time from the 3.538 s Start difference.
XP installed hash unchanged from S48. Cleanup removed 5,776,931 bytes,
slot empty and O free 281.80 GiB.

Keep S49 open. Even after detach XP missed S47 Start by 3.527 s.
The installed driver explicitly sleeps after successful autoload.
Do not suppress normal driver waits, hide optical hardware or revert
PnP. Vista S47 Start was 14.478 s with different host conditions,
so the new 17.686 s cannot establish non-regression. Further work
needs to separate common host overhead from driver and address
acquisition waits. Do not claim a new performance baseline.

## T36 decision inventory

Per non-merge T36 change, ordinary C and header definitions, source form
before preprocessing on both sides. Strip comments and strings. Count one
plus if, loop, non-default case, ternary and short-circuit operators.
A dash marks absent definitions, including renames. Count each revision
for review, not as independent live functions. Build scripts and guest
assembly use the functional evidence above.

| Commit | Path | Function and score before to after |
| --- | --- | --- |
| c8a6730c38 | src/app-runos/addon/winnt/runguest.c | `follow` 15 → 19 |
| bbd6be47ae | src/app-runos/addon/winnt/runguest.c | `follow` 19 → 18, `wait_update` − → 7 |
| bbd6be47ae | src/app-runos/addon/winnt/runvbe.c | `dispatch` 27 → 26, `reset_display` − → 7 |
| bbd6be47ae | src/app-runos/machine/scanout.c | `runos_viewport_ready` 4 → 3, `runos_frame_wait_us` 9 → 9 |
| bbd6be47ae | test/app-runos/machine/scanout.c | `viewport` 1 → 1 |
| b4e0f266f6 | src/x86-core-whp/executor.c | `x86_core_base_executor_reset` 7 → 7 |
| b4e0f266f6 | src/x86-core-whp/store.c | `x86_core_whp_prove` 17 → 15, `x86_core_whp_store_observe` 42 → 40, `x86_core_whp_scalar_transfer` 65 → 66, `x86_core_whp_price_grant` 5 → 5, `x86_core_whp_store_next` 48 → 49, `x86_core_whp_translate` − → 2, `x86_core_whp_select_origin` − → 5 |
| b4e0f266f6 | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_immediate_ports` 23 → 25, `x86_core_whp_test_port_budget` 30 → 32 |
| 0895a4abf1 | src/x86-core-whp/scalar.c | `x86_core_whp_operand_op` 81 → 85, `x86_core_whp_scalar_step` 26 → 27 |
| 0895a4abf1 | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_calculations` 4 → 4 |
| 0fd42aea06 | src/x86-core-whp/scalar.c | `x86_core_whp_decode_layout` 11 → 10 |
| 0fd42aea06 | src/x86-core-whp/scalar.h | `x86_core_whp_scalar_decode` − → 2 |
| 0fd42aea06 | src/x86-core-whp/store.c | `x86_core_whp_decode_next` 7 → 9, `x86_core_whp_scalar_transfer` 66 → 66 |
| 0fd42aea06 | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_port_budget` 32 → 37 |
| 76c6000ff2 | src/x86-core-whp/store.c | `x86_core_whp_resolve` 12 → 13, `x86_core_whp_staged_value` 8 → 11, `x86_core_whp_ram_operand` 14 → 14, `x86_core_whp_operand_page` 7 → 5, `x86_core_whp_route_memory` 19 → 22, `x86_core_whp_scalar_transfer` 66 → 66, `x86_core_whp_covers` − → 3 |
| 76c6000ff2 | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_overlap` 7 → 9 |
| bd44b961fe | src/x86-core-whp/store.c | `x86_core_whp_probe_delay` 4 → 4, `x86_core_whp_store_observe` 40 → 40, `x86_core_whp_price_grant` 5 → 12, `x86_core_whp_store_next` 49 → 48 |
| bd44b961fe | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_port_budget` 37 → 46 |
| 6c574b566b | src/x86-core-whp/store.c | `x86_core_whp_snapshot_pae` 7 → 14, `x86_core_whp_prove` 15 → 15 |
| 6c574b566b | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_port_budget` 46 → 50 |
| 2a6b75e269 | src/app-runos/board/transfer.c | `describe` 13 → 15 |
| 2a6b75e269 | test/app-runos/integration/machine/bar.c | `check_prd` 2 → 2 |
| 4c8dd601d1 | test/app-runos/integration/product/no_optical.c | `__wrap_runos_optical_discover` − → 1 |
| 0bd725414c | src/x86-core-whp/executor.c | `x86_core_base_executor_reset` 7 → 7 |
| 0bd725414c | src/x86-core-whp/store.c | `x86_core_whp_begin_store` 49 → 49, `x86_core_whp_price_grant` 12 → 14, `x86_core_whp_store_next` 48 → 47, `x86_core_whp_work` − → 1, `x86_core_whp_price_prefix` − → 5 |
| 0bd725414c | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_immediate_ports` 25 → 27, `x86_core_whp_test_port_budget` 50 → 50, `x86_core_whp_test_prefix` − → 9 |
| 5a9d36eb11 | src/app-runos/board/pc.c | `app_runos_board_pc_create` 11 → 12 |
| 5a9d36eb11 | src/app-runos/firmware/firmware.c | `app_runos_firmware_install` 13 → 11, `app_runos_firmware_vga_font16` 1 → −, `app_runos_firmware_prepare` − → 3 |
| 5a9d36eb11 | src/app-runos/machine/console.c | `app_runos_machine_mode3_pixels` 12 → −, `app_runos_machine_indexed_current` 3 → 2, `app_runos_machine_remember_indexed` 3 → 3, `app_runos_machine_capture` 31 → 24 |
| 5a9d36eb11 | src/app-runos/machine/driver.c | `app_runos_machine_driver` 1 → 1 |
| 5a9d36eb11 | src/app-runos/machine/session.c | `app_runos_machine_create` − → 2 |
| 5a9d36eb11 | src/app-runos/product/controls.c | `app_runos_product_start_guest` 1 → 1, `app_runos_product_handle_hotkey` 5 → 1, `app_runos_product_configure` 8 → 11 |
| 5a9d36eb11 | src/app-runos/product/main.c | `app_runos_product_interactive` 2 → 1, `app_runos_product_fullscreen` 1 → 1, `app_runos_product_start` 37 → 37, `app_runos_product_present` − → 2 |
| 5a9d36eb11 | test/app-runos/integration/firmware/check.c | `main` 10 → 11 |
| 5a9d36eb11 | test/app-runos/integration/product/monitor.c | `app_runos_firmware_vga_font16` 1 → −, `app_runos_firmware_prepare` − → 1 |
| 5a9d36eb11 | test/app-runos/integration/product/native.c | `app_runos_test_integration_product_painted_letter` 5 → 5, `app_runos_test_integration_product_prepare_capture` 4 → 4, `app_runos_test_integration_product_switch_view` 31 → 37, `app_runos_test_integration_product_check_fullscreen` 10 → −, `app_runos_test_integration_product_interact` 29 → 31, `app_runos_test_integration_product_window_chord` − → 9, `app_runos_test_integration_product_window_mode` − → 12 |
| c41adc6d3b | src/app-runos/firmware/firmware.c | `app_runos_firmware_load` 14 → 9, `app_runos_firmware_prepare` 3 → 3 |
| c41adc6d3b | src/app-runos/machine/driver.c | `app_runos_machine_deliver_input` 1 → −, `app_runos_machine_copy_frame` 1 → −, `app_runos_machine_driver` 1 → 1, `app_runos_machine_deliver` − → 6 |
| c41adc6d3b | src/app-runos/machine/session.c | `app_runos_machine_deliver` 6 → −, `app_runos_machine_session` 28 → 28 |
| c41adc6d3b | src/app-runos/product/config.c | `app_runos_product_trim` 6 → −, `app_runos_product_boot_order` 9 → 9, `app_runos_product_disk_value` 45 → 43, `app_runos_product_resolve_disk` 9 → −, `app_runos_product_adjacent` 5 → −, `app_runos_product_config_kit` 9 → 4, `app_runos_product_config_disk` 11 → 3, `app_runos_product_optional` − → 8, `app_runos_product_parse` − → 14 |
| c41adc6d3b | test/app-runos/integration/machine/control.c | `app_runos_test_integration_machine_exercise` 15 → 15, `app_runos_test_integration_machine_no_video` − → 1 |
| c41adc6d3b | test/app-runos/integration/product/native.c | `app_runos_test_integration_product_paint_time_ms` 1 → 2, `app_runos_test_integration_product_desktop_visible` 19 → 17 |
| f36004667e | src/app-runos/product/config.c | `app_runos_product_optional` 8 → −, `app_runos_product_config_kit` 4 → 7, `app_runos_product_parse` 14 → 12, `app_runos_product_config_disk` 3 → 3 |
| f36004667e | src/app-runos/product/controls.c | `app_runos_product_start_guest` 1 → 1, `app_runos_product_configure` 11 → 5 |
| f36004667e | src/app-runos/product/main.c | `app_runos_product_start` 37 → 33 |
| f36004667e | test/app-runos/integration/product/native.c | `app_runos_test_integration_product_switch_view` 37 → 37, `app_runos_test_integration_product_interact` 31 → 31 |
| 569d47bfcb | src/x86-core-whp/executor.c | `x86_core_base_executor_reset` 7 → 7 |
| 569d47bfcb | src/x86-core-whp/scalar.c | `x86_core_whp_decode_layout` 10 → 10 |
| 569d47bfcb | src/x86-core-whp/store.c | `x86_core_whp_probe_delay` 4 → −, `x86_core_whp_select_origin` 5 → 5, `x86_core_whp_store_observe` 40 → 42, `x86_core_whp_scalar_transfer` 66 → 64, `x86_core_whp_price_grant` 14 → 20, `x86_core_whp_store_next` 47 → 38, `x86_core_whp_terminal` − → 5 |
| 569d47bfcb | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_seed` 2 → 2, `x86_core_whp_test_immediate_ports` 27 → 25, `x86_core_whp_test_paired_ports` 10 → 10, `x86_core_whp_test_scalar` 24 → 25, `x86_core_whp_test_port_budget` 50 → 50, `main` 15 → 15, `x86_core_whp_test_register_seed` − → 1, `x86_core_whp_test_origin_context` − → 5 |
| 33b70b786d | src/app-runos/board/net.c | `app_runos_board_reg` − → 1, `app_runos_board_net_irq` − → 2, `app_runos_board_net_reset` − → 1, `app_runos_board_fcs` − → 4, `app_runos_board_ring_mask` − → 1, `app_runos_board_available_rx` − → 1, `app_runos_board_receive` − → 11, `app_runos_board_transmit` − → 6, `app_runos_board_net_service` − → 1, `app_runos_board_tx_summary` − → 2, `app_runos_board_net_read` − → 4, `app_runos_board_net_write` − → 17, `app_runos_board_net_query` − → 5, `app_runos_board_net_load` − → 1, `app_runos_board_net_store` − → 1, `app_runos_board_net_install` − → 2 |
| 33b70b786d | src/app-runos/board/peer.c | `app_runos_board_checksum` − → 3, `app_runos_board_discover` − → 8, `app_runos_board_lease` − → 11, `app_runos_board_echo` − → 5, `app_runos_board_ipv4` − → 12, `app_runos_board_peer` − → 9 |
| 33b70b786d | src/app-runos/board/power.c | `app_runos_board_power_bind` 8 → 9 |
| 33b70b786d | src/app-runos/machine/driver.c | `app_runos_machine_reset` 5 → 3, `app_runos_machine_run` 44 → 43, `app_runos_machine_reset_devices` − → 4 |
| 33b70b786d | src/app-runos/machine/session.c | `app_runos_machine_session` 28 → 29 |
| 33b70b786d | test/app-runos/integration/firmware/check.c | `app_runos_test_integration_firmware_verify_acpi` 19 → 19 |
| 33b70b786d | test/app-runos/integration/machine/bar.c | `app_runos_test_integration_machine_check_bar` 7 → 7, `app_runos_test_integration_machine_net` − → 9 |
| 81ac620fc5 | src/app-runos/machine/driver_interface.h | `app_runos_machine_deadline_crossed` − → 2 |
| 81ac620fc5 | src/app-runos/machine/heartbeat.c | `app_runos_machine_settle` 13 → 15 |
| 81ac620fc5 | test/app-runos/machine/scanout.c | `main` 3 → 3, `app_runos_test_machine_deadline` − → 1 |
| e175310221 | src/app-runos/board/peer.c | `app_runos_board_lease` 11 → 11 |
| e175310221 | test/app-runos/integration/machine/bar.c | `app_runos_test_integration_machine_net` 9 → 9, `app_runos_test_integration_machine_lease` − → 7 |
| 19f52c2966 | src/x86-core-whp/scalar.c | `x86_core_whp_scalar_result` 18 → 19, `x86_core_whp_stack_op` 30 → 37 |
| 19f52c2966 | test/x86-core-whp/store_smoke.c | `x86_core_whp_test_indirect` 16 → 20 |
| 25cd7ae02b | src/app-runos/addon/winnt/runguest.c | `app_runos_addon_winnt_wait_update` 7 → 10, `app_runos_addon_winnt_follow` 18 → 23, `app_runos_addon_winnt_desktop` − → 1 |
| a33fc0641b | src/app-runos/board/peer.c | `app_runos_board_discover` 8 → 12, `app_runos_board_lease` 11 → 12 |
| a33fc0641b | test/app-runos/integration/machine/bar.c | `app_runos_test_integration_machine_lease` 7 → 10 |

## Archived briefs

These admission records describe their original stages. See [closure](#t36-closure) for final disposition.

### M2 T36 S3 Vista shutdown, S4 startup and S5 desktop

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation from T36 S2 287082a755. |
| Admission And Approval | Owner approves S3 through S5 together before one RunOS qualification. No control group. |
| Objective | S3 trace X to power and exit. S4 trace startup. S5 trace desktop, input, idle and resize. Remove proven host overhead. |
| Non-goals | No guest service changes, forced power cuts, hidden animation, clock tricks, HAL changes or SP2 credit. |
| Reference Baseline | Same preview S2. Vista bar 19.367 s, X 17.987 s. XP 7.127 s and 3.966 s. |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | RunOS Machine, Board, display and matching tests as indicated. No ABI change planned. P1 admit, correction by owner, joint evidence. |
| Applicable Rules | Guide reading set, execution, documentation, architecture, coding, source policy and display firmware gates. |
| Verification | One published Windows RunOS gate after code completion. Serial visible Vista Overlay. Keep failed trials. |
| Expected Markers | Taskbar then real Start, close through S5 and exit zero. Resize and input reach the desktop. |
| Asset Needs | Existing Vista disk only, 275 GiB O floor. |
| Reporting Requirements | Attribute spans, compare with XP, record workload, release hash, scope and eight checks. |
| Stop Conditions | Unknown writes, low space, scope conflict, unverified correctness or regression. |
| Exit Criteria | XP parity for startup and close separately. Seek 80 ms resize, 30 ms menu and 2% idle. Report misses explicitly. |
| Original Owner Request | 开关机性能不低于 XP，先整体完成再联合验收，不跑对照组。 |
| Similar-Issue Sweep | Check reset, partial I/O, halt, IRQ, time, guest waits and NT5 compatibility. |

P2 bbd6be47ae delivered the viewport and message changes.
[Joint measurements](../history/M2-T36-vista.md#published-measurements)
failed XP parity. S3 through S5 remain open. Trace guest service waits
and device startup before repeating performance measurements.

### M2 T36 S6 WHP continuation cost

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, isolated side worktree at d50abd0661. S3 through S5 remain open. |
| Admission And Approval | Owner requested local implementation and validation for later main integration. |
| Objective | Separate competing scalar histories and price actual page walks and failed execution. |
| Non-goals | No release overwrite, guest change, control run or XP parity claim. |
| Reference Baseline | Vista Overlay trace with 3392.133 ms in continuation and 341352 translations. |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private WHP store and matching tests. P1 admission, P2 Shared, P3 evidence. |
| Applicable Rules | Same reading set and safety gates as S3 through S5. |
| Verification | Targeted Windows WHP tests and one visible Vista Overlay diagnostic. Joint release gate remains with main. |
| Expected Markers | Independent histories, bounded retry, real desktop and normal exit. |
| Asset Needs | Existing Vista disk, Overlay only. Keep 275 GiB free. |
| Reporting Requirements | Count software work, walks, failures, throughput and eight checks. |
| Stop Conditions | Interference, unsafe writes, functional failures or unexplained regression. |
| Exit Criteria | Preserve transfer semantics and show lower wasted work with measured evidence. |
| Original Owner Request | Isolate software execution improvements and decisions in a separate worktree. |
| Similar-Issue Sweep | Check collisions, reset, productive prefixes, tail failures and retry. |

[S6 local evidence](../history/M2-T36-vista.md#s6-isolated-whp-continuation-evidence)
records the tested candidate. Main integration is recorded below.

### M2 T36 S7 through S11 WHP continuation efficiency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, isolated side worktree at 594edb69b7. S3 through S5 remain open. |
| Admission And Approval | Owner requested local implementation and validation for later main integration. |
| Objective | S7 reduce scalar work, S8 review PAE reuse, S9 improve transaction locality, S10 adapt WHP return decisions, S11 measure together. |
| Non-goals | No release overwrite, guest change, control run or XP parity claim. |
| Reference Baseline | Vista Overlay trace with 2732.238 ms in continuation and 179374 translations. |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | Private WHP store and matching tests. Local admission, Shared implementation by scope and joint evidence. |
| Applicable Rules | Same reading set and safety gates as S3 through S5. |
| Verification | After all code changes, targeted Windows WHP tests and one visible Vista Overlay diagnostic. Joint release gate remains with main. |
| Expected Markers | Independent histories, bounded retry, real desktop and normal exit. |
| Asset Needs | Existing Vista disk, Overlay only. Keep 275 GiB free. |
| Reporting Requirements | Count software work, walks, failures, throughput and eight checks. |
| Stop Conditions | Interference, unsafe writes, functional failures or unexplained regression. |
| Exit Criteria | Preserve transfer semantics and show lower wasted work with measured evidence. |
| Original Owner Request | Optimize the execution engine first, then make dynamic cost decisions. One combined verification. |
| Similar-Issue Sweep | Check collisions, reset, productive prefixes, tail failures and retry. |

[S7 through S11 local qualification](../history/M2-T36-vista.md#s7-through-s11-joint-local-qualification)
is complete on the isolated branch. See main integration below.
The IDE post-exit interval and three missed challenges remain
explicit in the report. S3 through S5 stay open.

### M2 T36 S12 through S14 WHP and installed-system verification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, isolated side worktree at babea143d3. S3 through S5 remain open. |
| Admission And Approval | Owner requested local implementation and validation for later main integration. |
| Objective | S12 reduce software and PAE overhead, S13 inspect DMA handoff and pricing, S14 verify three installed systems. |
| Non-goals | No release overwrite, guest change, control run or XP parity claim. |
| Reference Baseline | S11 trace and T28, T30 and T36 published system records. |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | WHP, RunOS storage and matched tests as supported by evidence. Local admission, Shared implementation by scope and joint evidence. |
| Applicable Rules | Same reading set and safety gates as S3 through S5. |
| Verification | After all code changes, targeted Windows WHP tests and serial visible Win2000, XP and Vista Overlay Release boots. Joint release gate remains with main. |
| Expected Markers | Independent histories, bounded retry, real desktop and normal exit. |
| Asset Needs | Existing installed disks, Overlay only. Keep 275 GiB free. |
| Reporting Requirements | Record startup, interactive Start, X to exit, CPU and uncertainty. |
| Stop Conditions | Interference, unsafe writes, functional failures or unexplained regression. |
| Exit Criteria | Preserve transfer semantics. Hold performance signoff on unexplained regression. |
| Original Owner Request | S12 through S14, no control group, verify all three after code completion. |
| Similar-Issue Sweep | Check collisions, reset, productive prefixes, tail failures and retry. |

[S14 installed-system evidence](../history/M2-T36-vista.md#s14-installed-system-evidence)
records local functional success. Performance approval remains on hold
for SP2 timing and XP shutdown differences. See main integration below.

### M2 T36 S15 XP shutdown attribution

Continuation from ebaf4307ba on the isolated side branch by owner
approval. Use the S12 through S14 reading set, safety and ownership
rules. Diagnose early and settled desktop shutdown on the installed
XP Overlay via the same X and real S5 path. Record VP residence, exits,
port distribution, software continuation, IDE service and halted waits
without double counting. Keep instrumentation local to the leased slot.
No guest, official binary, shared API, boot policy or service changes.
No control run. Stop on interference, low space or failed checkpoints.
P1 admission and P2 evidence. Attribute only measured intervals, carry
unexplained cross-sample differences and the SP2 hold forward.
No performance signoff from a diagnostic binary.

[S15 findings](../history/M2-T36-vista.md#s15-xp-shutdown-attribution)
complete local attribution for both new samples. XP variance moves to
[TODO](../states/TODO.md) by owner direction. SP2 remains open. No production change.

[S6 through S15 main integration](../history/M2-T36-vista.md#s15-main-integration) passed Windows Medium through P9. P10 records the handoff. Performance holds remain open.

### M2 T36 S16 through S20 execution balance

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S15 in the isolated worktree, rebased onto 31d2dd292b. |
| Admission And Approval | Owner approved S16 through S20 as one implementation window and one joint qualification. |
| Objective | S16 isolate histories, S17 cost attribution, S18 select return to WHP, S19 IDE handoff, S20 verify cumulative behavior. |
| Non-goals | No guest changes, permanent disk writes, control group, unrestricted integration, main-tree overwrite or parity by exit count. |
| Reference Baseline | [S14](../history/M2-T36-vista.md#s14-installed-system-evidence) and [S15](../history/M2-T36-vista.md#s15-xp-shutdown-attribution), original build identities. |
| Candidate Proposal | [Execution plan](../history/M2-T36-vista-proposal.md#post-s15-execution-plan). |
| Files And ABI Surface | WHP private store, matching tests and manifests, RunOS disk boot and monitor fixtures. RunOS Board and Machine only for demonstrated overhead. No public ABI. |
| Applicable Rules | Same reading set as S12 through S14 with current shared rules. Attribute implementation and evidence separately. |
| Verification | Complete code before one impact-selected Windows gate. RunOS integrations only. Serial visible Overlay, disk first. |
| Expected Markers | Conflict isolation, retry, phase changes, correct interrupt and transfer boundaries, three interactive menus and X through S5. |
| Asset Needs | Installed SP2, XP and Vista RTM. Keep 275 GiB free on O. |
| Reporting Requirements | Report histories, cost distribution, VM exits, CPU and wall time, code size, gate scope and limits. |
| Stop Conditions | Unsafe transfer, lost ownership, disk budget, failed checkpoints or unexplained regression. |
| Exit Criteria | Resolve each candidate on evidence. Keep unresolved performance gates open and distinguish branch qualification from master delivery. |
| Original Owner Request | 动态平衡 VM Exit 和连续软件执行，先整体完成再一次验收，三系统实测。 |
| Similar-Issue Sweep | PIO and MMIO, real and protected modes, PAE and legacy, reset, collisions, phase changes, lost progress and DMA handoff. |

[S20 branch results](../history/M2-T36-vista.md#s16-through-s20-execution-balance)
record local implementation and functional acceptance. Hold performance
signoff. Main integration is complete. S3 through S5 remain open.

### M2 T36 S49 XP Welcome regression

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S48 6de6687fe8. |
| Admission And Approval | Owner approves diagnosing and fixing the XP Welcome delay while preserving shutdown gains. |
| Objective | Attribute the new XP Welcome wait and recover cold startup without disabling installed devices. |
| Non-goals | Isolated DHCP option 43 after S49 P2 review and owner continuation. No disk, service, persistent guest policy, login, animation, clock or licensing changes. No old controls. |
| Reference Baseline | [S48](../history/M2-T36-vista.md#s48-xp-device-persistence). |
| Candidate Proposal | [Vista](../history/M2-T36-vista-proposal.md). |
| Files And ABI Surface | RunOS Board and relevant tests if justified. P1 admission, correction, evidence. No public ABI changes. |
| Applicable Rules | S3 through S5 reading set and source policy. |
| Verification | Installed XP Overlay, measure cold launch and X separately. RunOS full gate after code completion. |
| Expected Markers | Taskbar, interactive Start, X and successful exit. Separate guest restart from release data. |
| Asset Needs | Installed disks Overlay only, visible desktop, O floor 275 GiB. |
| Reporting Requirements | Attribute observed time, preserve negative evidence, review quality and size. |
| Stop Conditions | Unsafe input, low space, unknown ownership or regression. |
| Exit Criteria | Identify actionable costs, measure outcomes, record unresolved bounds without relaxing T36 gates. |
| Original Owner Request | 查清 XP Welcome 等待，恢复启动性能并保留关机收益。 |
| Similar-Issue Sweep | Session switches, frame delivery, timers, I/O completion and S5. |
