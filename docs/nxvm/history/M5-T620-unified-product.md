# T620 Unified frontend and IBM PC component ownership

## S1 closure

The owner confirmed four layers and ten shared packages. Baseline 44fefec316.
Admission 0528af0bca, refinement f7b69795fa, unmodified receiver renames
51149f6f56, f0770ba054 and 4e048bdf28. Integrated delivery by owner
83e16f548f, a911dca695, 26d7283578, 2ceeccf985 and df0fa2ef50.
Each push was checked against master. Shared owns the frontend and D,
NXVM owns the five PC modules and their graph, MyNES, MyRaidenII and
RunOS own their respective backends. No sibling or Linux builds.

ABI v2 borrows host product services synchronously. Deploy both EXEs and
matching modules together for this cutover. Later private DLL changes can
reuse installed compatible hosts. Profiles keep their existing task IDs.
The literal backend filename drops my. The owner INI stayed byte-identical.
The five PC backends use the optional machine assembly. RunOS consumes
hardware and IBM PC hotkeys independently. No edits to A or B src/test.

### Evidence

- Fixed a nested target rename and the RunOS callback layout before
  qualification. Kept the monitor offset assertion.
- First full run bd9691a8 failed the automation gate on an inherited
  CMake prefix. Renamed helpers and callers, updated the manifest and
  reran the gate and preflight. Run 8913cc86 passed in 308.906 s.
  Its Git review exposed receiver retry evidence colliding with pending
  push state. Separated the fields, tested retry isolation, then reran full.
- run-96d38f9e-391c-453b-ae4a-5fa415784b10 Windows Large passed in
  233.729 s before Git delivery, including build 18.571 s and verification
  phase 194.596 s. Matched all 1631 identities to 1547 executions plus
  84 equivalence records in 192 groups. All 171 integrations retained.
  The merged package runs five combined checks per width for types,
  ownership, source and test manifests and corpus. All four former PC
  composition cases remain on each width. Twenty installed hashes matched
  the receipt and the Git tree. Reviewed exact NUL-delimited path digests
  for large moves and checked staged trees and push results.
- A redirected stdin exit probe timed out on six interactive PC launches.
  With the repository native Console fixture all six displayed the NXVM
  version, copyright, build time and correct machine once, then exited
  normally. Default x86/x64, 5160 and 5170 x64, PC110 x64 and WHP.
  Piped input is not proven equivalent to native console events.
- run-5932b5b3-faf7-4360-9e87-a8b3070461dd exercised private Raiden II
  x86/x64 in 50.182 s, 30 cases including two integrations. No host relink.
  Verified two DLLs with the real publisher in a temporary directory.
  All 20 installed digests and timestamps stayed unchanged. Archived 23
  receipts, current empty. Cleanup reported only pre-existing rc232-m0
  outside the current workspace. Preserved it.

### Eight review gates

1. Performance. Product identity is assembled once per launch. No change
   to guest execution algorithms or claimed guest speedup.
2. Complexity. Six PC startup functions scored 39 to 35 by manual branch
   counting, peak 10. Removed local banner sizing and failure paths.
3. Boundaries. The EXE owns branding, settings and module loading. DLLs
   own machine labels, bindings and policy. A retains Session rendering.
4. Reduction. D plus former PC assembly and entry header changed from
   184 production C/H files and 30235 lines to 183 and 30218.
5. Direction. Hardware has no Machine dependency. Runtime and media do
   not depend on the optional backend. Checked corpus negatives and maps.
6. Test ownership. D tests retained 319 C/H files, 72238 to 72250 lines.
   Native launch and loader fixtures cover identity, width and error paths.
7. Efficiency. Qualified together, then measured a private receiver pair
   against installed hosts. No per-machine host rebuild required.
8. Consistency. Ten symmetric shared roots, exe-nxvm and eight dll roots.
   Target and symbol checks follow owners. ABI and machine labels are
   independent of task profile names.

## S1 brief

### M5 T620 S1 Unified NXVM product and backend layout

