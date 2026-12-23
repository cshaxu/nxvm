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
