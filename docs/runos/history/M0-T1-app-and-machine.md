# M0 T1 App and Machine

[Proposal](M0-T1-app-and-machine-proposal.md). Baseline 1d8c498de.

| Stage | Required proof | Status |
| --- | --- | --- |
| S1 | x64 provider selection, actual Machine creation and destruction | Accepted 8b924d66b |
| S2 | 128 MiB, reset alias, synthetic signature and HLT twice | Accepted acd450c10 |
| S3 | Partial creation, cleanup retry, repeatability and performance | Accepted 415e0a784 |

## S1 integrated evidence

The x64 Release graph at 1d8c498de selects the provider at final link.
The same main object links both targets. Machine creation and destruction
passed. The Soft check returned exactly 2 for unsupported host service.
No VP execution or published binary claimed. No media, x86 target or
shared input changed.

1. CLI and real error boundaries only. No second capability probe.
2. Public Base declarations and final provider selection. A and B owned
   separate source and build paths. C independently inspected both.
3. One consumer, no fallback. C and CMake +78/-1 including checks.
4. New main CC 6 by four if statements and one short-circuit operator.
5. Strict GCC Release compilation and both final PE checks. Five registered
   checks. Initial Soft symbol audit failed with LTO. The isolated native
   test now consumes the fat archive without LTO and groups binaries behind a utility
   target so aggregate test link flags cannot affect the product.
   Only that target relinked. Its two checks passed on repeat.
6. Launch through exit on this Windows x64 host, QPC and GetProcessTimes
   milliseconds. One warmup 321.768/31.250, then wall 31.116, 28.768,
   37.116, 30.163, 27.671, 117.979, 35.939. CPU 15.625 except fifth
   46.875. Median 31.116/15.625, full spread retained. Baseline only.
7. RunOS Large covers governance, two unit link checks and two integration
   checks. Initial CTest 8.88 s, affected reruns 1.26 and 1.90 s.
   Single build owner, one relink correction, no write conflicts.

S1 accepted on final inputs. Helpers joined without write conflicts.
Coordinator reviewed the complete diff and isolated Soft relink. S2 owns VP execution.

## S2 reset execution

1. Each pass clears the marker after reset. A guest write and interrupt
   wait are both required. Unexpected status fails within the tick budget.
2. A wrote the ROM probe, B registered the scenario, main integrated
   the CLI and C traced the bytes and destruction independently.
3. One page shared by the high reset alias and low ROM. C, headers and
   build definitions +81/-7, net +74 for guest execution and its test.
4. Manual CC main 6 to 10 for CLI dispatch and cleanup status. New
   run_reset_pass 7 and runos_probe 5 including all fallible operations.
5. GCC strict Release. Configured 128 MiB. Far jump from FFFFFFF0
   to FF00:0000. RAM at 0500 contained 534F524E after HLT on both passes.
   No claim about all RAM addresses, firmware or disk boot.
6. Same timing method as S1 for --check-rom. Warmup 149.092/125.000.
   Wall/CPU ms 144.401/140.625, 134.108/109.375, 154.454/125,
   138.006/156.250, 136.213/125, 147.189/140.625, 153.405/140.625.
   Median 144.401/140.625. New workload includes two VP reset passes.
7. Large x64 App Release 6/6 in 3.70 s, no skip, failure, duplicate,
   rework or write conflict. No x86 variant or Shared production change.

S2 reviewed against 456f895d6 and accepted. S3 owns cleanup retry and final qualification.

## S3 and T1 cumulative qualification

1. Real VP construction failure closes its partition. On final teardown
   Machine keeps ownership for one retry. Even successful recovery reports
   the first failure. Permanent failure exits the process without claiming
   release. This does not test combined creation and rollback failure.
2. A injected at the Windows API link boundary in a separate MinGW test
   executable. B registered process cases. Main integrated CLI cleanup.
   C independently reviewed the actual combined inputs.
3. All cases reuse the consumer objects and one exit/output checker.
   S3 C and CMake +88/-18 net +70. No production injection or fallback.
4. Main stays CC 10. finish_machine 2. Test fault selector and VP creation
   2 each, partition deletion 6 to distinguish reset from final release.
5. Strict Release compile. Exit 1 with exact ordered markers verified
   separately for VP creation failure, transient and persistent final
   deletion failure. The first partition was released on the normal reset.
6. Same S2 workload and clock method. Warmup 154.492/156.250. Wall/CPU ms
   146.497/109.375, 150.486/140.625, 157.189/125, 165.025/109.375,
   149.559/140.625, 163.147/140.625, 150.149/125. Median 150.486/125.
   Wall +6.085 ms (+4.2%), inside prior spread. Sequential baselines,
   no causal speed claim.
7. S3 and T1 Large share x64 Release 9/9 in 4.28 s. Two final link
   checks, six integrations and governance. No duplicate cases. One
   assignment correction before build for the first partition release,
   no conflicting writes. P57 unchanged. App only, no x86 target,
   external test media or change to the 19 released variants.

S3 and T1 accepted through 415e0a784. Compared with 1d8c498de, git diff
--numstat for App source, headers, tests and build files is +222/-1.
No fallback or outstanding T1 case. T2 owns control, idle and wake.