| Field | Required record |
| --- | --- |
| Identifier Mode | New T after T619. |
| Admission And Approval | Owner approved T620 at 44fefec316, parallel agents and complete Windows Large. |
| Objective | Align src/test, targets and images. Centralize identity and frontend policy. Owner confirmed ten components after P1. Rename D to ibmpc-hardware and ibmpc-machine, absorb PC composition as an optional backend, preserve ibmpc-product. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | 44fefec316 with T619 independent delivery. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared EXE, ABI, tools and gates. NXVM Machine and PC DLLs, MyNES, MyRaidenII and RunOS DLLs and matching tests. Prefer unchanged B. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S1. |
| Original Owner Request | Reorganize exe-nxvm and eight dll components, remove my from outputs, unify Banner and retain private DLL delivery. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## Owner reopen

At owner direction T621 was withdrawn after admission only (b8a57c33d7). Reopen T620 with fresh S numbers. Keep the explicitly specified ABI identifier 0.5.621.1.1 independent of task allocation.

- S2 Pair file allocation and retirement across native tests and DLLs.
- S3 Guard host ABI layout, services and coherent release delivery.
- S4 Anchor INI paths and bound exceptional teardown.
- S5 Audit costs and deliver all Windows images.

## S2 closure

P2-P6 through d6339d2ee3. Reviewed all seven module reads and nine release sites including failure paths. Native firmware tools remain local. Cross-image free was a contract risk, no crash attributed. x64 focused build, host config and real loader fixture 2/2, component header and ownership gates passed. Both widths and final imports remain S5 obligations.

Eight checks. One call per release with zero payload copies. No new product branches. Storage retirement belongs to the allocator. One implementation replaces nine inline frees. The final image selects host import or native provider. Loader and PE tests cover the contract. Focused builds reuse the cache. Names and signatures are identical for both providers.

## S2 brief

### M5 T620 S2 Pair file allocation and retirement across native tests and DLLs

| Field | Required record |
| --- | --- |
| Identifier Mode | Owner-Reopen after S1. T621 withdrawn before implementation. |
| Admission And Approval | Owner approved four follow-ups at f33b76b702, reopened T620 after b8a57c33d7 and specified ABI 0.5.621.1.1. |
| Objective | Pair file allocation and retirement across native tests and DLLs. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | f33b76b702 unified frontend plus prior stages. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared EXE, ABI, tools and gates. NXVM Machine and PC DLLs, MyNES, MyRaidenII and RunOS DLLs and matching tests. Freeze A and B src/test. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S5. |
| Original Owner Request | Reopen T620 for file ownership, ABI delivery, paths and lifecycle, Windows Large and remote checks. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S3 closure

P1-P3 through 5fb0cafe0a. Owner selected ABI 0.5.621.1.1 independent of the reopened task number. The owner authorized a single Shared image P for this incompatible release and subsequently retired the 32-bit 5160, 5170, OB300 and PC110 receivers. This overrides the old EXECUTION matrix for this delivery. Include the four deletions alongside two hosts and fourteen modules. OB300 and PC110 retain WHP. No change to ordinary private updates.

Both Windows widths passed host.config and the loader including wrong revision suffix, previous size and no query. Both x64 real images passed candidate inspection. Publication, impact and isolated Git handoff tests passed including mixed rejection, complete and private pushes. x86 graph contains none of the four candidate targets. The previous three-field version gate rejected the new declaration before correction.

Eight checks. Fixed bounded comparison once per launch. No guest-loop branches. Descriptor owns identity. One version source. No frontend product map. Loader and publication fixtures cover both sides. Index checks run only for image commits. Both widths assert layout and use the same release tag. Image scans complement the live descriptor check, they cannot establish ABI semantics alone.

## S3 brief

### M5 T620 S3 Guard host ABI layout, services and coherent release delivery

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T620 S2. |
| Admission And Approval | Owner approved four follow-ups at f33b76b702, reopened T620 after b8a57c33d7 and specified ABI 0.5.621.1.1. |
| Objective | Guard host ABI layout, services and coherent release delivery. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | f33b76b702 unified frontend plus prior stages. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared EXE, ABI, tools and gates. NXVM Machine and PC DLLs, MyNES, MyRaidenII and RunOS DLLs and matching tests. Freeze A and B src/test. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S5. |
| Original Owner Request | Reopen T620 for file ownership, ABI delivery, paths and lifecycle, Windows Large and remote checks. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S4 closure

