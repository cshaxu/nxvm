# M5 T623 S81 Package-owned checks

## Admission

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S80](../history/M5-T623-S80-softpc.md) on e89b2de8c2. |
| Admission And Approval | Owner approved the proposed S81 import, adaptation and full delivery in this session. |
| Original Owner Request | Adopt the twelve SoftPC AB trees unchanged and remove redundant NXVM x64 and probe adapters. |
| Objective | Let each package enforce its contracts. Keep NXVM composition and CD registration checks. |
| Non-goals | No sibling writes, Linux build, guest changes or interference with T48. |
| Reference Baseline | SoftPC main da4f837b3e76772c54a4ee2214f6acc57675754c. |
| Candidate Proposal | Import the six pairs. Separate configured selections from script policy inputs. |
| Files And ABI Surface | Shared owns packages and repository gates. NXVM owns pin and preflight. Preserve the backend ABI and publish by owner. |
| Applicable Rules | [Guide](../README.md), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md), [source policy](../etc/operations/policy/source-policy.md). |
| Verification | Tree and manifest equality, independent and embedded Windows graphs, scripts and full all. |
| Expected Markers | One private MinGW64 binding, no local probe injection, selection and ownership enforced. |
| Asset Needs | Existing Windows toolchains and authorized full-suite inputs. |
| Reporting Requirements | Inventory changes, timings, quality review, failures and delivery identities. |
| Stop Conditions | Conflicting edits, lost coverage, unequal trees or failed qualification. |
| Exit Criteria | Verify published hashes, reviewed commits and actual remote. Keep T623 open. |
| Similar Issue Sweep | Check host, B probes, CD callers, script mode and width-specific selections. |

## Delivery and review

All twelve trees changed. The 488 blobs match SoftPC da4f837b and all
476 manifest entries match their local bytes. No sibling writes or
cross-repository build dependency.

1. Windows full qualification covered 1566/1566 after recovery.
   Full all run-e57396eb-ed06-4368-9d02-c5984c69b8dc published
   run-63501206-581a-4227-b137-248f2f9da8f4. RunOS guest-qualify
   reset took 1648.648 ms against the 1000 ms bound. Reboot and readback
   completed. Same publication recovery run-33320280-12e5-41b3-a80a-28b08d8a5360
   passed without edits. Successful output is truncated, so no exact second
   reset time or claim of a timing fix. Cause unconfirmed.
2. Windows C source count (entry plus conditions and short circuits,
   excluding the inactive Linux branch). Host backend name 5 to 4,
   setting 6 and parse 15 unchanged, main 12 to 4, workspace 5 to 2,
   product launch 2 to 1. New Lib module name 2, standard modes 2,
   attached 1, interactive and unshared 8, wait line 1, client size 4.
   The interactive checks keep redirected and shared consoles nonblocking.
   The window test main rises 8 to 9 to assert both client dimensions.
3. Lib owns native module suffix, console state and client area queries.
   Host retains backend path policy, launch and error reporting. No new
   backend descriptor fields or lifecycle state.
4. Public production C/H +100/-69, tests C/H +107/-91, outer files
   +51/-59. Removed local host linker injection, standalone input probe
   wiring and obsolete symbol exceptions. No fallback shim.
5. The host uses Lib exports. Tests use provider objects and fixture
   grants. The host test can use Lib test headers under provider policy.
   Guest imports remain forbidden. Shared checks cover CD registration.
6. Compared all CTest lists with S80. Only lib.linux-build-contract
   disappeared on each width. Upstream removed this CMake spelling check.
   Foundation 25, L0 270, L1 868, L2 224, L3 162, gates 17.
7. Eight slots, first attempt 465.434 s including build 288.962 s,
   discovery 2.478 s and publication 0.420 s. Recovery 37.581 s including
   tests 29.463 s with reused inventories, no rebuild or republication.
   Both test graphs had substantial rebuilds unlike S80's 14.213 s build.
   GCC warned about serial LTRANS and no cache locks as in S80. Caches
   are separate per graph, compiler version and target.
8. Standalone host test built and passed both widths. Both B consumers
   configured independently. Aggregate graphs and script preflight passed.
   Only the x64 MinGW host config test receives the private fprintf binding.
   No Linux build. No changes to RunOS T48.

## Handoff

Admission 879b2023f1, import e1f1ac7031, adapters 7166007a65, pin and
preflight f2118bac3d. Reviewed and pushed NXVM 77479a0911 (11), MyNES
bdef61fe61 (2), MyRaidenII c37932090d (2) and runos dce23479ce (1).
All sixteen SHA-256 values matched. Removed only S81 scratch graphs.
The T48 inventory of 130 paths, sizes and modification times was unchanged.
S81 closed. T623 remains open.
