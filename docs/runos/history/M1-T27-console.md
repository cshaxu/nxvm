# M1 T27 interactive console

## S1 presentation and control

Owner requested a clean host surface after T26 S6. Preserve Console
guest frames and Window input. [Proposal](M1-T27-console-proposal.md).

## S1 and T27 closure

P1 93035f3c9 admitted the task, P2 c94b79b69 attached the brief and P3
4dff42d27 published the preview. Owner confirmed monitor access after
pause and shutdown. Close still pauses. Raw input stays with Emulator.
The running Window page has no prompt, command reader or visible cursor.

First build run-e2b68f64-0b4d-42a0-bd57-88b887d362ea stopped before
publication because release identity requires the startup version.
Restored it on the launch banner only. RunOS Windows Large
run-b570527d-2423-42d3-8106-b7c8ec660e60 passed in 44.356 s including
10.830 s build and 21.949 s tests. All 21 RunOS integrations included
DOS switching, Window keyboard and mouse, pause, quit and SP2 boot.
Publication run-6f747c7b-8045-49a4-84c8-8593bdddfc1c installed SHA-256
3ce73bfcc3fcb217a61e54914e7ba043644bf45687259e49600de4c67aeff364.

Quality review: bounded formatting once per session, no extra input
checks or new layer. One timestamp and one hotkey table. Straight-line
page assembly and explicit runtime state handling keep the control path
readable. Product +26/-6 lines, preview +221 bytes. No frame-loop work
or guest speed claim. Extended the matching native integration without
another boot. No shared, disk or driver changes. No new scratch files.
Retain delivery receipts and build caches. Free space 280.09 GiB.
P4 closes the task. No successor admitted.

## S2 versioned banner

Corrective admission 137529c15 after 7719add6b. S1 only matched the
name, missing the lost version when Window took over. P2 13f9f0fd3
shares the launch identity with Window status and redirected output.
Window titles stay unchanged. The existing DOS switch test now requires
the complete RunOS 0.1.0018 banner, timestamp label and five hotkeys.

Windows Large run-c29d6fb9-692b-4d23-b8da-dc1275dafdc5 passed all
21 RunOS integrations. Build 9.453 s, tests 22.283 s, total 42.698 s.
Publication run-b5bab940-b8db-40f7-b758-268b417098ea installed SHA-256
6711a4726422221c35900c399af2133867acf88aa13dafb7d3a23890c7ef8cf7.

Quality review: one immutable product identity, no additional branches,
checks, layers or frame work. The native assertion is independent of
production and uses the same guest boot. Product +12/-6 lines, EXE
21 bytes smaller. No runtime performance claim. No shared or disk
changes, no new scratch files. Retain caches and receipts. Free space
280.03 GiB. P3 closes S2 and T27 without admitting a successor.

## S3 initial fullscreen

P1 fdf5501bb admitted owner-approved scheme C after S2. The product
selects the text-to-window presenter at launch. Emulator UI seeds its
existing fullscreen state once and uses the same asynchronous request
as on recreation. A brief normal window and the host console are possible.
No simulated input in production. No Session or lib changes.

The limited frozen exception covers P2 cdea9332f, P3 259f17bb9,
P4 d722c4c64 and P5 885c9c076. All eight resulting tree IDs verified.
The two Emulator trees carry an NXVM delta over SoftPC e6645bad.
P6 24d69d244, P7 6fd925ab2 and P8 636038e79 published 17 receivers.
P9 f30f12127 published RunOS SHA-256
cc3429c75818630c8ead777548fd07aa0906694e44da9d20ba0b75ca9efb1cd7.

Failed runs 6652ca62 and 4de97bef exposed the unlisted pre-existing
static power storage. Removed the new file-scope flag and classified
the borrowed process-lifetime state. Resume b06ed839 had no progress
file and ec08e43f required fresh inputs. Run 8101fcfe caught a missing
generation in the new UI test. Set the generation before creation of
the Window and verified the original assertion locally.

Windows RunOS-depth run-1051b8c7-efb2-43a4-83a1-f547f684e312 passed
1420 obligations in 97.221 s (build 8.550, tests 76.888), including
both UI unit widths, all 21 RunOS integrations and no foreign integrations
(143 excluded). Native 4.28 s covers explicit 0 and 1, popup monitor
bounds, DOS Console return and pause. SP2 default 18.99 s. These are
test durations, not guest boot timings. Invalid 2 rejected.

Seven gates: strict INI boundary, product-to-UI dependency, reuse of
Window and existing controls, startup-only selection, named presenter,
no frame work, matching unit and native coverage. RunOS source +44/-26,
UI +3, preview +559 bytes. Test slots retain CTest metadata. No added
disks or scratch copies. Keep receipts and caches. Free 279.85 GiB.
P10 closes S3 and T27 without admitting a successor.

## S4 guest power-off exit

Corrective reopening after S3. The owner superseded the S1 interactive
shutdown prompt and authorized the bounded Emulator Session exception.
RunOS requests exit only after confirmed APM or ACPI S5 stop. Session
honors that result before rearming the monitor. Initial stop, pause,
window close, reboot and error retain their behavior. Redirected
diagnostics retain their command protocol. No configuration change.

- b0607734ca runos M1 T27 S4 P1: Admit automatic exit after guest power off
- 018a10a85e Shared M1 T27 S4 P2: Honor runtime exit requests after machine stop
- e7a9d1f9c1 NXVM M1 T27 S4 P3: Pin the authorized Emulator Session exit change
- 40f3038062 NXVM M1 T27 S4 P4: Publish PC receivers with the verified Session change
- 225e600c31 MyNES M1 T27 S4 P5: Publish both Windows Session receivers
- 08de0ba675 MyRaidenII M1 T27 S4 P6: Publish both Windows Session receivers
- e256e179e4 runos M1 T27 S4 P7: Exit interactive RunOS on confirmed guest power off and publish preview

Windows Large run-269c09f4-f15d-416d-aaef-3729fbeceae7 passed 1436 obligations
in 101 batches, 1353 JUnit cases. Includes both Session monitor widths
and all 21 RunOS integrations, no foreign integrations. Total 113.285 s,
build 15.325 s, tests 85.352 s, publication 0.381 s. Published 17 Windows
receivers and RunOS preview. RunOS source +5/-5, Session +5/-1,
preview unchanged in size at 770168 bytes.

Release EXE, no arguments, serial private desktops with installed
Overlay disks. Start menu to shutdown dialog checked visually.
Confirmation key down to process exit includes guest shutdown.
XP SP3 3.609 s, Windows 2000 SP2 20.515 s. Both returned zero
without monitor input. Both source disk hashes unchanged. One sample
each, no boot or performance improvement claim.

Seven checks covered one authoritative power signal, product policy
separate from Session, reuse of the existing result and teardown,
one terminal branch, explicit state names, no polling or frame cost,
and matching Session smoke plus product shutdown coverage. Only the
two authorized Emulator trees changed. Probe, captures and slot removed,
five original disks retained, 278.88 GiB free. Keep receipts and
incremental caches. P8 closes S4 and T27 without a successor.

## S5 unified exit

Corrective after S4. P1 9fa4d69e0a admitted, P2 74bac5a7e6 handed
the approved local changes to [NXVM T612](../../nxvm/history/M5-T612-frames.md#s1-verification-and-closure).
Owner approved one combined full Windows delivery in place of separate
S5 pin and RunOS-only qualification. Resume at verified T612 P8 b86b0593ff.
Session consumes monitor and current runtime exit in one place, with
no stored latch, duplicate STOP or state restriction. RunOS still
requests automatic exit only on confirmed APM or S5 stop. A monitor
quit ends emulation without initiating a guest OS shutdown.

Run run-17afd2dc-6c06-4eaf-8731-f1a89dc7d801, 436.072 s including build 186.885 and
tests 236.548. Both Session widths and 21 RunOS integrations passed.
Release preview 779037 bytes (+8869), RunOS source +6/-7. Serial
Overlay launches on installed media through Start menu, checked both
dialogs. Confirmation key down through process exit, including guest
shutdown, XP 3.610 s, SP2 20.484 s. S4 3.609 and 20.515 respectively.
Both exit codes zero, VHD hashes unchanged. One sample each, no speed
claim. Probe slots removed. Seven gates and output digests recorded
with T612. P3 closes S5 and T27. No successor admitted.