P1-P4 through ee57265fd0. Drive-relative media names previously escaped the INI anchor or were prefixed as ordinary filenames. PC, NES and RaidenII reject them before I/O, including bare drives. RunOS already rejected these names. Relative, drive-rooted and UNC checks retained. Corrected a test variable collision before three x64 focused test passes. RunOS WHP and software test builds passed. Failed joins and failed destroy retries retain borrowed state to process exit without prompting. Exceptional join failure reviewed statically, not injected.

Eight checks. Constant-time path guard. No guest-loop branch changes. Resource checks remain with the consuming product. Reused the base resolver. No changes in frozen directories. Matching path regressions and manifests. Three focused executables before Large. Consistent invalid argument handling with existing product diagnostics and return conventions.

## S4 brief

### M5 T620 S4 Anchor INI paths and bound exceptional teardown

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T620 S3. |
| Admission And Approval | Owner approved four follow-ups at f33b76b702, reopened T620 after b8a57c33d7 and specified ABI 0.5.621.1.1. |
| Objective | Anchor INI paths and bound exceptional teardown. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | f33b76b702 unified frontend plus prior stages. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared EXE, ABI, tools and gates. NXVM Machine and PC DLLs, MyNES, MyRaidenII and RunOS DLLs and matching tests. Freeze A and B src/test. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S5. |
| Original Owner Request | Reopen T620 for file ownership, ABI delivery, paths and lifecycle, Windows Large and remote checks. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S5 closure

Owner exceptions. Direct EXECUTION update under T620, without Td. One Shared release P including all replacement images and the four withdrawn files. Frozen A/B production and test trees and the installed user INI match f33b76b702. No Linux builds.

The first PE gate missed the exe_nxvm import prefix. The next x86 automation gate mistook two unit owners for products. A stale publication was rejected after the HEAD changed. Matched all sixteen pending hashes before restoring only those generated images. P1-P3 through f86ca0f63e corrected these inputs and aligned the matrix. Windows Large run-8ed43711-1de4-429d-a310-67c4a5ba1b2f passed in 193.874 s including 12.650 s cached build, 0.441 s deployment and 164.269 s testing. Reconciled all 1611 selections against 185 batches including 84 covered entries. 1411 units, 163 integrations and 37 checks. Two hosts export 273 services each. Fourteen modules each export one query. P4 9fa98002ec matched the reviewed tree and remote. Review took 5.709 s and commit with push 14.663 s.

P5-P6 through 4ae53be00e removed historical release blacklists and redundant exclusions at owner request. No production changes after Large. Reran automation, application, publication and impact on both widths (8/8), both selected target checks and the installed image matrix. Private My5160 run-a463655a-4e4c-45b8-9293-fd823456ef43 selected only 516064.dll and passed two units and four integrations in 79.031 s. No host relink. Temporary deployment verified. All installed digests and times unchanged. Ten receipts archived. Current cleared. Preserved unrelated pre-existing rc232-m0, reported by the cleanup tool.

Eight checks. Private updates avoid unrelated links. One positive receiver matrix replaces historical exclusions. Host and guest ownership remain separate. Final gate cleanup removes 47 net lines. Both link widths verified. The two x86 machine unit groups still run without retired images. Aggregate and private timings above cover different scopes. Consistent version and naming verified. No forced join failure experiment. T620 closed.

## S5 brief

### M5 T620 S5 Audit costs and deliver all Windows images

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T620 S4. |
| Admission And Approval | Owner approved four follow-ups at f33b76b702, reopened T620 after b8a57c33d7 and specified ABI 0.5.621.1.1. |
| Objective | Audit costs and deliver all Windows images. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | f33b76b702 unified frontend plus prior stages. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared EXE, ABI, tools and gates. NXVM Machine and PC DLLs, MyNES, MyRaidenII and RunOS DLLs and matching tests. Freeze A and B src/test. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S5. |
| Original Owner Request | Reopen T620 for file ownership, ABI delivery, paths and lifecycle, Windows Large and remote checks. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S6 closure

