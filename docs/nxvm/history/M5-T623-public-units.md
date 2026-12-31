# M5 T623 Public package unit boundary

### M5 T623 S1 Public package unit boundary

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T622. |
| Admission And Approval | Owner requires unit-only public packages and a portable SoftPC handoff. |
| Objective | Separate repository integrations from ten independent public suites. |
| Non-goals | No Linux builds, sibling writes or application behavior changes. |
| Reference Baseline | 4e24f6d176 and Td S215. Preserve local INI. |
| Candidate Proposal | [Public units](M5-T623-public-units-proposal.md). |
| Files And ABI Surface | NXVM and Shared. CMake, tests, registration, entry tools and documentation. No ABI change. |
| Applicable Rules | NXVM reading set, execution, coding, architecture, documentation and source policy. |
| Verification | Windows Common, targeted negatives, full delivery and independent graph comparison. |
| Expected Markers | Unit-only packages and every former integration in L2. |
| Asset Needs | Existing Windows fixtures only. |
| Reporting Requirements | Eight gates, selection parity, export hashes, actual remote and residual risks. |
| Stop Conditions | Lost tests, undeclared dependencies or unrelated publication. |
| Exit Criteria | Independent and aggregate inventories verified, repository delivery accepted. |
| Original Owner Request | Public components must have only unit tests. NXVM owns the cleanup for upstream reuse. |
| Similar-Issue Sweep | Check directories, commands, incremental scopes, registration and scheduler. |

## S1 evidence

Td S215 closed at 7c6424f9ed. P1 6ead78df75 admitted S1. Shared P2
5339b3727d moved eight native WHP sources and three PC product sources
to repository integration directories. The existing host fixtures remain
outside the exchange packages. The platform inventory now owns twelve
audio/desktop cases, eight WHP probes and the WHP Machine binding.
The three PC sources remain product tests. No integration became a unit.

The previous placement check caught the moved session INI fixture
without an owner (13de1e6d). Automation caught a missing Ninja owner
mapping (2852159f). The application roster caught the new platform
receiver (40b30b90). Fixed all three and retained the checks.
The component integration request was rejected (b7a00fbe).
WHP component passed 6/6 (2e14f4ad). Common b1023ecb passed 1181/1181
units in 56.945 s, 38.248 s active. Checks 7a5327fb passed 41/41.
The 19 Windows standalone graph inventories have 1149 unit registrations.
The joint graph adds 30 board timing, boundary and diagnostic cases and
two CPU link checks. Compared registrations against the embedded suites.
Did not separately execute all standalone binaries or build Linux.

## Exchange

SoftPC 28711cc907cd6378b17f8a22847fe2d830934131 and NXVM P2 match
byte for byte across 428 files and ten Git trees. Exchange only src and
test for lib, kvm, emulator, x86-debug and ibmpc-product. No changes
to these directories were necessary. A consumer supplies its own
integration registration, desktop isolation and delivery runner.
No dependency on the sibling checkout.

## Windows delivery

Full all run run-d3e9cb58-e718-4e93-af60-011df92afa78 took 196.811 s.
RunOS guest-sp2 failed with Win32 1460. Cause remains unproven.
Same publication run-ee9f230c-bc75-4eab-8057-b3dce4e13623,
same checks and timeouts, SP2 passed in 17.23 s on continuation
run-60c1ce72-7dd7-4c27-b9a0-f05962f72a99.
Continuation took 138.983 s. Combined entry time 335.794 s.
All 1611 selections matched by architecture, name and execution class
with 185 batches and 83 equivalent registrations. Common 1181, L1 226,
L2 163 and Checks 41 passed. Both specialized audits passed.
Review run-bcd5ec71-e0a8-4e17-8ad0-b501c28ea8a4 bound tree
92b95d681e180e53a14080f78c91cffaad553ca3. Shared P3 ee32fb7c86
matched remote master. Verified all 16 image hashes and 0.5.620.7 tags.
Preserved local NES selection, CMOS, snapshot and prior rc232-m0.
Archived 13 receipts and cleared current.

## Eight checks

1. Performance. Common now schedules both widths together and omits
   platform execution. Its revised time cannot measure like-for-like speedup.
2. Complexity. Removed WHP class overrides and the target-name split.
   No production function body changed.
3. Boundaries. Repository platform registration owns real host sessions.
4. Simplicity. Reused scheduling, native locks, evidence and existing
   fixture implementations. Non-document diff +162/-138 including gates.
5. Dependencies. Exposed only scheduled interval type and stopped clean
   observation for external probes. Kept implementation hooks private.
6. Symmetry. Checked registration class, integration directories, owner
   selection, exact linker bindings and compiled target identity.
7. Execution. One full publication, verified recovery and no reduced timeouts.
8. Consistency. Preserved CTest names and per-architecture obligations.
   The four guides, packet identifiers, queue, proposal links and actual
   changes were reviewed for P4 closure of S1 and T623.

### M5 T623 S2 Portable AB probes

| Field | Required record |
| --- | --- |
| Identifier Mode | Owner-Reopen. Owner directed T623 S2 after withdrawal of T624 S1 (534ae62285) before implementation. |
| Admission And Approval | Owner requested further P commits for AB test efficiency. |
| Objective | Reduce repeated setup in portable AB verification. |
| Non-goals | No Linux, sibling edits, production change or reduced coverage. |
| Reference Baseline | 2a2875d9cf. Preserve local INI. |
| Candidate Proposal | [AB probes](M5-T623-ab-probes-proposal.md). |
| Files And ABI Surface | NXVM documentation and Shared unit CMake or scheduler. ABI unchanged. |
| Applicable Rules | NXVM reading set, execution, coding, architecture, documentation and source policy. |
| Verification | Windows dual-width probes, independent and joint qualification. |
| Expected Markers | Retained diagnostics, link maps, runtime assertions and unit inventories. |
| Asset Needs | Existing Windows fixtures only. |
| Reporting Requirements | Cost comparison, eight gates, residual risks and remote identity. |
| Stop Conditions | Lost checks or undeclared inputs. |
| Exit Criteria | Measure before and after, review all affected cases and deliver. |
| Original Owner Request | Improve AB public component unit efficiency in NXVM. |
| Similar-Issue Sweep | Check Lib, KVM, Emulator, Debug and PC Product standalone probes. |

## S2 delivery and qualification

