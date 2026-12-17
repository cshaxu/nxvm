# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T5 S2. |
| Admission And Approval | Owner approved SeaBIOS and M0 after 4456ff034. Verified Debian 1.16.3-2 package hash. |
| Objective | Publish automatic guest VGA mode 3 output and verify BIOS keyboard input and reboot. |
| Non-goals | No media, install, new CLI or GUI. Serial and memory proof and qualification follow. |
| Reference Baseline | 4e9eca1d1 |
| Candidate Proposal | [Firmware and VGA](../proposals/m0-firmware-and-vga.md). |
| Files And ABI Surface | App-local session, firmware and board observations, tests, README, assets and T5 docs. Main integration and Git. A and B read-only. C reviews. |
| Applicable Rules | Guide, architecture, execution, documentation, coding, source policy and contributing. |
| Verification | Large x64 Release. Require changed guest text from VGA separately from debug. Check BIOS keyboard buffer before and after A and reset. |
| Expected Markers | Visible SeaBIOS POST, BIOS A, second POST, clean stop. |
| Asset Needs | Main owns build/.ninja/runos and pinned local files. Serial 60 s tests, 5 min idle, 30 min each batch. |
| Reporting Requirements | Report package license, hashes, paths, limitations and publication. |
| Stop Conditions | No unidentified ROMs, silent fallback, fabricated markers, frozen changes. |
| Exit Criteria | Published no-argument interactive diskless console. |
| Original Owner Request | Finish M0. No argument paths. Publish every S. |
| Similar-Issue Sweep | Check writable shadow, VGA file delivery, timers and repeated load. |
