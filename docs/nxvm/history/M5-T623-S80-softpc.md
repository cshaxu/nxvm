# M5 T623 S80 SoftPC package refresh

## Admission

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S79](../history/M5-T623-S79-reliability.md) on 658a57c1c8. |
| Admission And Approval | Owner requested the latest twelve public directories and consumer adaptation, then full repository delivery. |
| Original Owner Request | Import the SoftPC packages unchanged and adapt NXVM, and qualify all products while preserving the active RunOS work. |
| Objective | Bring in the first-paint repair and provider-owned test gates. Preserve the x64 host diagnostic binding without changing registered test inputs. |
| Non-goals | No sibling writes, App source changes or interruption of RunOS T48. |
| Reference Baseline | SoftPC main 6b9567d7ebecfa8709d0325b5b0708b6195aa616, twelve trees unchanged from 2ed0fa96. |
| Candidate Proposal | Import the six source and test pairs byte for byte. Keep host toolchain policy outside them. |
| Files And ABI Surface | Shared owns the twelve trees and registration logic. NXVM owns the pin. Each product owns its published artifacts. No ABI change. |
| Applicable Rules | [Guide](../README.md), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Compare tree contents and manifests, check the Windows aggregate and standalone host graphs and new gates. Full Windows delivery required before closure. |
| Expected Markers | Exact upstream contents, MinGW diagnostic wrapper only on the x64 configuration test, intact registration checks. |
| Asset Needs | Existing toolchains. No guest disks for focused checks. |
| Reporting Requirements | Report identities, scope, verification and delivery status. |
| Stop Conditions | Conflicting edits, source mismatch or loss of test coverage. |
| Exit Criteria | Qualified full delivery and recorded review before closing S80. |
| Similar Issue Sweep | Check standalone, aggregate and shared test registrations for late link options. |

## Delivery and review

SoftPC main 6b9567d7ebecfa8709d0325b5b0708b6195aa616 supplied 485
files. All 473 manifest entries matched. Eleven of twelve trees changed
relative to 658a57c1c8. The ibmpc-product source tree was already equal.
No sibling writes or cross-repository dependencies.

1. Full Windows qualification 9ea38abb-30c7-4bd3-bff4-dd8dbd013966
   passed 1568/1568 in 188.286 s before Git handoffs. S79 ran 1553
   checks in 184.689 s. Inventory and load differ, so no speed claim.
2. Manual C count for the sole production change, lib_window_win32_paint,
   stays 14 to 14 (seven ifs, one loop, five short circuits plus entry).
   No new paint state or timer. The host header rule admits two exact
   provider headers for one test. The build rule accepts one exact fixture
   include at the two declared B consumers.
3. Lib owns black fill when no valid surface exists or the paint callback
   declines. The DC clips the invalid region. A failed fill returns failure.
   Provider objects own the probes, including the independent input target.
4. Production C +4/-4, test C and headers +2331/-2079. Test support and
   checks grew with the shared migration. No second renderer or ABI change.
5. The x64 MinGW binding uses the config object's usage requirements with a
   receiver condition. All three graph families showed one binding on the
   config test only and none on x86. The standalone consumers still traverse
   the Emulator probe. No new production dependency.
6. Both Win32 host paint fixtures and host configuration tests passed targeted
   checks on both widths. The final run used no resume. Compared to S79 the
   scheduled inventory gained 16 symbols/contracts and one WHP population
   check (cc036d0b45). Two Soft launch checks retired earlier (3b951182cc).
7. Eight slots, cached build 14.213 s, discovery 1.521 s, publication 0.446 s,
   tests 161.876 s. Foundation 25, L0 272, L1 868, L2 224, L3 162,
   repository gates 17. No Linux build. S80 private diagnostic trees removed.
   Global scratch cleanup deferred to protect active T48 files and receipts.
8. Aggregate, public suite and standalone Windows graphs retain the same
   provider ownership and unchanged package bytes. No independent NTVDM64
   delivery or manual guest screenshot claim.

## Failure history

- 0d36b93e stopped before publication at 59.663 s of build. In an isolated
  consumer the provider object was checked as a local test. P4 registers it
  in a separate directory after compiler detection. Both B graphs configured
  and compiled the object on x86 and x64.
- 14f799c5 published b9d71418 but failed repository.component-headers and
  repository.shared-boundaries. P5 removed three stale function bindings,
  recognized Lib's test interfaces and the Emulator fixture script. These
  gates are outside the allowed resume set. Both passed in the final run.
- 29ecf771 stopped at preflight because P5 changed HEAD. Verified and stashed
  only the 16 earlier candidate images. The new full delivery supersedes them.
  Removed only this temporary stash after verifying both sets of hashes.

## Handoff

Admission cef345863b, import 1f94f22cb3, pin 922086decd, standalone
3607dedd06, repository gates 9956d8f80c. Publication dc896c93 installed
sixteen images. Reviewed, pushed and verified NXVM 13f8435bd9 (11),
MyNES a07f6b2d73 (2), MyRaidenII 6a3fe5cf26 (2) and runos a779fc5dee (1).
S80 closed. T623 remains open.