T624 S1 was withdrawn before implementation. P1 451d0468d5 reopened
T623 under owner direction. Shared P2 f62c24741f separates source
mutations from four native consumers. NXVM P3 f495d7ef3c pins all
ten trees. Shared P4 0253ba8e46 publishes 16 verified Windows images.
Exchange all five AB test directories together with the matching src.
No sibling writes or Linux builds. The cache environment setting is
optional for consumers outside this repository.

The first full run 7e202caa failed the LF check on a local proposal
line ending. Corrected it and restarted on changed bytes. Full all
run-4a581206-6cd3-4725-96ef-f92ebbe2d0dd passed 1617/1617 in 210.198 s,
including 174.168 s of checks and tests. Common 1187, L1 226, L2 163,
Checks 41, both specialized gates passed. No verifier history reused.
Compared all S1 selection rows, six additional ABI unit registrations.
Archived 21 receipts. Current cleared. The cleanup command still flags
pre-existing rc232-m0, intentionally retained. Preserved local NES INI.
It prevents automatic baseline advancement. Explicit P4 scope selection
for MyNES returned only nes32.dll and nes64.dll. No standalone full
binary rerun per package. Isolated graphs and real consumers verified.

## S2 eight checks

1. Performance. Eight slots, S1 b1023ecb to S2 dca20541, Common
   56.945 to 45.034 s, active 38.248 to 35.915 s. Preparation build
   13.193 to 3.295 s varies with graph reuse. AB JUnit sums 94.422
   to 68.703 s. Four groups 57.931 to 30.221 s. KVM 12.573 to 4.711,
   Monitor 12.233 to 6.120, Debug 14.764 to 7.506, PC 18.361 to
   11.884. These sums overlap. No five-second claim. First cache
   population d4b35030 took 116.558 s with graph refresh, 64.999 active.
2. Complexity. Production unchanged. One shared CMake cache decision,
   four isolated consumers and existing scheduler. No second result store.
3. Ownership. Lib test support owns cache invalidation. Repository injects
   stable per-graph directories. Only consuming packages own their probes.
4. Simplicity. Removed duplicate source-only execution from three pairs.
   Fresh source imports retain exclusion checks. The split adds support
   and registration code. No source count reduction claimed.
5. Dependencies. Consumer links never enter mutation history. Run maps,
   header probes and runtime assertions per ABI. Clean rebuild on changed
   copied bytes, drivers, options or compiler. System SDK replacement
   outside recorded inputs still relies on toolchain and Ninja behavior.
6. Correspondence. Five manifests and ten pinned trees checked. Retained
   all negative assertions and delivery checks from S1.
7. Execution. Earlier four-slot trial 7b148765 regressed to 121.994 s.
   Staggered two-job consumers and reserved slots. Intermediate warm
   02994766 took 66.526 s versus b542311e 102.267. Final changed cache
   routing measured at eight slots. Seven scratch checks covered hits,
   equal-time byte replacement, deletion, absent digest and flag changes.
8. Consistency. Reviewed cumulative T diff, naming, queue, manifests,
   four documentation gates and remote identities. No product ABI change.
   S2 and T623 close with P5.

### M5 T623 S3 Warm AB unit execution

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T623 S2. |
| Admission And Approval | Owner requested further P commits for AB test efficiency. |
| Objective | Target a three-run warm AB median below ten seconds on eight slots. |
| Non-goals | No Linux, sibling edits, production change or reduced coverage. |
| Reference Baseline | c1034e0ef0. Preserve local INI. |
| Candidate Proposal | [AB probes](M5-T623-ab-probes-proposal.md). |
| Files And ABI Surface | NXVM documentation and Shared unit CMake or scheduler. ABI unchanged. |
| Applicable Rules | NXVM reading set, execution, coding, architecture, documentation and source policy. |
| Verification | Windows dual-width probes, isolated and joint execution, full all. Use managed current slots, temp.ini quota, normal timeouts and cleanup. |
| Expected Markers | Retained diagnostics, link maps, runtime assertions and unit inventories. |
| Asset Needs | Existing Windows fixtures only. |
| Reporting Requirements | Cost comparison, eight gates, residual risks and remote identity. |
| Stop Conditions | Lost checks or undeclared inputs. |
| Exit Criteria | Measure before and after, review all affected cases and deliver. |
| Original Owner Request | Improve AB public component unit efficiency in NXVM. |
| Similar-Issue Sweep | Check Lib, KVM, Emulator, Debug and PC Product standalone probes. |

## S3 evidence and eight checks

Admission 7706583110, Shared 9f8e1a0da3, NXVM pins 695fd21cdb,
Windows assets d86753a3ff. P5 closes S3. No production or ABI change.

1. Performance. Eight slots, joint x86 and x64 AB only. Time the
   qualification prove call after inventory discovery and before teardown.
   S2 18.647, 15.821, 15.387 s. S3 9.551, 9.592, 9.528 s in order
   (822fde87, c7044b1b, fc02982c). Median 9.551 s, down 39.6 percent.
   Warmup 511d1a5f took 21.305 s with partial graph invalidation.
   No ten-second bound for cold caches, discovery or competing jobs.
2. Complexity. One shared decision for configure reuse. Ninja owns
   regeneration and header dependencies. No new test-result cache.
3. Boundaries. Package tests own isolated consumer imports. Repository
   scheduling and equivalence remain outside the portable trees.
4. Simplicity. Preserve identical generated input times and remove repeated
   configure work. Keep fresh imports. Eight PC header translation units
   have individual dependency outputs checked on every run. Test and
   tooling diff adds 119 lines and removes 62 including manifests.
5. Dependencies. Changed bytes with an older timestamp and a missing
   build graph each forced reconfiguration in a synthetic probe.
   Changed KVM input paths prevent folding. Keep both ABI consumer
   executions, link evidence and runtime checks. System toolchain changes
   outside recorded inputs still rely on Ninja and toolchain behavior.
6. Correspondence. Each timed run covered 292 units, 251 executions and
   41 equivalent registrations within that run. Compared id, name and
   group against S2. Standalone x64 registration and each of the four
   consumer probes also passed separately. No second standalone suite
   per component. Five test pins changed, five source pins unchanged.
   Import matching test trees together. SoftPC untouched and untested.
7. Execution. Windows full all run-efdcc66f-44f7-478c-90a4-d7f2ce4371cb
   passed 1617/1617 in 218.099 s, tests 176.682 s. Common 1187,
   L1 226, L2 163, Checks 41. Selection identical to S2 full 4a581206.
   End-to-end time increased from 210.198 s. No full-suite speedup
   claimed. Verified 16 deployed hashes and explicit P4 MyNES scope
   (nes32.dll and nes64.dll). No Linux build.
