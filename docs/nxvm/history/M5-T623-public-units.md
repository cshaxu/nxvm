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
