# M5 T623 S84 Host provider contracts

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S83 and Td S230 at d9a8c1286b. |
| Admission And Approval | Owner approved import, full delivery, commits and ordinary pushes to master. |
| Original Owner Request | Import again and pass the whole repository suite. |
| Objective | Match all twelve AB trees to SoftPC bc1f0c3e2e704ba2c04e97d4c7d1136089a43814. |
| Non-goals | No sibling writes, other session changes, Linux builds or new runtime behavior. |
| Reference Baseline | S83 on d354397c, 1560 checks. |
| Candidate Proposal | P1 admission, Shared import, NXVM pin, adapt affected consumers as needed, publish by owner and record audit. |
| Files And ABI Surface | Host build contracts, Lib test support, manifests, pin, releases and records. No ABI change. |
| Applicable Rules | [Guide](../README.md), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md). |
| Verification | Windows full all, both widths, independent and assembled host checks, manifests and remote identity. |
| Expected Markers | Matching trees and complete passing selection. |
| Asset Needs | Existing Windows qualification inputs. |
| Reporting Requirements | Eight checks, timings, artifacts, cleanup and commit identities. |
| Stop Conditions | Conflicting ownership, missing evidence or failed checks block closure. |
| Exit Criteria | Verified publication, remote and clean handoff. T623 stays open. |
| Similar Issue Sweep | Direct and exported links, fixtures and outer consumers. |

## Delivery review

1. Full Windows all run-0ae8326e-46ec-4840-8f01-0a7ae152dd02 passed
   1560/1560 with 189 JUnit reports. Selection bytes match S83.
   Foundation 25, L0 270, L1 856, L2 210, L3 182, gates 17.
2. No C changes. The host unit verifier now iterates owners, checks
   exports separately and compares sorted links per owner. Lib checks
   declared providers for direct and exported edges including LINK_ONLY.
3. Production owns provider facts. Tests own fixture links and reject
   unexpected exports. All twelve source and test trees matched upstream
   and 487 manifest entries matched their SHA-256 values.
4. Seven changed files (+58/-18) including three manifests. No local
   wrapper, duplicate provider list or consumer patch was necessary.
5. Config links the production target. Presentation compiles the product
   implementation and derives its permitted links from that owner.
6. Standalone host test configuration and generation passed for both
   widths. The full run supplied assembled execution and integration.
7. Eight slots, build 54.631 s, publication 0.430 s, tests 195.900 s,
   total 264.418 s versus S83 210.400 s. Both widths reconfigured.
   No causal timing claim. GCC reported serial LTRANS and lack of
   LTRANS cache locking. No additional parallel build was started.
8. No runtime, ABI or platform split changed. Removed the temporary
   host configuration graphs. Retained managed caches, receipts and
   independent T48 work.

## Handoff

Admission eda6f21b87, import bdb367e012, pin 34474619f8.
Publication run-8848dd05-169c-4b26-b097-6bff989134ae matched all 16
installed digests. NXVM 700df0920b, MyNES 320c87869f, MyRaidenII
746c23084b and RunOS cd048f30d7 reached remote master.
S84 closed. T623 stays open.
