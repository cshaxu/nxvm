# T619 Independent Windows delivery

- S1 Freeze ABI and ownership, include owner asset edits
- S2 Remove cross-App packet restrictions
- S3 Decouple DLL import libraries from host linkage
- S4 Verify and reuse installed hosts for scoped integration
- S5 Select actual consumers and exclude assets from scope
- S6 Exercise eight independent Windows deliveries
- S7 Qualify integrated Windows release and close

## S1 closure

Verified both PE maps, imports from all eighteen DLLs and ABI v1. Owner changes 739a981e05, 2568ad263a and aa54df8834 retained the selected backend and disk. An isolated comparison reproduced silent exit 1 with floppy_disk0 on a zero-drive machine. Disabling that pair avoided immediate exit. S4 will add host diagnostics. No frozen source change.

## S1 brief

### M5 T619 S1 Freeze ABI and ownership, include owner asset edits

| Field | Required record |
| --- | --- |
| Identifier Mode | New T after T618. |
| Admission And Approval | Owner approved the seven-stage independent delivery plan, excluding assets from test scope and including the five pending asset edits. |
| Objective | Freeze ABI and ownership, include owner asset edits. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | d7d3ceb23d plus preceding T619 deliveries. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM records, Shared tools, rules, tests and CMake. Shared INI and NXVM and MyRaidenII asset notes. Freeze A and ABI v1. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Inspect maps, PE and owner edits. Documentation gates and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S7. |
| Original Owner Request | Independent App delivery, resource isolation and intact coverage. Preserve unrelated work. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S2 closure

b1a33495e4 removed task-heading selection and specific grants. Mixed coverage, Small and Medium selection, rejected historical restricted receipts and impact fixtures passed. Existing scheduler leases and full RunOS guest requirements remain. No edits to the parallel task.

## S2 brief

### M5 T619 S2 Remove cross-App packet restrictions

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T619 S1. |
| Admission And Approval | Owner approved the seven-stage independent delivery plan, excluding assets from test scope and including the five pending asset edits. |
| Objective | Remove cross-App packet restrictions. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | d7d3ceb23d plus preceding T619 deliveries. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM records, Shared tools, rules, tests and CMake. Freeze A and ABI v1. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Mixed and scoped coverage, old receipt rejection. Documentation gates and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S7. |
| Original Owner Request | Independent App delivery, resource isolation and intact coverage. Preserve unrelated work. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S3 closure

71ff2606b0 generated import libraries directly from services.def on both supported Windows MinGW toolchains. Initial adjacent assembler lookup failed. The compiler now locates each tool. MyNES both widths built and passed PE, map, query and stamp checks without a frontend link edge. Non-MinGW fallback retains native import generation.

## S3 brief

### M5 T619 S3 Decouple DLL import libraries from host linkage

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T619 S2. |
| Admission And Approval | Owner approved the seven-stage independent delivery plan, excluding assets from test scope and including the five pending asset edits. |
| Objective | Decouple DLL import libraries from host linkage. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | d7d3ceb23d plus preceding T619 deliveries. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM records, Shared tools, rules, tests and CMake. Freeze A and ABI v1. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check DLL-only graphs, exports and widths. Documentation gates and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S7. |
| Original Owner Request | Independent App delivery, resource isolation and intact coverage. Preserve unrelated work. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S4 closure

f63091991c through a6a2b14a31 select installed hosts for private graphs, check the committed image and PE, and report startup failures without changing ABI. Owner subsequently selected nxvm32.dll. Both widths passed host.config and loader. Real isolated MyOB300 rejected floppy_disk0, orphan mode, invalid memory and unknown key with names. Opposite-width DLL reported Win32 193. Redirected exits did not wait. Standalone console dismissal was not manually exercised. Private graph runs and release integration follow.

## S4 brief

### M5 T619 S4 Verify and reuse installed hosts for scoped integration and report launch errors

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T619 S3. |
| Admission And Approval | Owner approved the seven-stage independent delivery plan, excluding assets from test scope and including the five pending asset edits. |
| Objective | Verify and reuse installed hosts for scoped integration and report launch errors. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | d7d3ceb23d plus preceding T619 deliveries. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM records, Shared tools, rules, tests and CMake. Host startup and PC launch diagnostics as requested by the owner. Freeze A and ABI v1. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Match installed PE and reject missing or modified hosts. Documentation gates and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S7. |
| Original Owner Request | Independent App delivery, resource isolation and intact coverage. Preserve unrelated work. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S5 closure

fed9b117f0 passed impact, application and handoff fixtures. Verified asset-only and mixed selection, test-only publication exclusion, shared desktop pair, private profile build files, changed PE rejection and timestamp-only interference. Shared source or untrusted ancestry still expands coverage. Single-App test and delivery graphs select only that App.

## S5 brief

### M5 T619 S5 Select actual consumers and exclude assets from scope

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T619 S4. |
| Admission And Approval | Owner approved the seven-stage independent delivery plan, excluding assets from test scope and including the five pending asset edits. |
| Objective | Select actual consumers and exclude assets from scope. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | d7d3ceb23d plus preceding T619 deliveries. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM records, Shared tools, rules, tests and CMake. Freeze A and ABI v1. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Exercise asset, private and shared selection. Documentation gates and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S7. |
| Original Owner Request | Independent App delivery, resource isolation and intact coverage. Preserve unrelated work. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S6 closure

Eight Windows app full tests used installed hosts without relinking them. Selected/integration counts and elapsed seconds were MyNES 124/36 54.027, MyRaidenII 30/2 28.145, My5160 8/4 67.703, My5170 18/6 60.822, NXVM 128/56 85.662, RunOS 32/22 58.255, MyOB300 5/1 127.694 and MyPC110 41/21 175.024. Initial NXVM failure exposed a missing host argument at registration. Registering the frontend first and avoiding hidden console waits restored the identity test. All 20 installed hashes and timestamps stayed unchanged. Published and verified each owner's receipt separately against temporary copies, covering 18 DLLs without altering any sibling receiver. Formal release and new host error marker tests belong to S7.

## S6 brief

### M5 T619 S6 Exercise eight independent Windows deliveries

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after T619 S5. |
| Admission And Approval | Owner approved the seven-stage independent delivery plan, excluding assets from test scope and including the five pending asset edits. |
| Objective | Exercise eight independent Windows deliveries. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | d7d3ceb23d plus preceding T619 deliveries. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM records, Shared tools, rules, tests and CMake. Freeze A and ABI v1. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Run each App and compare protected receivers. Documentation gates and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S7. |
| Original Owner Request | Independent App delivery, resource isolation and intact coverage. Preserve unrelated work. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |
