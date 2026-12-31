# M5 T622 Windows verification layers

### M5 T622 S1 Four-layer Windows suites

| Field | Required record |
| --- | --- |
| Identifier Mode | New after closed T620 and withdrawn T621. |
| Admission And Approval | Owner approved four independent layers and two delivery suites. |
| Objective | Select and report Common, L1, L2 and Checks with product sets. |
| Non-goals | No Linux, product source or ABI revision. |
| Reference Baseline | e5105398d5 and policy 00b9ceb916. |
| Candidate Proposal | [Windows delivery](../proposals/m5-delivery.md#four-verification-layers). |
| Files And ABI Surface | Shared Windows JS, CMake, test tools, entry guide and refreshed receivers. |
| Applicable Rules | NXVM reading set, execution, architecture, coding and documentation. |
| Verification | Compare inventories, multi-target selection, negative cases and full Windows delivery. |
| Expected Markers | Exact coverage, scoped outputs, independent layer timing and evidence. |
| Asset Needs | Existing local Windows test media. |
| Reporting Requirements | Coverage, exclusions, eight review gates, failures and remote proof. |
| Stop Conditions | Missing obligations, lease conflict or unintended publication. |
| Exit Criteria | Four selections, two suites and full Windows acceptance. |
| Original Owner Request | Remove the middle tier and support any set of EXE and DLL targets. |
| Similar-Issue Sweep | Diagnostic, incremental, staged, profile, package and recovery paths. |

## S1 closure

P1 0dcadc78f2 admitted the owner request under Td S214. Shared P2
f6a670be77 implemented the [entry contract](../../../tools/README.md).
The sole explicit all selector covers the repository within the selected
suite or layer. Omission retains automatic delivery impact. Named products
can be combined. A narrower publication than proven impact fails before
assembly. Small excludes integrations. Full includes them. Per-layer
diagnostics do not publish. No production, ABI or Linux work.

### Independent Windows evidence

Local receipt UUID prefixes identify development probes. The four
diagnostics matched the e5105398d5 graph, case and group multiset
(normalize only the public graph profile). Seconds include preparation.
These independent runs used different cache states and cannot be summed
to predict a combined run.

| Diagnostic | Receipt prefix | Passed | Seconds |
| --- | --- | ---: | ---: |
| Common | d77e9479 | 1202 | 94.004 |
| L1 | 3e6801f6 | 226 | 47.038 |
| L2 | 8fb1fd0b | 142 | 178.085 |
| Checks | 6b92b43f | 41 | 66.750 |
| L1 dll-5160 | eb8d2fc1 | 4 | 31.711 |
| L2 exe-nxvm dll-raidenii | ce0e4dae | 4 | 29.233 |
| Small exe-nxvm | 462e6bc9 | 2 | 19.210 |
| Small dll-nes | be9f006b | 88 | 34.983 |
| Full dll-nes | 9ac686ae | 124 | 28.445 |

Also passed combined L1 for the host, 5160 and NES (a2e99288).
Rejected the retired depth (379b7698), mixed all and names (5036653e)
and NES-only delivery of shared tool changes (e96ee9fd).

### Delivery

Windows full all published both EXEs and fourteen DLLs under
run-6b22a473-6c4f-42ce-956e-1ddd77042306. Initial run
run-49672558-9ce0-4788-ae67-6ad60211cb2d stopped after 207.400 seconds.
The native console check for runos.guest-sp2 reported Win32 6 and
exit 1. The cause remains unproven. Unchanged publication and budget,
fresh specialized checks and validated prior receipts on continuation
run-c191c163-eaf5-4d7c-9273-83cb0a7350bd. SP2 reran successfully in 17.53 seconds.
Continuation took 132.678 seconds. Total entry time was 340.078 seconds,
excluding investigation and Git. Final 185 batches reconciled 1611
registrations including 83 equivalent obligations. All 1411 unit, 163
integration and 37 check registrations passed. Separate x86 and x64
specialized audits passed. Review run-73049e62-931b-40c4-9f8e-87eb046493d0
bound tree 51fb87573e30fe0da9d5613cc271028a7cf7b771. Shared P3 f8dcc3fc00
matched remote master. Verified 16 installed digests and version 0.5.620.7.
Both CMOS files and the NES snapshot retained their original hashes.
Archived 19 runs, cleared current and preserved the pre-existing rc232-m0.

### Eight quality checks

1. Performance. Measured interval unions independently of summed work.
2. Complexity. Selection uses existing group and receiver identities.
3. Boundaries. The reporter observes scheduler tasks without owning execution.
4. Simplicity. Removed the middle selection and duplicate output filtering.
5. Dependencies. Public components and runtime code stayed unchanged.
6. Test symmetry. Added selector, timing, scope and change-impact cases.
7. Efficiency. Kept parallel widths, resource leases and verified continuation.
8. Consistency. Both suite entries use the same names and reporting format.

P4 closes S1 and T622 after documentation verification.
