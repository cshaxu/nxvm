# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T5 S3. |
| Admission And Approval | Owner approved SeaBIOS and M0 after 4456ff034. Verified Debian 1.16.3-2 package hash. |
| Objective | Qualify guest BIOS memory reporting, serial progress, POST, keyboard and repeated reset. Close T5 and M0. |
| Non-goals | No M1, new CLI, imported binaries in Git or Shared changes. |
| Reference Baseline | cc72d28f2 and T5 from 4456ff034. |
| Candidate Proposal | [Firmware and VGA](../proposals/m0-firmware-and-vga.md). |
| Files And ABI Surface | A owns test/integration/firmware/serial.c and serial.h under app-runos. B owns same folder memory.asm. Main owns fw_cfg composition, builds, performance fixtures, docs, tests and deployment. C reviews. |
| Applicable Rules | Guide, architecture, execution, documentation, coding, source policy and contributing. |
| Verification | Scoped Large x64 Release, P57, seven gates. Test guest serial and INT 15h under real firmware. Exclusive final preview after warmup, five runs, cold/reset POST and quit times. Keep all samples. 10 s POST and 1 s quit bound. Compute and RAM synthetic reference only, no relative claim. |
| Expected Markers | 128 MiB, real serial progress, no boot device, keyboard ring resets, elapsed time and shutdown. |
| Asset Needs | Main owns build/.ninja/runos and pinned local files. Serial 60 s tests, 5 min idle, 30 min each batch. |
| Reporting Requirements | Report package license, hashes, paths, limitations and publication. |
| Stop Conditions | No unidentified ROMs, silent fallback, fabricated markers, frozen changes. |
| Exit Criteria | Publish verified manual preview, record limits, archive and hand off to M1. |
| Original Owner Request | Finish M0. No argument paths. Publish every S. |
| Similar-Issue Sweep | Check writable shadow, VGA file delivery, timers and repeated load. |