8. Consistency. Maintained package manifests and independent generators.
   Lib uses Ninja when present and falls back to the default generator.
   Archived 22 receipts and cleared current scratch. Unrelated rc232-m0
   remains flagged. Local NES INI preserved outside commits, preventing
   automatic scope baseline advancement. Remote checked after each push.

### M5 T623 S4 CD corpus coverage

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective public unit coverage after closed T623 S3. |
| Admission And Approval | Owner requested CD parity at 48aafd0e55 and approved internal layout and WHP adaptation with full rebuild. |
| Objective | Enforce C and D production and test boundaries in independent and joint unit runs. |
| Non-goals | No AB edits, guest behavior change, Linux build or general scheduling overhaul. |
| Reference Baseline | 48aafd0e55. Preserve the local NES INI. |
| Candidate Proposal | [CD corpus](M5-T623-cd-corpus-proposal.md). |
| Files And ABI Surface | Base internal attachment and query callers rebuilt together. WHP SDK and white-box test scope reviewed. EXE/DLL ABI fixed. |
| Applicable Rules | NXVM reading set, execution, architecture, coding, documentation and source policy. |
| Verification | Independent Windows corpus probes, rejection cases, full all and inventory comparison. |
| Expected Markers | Five production corpus checks, test ownership, unchanged prior cases and verified release hashes. |
| Asset Needs | Existing Windows inputs only. |
| Reporting Requirements | Coverage delta, measured cost, eight gates, limitations and remote. |
| Stop Conditions | Lost tests, weakened platform boundary or undeclared dependency. |
| Exit Criteria | All five owners covered and reviewed, delivered and archived. |
| Original Owner Request | Bring CD public components to corpus standard. |
| Similar-Issue Sweep | Compare Base, Soft, WHP, Hardware and Machine against AB registration patterns. |

## S4 CD corpus evidence and eight checks

Admission e3d70085f1, Shared 31cf39c537, verified Windows images 586c725131.
Owner approved moving the internal attachment context behind callbacks,
adapting WHP and rebuilding consumers. No external EXE/DLL contract change.
Internal consumers must rebuild together for layout and physical query order.

1. Performance. Full Windows rebuild 8f28d80a took 407.435 s in build.
   Automation rejected the initial helper prefix. Corrected it to the
   Base owner and retested automation. Fresh full all run-9c4b0cee-fe7e-452c-a20f-5096b4326001
   passed in 233.647 s including 16.109 s incremental build and 195.196 s
   tests. S3 took 218.099 s. No speedup claimed. Base and WHP production
   scan cases took 0.927 and 0.588 s. Both rejection cases took 0.13 s each.
2. Complexity. No C decision, loop or short-circuit expression changed
   in the query, routes, WHP entry and callbacks or tests. Added decisions
   in CMake validate package, file role, allowed includes and owner links.
   The source scanner has the most branches due to native SDK boundaries.
3. Ownership. Base owns common CPU validation. WHP imports it inward.
   Soft and both D packages keep their existing source checks. The store
   unit alone consumes private scalar.h and winerror.h for WHv substitution.
4. Simplicity. No new runtime state. Reuse Lib token, vocabulary, graph
   and diagnostic helpers. Negative cases run in-process. P2 adds 221
   and removes 49 lines across 27 files including tests and manifests.
5. Dependencies. Prevent CPU to Machine, cross-backend, App and private
   header leakage. WHP uses Lib lookup and calling-convention interfaces.
   Native VP deadline thread-pool timers remain in executor.c because Lib
   lacks an equivalent adapter. SDK result and count types are private.
6. Correspondence. S3 inventory retained by id, name and group, plus nine
   unit registrations. Common 1196, L1 226, L2 163, Checks 41, all 1626
   passed. Five packages, nine standalone Windows graphs, 29 selected
   corpus and test boundary checks passed. Direct Machine probe first
   omitted its host fixture declaration. Registered host list passed.
7. Execution. Base dual-width pure source checks share identical commands
   under existing equivalence rules. No verifier history reused. Compared
   all sixteen receiver SHA-256 digests. Archived ten receipts. Unrelated
   rc232-m0 and local NES INI retained. No Linux build or sibling changes.
8. Consistency. Frozen AB trees unchanged. Base and WHP use the historical
   vocabulary mode used by Debug. It still checks interface ordering but
   permits legacy bare output parameter names. Broad renaming was rejected
   by automatic review. This scope establishes corpus checks, not complete
   naming parity or proof of every possible CMake expression. All four
   documentation checks and line endings required at closure.

### M5 T623 S4 Frontend presentation follow-up

| Field | Required record |
| --- | --- |
| Identifier Mode | Owner-directed continuation after S4 P4, numbering from P5. |
| Admission And Approval | Owner approved the ABI change and a single Shared publication for all 16 Windows images. |
| Objective | Give the host ownership of interactive presentation for RunOS, NES and RaidenII. |
| Non-goals | No common component changes, PC framework redesign, Linux build or local INI change. |
| Reference Baseline | ef5a9347e7. |
| Candidate Proposal | [Presentation](M5-T623-presentation-proposal.md). |
| Files And ABI Surface | Host, backend contract 0.5.623.4, three DLL families and their tests. |
| Applicable Rules | Product reading sets, execution, architecture, coding, documentation and source policy. |
| Verification | Host presentation regression, native RunOS, full all and release hashes. |
| Expected Markers | One cooked prompt without injected status, raw window help retained, matching ABI. |
| Asset Needs | Existing Windows inputs only. |
| Reporting Requirements | Eight gates, measurements, limitations and remote. |
| Stop Conditions | Mixed ABI, lost product policy or common changes. |
| Exit Criteria | Windows suite passes and matched images delivered. |

## S4 presentation evidence

P5 6a7715c653 resumed at owner direction. P6 875a15b23a delivered
the ABI and EXE, P7 ddc31b97e7 NES, P8 e3695402e0 RaidenII, P9 e77dc123a9
RunOS, P10 1b6a5bd705 ownership and P11 fbeedeeef5 all matched images.
Each push was checked against the remote. P12 closes the follow-up.

