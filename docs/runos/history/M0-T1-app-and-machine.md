# M0 T1 App and Machine

[Proposal](../proposals/m0-app-and-machine.md). Baseline 1d8c498de.

| Stage | Required proof | Status |
| --- | --- | --- |
| S1 | x64 provider selection, actual Machine creation and destruction | Accepted 8b924d66b |
| Candidate S2 | 128 MiB, reset alias, synthetic signature and HLT twice | Pending |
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