The owner selected default64.dll for both the repository and the local
installation, replacing the local RunOS selection. P1 bc24b362d4 and P2
b214b8420f recorded scope. P3 838b68bce0, P4 1f192ee51b, P5 857aa0f427,
P6 ebe98beefb and P7 1a5c8a318d updated Shared and the four product owners.
Under the T620 rule and atomic publication exceptions, P8 a9d2c5dcb6
published both EXEs, 14 DLLs and nxvm.ini together and retired three old
DLL names. Confirmed remote master and matching INI. Default uses the
Win3.1 overlay. Media remain external. No Linux build.

Windows Large run-92cf96cb-811f-49e9-bd67-7c02c64663e4 passed in
254.16 s (build 55.872 s, tests 179.365 s). Reconciled 185 owners
against 1,411 unit, 163 integration and 37 check selections including
84 covered entries. Verified all 16 published digests and reviewed tree
5060a93991c4a2f8a5a7dd96a7701bf6663eb67d. Each of 14 DLLs rejected
its own distinct invalid key with status 2 in a document containing
all eight invalid sections. An isolated Default x64 copy with media
paths resolved and console control enabled showed the expected banner,
reached Monitor and exited. This probe did not boot all guest images.
Archived five evidence runs and cleared current. Left pre-existing
rc232-m0 untouched.

Eight-point review. Section selection scans startup settings only.
Nonmatching sections skip further dispatch. The host owns common and
each backend owns its family. No host catalog or repeated frontend
parser. A/B trees and ABI 0.5.621.1.1 stayed fixed. Loader and product
fixtures follow their readers. Both widths shared one qualification.
Default uses one section across default32.dll, default64.dll and
defaultwhp.dll with unchanged host names.

## S6 brief

### M5 T620 S6 Common frontend settings and independent backend sections

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T620 S5. |
| Admission And Approval | Owner refined bc24b362d4 to enable one named section per backend family. |
| Objective | Rename the frontend INI section to [common] across parsing, generation and testing. Use active backend sections with one literal DLL selector. |
| Non-goals | Preserve local values unless specifically approved. No Linux builds or A/B changes. |
| Reference Baseline | b75b895b9b with user-edited assets/nxvm.ini. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared EXE, unchanged ABI, tools and gates. NXVM Machine and PC DLLs, MyNES, MyRaidenII and RunOS DLLs and matching tests. Freeze A and B src/test. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S6. |
| Original Owner Request | Only change backend to switch machines. Keep [common] and all eight backend sections active. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S7 closure

S7 corrects the S6 publication. The owner selected 0.5.620.6 without
a P suffix. P1–P6 corrected version gates and startup. P7–P11 removed
display from the common keys and launch ABI. P12–P13 applied the final
one-line gap. Per owner approval the T620 rule update and coordinated
release used one shared image commit P14 3b9dc79dd5 after review of
f19cd723fe3002120cacc47b3b43a2144f01e961. Remote master verified.

Earlier attempts exposed a five-field CMake guard, an occupied DLL
(publication rolled back), an illegal RunOS test include and a stale
Machine manifest. Corrected each before final Windows Large
run-5781f060-b219-4f83-a79a-bb7771faecfa. Passed in 212.277 s including
15.233 s build and 177.572 s tests. Reconciled 185 owners and 83 covered
entries to 1,411 unit, 163 integration and 37 checks. All 16 installed
SHA-256 values and version tags matched. Verified the Default x64 console
in isolation with control enabled. Machine and hint started two rows
apart. No automatic help page. Explicit help showed commands and hotkeys.
Both widths passed exact loader output. No Linux builds. Archived 14 runs,
cleared current and preserved existing rc232-m0.

