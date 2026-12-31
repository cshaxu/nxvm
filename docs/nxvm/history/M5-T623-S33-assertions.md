# M5 T623 S33 Assertion ownership audit

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue T623 after S32 P7. |
| Admission And Approval | Owner approved parallel review and correction of every L1 and L2 assertion. |
| Objective | Prove private behavior at its owner and retain distinct outer evidence. |
| Non-goals | No new levels, relaxed checks, Linux products, media or ABI changes. |
| Reference Baseline | 19052f394d, S32 selection c09a2f06721b. |
| Candidate Proposal | Direct request after S32 and Td S223. |
| Files And ABI Surface | EXE, PC, MyNES, MyRaidenII, RunOS and Shared tests and essential wiring, Windows delivery, NXVM records. |
| Applicable Rules | Product reading sets, architecture test ownership, coding, documentation, execution. |
| Verification | Map L1 and L2 registrations to sources and assertions, compare before and after, Windows delivery full all in eight private slots, docs, hashes and remote. |
| Expected Markers | Account for all 228 and 163 obligations including reused proofs. No distinct observation lost. |
| Asset Needs | Existing approved Windows fixtures only. |
| Reporting Requirements | Review inventory, migrations, limitations, eight gates, failures and delivery. |
| Stop Conditions | Lost proof, unsafe publication, ownership conflict or unverified equivalence. |
| Exit Criteria | Reconciled batch, full acceptance, owner commits, clean remote-aligned tree. |
| Original Owner Request | Audit all L1 and L2 assertions in parallel, fill inner gaps and simplify outer tests without lowering standards. |
| Similar-Issue Sweep | Include embedded checks, helpers, scripts, markers, negative paths and shared registrations. |

The batch ledger starts with S32 receipt 9b392b09 owners and L1/L2
reports. Track every registration and assertion group, preserve distinct
boundary proofs and transfer unresolved gaps explicitly. RunOS helper
owns test/dll-runos, games owns test/dll-nes and test/dll-raidenii,
PC owns test/dll-nxvm, test/dll-5160, test/dll-5170 and test/integration/pc.
Each reads its product authorities, real callers, S32 and S223. No helper
Git writes, docs, builds or generated outputs. Coordinator owns remaining
paths and sole qualification. Join at assertion review before delivery.
RunOS reviews coordinator, games reviews PC and PC reviews games.

## Scope and traceability

[Registration and source index](M5-T623-S33-index.md) records the
case names, configurations and source locators. Compared the sorted
profile and case pairs in each layer, including covered aliases, from
9b392b09 and 2b74fb7c. No addition, omission or layer drift in the plan.
Assertions moved within the existing executables and registrations.
The review groups checks by the contract they exercise. The index is
a source navigation aid, not a proof of runtime branch coverage.
No independent mutation run for every condition was performed.

| Owner | L1 | L2 | Decision |
| --- | ---: | ---: | --- |
| Frontend | 4 | 2 | Strengthen config boundary, retain real loader |
| Default | 72 | 56 | Consolidate duplicate construction and HDC observations |
| 5160 | 4 | 4 | Keep XT setup, DMA, plan and boot evidence |
| 5170 | 12 | 6 | Strengthen memory bounds and callback rollback |
| PC110 | 10 | 13 | Separate wrong-image verification from deployment |
| OB300 | 1 | 1 | Keep board logic and desktop checkpoints separate |
| NES | 88 | 36 | Move debug packets, require observed Start and release |
| RaidenII | 28 | 2 | Require completed startup budget |
| RunOS | 9 | 22 | Move device and VHD cases into their units |
| Platform | 0 | 21 | Keep real OS, broker, host and WHP behavior |
| Total | 228 | 163 | 225 + 3 equivalent L1 proofs and 163 L2 |

## Disposition by assertion group

- EXE. L1 verifies path selection, option rejection, diagnostic text,
  borrowed pairs, prompt policy, hotkeys and release. Add the last valid
  512th pair including its section and reject item 513 without increasing
  count. L2 proves adjacent selection against a decoy, forwarded pairs,
  cross-module storage release, PE and ABI rejection, actual diagnostics,
  exit propagation and reload. A local parse cannot prove these.