1. Performance. One launch-scoped host instance holds 16 KiB of status
   and two 256-byte titles. It occupies stack space even on legacy PC
   paths. Formatting is outside frame dispatch. No runtime speed claim.
2. Complexity. The host selects startup and defaults from policy with
   no machine name checks. No additional session state machine.
3. Ownership. RunOS used startup detail to duplicate status on the
   monitor. The EXE now supplies prompt and status separately. RunOS
   retains its power, viewport and runtime policies. Frozen PC assembly
   still owns its existing setup. No common source or test changes.
4. Economy. Production added 88 and removed 115 lines. Three sets of
   title and status fields and duplicate option handling were retired.
5. Dependency. The host copies registrations and borrows the provider
   synchronously. External backends require ABI 0.5.623.4 adaptation.
6. Correspondence. Tests added 107 and removed 73 lines. Explicit
   Window and fullscreen exercise the cooked prompt. DOS graphics
   and linear modes exercise raw six-key help. The host unit covers
   defaults, overrides and invalid help on both widths.
7. Execution. Windows full all run-a1e353c6-3362-41ae-a502-a19894facbb4
   passed 1628/1628 in 228.915 seconds, build 40.491, tests 167.288.
   Common 1196, L1 228, L2 163, Checks 41. All 16 SHA-256 values matched.
   No Linux build. Archived 27 receipts. Left unrelated rc232-m0 and
   the local NES INI untouched.
8. Consistency. Removed three obsolete test bindings and required the
   host case in both inventories. An early gate found the bindings.
   A temporary build-root audit script blocked another run before any
   checkpoint. A fresh test exposed a missing fullscreen prompt, fixed
   through the host callback on entry to Running. AttachConsole error 6
   and PCI reset timeout were transient with unknown cause. Final full
   passed without retries, timeout changes or verifier history.

### M5 T623 S8 CD preconditions and quality

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S7 P12. |
| Admission And Approval | Owner requested CD quality work with emphasis on defensive programming. |
| Objective | Remove redundant decisions proven unreachable by caller contracts. |
| Non-goals | No AB, ABI, Linux or local INI changes. |
| Reference Baseline | fe2006292a. |
| Candidate Proposal | [CD corpus](../history/M5-T623-public-units.md). |
| Files And ABI Surface | Three CPU packages and IBM PC Hardware and Machine, manifests and Windows receivers. |
| Applicable Rules | Product guide, execution, documentation, coding and architecture rules. |
| Verification | Trace callers and tests, private desktop Windows full all, verify release hashes. |
| Expected Markers | All four layers pass with unchanged public contracts. |
| Asset Needs | Existing Windows fixtures and authorized guest media. |
| Reporting Requirements | Eight checks, complexity, deltas, limitations and remote. |
| Stop Conditions | Ambiguous ownership, lost coverage or changed guest semantics. |
| Exit Criteria | Reviewed CD changes, passing delivery and remote verification. |
| Original Owner Request | Review and improve CD under all eight gates, especially defensive programming. |
| Similar-Issue Sweep | Check null guards, repeated range checks and silent defaults across five packages. |

## S8 closure

P1 10bda14871 admitted CD. Owner extended the sweep to repeated work,
I/O and judgments and approved a 270 GiB O-drive floor for S8 only.
P2 0b5d50621e changed CD. P3 0c91fdc7b7 published 16 images.
S8 closes with T623 retained. The source-only FDD reset removal supersedes
the initial public contract constraint. No DLL ABI or AB edits.

1. Performance. Four private Windows slots, delivery full all. Initial
   build-root log placement was rejected before execution and removed.
   Run abc54989-456b-4fe0-8084-07e66c1312bb passed 1628 in 795.374 s
   (421.830 build, 346.908 tests). Final cea0a1b3-110f-4dbc-a33a-d87af9f5c0cd
   passed in 449.325 s (90.108 build, 334.314 tests). Different rebuild
   sets preclude speedup attribution. Matched x64 arithmetic and stack
   JUnit seconds 0.640 to 0.067 and 0.500 to 0.068, one pair only.
2. Complexity. Same lexical C count excluding comments and strings,
   one plus decisions including short circuits and ternaries. Changed-score
   production functions 228 to 180 including removals, peak 24 to 23.
   See table. No CPU throughput claim.
3. Ownership. The scheduler's private observation and refresh consumers
   have live machines and valid output storage. Soft validates before
   inspecting lock state. Base rejects zero backing for writable WHP
   windows (plan_smoke). Binding owns PIC source identity and line range.
   Machine supplies its bound display context. Keep snapshot admission
   before replacing good state and conversion validation for direct callers.
4. Simplicity. Production C/H +67 -170, test C/H +28 -43, test CMake
   net +13. One validated floppy geometry replaces four narrowing fields
   and repeated CHS products. A 65537-byte sector previously narrowed to
   one byte. No claim of a physical drive reproducing that synthetic case.
   Marks live with the drive and clear on successful replacement, avoiding
   per-insert allocation. HDD format shares the byte span with ECC invalidation.
5. Dependencies. No new layer edge. All tracked callers of the removed
   floppy reset migrated. Reset never changed media. Keep optional DMA,
   device and provider failures and query changes across medium replacement.
6. Tests. Machine device reset now checks data, mark and generation.
   Retain rejected replacement, close failure, invalid range and second
   query removal tests. The wide geometry case exercises the opaque drive.
   Common 1196, L1 228, L2 163, Checks 41 passed. Verified installed hashes.
7. Efficiency. One write-all call replaces 360 writer calls with the same
   1440 KiB fixture (static writable test buffer replaces 4 KiB). Two
   duplicate writer helpers retired. Fourteen CPU cases per invocation
   run in memory without temporary source or nested CMake. Both real
   file gates rejected malformed inputs and the CD preflight passed.
   Device byte callbacks, live medium queries and evidence files retain
   distinct contracts. No cache across guest-visible events.
8. Consistency. Matched source and test manifests. No new runtime helper
   or compatibility alias. No Linux build. Preserve local INI. Early
   read-only inspection used PowerShell contrary to the CMD rule.
   Edits, verification and delivery used CMD and Node.

