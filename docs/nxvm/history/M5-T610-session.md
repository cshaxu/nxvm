# M5 T610 Session synchronization

### M5 T610 S1 Session ownership and focus synchronization

Identifier Mode: New. Owner priority after T609 closed at f393f5542.
[Proposal](M5-T610-session-proposal.md). Read NXVM guide, status, queue,
roadmap, architecture, coding, UI, source policy, Contributing, shared
execution, documentation, architecture and coding rules, receiver guides
and T608 S11. P1 admit, Shared P2 ten roots, NXVM P3 pin, migrate and
deliver by target, close with seven findings. Windows x86 and x64 Large,
all eight Apps, 17 releases and RunOS preview, no Linux or guest edits.
Preserve monitor, native input readiness, fullscreen, capture and hotkeys.
Stop for source mismatch, lost coverage, ownership conflicts or disk risk.
Keep 275 GiB free. No comparison run.

## S1 verification and closure

Owner priority after f393f5542. P1 02f6e7521 admitted the refresh.
Shared P2 f61d311b8c imports SoftPC main a5039099964f93e28deaea81b23f91338c33f7ce
including 6bee17a4 and the peer's extension of ddbfcb80d. P3 c1d805f700
records the [baseline](../../../tools/nxvm/shared_baseline.json).
All ten tree identities, 374 Git blobs and 364 manifest entries checked.
No extra focus patch. Seven tree identities changed. Three were identical.

### Seven review gates

1. Validation. Session owns creation failure and presentation cleanup.
   The App configures one options value. Removed duplicate receiver
   preconditions. Esc registration and monitor formatting errors propagate.
2. Layering. Composition owns Session, Session owns Presentation, KVM owns
   the surfaces. The PC closure check now requires this ownership for both
   create and destroy. Existing zero-initialized PC definitions only assign
   console control, requiring no factory adaptation.
3. Reuse. Each product supplies one configuration callback. Both input
   sources use the same hotkey definitions. No duplicate presentation
   lifetime, private binding wrapper or foreground worker.
4. Complexity. The single surface enum distinguishes status and guest
   output. While a Window retires, text leaves focus pending. The next
   eligible publication can request it without a repeated OS call per frame.
5. Readability. Nested KVM settings expose fullscreen, adaptive rendering
   and capture policy together. MyNES native fixtures no longer intercept
   the Session event sink. The console fixture waits for real raw input,
   current generation text and the hidden NES cursor on the active buffer.
6. Performance. Peer import relative to NXVM f393f5542 changed 33 files
   (+326/-390). Receivers and the PC ownership check +74/-116, including
   RunOS production +13/-17. Preview 788478 bytes, down 2133. No new
   runtime timer, polling or worker. Only the bounded native console test
   observes mode and cursor. No guest throughput claim.
7. Coverage. Unchanged ten-tree test sources plus MyNES console and window
   probes, MyRaidenII dual hotkey assertions and the PC lifetime check.
   Both MyNES probes passed on both ABIs (console 1.16/1.12 s and window
   0.50/0.35 s, x64/x86). RunOS guest-native 5.39 s and guest-sp2 18.37 s.
   These are complete test durations. Foreground requests are checked at
   the presentation boundary, not across all physical terminal hosts.

### Windows delivery

One full eight-slot Windows run run-076252b3-b0a8-46cc-9088-a81d9b320b39.
Automatic accepted base a3561deb0. All Apps selected through the shared
inputs. No Linux build, comparison, retry or guest media edit.
411.264 s wall including build 148.925, discovery 1.181, publication 0.402
and tests 248.612. 178 batches and two specialized width checks released
their slots. Workload reconciled 1308 unit, 166 integration and 24 check
executions plus 83 equivalent cases, 1581 covered. No failed cases.
Publication run-6606a282-c680-4e03-b79f-9e3951e68cbf. All 17 official
outputs and the RunOS preview match their receipt. No active leases,
busy markers or VHDs in current workspaces. Persistent Ninja and compiler
caches and run evidence retained.
Handoff run-a1b9e589-98cc-4684-b1d9-8a62cc06457b accepted 60ee91c099.
Free space 279.33 GiB at cleanup. S1 and T610 closed.

- fc69617784 NXVM M5 T610 S1 P4: Enforce Session presentation ownership and publish PC variants
- 40f00a75ef MyNES M5 T610 S1 P5: Use Session configuration and verify native buffer readiness
- 8db4ea3b92 MyRaidenII M5 T610 S1 P6: Unify Session setup and verify both hotkey registries
- 60ee91c099 runos M5 T610 S1 P7: Configure fullscreen capture and controls through Session and publish preview

| Windows output | SHA-256 |
| --- | --- |
| assets/nxvm/nxvm_0_5_0600_x64.exe | ff78b45eae8c63b4fb5daa7f54cc2ade52c73a0b4fe85b91618e76d626edfdde |
| assets/nxvm/nxvm_0_5_0600_whp.exe | 5ae30fd94d64c629b7a97d42d18689e58da64858026d337b41a85ed8ffcf52d6 |
| assets/mypc110/mypc110_x64.exe | 42553f785ff54451a33745d1cbfd957a70a519733096161bfc52a79a94562e09 |
| assets/mypc110/mypc110_whp.exe | a68d4ac7452658c5585425912cc86e4c45a02ede572cf79972cbc4a2484b7209 |
| assets/myob300/myob300_0_5_0600_x64.exe | c2177c1dadb524f9e5769a54a7471a40e2d74a2c7fefcf0324b6af58d85036b6 |
| assets/myob300/myob300_0_5_0600_whp.exe | f28047e89726edf412289be16b4d37af7261dac1b0135dd55b2c354b5d82cdcc |
| assets/mynes/mynes_0_0_0044_x64.exe | 8de567561d056ca621ca007ca3fd8e158963d0d5b49aa2cf00595127c6fad1d1 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | 9368af0c052134fc4e1588b9f21e690800025d0ceed7bbcd91b3d1307e3e7e61 |
| assets/my5160/my5160_0_5_0600_x64.exe | e83ac07ccb061d3d714cdb1a0f5d0b9cf6f8e978395b38f7003a1671b82b2cea |
| assets/my5170/my5170_0_5_0600_x64.exe | 5bc297b7dd3772eec63558e2881cc706d5546f13b2d1cbc64f5c85f506732726 |
| assets/runos/runos.exe | 8afdfa4d9fbcf8c232f935b3ea314515f789e3a773f560f47a62cb5249376603 |
| assets/nxvm/nxvm_0_5_0600_x86.exe | e269aa5ccedeb43c0766c7fdc76de0ebfae976edacfb1949ace39d39374c0762 |
| assets/mypc110/mypc110_x86.exe | 355ec33ad6bb0978f5c909025d4b7a466020180a6a61d5cae8bdd2ecbed237ff |
| assets/myob300/myob300_0_5_0600_x86.exe | a64309ea1f2d7aff3a8e03a3adb77a44e7e30e5e7bbdd4b710f7adbfc36cc355 |
| assets/mynes/mynes_0_0_0044_x86.exe | 60fc4bd4cb3daa30496a7727d29820bd71aabf0b482ca7cba60d1cf9cab98309 |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | 77dfd01797b3933a928cd027014acbb4b9917b253367310315b8aba7cb656870 |
| assets/my5160/my5160_0_5_0600_x86.exe | 026490f5cca787ce44c199b86fb6ca68ee79ed3e38b30df2168a3e57cafacbef |
| assets/my5170/my5170_0_5_0600_x86.exe | 46126f651bebc0eca8dbc7efd910e350c74557b31cca8234a99b26c10749e818 |
