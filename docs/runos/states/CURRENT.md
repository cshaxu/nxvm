# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M0 T5 S1. |
| Admission And Approval | Owner approved SeaBIOS and M0 after 4456ff034. Verified Debian 1.16.3-2 package hash. |
| Objective | Boot pinned real SeaBIOS from reset, supply ISA VGA discovery, verify progress and publish. |
| Non-goals | No media, guest install, firmware binaries in Git, Shared changes or CLI parameters. Display interaction and repeated qualification may follow. |
| Reference Baseline | 4456ff034 |
| Candidate Proposal | [Firmware and VGA](../proposals/m0-firmware-and-vga.md). |
| Files And ABI Surface | A owns app-runos/src/board/video.c and video.h plus pc.c only. B owns src/firmware/fwcfg.c and fwcfg.h in app-runos. Main owns session, firmware loading, build, preview, tests and Git. C independent review. |
| Applicable Rules | Guide, architecture, execution, documentation, coding, source policy and contributing. |
| Verification | Large scoped x64 Release. Require actual reset, serial or debug identification and ROM access. Keep AT monitor as integration test. |
| Expected Markers | Firmware progress and bounded controls. |
| Asset Needs | Main owns build/.ninja/runos and pinned local files. Serial 60 s tests, 5 min idle, 30 min each batch. |
| Reporting Requirements | Report package license, hashes, paths, limitations and publication. |
| Stop Conditions | No unidentified ROMs, silent fallback, fabricated markers, frozen changes. |
| Exit Criteria | Deployed preview with real firmware execution and explicit progress. |
| Original Owner Request | Finish M0. No argument paths. Publish every S. |
| Similar-Issue Sweep | Check writable shadow, VGA file delivery, timers and repeated load. |