| Owner and function suffix (unchanged scores omitted) | Before to after |
| --- | --- |
| Base capture_time_observation_private, refresh_hold_advance | 3→1, 14→13 |
| Soft cpu_bus_read_memory, cpu_bus_write_memory | 24→23, 17→16 |
| WHP management_window | 5→4 |
| Media set_result, find, get_binding, get_sector_range, query_binding, flush, get_address_mark | 2 removed, 5→3, 6→4, 13→10, 5→4, 6→5, 9→8 |
| PIC irq_source_assert and deassert | both 11→8 |
| FDC schedule_dma_byte, publish_due_dma_byte, schedule_ndma_byte, publish_due_ndma_byte, execution_active | 11→6, 10→9, 9→8, 8→7, 6→5 |
| FDD allocate, replace_bytes, initialize_with_geometry, insert_for | each 6→5 |
| FDD apply_geometry, reset, finalize, remove_for | 1 and 2 removed, 5→2, 3→2 |
| HDD finalize | 3→2 |
| Runtime capture_display_snapshot, publish_display, devices_reset | 2→1, 9→8, 4→3 |
| Test direct_write and write_file, mark_lifetime, check_floppy_lifecycle | both 5 removed, renamed 25→25, 14→16 for reset observations |

### M5 T623 S9 CD unit and verifier efficiency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S8 P4. |
| Admission And Approval | Owner approved parallel work on CD unit tests and gates. |
| Objective | Eliminate repeated calculations, reads, writes and checks on verified paths. |
| Non-goals | No AB tree, guest behavior, ABI, local INI or Linux changes. |
| Reference Baseline | f6af1eb841. |
| Candidate Proposal | [CD corpus](../history/M5-T623-cd-corpus-proposal.md). |
| Files And ABI Surface | Five CD test packages, checkers, manifests and receiving registration. No ABI change. |
| Applicable Rules | NXVM reading set, execution, coding, architecture and documentation. |
| Verification | Three paired warm CD runs per revision, standalone checks and four-slot isolated Windows full all. |
| Expected Markers | All assertions, independent entry support and installed hashes verified. |
| Asset Needs | Existing Windows inputs. Owner permits 270 GiB floor for S9 only. |
| Reporting Requirements | Wall times, case reconciliation, eight checks, limitations and remote. |
| Stop Conditions | Lost coverage, unsafe sharing or ambiguous ownership. |
| Exit Criteria | Reviewed tests and gates, Windows acceptance and verified delivery. |
| Original Owner Request | Clean CD unit test redundancy with multiple agents and preserve independent execution. |
| Similar-Issue Sweep | Base and WHP coordinator, Soft, Hardware and Machine one helper each. |

## S9 closure

P1 a8db160e65 admitted CD. Owner extended same-run proof reuse to
all components, approved joint source gates with marker reconciliation
and allowed 270 GiB for S9 only. Shared owns component tests and
selection, NXVM owns receiving gates and evidence. T623 stays open.

1. Performance. Three warm Windows CD runs per revision, four isolated
   slots excluding AB, build and discovery. Actual wall seconds
   49.254, 44.122, 43.933 before and 39.063, 39.774, 38.671 after.
   Median 44.122 to 39.063, down 11.5 percent. Including discovery
   50.185, 44.810, 44.429 to 39.682, 40.217, 39.209.
   Samples 9aeb89a8, 58b85949, ead6d4fc and 2bbfd854, 15972b0e,
   9c85e5e9 characterize CD before subsequent repository harness edits.
2. Complexity. Changed C/H files only. Function base plus if, for,
   while, non-default case, conditional and short-circuit operators
   on comment and string stripped source. Lexical estimates 5246 to
   4936 lines, 156 to 149 functions, 1714 to 1584 points, peak 64 to
   63. Media adds end-byte checks. Runtime main dispatches capabilities
   once. Constant ROM data trades 68 KiB for stack setup and copies.
3. Boundaries. Base shares immutable port and clock inputs. WHP
   coalesces execute checks. Soft shares one decoder source across
   three separately compiled profiles. Hardware owns timing setup.
   Machine owns file readback. No production C or ABI changes.
4. Simplicity. Avoid read-only write scans, stop at the newest committed
   V30 write, keep full RAM comparisons and failed transfer observations.
   Three timing receivers retain their resets. Two FDD fixture seeds
   per width total 12288 bytes instead of 2949120. Preserve full size
   construction, invalid geometry, reopen, page and fault cases.
5. Dependencies. CPU/PIC, FDC and DMA gates use real inputs. No 54-file
   staging or 27 nested CMake calls. Match first diagnostics for 17 and
   seven injections. Hardware retains real exit and nested path probes.
   Exercise 29 scalar failures in memory. Keep standalone aggregates.
6. Coverage. Component runs Base 40, Soft 383, WHP 9 (x64), Hardware
   430 and Machine 36 passed. CD 904 to 898 solely from four instruction
   checks sharing one scan per width. Require all four markers. Six
   inventories match the three original SHA-256 values. Removing CPU,
   DMA or stack success text failed reconciliation.
7. Execution. Pair actual Ninja commands and source roots. Joint runs
   execute 70 source checks once, nine graph checks on each width and
   three real boundaries through selected mutation suites. Prior pushes
   select impact only. Keep same-publication recovery. Cache configuration
   per graph. NXVM adds build-edge checks to portable ownership.
   Installed bytes, graph freshness and checkout integrity remain distinct.
8. Consistency. Updated manifests, registration and probe accounting.
   e7fb9437 exposed stale constructor classification. Verify 122 direct
   owners including the shared timing header, three callers and 97
   historical identities. 38054e31 exposed two tests expecting retired
   history fields. Check isolation from old receipts and input invalidation.
   AB and local INI unchanged. No Linux build.


### S9 complexity detail

Lexical scores above, grouped by receiver. Soft decoder 186/286/386
main 30/43/41 replaced with scan 7, write 5 and main 32. V30
entry_prepare 20 to 19, entry_check 64 to 63, memory_check_plan
31 to 30. WHP __wrap_WHvTranslateGva 9 to 8. Machine removed
direct_read_first and read_first at 5 each for first_byte_matches 4.
Direct and provider main 55/43 to 49/42, fdd_mark_lifetime 25 to 28,
backend check_service_profiles/check_routing/main 8/11/1 to 7/10/3.
Hardware three reset and advance pairs at 2 each and prepare 8/8/7
become shared reset/advance/prepare 1/1/6. Arithmetic run_with_setup
and seed_words 16/7 to 11/5. Control run, seed_pop, seed_loop_not_taken,
seed_transfer, seed_interrupt and seed_iret 16/3/3/6/8/4 to 13/2/2/5/6/3.
Legacy run_case 15 to 12.

### S9 delivery