- Default, XT and AT. L1 verifies firmware, topology, isolation, clocks,
  ROM, media, DMA, debugger and ownership. One construction now proves
  the same vector and geometry. Added AT 3072 KiB acceptance and exact
  low, misaligned and high rejects. DOS video and default profile check
  reset status. Retain input, interrupt, VGA, mouse, HDD, VBR, Windows,
  Soft and WHP interactions. Read HDC once per quantum. Print FDC success
  once. Prove actual composition before accepting UNSUPPORTED from the
  injected transform. A missing asset can return the same status earlier.
- PC110 and OB300. Board units cover routing, matrix, configuration,
  audio, EC, ROM, PCIC, LPT and machine setup. L2 requires BIOS handoff,
  actual resume and FDC reset, audio mix, CMOS persistence across launches,
  untouched neighboring files, desktop CRC and lifecycle. Compare both
  sentinels over their exact lengths. Retain positive deployment checks
  per backend. Wrong BIOS now invokes the same identity checker directly,
  with one fewer deployment. Empty expected firmware is rejected.
- NES. L1 covers processor, mapper, rendering, snapshot, input and
  monitor contracts. Machine now owns bad version, payload and 51 versus
  52 byte response boundary. Invalid output mode already had a direct
  unit. Remove duplicate first pixel assertion. L2 keeps actual leases,
  ROM protection, unsupported response and unchanged output, breakpoint
  limits, snapshots, media, mouse and native display. The NROM probe
  requires 08 then 00 for both held and character Enter input. A latch
  count alone cannot prove this. The diagnostic source and CMake comments
  predate its inclusion via owner_media.js. The receipt governs execution.
- RaidenII. Retain board, sprite, sound, image, FIFO, driver, product and
  ROM inventory units. The registered window case runs the twelve-input
  ROM probe and Console. It does not observe a native Window. Reject
  excess execution and early default-budget completion. Diagnostic modes
  retain early boundary reporting. Corrected the test guide.
- RunOS. VBE, DDC, GPU, scanout, draw, host configuration, links and
  storage belong to units. The resource unit now owns 25 USB serial and
  17 optical assertions. VHD type, size, data offset and checksum errors
  exercise probe, open and release on one fixture, followed by a valid
  reopen. Retain one bad disk at the EXE boundary, real lease failure,
  LBA, overlay, ROM, PCI, IRQ, power, boot, native input, SP2 and timing.
  Real VP creation and deletion faults still require the host.
- Platform. Retain Lib stream restoration and MIDI, KVM broker replacement,
  replay without producer writes, modal and retired windows, actual
  backend contract and WHP executor, SMM, mapping, cleanup, poll and
  deadline evidence. Unit stubs cannot prove host resource transitions.
  Keep fixture and setup checks that prevent false positives.

## Eight gates and acceptance

1. Four full invalid RunOS image writes avoided and three EXE starts
   removed. One VHD unit process mutates only the footer. No matched
   warm timing claim.
2. NES controller static control-flow estimate 37 to 42 and RaidenII
   startup 99 to 102 include additional completion checks. Removed
   duplicate reset failure paths. Branch counts alone do not justify
   accepting a partial run.
3. Device objects shared between the DLL and its tests with one producer.
4. One firmware check path, fewer observations, no redundant FDC markers.
5. Two RunOS local declaration exceptions removed. Public trees unchanged.
6. Source and test ownership reconciled above. Games and PC independently
   reviewed each other. RunOS reviewed coordinator changes and the
   coordinator reviewed guest wiring and real integration evidence.
7. Windows full all, eight private slots, 2b74fb7c, input 5b66f3e295dd,
   selection c09a2f06721b. First pass 259.473 s including build 73.484 s,
   publication 0.418 s and tests 162.951 s. Common 1188, L1 228, L2 163,
   Checks 41 passed. No retries, no Linux build. No ABI change.
8. Product test headers, registrations and labels checked. Reviewed packet,
   identifiers, queue, links, documentation gates, staged paths and diff.
   No new test levels. Counterexamples for actual system behavior remain.

Admission 9b8aa09290. PC 7f31910011, NES c598150ecb, RaidenII 696e16f9fd,
RunOS f18096d493, Shared 7a052ac1b7. Published 017f1bf72d after comparing
16 installed hashes with candidates and checking staged bytes. Archived
both receipts. Current empty. Pre-existing rc232-m0 reported and retained.
T623 stays open.
