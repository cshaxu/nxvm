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
