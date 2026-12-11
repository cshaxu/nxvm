# T594 S36 - Reuse one admitted DMA request observation

Status: implementation and sixteen-artifact qualification complete; delivery
and coordinator acceptance pending.
Baseline: S35 closure `c307e001f`. The selected design and isolated dual-width
screens are in [S35 research](t594-s35-desktop-reassessment.md).

## Actual change and preserved boundaries

`src/x86-core/machine/machine_scheduler.c` changes +6/-6 lines. Its existing
private helper now reports only whether the CPU supports HOLD. In the wait
loop, entry already proves that a DMA request is active. Before the grant,
only ready-gate reads and local wait-counter updates occur; no attachment or
device callback can invalidate that observation. The redundant second request
query is removed. The no-wait branch retains its explicit request query.

After a DMA service callback the next loop condition still obtains fresh
request state. Post-DMA refresh/prefetch observations remain unchanged, as do
the advance callbacks, grant-failure path, elapsed clocks, CPU locks and READY
gating. The attachment contract already defines a request callback as a
non-advancing observation on the Core execution owner. No public interface,
state, cache, thread, second timing path or App-specific branch is added.

Coordinator source review checked both helper callers and the grant helper.
`attachment_interface.h` explicitly prohibits request observations from advancing
controller time or state. HOLD request/acknowledge/release remain in the existing
transaction owner; the only attached progression in the grant helper is the
existing `dma_advance` callback. No callback occurs between the wait-loop request
observation and entering that helper. Legacy profiles still take their original
direct advance branch. A failed HOLD request still takes the original fallback;
this batch neither introduces nor changes that behavior.

| Path | Preserved proof or review |
| --- | --- |
| 286/386/AM386SXLV/486, wait and no-wait | Existing profile/quantum matrix checks granted clocks and released ownership. |
| READY blocked and partial wait | Existing assertions retain wait accumulation and prohibit premature grants. |
| CPU lock and reset | Existing assertions retain exclusive CPU ownership and reset the partial wait. |
| Idle or blocked long interval | Exactly one request observation, no extra service. |
| Request withdrawn by service | One grant, then a fresh observation detects withdrawal; two observations rather than three. |
| Refresh and prefetch after DMA | Source review confirms the later callbacks are unchanged and are not reused across DMA progression. |

The existing `executor_run_smoke.c` changes +2/-2 lines: its profile matrix
adds AM386SXLV, and the single-service withdrawal case expects two request
observations instead of three. Idle and blocked counts remain one. All grant,
wait, reset, lock and withdrawal assertions remain. The two manifests each
change one hash. No new test target or fixture is introduced.

## Verification

Both manifest checks and the source dependency gate pass. The changed executor
build and its registered test pass on x64 and x86. Complete cached repository
builds and both full suites pass on both widths:

| Architecture | Complete build | Unit suite | Integration suite |
| --- | --- | --- | --- |
| x64 | 170.10 s | 716 passed, 264.07 s driver time | 48 passed, 88.04 s driver time |
| x86 | 182.06 s | 716 passed, 110.03 s driver time | 48 passed, 108.04 s driver time |

Each JUnit report has no failure, error or skipped case. All four case-name sets
match the unchanged S34 registration baseline. The registered integration suites
include native window and audio contracts; no additional physical RDP interaction
or Windows desktop latency measurement is claimed.

The existing publisher completed all sixteen products in 516.13 seconds. Each
deployed EXE matches its own product/profile publication SHA-256, expected PE
width and embedded version. The assets tree contains exactly those sixteen EXEs.
All eleven original INI/CMOS hashes remain unchanged. App sources, external media,
Lib and Emulator source/test trees were not changed. See [the qualification
receipt](t594-s36-dma-request-reuse.json) for individual test names, durations,
source hashes and artifact identities.

The build logs include GCC's serial LTRANS-job warnings during existing LTO
links. These are not C source warnings or PGO coverage mismatches; this batch
does not change the release link policy.

PGO remains a separate release optimization. This batch does not change either
profiled source (`cpu_instructions.c` or `memory.c`), so it reuses their existing
qualified counters instead of retraining unchanged code. The S35 isolated
reference/candidate screens used unprofiled scheduler objects and established
fewer calls with preserved outcomes; no whole-desktop throughput claim follows.

All long stages run hidden with retained process IDs and logs in the admitted
scratch directory. Compile/build steps have a 600-second budget; whole suite
drivers have 1200 seconds and the sixteen-product publication driver 1800
seconds, with normal registered per-test budgets unchanged. These aggregate
budgets do not replace progress monitoring or permit an indefinite native wait.

After native process inspection confirmed the driver and publisher had exited,
the real cleanup tool previewed and removed only `build/t594-s36`: 26 files,
849808 bytes. The [cleanup inventory](t594-s36-cleanup.json) retains their hashes;
stable Ninja and ccache trees remain intact. Final source/test diff is +8/-8,
manifest diff +2/-2. There are no added production or test files and no public
API changes. Task documentation and sixteen binary artifacts are separate from
those source counts.

Scoped implementation commits: Shared `18e233f06`, MyNES receiving artifacts
`702836d84`, and MyRaidenII receiving artifacts `76af47232`. The NXVM delivery
contains the twelve PC artifacts and this evidence; coordinator acceptance is
recorded separately after remote and actual-change review.