Shared P2 f7efd71de5, NXVM P3 0cde283236 and Shared P4 34efbe6a22
pushed and verified. Windows build 8eee26f1 took 23.683 seconds,
publication 173dc790 took 44.595. All 16 installed SHA-256 values
matched. PC110 missed post_102 before the first run was interrupted.
Recovery be72fcae reported ENOENT after a runtime path change. Refreshed
stale inventories and ran full tests afresh on the same publication.
PC110 passed unchanged. The transient cause remains unconfirmed.

7b609759 passed 1622 of 1622 in 187 batches, 1531 actual and 91
same-run credits. Test entry 454.414 seconds including preflight 6.927,
discovery 36.774, execution 405.829 and finish 4.883. Overlapping layer
seconds Common 1190 in 149.791, Checks 41 in 70.015, L1 228 in 34.521
and L2 163 in 265.114. Archived 28 runs. Current output empty.
Unrelated rc232-m0 retained. P5 records closure and remote check.

### M5 T623 S10 AB consumer import

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S9 P5. |
| Admission And Approval | Owner requested latest SoftPC AB and two-slot audit. |
| Objective | Use main graph consumers and retire stale nested build scheduling. |
| Non-goals | No S6 host ownership, ABI, local INI, CD implementation or Linux changes. |
| Reference Baseline | NXVM 87214588a9 and SoftPC 67da0f8a75d07a951fc789a902249bbaf00aa7d8. |
| Candidate Proposal | Direct owner request after S9 timing review. |
| Files And ABI Surface | Shared AB source and test pairs, build and verification receivers. No ABI change. |
| Applicable Rules | NXVM reading set, source policy, execution, coding, architecture and documentation. |
| Verification | Compare ten trees, inspect link and negative probes, four-slot isolated Windows full all. |
| Expected Markers | Main graph consumer checks, all four layers and installed hashes. |
| Asset Needs | Existing authorized Windows inputs for host and all DLL profiles. |
| Reporting Requirements | Ownership, probe replacement, time, failures and remote. |
| Stop Conditions | Lost coverage, unsafe release, peer drift or ambiguous ownership. |
| Exit Criteria | Verified import, consumer acceptance and reviewed delivery. |
| Original Owner Request | Import SoftPC AB and explain two-slot reservations. |
| Similar-Issue Sweep | Check all package registrations, caches, resource locks and scheduling tests. |

## S10 closure

NXVM e9c455d8f7 admitted this stage. Td S218 separately withdrew the O
volume reserve. Shared 065af0fddf imported SoftPC
67da0f8a75d07a951fc789a902249bbaf00aa7d8 and adapted receivers.
Shared 9365a9cc55 published 16 Windows images. Both pushed and verified.
All 431 tracked files across ten trees match. No production C/H, ABI,
S6 ownership, license, guest media or local INI change. No Linux build.

- Retired four nested consumers per width, their cache injection, task
  priorities, two consumer locks and corresponding two-slot reservations.
  Only repository.coverage reserves two for simultaneous isolated children.
  Main graph links, independent headers, Hotkey maps, two rejection tests
  and separate policy coverage replace the old consumers. No sibling input.
- ef021a0b failed repository.shared-boundaries. After owner authorization,
  accept only the two exact forbidden-link registrations in their own
  CMakeLists. Three additional misuse cases and the existing probe passed.
  The probe exposed the changed Lib vocabulary signature. Adapted Core
  Base, WHP test and mixed host receivers with their checked token streams
  and updated the Base manifest. b707bea4 refused stale build recovery.
- Four isolated Windows slots, delivery full all b832b5c4, publication
  6d2b5518, 385.459 seconds including build 18.378, discovery 1.249 and
  tests 346.285. Common 1188, Checks 41, L1 228, L2 163 passed. Of 1620,
  1529 ran and 91 used same-run evidence. JUnit confirms both widths
  executed x86-debug.forbidden-link, ibmpc-product.forbidden-link and
  ibmpc-product.hotkey_policy. S9 tests took 405.829 seconds under
  different cache conditions. No isolated causal speedup claim.
- Installed SHA-256 values verified. Archived eleven runs, emptied current,
  retained unrelated rc232-m0. P4 records S10 closure. T623 stays open.

### M5 T623 S11 Eight-slot Windows delivery

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S10 P4 and Td S219. |
| Admission And Approval | Owner approved S11 through S19 in order, parallel research, no lower-slot comparisons. |
| Objective | Restore eight private slots and target a three-run warm full median below 200 seconds. |
| Non-goals | No Linux, changed guest behavior, reduced checks, stale results or user INI edits. |
| Reference Baseline | ab723a315d and S10 full b832b5c4. |
| Candidate Proposal | Owner-approved delivery sequence below. |
| Files And ABI Surface | Shared and NXVM build, verification, scheduling and test harnesses. No product ABI change. |
| Applicable Rules | NXVM reading set, execution, coding, architecture, documentation and media policy. |
| Verification | Windows delivery full all, eight isolated slots, all widths, host, DLLs and guest profiles. |
| Expected Markers | Every layer reconciled, release digests, remote master and intact isolated workspaces. |
| Asset Needs | Existing authorized fixtures, overlays and private desktops. |
| Reporting Requirements | Record wall times, failures, resource constraints and eight findings. |
| Stop Conditions | Lost isolation, coverage, media safety or ownership. |
| Exit Criteria | Functional full proof and reviewed delivery. Record residual performance gap if any. |
| Original Owner Request | Restore eight directly, govern continuously and deliver three warm measurements. |
| Similar-Issue Sweep | All job limits, worker pools, CTest resources, build receivers and owner locks. |

S11 restores eight and measures full. S12 scheduling, S13 resource locks,
S14 inventory, S15 native units, S16 guest startup, S17 modal waits,
S18 incremental build and S19 joint timing follow in order. Use the
cumulative final full proof for unchanged inputs across the series.

## S11 closure

Eight private slots after Td S219. P1 df6007982a, P2 494bde798c, P3 cf89962c81 and P4 846e71f15a verified on master. No smaller trial. Full 561bcd51 hit the historical PC110 service-resume stop at f699a. Same publication 17d69743 passed on continuation 9b213589, 1620 of 1620. No timing sample claimed. Investigate normal HLT servicing in S16. No Linux.

### M5 T623 S12 Unified scheduler and S13 through S19 delivery

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S11 P4, sequential acceptance of the approved batches. |
| Admission And Approval | Owner approved S11 through S19 in order, parallel research, no lower-slot comparisons. |
| Objective | Restore eight private slots and target a three-run warm full median below 200 seconds. |
| Non-goals | No Linux, changed guest behavior, reduced checks, stale results or user INI edits. |
| Reference Baseline | 846e71f15a and S11 continuation 9b213589. |
| Candidate Proposal | Owner-approved delivery sequence below. |
| Files And ABI Surface | Shared and NXVM tools, PC110 service test and platform fixtures. No product ABI change. |
| Applicable Rules | NXVM reading set, execution, coding, architecture, documentation and media policy. |
| Verification | Windows delivery full all, eight isolated slots, all widths, host, DLLs and guest profiles. |
| Expected Markers | Every layer reconciled, release digests, remote master and intact isolated workspaces. |
| Asset Needs | Existing authorized fixtures, overlays and private desktops. |
| Reporting Requirements | Record wall times, failures, resource constraints and eight findings. |
| Stop Conditions | Lost isolation, coverage, media safety or ownership. |
| Exit Criteria | Functional full proof and reviewed delivery. Record residual performance gap if any. |
| Original Owner Request | Restore eight directly, govern continuously and deliver three warm measurements. |
| Similar-Issue Sweep | All job limits, worker pools, CTest resources, build receivers and owner locks. |

S11 measured eight. S12 scheduling, S13 resource locks,
S14 inventory, S15 native units, S16 guest startup, S17 modal waits,
S18 incremental build and S19 joint timing follow in order. Use the
cumulative final full proof for unchanged inputs across the series.

## S12 through S19 closure

The owner approved the complete sequence and concurrent research. The
coordinator used one cumulative candidate for S12 through S19 after the
S11 continuation. Shared implementation for S12 to S14 was reviewed
together because the scheduler consumes the qualification request shape.
No separate executable change was justified for S15 or S17. Full runs
cover each batch. S11 remains in the preceding record. T623 stays open.

| Stage | Evidence and disposition |
| --- | --- |
| S12 | Replaced the blocking pre-test pool with scheduled gate requests. Two x64 and one x86 slots at most for the paired checks. Count actual pending supplier batches once and prioritize long dependent chains. All marker checks retained. |
| S13 | Removed inferred desktop ownership for KVM fixture units and duplicate INI locks under the XT and AT profile leases. Keep explicit native resource locks, MIDI, firmware, profile and two-child isolation checks. Owner tests cover scheduling, budgets and exclusion. |
| S14 | Cold inventory uses bounded asynchronous capture on the private desktop. Parse and hash captured bytes directly. Read a warm cache once. Match the registration key and digest and archive the original bytes. Exercise cold, warm and corrupt-cache cases. |
| S15 | Examined native startup cost. S11 continuation evidence showed about 7.2 cumulative seconds between CTest and JUnit across the native batches. Keep real processes, streams, timeouts and independent unit launches. Earlier large gaps did not recur consistently. |
| S16 | PC110 halt handling now requests a Core deadline then the existing L1 fallback for ordinary waits. Leave true suspend and shutdown alone. Preserve 30000 and 100000 limits, F12, zero ticks, SMRAM and addresses 39333 and fdd11. All three measured rounds passed. Initial f699a cause not uniquely proved. Independent fresh boots and post-run host identity checks still cover distinct states. |
| S17 | Advance platform prerequisites, retaining serialized real desktop validation. The two modal tests still cost about seven seconds each. No evidence supports dropping waits, reducing assertions or treating a successful timeout bound as an unconditional sleep. |
| S18 | Run independent service and link inspections in a bounded pool. Warm build inspection found one link per image. Three RunOS probes also consume the refreshed product main object per Ninja. Keep those links and separate final publication digests. |
| S19 | Three successive warm Windows full all entries on identical source and selection digests passed. Each independently built, published and ran the full suite. No Linux builds or lower-slot comparison. |

### S19 wall times

Preliminary candidate 107af86b took 199.109 seconds including the
changed PC110 test build. Excluded from the three warm samples.
Use delivery entry elapsed time in seconds, excluding Git handoff.

| Run | Prepare | Build | Candidate | Discovery | Verified | Publish | Checkpoint | Tests | Finish | Total |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| f38dd726 | 7.793 | 15.633 | 1.239 | 1.727 | 2.554 | 0.458 | 0.247 | 157.558 | 3.942 | 191.154 |
| 40666b3d | 7.593 | 17.305 | 1.540 | 1.674 | 2.336 | 0.394 | 0.181 | 160.657 | 4.721 | 196.403 |
| 91add1b3 | 8.221 | 18.224 | 1.189 | 1.613 | 2.287 | 0.409 | 0.186 | 155.321 | 4.143 | 191.595 |

Median 191.595 seconds. Each had 38 inventory hits, 67 graph inputs,
179 private batches and peak eight slots. Common 1188, L1 228, L2 163
and Checks 41 passed in each run. Reconciled 1528 executed cases with
92 same-run covers. Both widths ran both forbidden-link probes.
One more equivalent naming fixture than S10 matched across widths.
This measures the entire candidate on this host. Cache state, host load
and slot count preclude attributing the change to one optimization.

### Eight checks

1. Performance meets the requested warm median. No stable cold bound.
2. Complexity. Lexical function and branch estimates on the joint
   candidate versus S11 count JS callbacks and C functions plus decisions
   and short circuits. Scheduler 129 to 119, qualification 224 to 223,
   coverage 95 to 97, entry 210 unchanged. PC110 37 to 43 and the two
   harness tests 113 to 123 reflect explicit wait and negative coverage.
   These are approximate source counts, not a compiler CFG measurement.
3. Boundaries. Shared owns host orchestration. PC110 only exercises Core
   through its published clock services. No runtime change.
4. Simplicity. Remove discovery workers, redundant log reads, duplicate
   inferred locks and repeated scans of pending units. Added regression
   code and diagnostics. No overall line reduction claimed.
5. Dependencies. Keep owner prerequisites across widths, real resource
   locks, fresh binaries, independent gates and packaging.
6. Test symmetry. No test removals. Confirmed cache invalidation,
   eight-slot reservation, desktop exclusion and real guest transitions.
7. Efficiency. Each sample used a fresh publication. Reuse only within
   each run for equivalent checks. External input snapshots still guard
   different moments in the publication lifecycle.
8. Consistency. JS, CMake and documentation use the same eight-slot
   ceiling. Preserve source ownership, local INI and private desktops.