Eight-point review. Removed startup help formatting and display parsing.
Two boolean options use one parser. Host owns the hint and prompt policy.
Removed redundant display fields and configuration rejection branches.
Kept A/B unchanged and verified launch layout, service exports and imports.
Updated loader, parser, product fixtures and both Machine manifests.
Qualified both widths together. The release, INI examples and UI rules
agree on Console by default, automatic graphics and explicit fullscreen.
Use the complete published set together. Intermediate local candidates
predating the request layout change are not compatible.

## S7 brief

### M5 T620 S7 Correct S6 release numbering

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T620 S6. |
| Admission And Approval | Owner requires 0.5.620.6, excluding P. |
| Objective | Correct the issued S6 version to 0.5.620.6 across hosts, backends and verification. |
| Non-goals | Preserve local values unless specifically approved. No Linux builds or A/B changes. |
| Reference Baseline | c3f946bfa2. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared ABI tag, release checks and rule, RunOS native expectation, all Windows images. Separate the EXE startup hint from Current Machine by one blank line. Remove display from the launch request and rebuild every receiver. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Record the S6 correction and version checks. |
| Stop Conditions | Mixed versions, conflicting work or weakened obligations. |
| Exit Criteria | Windows Large, all 16 image versions and digests, eight-point review and remote verification. |
| Original Owner Request | Use the S6 version 0.5.620.6 without P. Print the help hint directly under Current Machine instead of the full help page. Limit [common] to backend, console_control and initial_full_screen. |
| Similar-Issue Sweep | Check CMake, JS, RunOS and all Windows receivers. |

## S8 closure

The owner specified 0.5.620.7 for the S7 release and moved machine
files beside the EXEs. S8 is the corrective record after closed S7.
P1 564b0650f9 admitted the work. P2 95bf2b0c0f, P3 186bddd8b9,
P4 bbaba10cc6 and P5 7edcde1402 updated the tag, CMOS paths, tests,
instructions and owner moves. The tracked NES snapshot retained its
Git blob. Both released NES hosts loaded isolated copies with the
configured ROM and reported Machine loaded and paused. Verified
unchanged hashes for nes.snapshot, pc110.cmos and ob300.cmos.
CMOS stays untracked. PC110 WHP retains separate pc110whp.cmos.

Windows Large run-fb7b267e-9660-413d-aa26-57e5e768987f built and
published. RunOS guest reset took 1109 ms against the 1000 ms limit.
Continuation without the original baseline variable was rejected.
With that variable restored run-b5f32aa9-900e-4db7-894a-73c5b5d978d2
passed the same test and completed coverage on unchanged binaries.
No timing relaxation or claim of a permanent latency fix. Reconciled
185 owners including 84 covered entries against 1411 unit, 163 integration
and 37 checks. All 16 versions and digests verified. P6 4d26bc9e5f
published all images together per the T620 exception. Remote checked.
Archived seven runs and cleared current, preserving rc232-m0. No Linux.

Eight checks. Literal paths add no runtime work or branches. CMOS policy
stays with each DLL. Removed nested staging and retained explicit NES
filenames. Frozen A/B unchanged. Both PC110 profiles check persistence
and sibling isolation. Reused the existing desktop and snapshot tests.
Host, DLL and asset naming now match the selected release and files.

## S8 brief

### M5 T620 S8 Correct S7 identity and flat state paths

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after T620 S7. |
| Admission And Approval | Owner requires 0.5.620.7 and moved the local CMOS files and tracked snapshot into assets. |
| Objective | Correct the S7 version and follow the new state paths. |
| Non-goals | Preserve local values unless specifically approved. No Linux builds or A/B changes. |
| Reference Baseline | 09342b0822. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared tag and gates, PC110 and OB300 CMOS, NES snapshot, docs and integration tests. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Record the S7 correction and version checks. |
| Stop Conditions | Mixed versions, conflicting work or weakened obligations. |
| Exit Criteria | Windows Large, all 16 image versions and digests, eight-point review and remote verification. |
| Original Owner Request | Use 0.5.620.7 and align DLLs with flat assets. |
| Similar-Issue Sweep | Check CMake, JS, RunOS and all Windows receivers. |
