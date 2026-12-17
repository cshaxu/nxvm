# M0 T1 App and Machine

[Proposal](../proposals/m0-app-and-machine.md). Baseline 1d8c498de.

| Stage | Required proof | Status |
| --- | --- | --- |
| S1 | x64 provider selection, actual Machine creation and destruction | Accepted 8b924d66b |
| S2 | 128 MiB, reset alias, synthetic signature and HLT twice | Accepted acd450c10 |
| Candidate S3 | Partial creation, cleanup retry, repeatability and performance | Pending |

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