Admission 13582ea90e, Shared 8580f9de6b, NXVM e4144097fe, Shared
861695c34b and release e8c2075d0e pushed and verified. All 16 installed
SHA-256 values matched. Archived 32 runs and cleared current. Unrelated
rc232-m0 remains outside this delivery.

### M5 T623 S20 Window retirement fixture import

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S19 P2. |
| Admission And Approval | Owner requested latest SoftPC AB ten-tree refresh. |
| Objective | Verify blocked retirement at the actual worker join. |
| Non-goals | No S6 host ownership, ABI, local INI, CD implementation or Linux changes. |
| Reference Baseline | NXVM 2e591fddaf and SoftPC 7fa3049b6c66235ae9d0da5ccfcf14e0615fc564. |
| Candidate Proposal | Direct owner request after S19. |
| Files And ABI Surface | Shared Lib and KVM test fixtures and manifests, all product receivers. No ABI change. |
| Applicable Rules | NXVM reading set, source policy, execution, coding, architecture and documentation. |
| Verification | Compare ten trees, inspect join and lifecycle assertions, eight-slot isolated Windows full all. |
| Expected Markers | Dual-width KVM window retirement, all four layers and installed hashes. |
| Asset Needs | Existing authorized Windows inputs for host and all DLL profiles. |
| Reporting Requirements | Ownership, probe replacement, time, failures and remote. |
| Stop Conditions | Lost coverage, unsafe release, peer drift or ambiguous ownership. |
| Exit Criteria | Verified import, consumer acceptance and reviewed delivery. |
| Original Owner Request | Import latest SoftPC public ten directories. |
| Similar-Issue Sweep | Audit the Win32 wait, test macro lifetime, scenario driver and all ten directories. |

## S20 closure

P1 1dc4d1a228, Shared b19f8ab1a3 and publication e64d2949c1 pushed
and verified. SoftPC main 7fa3049b6c66235ae9d0da5ccfcf14e0615fc564
matches all ten committed trees and 431 files. Only two test sources and
their manifests changed. No production, license, ABI or S6 changes.

Scenario 24 checks the blocked worker and infinite timeout at the real
Win32 join, releases the worker and waits for successful destruction.
The test macro is scoped to the component include. No elapsed five-second
threshold remains. The desktop driver continues to own the real probe.
Windows full all 268165c4 passed in 196.141 seconds with eight private
slots. Common 1188, L1 228, L2 163, Checks 41. JUnit x86 and x64
retirement took 0.260 and 0.207 seconds versus 5.320 and 5.252 in
91add1b3. Single samples, no suite speedup claim. All 16 hashes matched.
Archived eight runs. Local INI and unrelated rc232-m0 retained. No Linux.
T623 remains open.

### M5 T623 S21 SoftPC Lib test slot refresh

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S20 P4. Owner expressly kept T623 open and corrected the requested number to S21. |
| Admission And Approval | Owner approved the latest ten-tree import, full suite and timing. |
| Objective | Align the Lib layout probe with the actual single-process test budget. |
| Non-goals | No behavior, ABI, user configuration, Linux, media or RunOS task changes. |
| Reference Baseline | NXVM 7ddedddb4d and SoftPC 02c98f1c752b445aa712722322376b80cb409861. |
| Candidate Proposal | Direct owner request after S20. |
| Files And ABI Surface | Shared Lib test registration and manifest, WHP direct atomic include and manifest after d782d575, local budget alignment, Windows delivery and NXVM records. |
| Applicable Rules | NXVM reading set, source policy, execution, architecture, coding and documentation. |
| Verification | Compare five source and test pairs. Time three warm Windows delivery full all runs with eight private slots. |
| Expected Markers | Unchanged selection, real layout selftest, four layers and installed hashes. |
| Asset Needs | Existing authorized Windows fixtures and overlays. |
| Reporting Requirements | Wall times, input equivalence, failures, artifact and remote verification. |
| Stop Conditions | Lost ownership, isolation, test coverage or unsafe publication. |
| Exit Criteria | Reviewed import, full qualification, timing and remote confirmation. |
| Original Owner Request | Import current SoftPC public ten directories unchanged and measure full delivery. |
| Similar-Issue Sweep | Check CTest registration and NXVM scheduling on both widths. |

## S21 closure

P1 6bd76b10d4, import 6a195e6c33, WHP d4bc6422dd, workspace
bab5a2545b and release 7d241f8505 verified on master. SoftPC 02c98f1c
and final aeca4578 match all ten trees and 431 files. Only the Lib test
registration and manifest changed there. The layout probe lost its
two-processor reservation. Timeout, cost, mutation lock, independent
execution and S6 ownership remain intact.

First full d782d575 exposed a missing direct atomic interface include
after d43cdc7432. Updated WHP and its manifest without changing behavior.
Initial budget overflow stopped entry. Td S220 then S221 made local
temp.ini the sole positive MiB authority. No historical archive cleanup
by S21. Governance changed HEAD and 6a081c22 rejected stale receivers.
Preserved those receivers before rebuilding. fc2bfa1c caught a stale
fixed-limit negative. Cleanup contract passed. Preliminary full times
206.479, 188.749 and 185.253 precede S221 and are excluded.

Windows delivery full all, eight private slots, warm caches, seconds.
Each run includes entry compilation, relinks, publication and checks.
Commit and push are separate.

| Receipt | Build | Tests | Wall |
| --- | ---: | ---: | ---: |
| 81b59add | 15.945 | 156.897 | 194.177 |
| b2aa6817 | 16.111 | 153.794 | 187.959 |
| bbaa1210 | 17.699 | 159.328 | 195.586 |

Median 194.177. Same inputs f339d9fc37 and S20 selection c09a2f067.
Common 1188, L1 228, L2 163 and Checks 41 passed each time.
Layout selftest ran in 0.853, 0.805 and 0.819 seconds. All 16 hashes
matched. No speedup attribution. No Linux build. Product INI unchanged.

Quality review covered timing and scheduling, one fewer parser branch,
local ownership, removal of duplicate limits, explicit WHP dependency,
paired parser tests, unchanged coverage and consistent units and naming.
Reviewed packet, queue, baseline and four documentation gates.
Scoped cleanup archived 29 runs and removed 528 spent files after graph
review. No change to other owners' scratch. Automatic review retained
two S21 Git stash backups 3e75596225 and 8c562ce822. T623 remains open.
