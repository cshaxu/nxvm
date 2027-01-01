# M5 T623 S78 Portable Windows test launcher

## Admission

| Field | Record |
| --- | --- |
| Identifier Mode | Continuation after S77 at 0b5118ef1c. P1 admission. |
| Admission And Approval | Owner requested a portable test foundation package and prevention of foreground console leaks. |
| Original Owner Request | Extract tools/test-launcher for reuse by SoftPC and support other compilers. |
| Objective | Private desktops and windowless real consoles from process creation, including nested probes. |
| Non-goals | No user settings, interactive fallback, sibling changes, product ABI changes or Linux builds. |
| Reference Baseline | [S77](../history/M5-T623-S77-archive.md), existing Windows launcher and console probes. |
| Candidate Proposal | Standalone CMake and native interface, repository wiring and independent window observation. |
| Files And ABI | Shared owns the launcher, broker and setup, gates and common wiring. NXVM owns PC probes, registration, host error exit without a console window and evidence. MyNES and runos own their native consumers. MyRaidenII and all other products own their rebuilt receivers. Separate P commits under one Windows full all. |
| Applicable Rules | Product guide, execution, architecture, coding, source layout and documentation. |
| Exact Verification | Isolated compiler matrix, console I/O, nested paths, window events, Windows delivery full all and remote review. |
| Expected Markers | Private identities, console prompt and window assertions, no foreground leaks or lingering workers, hosts and desktops after cancellation or exit. |
| Asset Needs | Existing Windows tools, local media and approved product receivers. |
| Reporting Requirements | Eight checks, observations, limits, delivery and remote. |
| Stop Conditions | No desktop fallback or weakened product expectations. |
| Exit Criteria | Portable launch, full Windows verification and clean master. Keep T623 open. |
| Similar Issue Sweep | PC, RunOS, NES, broker, supervisor, standalone and nested paths. |

## Windows evidence

The Windows host tools now live in tools/test-launcher. Copy the entire
directory including its manifest. No product headers, linked product code,
repository paths, Linux build or sibling checkout are required. P1 b56c53b128
admitted the task. Shared P2 53cf2221d0 owns launcher and discovery. NXVM
P3 425d4120da owns PC integration and frontend. MyNES P4 2d8fcf3c26,
MyRaidenII P5 3bcdebc245 and runos P6 c3adc388db delivered the other
qualified receivers. Each owner was separately reviewed, pushed and verified.
No shared AB source or test edits. No change to the single-App matrix.

Windows delivery full all 7142fdf2 used 201.808 s through the historical
PC110 service-resume f699a failure. Same publication ecb9f04e passed on
verified continuation c72da049 in 36.733 s, including service-resume in
7.565 s. No relaxed 30000 bound, firmware change or claim of a timing fix.
1553/1553 comprised foundation 25, L0 256, L1 867, L2 225, L3 163 and 17
gates. Sixteen installed Windows receivers. No Linux or SoftPC run.

Before this qualification Ninja rejected duplicate bootstrap registration.
An isolated native probe reproduced error 87 on SetConsoleScreenBufferSize
even after shrinking the viewport to 20 by 10. SetConsoleScreenBufferInfoEx
could resize but did not exercise the same production operation. Only Lib
and KVM broker geometry tests request a hidden windowed console at creation
on a private desktop. Both widths passed without changing AB. All ordinary
launches use CREATE_NO_WINDOW and keep the first GUI ShowWindow intact.
A missing adjacent INI had waited for Enter on an invisible console.
The host now checks for a console HWND before waiting. Real INI identity
tests passed with output and exit semantics intact.

An environment restart killed the coordinator during 2a2183d4. Eight
interrupted slots were isolated with that failed run after confirming the
owners exited and release completed. They contributed no passes. Discovery
then detected a removed runtime executable in cached metadata. Bind the
inventory to PATH and PATHEXT before reusing resolved commands. A fresh
delivery followed. The earlier Terminal report has no confirmed origin.

## Visibility and resource lifetime

Independent Default desktop WinEvent hooks observed creation, display and
foreground changes. Process snapshots sampled hosts and NXVM images about
every 50 ms. During the delivery and continuation observation 265 create,
86 show and one foreground event occurred. The foreground PID belonged to
RadeonSoftware. No observed test popup, new Terminal or OpenConsole.
Two hidden host windows plus their IME windows were seen on Default.
The conhost and WerFault processes exited within 3.7 seconds. Their
parent identities were not captured in this first trace. Of 89 observed
NXVM starts, 71 had directly matched console hosts. All observed NXVM
and matching hosts exited, last associated host within 125 ms of observed
client exit. Desktop enumeration ended with zero private desktops.
A separate dual-width broker and supervisor repeat had zero candidates,
zero foreground changes and zero remaining private desktops.

Independent outer job accounting and pipe probes exercised 20 iterations
including missing image, abort, quick exit and early forced launcher kill.
Zero active processes and pipe EOF within 32 ms after launcher exit. Control
cmd and job/pipe initialization took observer handles from 54 to 59 to 60.
The next 20 cases stayed at 60. A second series killed after worker launch
and also drained. The permanent supervised cases cover raw arguments,
UTF-8, cwd, standard streams, exit 77, separate nested desktop, broken pipe,
timeout, direct exit and supervisor termination. Three concurrent copies
per failure mode. No user process was closed or settings modified.
Snapshots cannot identify every short-lived PID or certify every Windows
version. Window hooks supplement process sampling. No screenshot or input
inspection. The system observer was a local qualification tool.

## Eight checks

1. Performance. Cached host image by source, interface, bootstrap and compiler.
2. Complexity. One attachment wait with bounded child exit and error handling.
3. Boundaries. Package owns native startup. Repository owns scenario choices.
4. Simplicity. Removed repeated attach loops and forced display from the PC diagnostic.
5. Dependencies. No product includes or ABI in the package. Keep the separate
   supervisor and the existing three repository entries.
6. Coverage. Standalone real buffer readback and first window visible with
   GCC, MSVC and clang-cl. Kept real console, PC, RunOS and NES assertions.
7. Efficiency. Validated prior passes on continuation and preserved independent
   product selection. No timing target claimed.
8. Consistency. One CLI and C interface, script bootstrap and project CMake.
   Manifest verified. Clang-cl needed explicit linker argument separation.

Automatic review refused moving the credential manager registration marker
together with bulk closeout. Preserve the marker, run directories and
interrupted evidence for owner review. Do not treat those files as live
processes. No quota change.

## Independent complete repeat

With process-parent recording added for candidate windows, Windows test
full all e88e2e48 ran from the delivered tree without publication or
continuation. All 1553 passed including PC110 service-resume (7.171 s).
Wall 185.399 s, build 20.665 s, tests 154.050 s. Default desktop hooks
observed 48 creates, 62 shows, zero candidate events and zero foreground
transitions. No Terminal, OpenConsole or WerFault starts. All monitored
starts closed including 85 observed NXVM processes. All 68 directly
matched conhosts exited within 94 ms of observed client exit. After five
seconds zero outstanding observed starts, private desktops or slot leases.
This clean repeat establishes the result independently of the ambiguous
hidden events in the first observation. S78 closed. T623 remains open.
