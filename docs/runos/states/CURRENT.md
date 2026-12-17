# RunOS status

No active packet. M1 remains open. Pause for the approved main worktree
handoff. [Interactive DOS](../proposals/m1-dos-interaction.md) remains
queued, next new identifier M1 T7 S1 P1. No admission here.

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md) through S4 P5 ca10773a1. Preview [runos.exe](../../../assets/runos/runos.exe). |

## Reviewed packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T6 S4. |
| Admission And Approval | Owner approved M1 after b2221f203. First queued outcome. |
| Objective | Write a DOS marker via guest keyboard, verify across reset, restart and offline Windows mount. Close T6. |
| Non-goals | No new controller, NT implementation or qualification, alternate media or unrelated Shared edits. |
| Reference Baseline | 8ff98109a. |
| Candidate Proposal | [Writable DOS boot](../proposals/m1-dos-boot.md). |
| Files And ABI Surface | A owns App test/integration/storage/mount.c, B reviews performance plan read only, C independent review. Main owns console line entry, integration, build, evidence, publication and Git. App private API. Shared scope below. |
| Applicable Rules | RunOS guide and its shared rules, contributing, design, source policy and reuse review. |
| Verification | App Large x64 Release, serial 60 s cases. Test disposable good/bad images, bounds, conflicts, diskless POST and deployed preview. P57 and governance. Seven gates at T exit. Exclusive warmup and five DOS launches. Measure prompt, reset, quit and CPU per core. Retain failures. 10 s per prompt, 1 s to quit. |
| Expected Markers | Guest file read back twice, host read after release, original MBR and footer unchanged. |
| Asset Needs | Main owns build/.ninja/runos, disposable fixed VHD, local pinned firmware. 5 min idle and 30 min batch limit. |
| Reporting Requirements | Record tests, limits, deployed digest, hand test and remote. |
| Stop Conditions | Raw fallback, exposed footer, lease leak or unrelated edits. |
| Exit Criteria | Verified preview, T audit including performance, archive. |
| Original Owner Request | Complete M1 in order. Each S brief and runnable release. |
| Similar-Issue Sweep | Inspect capacity rounding, overflow, path interpretation, cleanup and conflicting opens. |

Cumulative base b2221f203 has no disk. First task baseline only. Each sample uses a fresh clone, writes nine bytes and reads across reboot and launch. No retries. Flag spread above 25% of median as noisy, no improvement claim. Report wall, CPU, median, p95 and maximum. Full pre-NT matrix belongs to the next T.

Owner supplied SP2 media and requested a bootable DOS 6.22 single disk. Include translated BIOS write coverage in the current storage sweep. Keep subsequent installation and desktop qualification distinct. Verify native read-only attach via UAC. Prepare a nonzero disk signature only on the disposable DOS clone before boot. Retain the original zero-signature MBR boot and write evidence.

Owner prioritizes the reported preview exit and Windows 2000 Setup halt diagnosis on disposable clones. Capture VGA generations and report boot boundaries. LBA48 and PCI IDE DMA are planned for M2, outside this implementation. Preserve private disks and user selection.

Owner screenshot shows repeated full dumps after every key. Bring forward native Console binding and raw input as a preview correction, without admitting the later qualification task. A owns product/controls.c and .h, B test/integration/product/native.c, C independent review. Main integrates the App, runs disposable native and redirected cases, and verifies publication.

Owner requests the common CAP, CAF, CAD and CAM controls. F switches Console and Window without guest input. Use the existing
IBM PC keyboard handler for D and M. Exercise guest-initiated CF9 system reset on a
DOS clone, independent of the hotkey. Keep this App-only.

Reproduce the reported DOS Machine error on a clone. Check unsolicited
Console mouse input before a guest driver enables reporting, retain IRQ12
coverage when enabled, and retest the deployed App. No device model change.

Owner adds Direct and Overlay fixed VHD access to S4. Reuse the frozen
Storage public modes unchanged. Default existing path-only INIs to Direct.
Check explicit mode selection, invalid mode, reset retention, exit discard,
read-only base integrity and persistent Direct writes. App only.

### Approved Shared prerequisite

Owner explicitly approved VGA attribute address readback after the CLS
failure on DOS 5. Target Shared separately from runos. Owner subsequently approved ongoing changes outside
the P57 trees. Extend this packet to generic VGA 3CC readback and paired
CRTC writes in x86-nxvm chips/video and board-base/vadp, their register
declarations, manifests and tests. Append one register without changing
existing values. Check position and visibility with DOS in Console and
Window. Diagnose Setup Enter on a disposable copy. No EGA or C&T port change. Main owns both
source edits and integration. A and B advise on test and release coverage,
C reviews. Consumers are the six PC Apps and RunOS. Preserve separate
C&T devices in MyPC110 and MyOB300, EGA in NXVM, legacy My5160,
My5170 and MyDeskPro386, unrelated MyNES and MyRaidenII. Large Shared
matrix, both Windows widths, x64 integration, P57, 19 artifacts and three
WHP checks per shared rules. Verify enabled/disabled bit, index, unchanged
flip-flop and reset. Run real native VER, scroll, CLS and pause/quit.

Owner requests complete verification and publication in S4, then clean
master. Include the blocking Shared controller ownership check in
cmake/nxvm. Match the existing Base public and private validator types
while checking forbidden Board and Soft definitions for both supported
return types. Run both specialized gates. Admit NXVM, MyNES and MyRaidenII
for their separate unchanged-source release artifact commits only, then
runos implementation and governance. No product matrix or P57 changes.
