# M5 T601 Windows verification throughput

[Proposal](../proposals/m5-verification-throughput.md) · [Current](../states/CURRENT.md)

## S1 admission

The owner promoted the existing verification study on 2026-12-17.
T600 closed at a73dfd127. RunOS paused independently at f25839838
after T9 S4 P1. Preserve its work, evidence and next part.
S1 P1 admits a single ordered implementation effort. The proposal records
the investment order and measurement design. No implementation, measured
improvement or change in acceptance requirements is claimed at admission.

### Reference observations

The [S22 receipts](../etc/evidence/t600-s22.json) give 390/349 s for
x64/x86 builds, 304.59/278.77 s for units, 208.36 s for default integration
and 3,013 s elapsed through media. This was a shared refresh with a
boundary timeout and a missed MyPC110 setup prompt. Account for the
31.40 s recheck and the 235 s observation limit. The 16.76 s sample
is the last changed frame, not the elapsed timeout. The previous five
lane sum excludes additional mandatory work. Establish comparable
clocks before claiming savings.

SoftPC M9 T106 S27 recorded a 20.85 s Types selftest under Kitware
4.4.1. NXVM recorded 75.56/76.31 s under WinLibs 4.3.3. The shared
registrations agree by name (80 + 23 + 12 + 10). Different host load,
scheduling and cache state prevent causal attribution. The earlier
50 matching script commands, 86 normalized candidates and 48 similar
specialized targets overlap. They are leads only. The strict matrix
also pulls 23 integration executable targets into each width. Count
actual Ninja edges and elapsed critical work before changing scheduling.

### Review

Admission affects NXVM planning and status only. No runtime, ABI,
asset, provenance, license or distribution change. Review the packet
against the prior allocation, candidate, owner request, seven gates,
measurement controls and documentation checks. Keep x87 next in
the pending product order.

## S1 implementation review

The owner selected 4.4.1 for all Windows entries. P2 Shared owns
configuration, publication, paired selection and governance. P3 MyNES
owns independent verification and measurement. P4 MyRaidenII owns startup.
P5 runos checks the pair before firmware preparation. P6 NXVM owns the
PC tools, verification entry, tests and receipts. No firmware retrieval,
global PATH edit, Linux build or product source change.

### Tool boundaries

Searched `git ls-files "*.cmd" "*.bat" "*.yml" "*.yaml" "*Presets.json"`
and `rg -ni "cmake|ctest|project[(]" -g "*.js" -g "*.cmake" -g CMakeLists.txt`.
The single preset file declares 4.4.1. Windows configuration and the
repository's command entry points require exact versions for both programs.
MyNES now uses CMake's own CTest. Raw upstream projects stay independent.
Use [the documented hook](../../../tools/README.md#windows-root-verification)
for standalone packages. An arbitrary external invocation of a package
without the hook, a stale pre-generated build, or a direct external CTest
binary is outside launcher control.

Checked both executable paths in 16 active caches and enumerated presets.
WinLibs 4.3.3 failed at 12 script paths, eight configuration probes
through the hook, CMD and direct Node. An invalid explicit pair must fail
before a new result directory is created. No fallback to a different
installation on an explicit selection. All eight imported tree IDs and
the [19 deployments plus RunOS](../etc/evidence/t600-s22.json) retained
their hashes. Checked PE identity, adjacent INIs and WHP imports.
No publication or release timing for this tooling change.

### Measured work

See [S1 receipts](../etc/evidence/t601-s1.json). All times in seconds.
The first layout sample per tool and the first worker sample per job
count are warmups. Three alternating pairs of the same Types check gave
WinLibs 85.138 / 83.145 / 77.342 versus Kitware 19.743 / 19.471 / 19.205.
Median reduction 76.6% for this check alone. The 27 V30 cases with
four workers took 31.404 / 31.285 / 31.799, with eight 27.585 / 27.917 /
27.967. Host CPU samples include unrelated processes. Eight jobs stay
within a single width. No simultaneous width writers or GUI lanes.

Used the SoftPC T106 S27 tool comparison and ntvdm64 T498 S12 batching
approach as read-only references. The 27 static checks retain their
individual markers. Reviewed changes to WHP/runtime inputs, interrupt
assertions and the guest input fixture before renewing the cohort digest.
Tested stale inputs, changed commands, exit failure, missing, duplicate
and reordered markers. Both widths still execute the gates. The graph
comparison is diagnostic. No cross-run or cross-width result reuse.

The first two root runs took 1261.465 and 1084.831. The latter included
37.513 and 250.207 in verbose unit discovery. A direct pipe reproduced
the same 241712 bytes in 0.491 / 0.372 / 0.419. Only list mode now
uses a bounded direct pipe with a timeout. Preserve the verbose plan,
JUnit, logs and hashes. Builds and real tests retain process supervision.
Reject empty, duplicate, missing or inconsistent names, nonzero failure,
skip and disabled counts. Tested both CTest summary formats and both
registration encodings including wrong CPU, duplicate and missing routes.

Each width built five packages independently. Of 346 names per width,
342 match units and four Lib native names match x64 integration.
The first 125 names span Lib, Emulator, Debug and IBM PC. No separate
execution credit for standalone lists. Other runs passed 6/5/3 profile
cases, two Model 40 checks, 17 RunOS cases, DOS, graphics and native
checks. MyNES passed 24 mapper/display observations without traps and
both controller probes. Verified legacy consoles, NXVM windows and
MyRaidenII startup and control. NXVM WHP took 1.406, MyOB300 115.136,
MyPC110 fresh 51.342 and cycle 90.712. Preserved the dependent order.

### Failures and limits

Discarded an incorrect path probe. A host interruption stopped x64 at
1719/1956. Checked for remaining processes before resuming. The original
reader rejected the shortened CTest summary. Rechecked saved XML and logs
after updating the parser. A trial including repository policy directly
in independent projects failed seven x86 manifest and ownership checks.
Removed those includes without changing manifests or exemptions. All
seven passed on replay. Retained the failed run separately.

The build stamp in the imported Emulator package refreshes compilation
time on each build. The second root run linked 49/38 executables. No
change to that contract, strict compilation, Release LTO or link coverage.
Remaining work includes scheduling isolated expensive checks, measuring
link cost under a shared CPU budget and proving full matched runs. No
matched incremental, shared rebuild or complete delivery series, process
tree CPU or peak memory result. The partial runs cannot establish the
600 second goal. Keep T601 S1 open.

### Final root attempt

Configuration 23.166 / 11.908 and builds 198.497 / 201.196 (x64/x86).
All 550/525 strict rows passed. x86 715 in 112.891 and x64 721 in
106.913. Two additional controls per width. Sorted name hashes match
all three runs. Unit discovery took 1.499 / 1.209 (x86/x64). Seven
subsequent x64 probes returned identical 241686-byte output. Direct
pipe 507 / 468 / 435 ms, file 437 / 409 ms, supervised 532 / 531 ms.
Neither disk nor the supervisor explains the earlier stalls in isolation.
Retain bounded capture for review and instrument any recurrence.

The 845.099 second attempt failed integration after 183.927 seconds.
64/65 passed. MyPC110 service-resume stopped at 000f699a instead of
00039333. The same executable passed one isolated repeat and failed
the next at 0003e537 instead of 000fdd11 on resume. The two earlier
complete runs passed. Reproduction outside discovery rules out a
requirement for list capture to trigger the failure. The underlying
cause remains open. No altered firmware, assertion, deadline or test
selection. The complete serial integration replay passed 65/65 in
191.712 seconds including service-resume in 8.30 seconds. This separate
replay does not convert the failed root attempt into a clean timing.
Keep the intermittent failure open for product investigation.

### P7 INI observer links

The owner approved link, width and supplemental scheduling work in that
order. Compared Ninja executable inputs before and after at 00d8209ff.
A trial splitting the production archive passed strict compilation but
changed product links. Discarded it. Test-only interface targets now
link the existing binding and Product archives by target file and declare
the required machine, profile, firmware and execution dependencies.
Only INI test/probe edges changed (30 of 713 x64 and 28 of 695 x86).
The production graph, fresh Built on object, all eight trees and release
inputs stay intact. No deployment. Searched vm-app, x86-nxvm-product,
emulator-product and build.stamp across CMake and reviewed the generated
Soft and WHP links. The linker still tracks both archives as file inputs.

The transition run of `tools\verify.cmd t601-p7` took 736.000 seconds.
x64 configure/build 12.252/177.045, x86 11.489/146.932. Strict 550/525,
none deferred. x86 715 in 108.148, x64 721 in 101.016 and 65 integrations
in 174.150 all passed including MyPC110. All three plans byte-identical
to the last P6 attempt. No added or removed names against the last clean
P6 suite. Unchanged builds relinked 23/14 executables instead of 49/38.
All 16 build logs matched their hashes, strict, ownership, scalar and
supervisor markers. The paired pilot ran the same two target lists after
configuration. A used 8 jobs serially, B used 4 per tree concurrently.
CPU is whole-host busy milliseconds. Free memory sampled every 750 ms.

| Pair | Order | A ms | B ms | A/B CPU ms | A/B minimum free MB |
| --- | --- | --- | --- | --- | --- |
| Warmup | AB | 77490 | 58357 | 605702/532427 | 2662/3008 |
| 1 | AB | 85094 | 52603 | 596493/466799 | 2595/2548 |
| 2 | BA | 76633 | 49674 | 614031/413000 | 2388/2210 |
| 3 | AB | 82919 | 63561 | 781941/797499 | 2487/2244 |

Median 82.919 to 52.603 seconds. All three comparisons favor B.
One writer per tree, shared ccache, unchanged flags, targets and limits.
This comparison covers warm builds only. No Large or closure claim.

### P8 dual-width build

Use `tools\verify.cmd new-directory` for two isolated configure/build
workers, or append `--serial` to run one width at a time. Each worker
uses the pinned pair and the verified supervisor. Unit and integration
order remains unchanged. Injected failure on each side and verified
both workers finish before rejection. Checked serial ordering, parallel
slots and a rejected unknown option. P7 and P8 verbose plans were identical
byte for byte. At 3f520ec12 plus the runner change, wall through the last
build was 75.405 s, through root verification 499.218 s. Configure/build
x64 12.533/59.354, x86 12.843/44.304. Passed 715/721 units in
124.098/123.308 and 65 integrations in 173.432. The small build time
also reflects a warm graph after P7. Keep the pilot separate from the
transition. Additional acceptance is outside this root clock.

### P9 legacy profiles and additional acceptance

Run `tools\verify.cmd new-directory --profiles` from CMD in the
[Windows environment](../../../tools/README.md#windows-root-verification).
Append `--serial` to serialize build workers. Default root coverage stays
unchanged. Node schedules three isolated trees with two jobs each after
root verification, drains the workers, runs both Model 40 probe self-tests
and verifies Model 40, AT and XT sequentially with the existing CTest
limits. Each suite reconciles inventory, console and JUnit. No parallel
guest input. Keep the default profile intact.

[Receipts](../etc/evidence/t601-s1-p7-p9.json) cover P7 through P9.
The two P9 measurements used 5fba92a1d plus the same runner changes.
Times are elapsed seconds. Nested stages overlap.

| Stage | Transition | Warm attempt |
| --- | --- | --- |
| Through dual build | 70.520 | 97.710 |
| Through 715/721 units and 65 integration cases | 436.771 | 478.636 |
| Through additional 6/5/3 integration cases | 594.309 | 611.599 |
| Concurrent MyNES lane | 110.788 | 109.542 |
| RunOS including 17 cases and separate DOS probes | 37.657 + 17.647 | 26.426 + 17.377 on continuation |
| WHP | 252.778 | 6.882 failed, 267.462 replay |
| Native console and window checks | 146.301 | 130.994 on replay |
| Complete continuous wall | 1292.065 passed | Interrupted at 723.648 |

The outer clock used a task-local driver and existing local native probes.
These extra stages remain separate from the CMD entry. Checked 19 deployed
PE identities and INIs, RunOS and the eight source trees before and after.
Configured and built lib, emulator, x86-debug, x86-ibmpc and x86-nxvm
independently for both widths, three jobs per width alongside two MyNES
workers. Verified each standalone plan against prior names and aggregate
coverage. Both x86-nxvm trees switched to ccache in the transition
(189.137/209.866 s x64/x86). All ten verbose plans matched byte for byte
between runs. Both widths passed controller checks and 24 total ROM frame
checks with zero traps. Kept RunOS, DOS, WHP and native desktop ownership
exclusive. Checked NXVM console, MyOB300 cycle 302f07c5, MyPC110 fresh
then cycle 68a22286 with retained CMOS, three legacy consoles, three NXVM
windows and both MyRaidenII startup and control paths.

The warm x64 standalone x86-nxvm verbose list hit the driver limit of
60 s even without supervisor forwarding. Its isolated file capture passed
at the same limit (221 names, 35.986 s including setup). During continuation
the WHP console saw extra keyboard input before x (probe 45). Exclude this
from product defects. Replayed the entire WHP group in fresh directories
with unchanged checks. The two continuations took 86.681 and 400.859 s.
Keep both failures. No continuous warm result or inferred savings.
All executed CTest suites passed without skips. The earlier P6 service
resume failure did not recur.

S1 remains open. The 600 s target was missed. The successful run alone
spent 399.079 s on WHP and native probes. Investigate standalone inventory
latency and exclusive probe waits before adding concurrency. Host available
memory dipped to 592 MB sampled at one second. Host CPU and memory samples
do not establish process peaks or rule out paging. No matched Large series,
incremental or cold rebuild series, deployment or Linux build. No product
input changed. Publication and Git delivery are outside these clocks.

### P11 private desktop and scheduling pilot

Owner continued S1 after 8731f42ff. On resume some initial read-only
queries used PowerShell in error. Switched to CMD and Node for the work
that followed. No changes from those queries.

The three legacy consoles spent 35.297, 16.922 and 56.141 s reaching real
Setup prompts in P9. The WHP cycles wait for real desktop checkpoints.
Keep these waits, Standard speed, CMOS transfer, prompt responses,
pause counts, deadlines and exit checks. Isolate the remaining deployed
PC console and Window probes from interactive input. The Win32 fixture
is required for CreateDesktopW and STARTUPINFO.lpDesktop. Never switch
the user's desktop. MyOB300 and MyPC110 already own private desktops.

After the x64 build, invoke the verified supervisor with the existing
probe limit and `-- nxvm-private-desktop.exe ABSOLUTE-PROBE-PATH ...`
using absolute paths to both binaries. For the NXVM DOS console use
100 s and for the three Window and three Setup probes use 202 s each.
The probes write their own log files. The supervisor owns tree cleanup.
The fixture preserves the command tail, working directory and exit code.
Tested missing arguments, launch failure, spaces, quoted and empty arguments,
Unicode, trailing slash, cwd and exit 37. The CMake build passed the real
WHP console (1.141 s to DOS, both acknowledgements and normal exit) and
x86/x64/WHP Window captures, pause and exit. Kept the deployed files intact.

[Paired measurements](../etc/evidence/t601-s1-p11.json) compare sequential
and overlapped x64 Window plus one headless MyNES NROM/controller run
on each desktop. Private pilot used the same fixture source compiled with
GCC C11 strict warnings. Warmup AB then AB BA AB. Median wall 26.742
versus 19.474 s. ROM and product receipts matched. An interactive serial
capture had an extra line of input. Private captures showed only the two
DOS prompt phases, differing at x32–39, y14–15. The predeclared exact
image comparison therefore did not pass. Do not enable this overlap.
No change to WHP or native pixel checks. No Large speedup claimed.

### P12 standalone discovery

Direct 4.4.1 verbose discovery timed out after test 168 on x64.
Moving cwd gave 37.359 s followed by 0.166–0.213 s in both modes.
The first access to fresh executable copies reproduces this. No specific
OS service identified. Plain file hashing took 0.291 s on x86 and still
left 12.7 s in discovery. Avoid speculative reads and blind retries.

After the independent x86-nxvm build run
`node tools/nxvm/verify_standalone.js x64 new-directory` (also x86).
Append `--serial` for one reader. Node joins interleaved CTest -N -V
output from three separate Testing directories within one 60 s deadline.
Each loads the real tree. Preserve raw headers per reader and check
ordinal, command, directory, labels, name and total against live registration
order and structure. Retain direct discovery for other packages.
Tested invalid orders, duplicates, missing commands, count changes, added
fixtures and output collision. Final x64 single and triple plans identical.

Fresh copies of 215 x64 EXEs per trial, identical registrations and paths
relative to each new root. Compare complete command blocks through count
byte for byte after root normalization. Host busy CPU in ms.

| Pair | Order | Single ms / CPU | Triple ms / CPU |
| --- | --- | --- | --- |
| Warmup | AB | timeout 60029 / 342257 | 37683 / 215170 |
| 1 | AB | timeout 60027 / 223701 | 36452 / 159610 |
| 2 | BA | timeout 60031 / 142697 | 37662 / 173172 |
| 3 | AB | timeout 60047 / 196915 | 38825 / 222042 |

Warm pilot A/B ms x64 166/244, 141/167, 144/190 and x86
148/180, 156/175, 235/202. This trades a small warm cost for bounded
cold completion on this host. No faster warm claim.

[Full Windows receipts](../etc/evidence/t601-s1-p12.json) at 1710b5324
plus P12. P9 scope with P11 isolation and live P12 collection.
Continuous 1189.870 s, root 482.326 s, through profiles 617.900 s.
Standalone x86/x64 plans matched in 256/254 ms. WHP 265.394 and native
144.709 s. All gates passed without retry. No Linux, deployment, matched
incremental or rebuild comparison. S1 open. Next test WHP overlap with
headless software, width scheduling, profile ownership and duplicate work.

### P13 handoff

Owner stopped the study to resume RunOS T9 S4 P2. Keep T601 S1 paused.
The owner directs subsequent RunOS work to use Medium with integration
limited to RunOS-related checks. No change to other products.

The first pilot harness required a PASS line that the WHP console did
not print. Retained the check and emitted PASS only after verifying the
receipt, executable and log hashes, cycles, echo, two pauses and exit.
Sequential vs overlapped WHP console and headless NROM elapsed ms were
23549/19528 warmup, 23353/19925, 23505/19922 and 23347/19580.
The expanded trial stopped at 138.026 s. MyNES completed 24 checks,
NXVM and MyOB300 passed, MyPC110 fresh reached POST 102 (d92cec49)
after 22.571 s. Lifecycle and input integrity passed, required desktop
absent. Cycle not run. No attribution to concurrency. Discarded the
candidate, retained P12 as last continuous pass. No retry.

Of 1532 P12 CTest entries only repository.component-headers shared an
identical command and working directory across widths. Kept both.
Each width has four RUN_SERIAL units including isolated negative probes.
The legacy floppy matrix also declares RUN_SERIAL. No dual unit or
integration scheduling trial or additional Large after the stop request.

### P14 through P38 Windows delivery

2026-12-18. S1 entry acceptance on master. Keep T601 open. See the
[proposal](../proposals/m5-delivery.md) and [commands](../../../tools/README.md).
Td S197 and S198 govern depth and impact. No sibling code or Linux build.
P15–P33 separate production, qualification and delivery. Replace verify.cmd,
verify_windows.js, verify_profiles.js and verify_standalone.js with test.cmd
and shared graph discovery. Keep verification_audit.js for prior timings.
CMake declares candidates. Node handles PE inspection, structured CTest
and Git evidence, exclusive placement and journal recovery. Placement is
per file with rollback. Readers may see partial progress.

**Acceptance.** At bbb0fd194, delivery.cmd build (run-be68ec3e-907a-4f54-87b6-15f416532358)
808.309 s including two stamp passes, publish (run-4f05f76d-a5de-4d7e-b385-27f8004edc3a)
20.641 s, test full (run-f9a8a7b9-42f4-4b37-b28c-528a49a9292a)
1580.450 s. Kitware pair 4.4.1, headless-run v2.0.0, Release, eight slots.
No product rebuild between publication and tests. SHA-256 of selection
`0a822a77e10e7c60b083a0308ebb12edd867fc224737e6e4ca676c63882628d1`.
JUnit reconciled 2514 unit, 183 integration, 32 checks. Both strict
gates and two Model 40 probes passed outside JUnit. Default x64/x86,
XT, AT and Model 40 x64 integration, x64 RunOS, 15 standalone graphs.
Includes WHP, Soft, real DOS, graphics, SP2, ROMs, native desktop,
audio and MIDI. Legacy x86 receivers built and checked for identity,
without a second x86 execution of x64-only profile scenarios.
Review, commit and push with full tree and remote comparisons per owner
gave NXVM efaafa0fe, MyNES 0dabc7d7b, MyRaidenII e738bd3bf and
runos c23738d84. Only the 20 EXEs changed in these four commits.

**Failures.** First full attempt stopped on CTest enumeration at 180 s.
Four readers with independent deadlines passed. A superseded build
failed on baseline change before publication. First published test
(run-d07b2f07-0f58-4f8a-8d07-92db0aace981, 1565.120 s) lacked ATA ID
in runos.lease despite PASS. Sandbox diagnostic stopped VP with status 5.
Five successive real-host repeats and the full rerun on the identical
publication passed. Intermittent missing marker remains unexplained.
No retry waiver. Isolated gates exercise bad medium selections, malformed
results, PE width and freshness, partial failure, conflicts, changed
inputs, path and tree mismatch, local remote and ownership moves.
No exhaustive cold-cache CLI or missing-tool fault sweep claimed.

**Seven observations.**

1. Performance. Private P33 fixture change selected one x64 receiver in
   41.299 s including 22.227 s cached assembly. Verified unchanged
   digests for all 19 other EXEs. Full RunOS plan 4 units, 1 check and
   17 integrations took 85.598 s during repository acceptance. No separate
   private publish or end-to-end private time claimed.
2. Complexity. Changed JS function AST decisions including logical and
   optional branches at b523c5564 and bbb0fd194. Tool sum 234 to 481,
   peak 22 to 25 (entry main). Test sum 148 to 227, peak 38 to 44
   (desktop observe). Additional validation and desktop paths increased
   complexity. Revisit branching before adding further modes.
3. Boundaries. Shared orchestration uses owner probes and CMake profiles.
   RunOS scope is automatic for private app-runos diffs. Other Apps and
   partial shared dependency sets still expand to all. No general minimal
   dependency resolver yet. Use an accepted cumulative base across commits.
4. Size. Git numstat excluding Markdown and binary receivers in tool,
   build and test paths gives tools +1007/-436 and tests +534/-77.
   No production source change by this task. Separate RunOS T9 work excluded.
5. Dependencies. Product-only configuration omits verification drivers.
   Supervisor and Git stay outside product runtime. Frozen trees checked.
6. Correspondence. Cross-check standalone registrations against aggregate,
   reconcile by graph and name. Isolate repeated guest runs in fresh folders.
   Compare staged paths and actual release hashes for each owner.
7. Execution. Successful technical path 2409.400 s excluding Git and retries.
   Coverage exceeds the P12 sample. Default integration alone cost 536.767 s
   x64 and 248.360 s x86. Ten minutes remains unmet. Avoid these graphs
   on private RunOS work. Preserve evidence of serial execution costs.

#### Published SHA-256

| File | Candidate and installed digest |
| --- | --- |
| nxvm_0_5_0600_x64.exe | `0a9753da9a9a5f17d751e6f31b5a86c08223247705993156f01924c4a421e881` |
| nxvm_0_5_0600_whp.exe | `1d4203f50ff2a30c605ca09bd4d125b026cce5af5e51ce4ecb6f7addeb2f1978` |
| mypc110_x64.exe | `ac50959e215d715acbb578fe52e2689b08bcfe39e3483e3e5951307be8254d57` |
| mypc110_whp.exe | `5663e8b512abadcee7cd760f08494209818e41aa27aafe47897bc3e5bbac98e0` |
| myob300_0_5_0600_x64.exe | `4e14acf1e1f202d2d7734067b806e5361e9aa7fe7ddd26e60dc8a393b44dd2fe` |
| myob300_0_5_0600_whp.exe | `c24b218e1a9103e5c6d0b3dba9cd168853ab63b4a7e535fa4e82f44fb947fbca` |
| mynes_0_0_0044_x64.exe | `7a748b66e8e5d246d7352ffeb6bfb566d202f02d825ec26300112a6980a745ed` |
| myraidenii_0_0_0007_x64.exe | `5b90615c1f592980ffb1db6dc328052dc47200a5aabdfc3610d15cca0a379be9` |
| my5160_0_5_0600_x64.exe | `3a6fa2829691a6b85335ca2e3081ab1e92d4f311a44440bcbff584baed53ce26` |
| my5170_0_5_0600_x64.exe | `ab18f174ec77ede38013e129a9cb26116f1d35025b922b8e9bdc21a3d65731cd` |
| mydeskpro386_0_5_0600_x64.exe | `e7e131d132c706b9811b0425f8ec3669746e09513cc902268c9ccd2257f6b767` |
| runos.exe | `eee1e3a5e8758e625647eda888e47ca9570a79f36e097997a64fedfa155cacdd` |
| nxvm_0_5_0600_x86.exe | `8dacd12445f8402dc1378ed7dbaa1bd5cda74152fd9fcbc7b9ae7826dcf345e1` |
| mypc110_x86.exe | `790c4a193f6734cc3fdace42faa1a919ed5422de00a8e31ad4ecec77278dc596` |
| myob300_0_5_0600_x86.exe | `e2abe5af7a16977367b516cf2b1f13e4c5fb115df76125f4d0934036916e12d9` |
| mynes_0_0_0044_x86.exe | `a03f3a8bc5ff17708fcc3eef80882843985d2ba210bd8a62e092de197e19ee63` |
| myraidenii_0_0_0007_x86.exe | `0b4dd5c80856dd8617989b9e6520c104b7d8d3344caa4901d25fa5d4a0ce5680` |
| my5160_0_5_0600_x86.exe | `cf42d8e704c31b17ec029e772d81854b5f517f18cd8fbd22a4dff0ba562f34e3` |
| my5170_0_5_0600_x86.exe | `e4225a40f3742f436b6378373f2858e9a1481f98ca50d5a41880cb7348dce31a` |
| mydeskpro386_0_5_0600_x86.exe | `e6ba8b25b2bdf0524ea9fdb55069135d3cacf09f0bbdca2c648b65e3aa966122` |

## S2 cached Windows linking

P1 admission after S199. Inspect the actual HDC build and query Ninja
edges. P2 record attribution and a controlled link experiment. Only a
repeatable candidate may proceed to Shared implementation, separate
receiver delivery and acceptance. Reject a failed pilot before rollout.
Keep the [study criteria](../proposals/m5-verification-throughput.md#cached-windows-linking)
and report unmeasured lanes. No proof of the ten-minute goal from a
partial build. Hand the tree back for RunOS S5 after S2.

### S2 attribution and rollout decision

S4 build run-3c668775-6f90-4e10-9464-1fdcb0ecd62c. Matched qualified
link actions backwards by tree and output to .ninja_log before the pilot.
Read ordinary Ninja input edges before order-only dependencies. Summed
edge durations include concurrent work. They do not measure wall time.

| Graph | Actions | Unique outputs within graph | HDC input | Over 10 s |
| --- | ---: | ---: | ---: | ---: |
| x64 default | 309 | 301 | 291 | 34 |
| x86 default | 299 | 294 | 281 | 34 |
| x64 XT, AT, model | 20 | 17 | 20 | 17 |
| x86 XT, AT, model | 6 | 3 | 6 | 6 |
| RunOS | 6 | 5 | 6 | 0 |
| Standalone x86-nxvm x64, x86 | 326 | 326 | 326 | 0 |
| Standalone Emulator and IBM PC | 6 | 6 | 0 | 0 |

930 of 972 links have the chip archive as a normal input. Board Base
links the HDC with the other controllers. Edges alone do not establish
which archive members the linker uses. Keep package closure. The second
candidate pass refreshes the composition stamp, recompiles its object
and updates the Emulator product archive. Keep both passes. A dry Ninja
explain stopped at VerifyGlobs, so used actual logs and link lines.
Slowest x86 CGA link 50.635 s. No inferred savings from action counts.

Local scratch build/t601s2. Replay the Ninja GCC command into isolated
outputs, one serial link at a time. A ordinary, B GCC 16.1 incremental
LTO with a private cache per target. Preserve fat objects and PGO.
Unmodified x86 CGA 46.508 s vs 42.772 cold and 1.818 warm. WinLibs
warns that file locking is unavailable. Never share directories across
parallel links. No compiler warning suppression. Use one tree writer.

x64 link-only pairs, wall/process tree CPU ms from monotonic clock and
a Windows job. Each row lists A then B. Alternate AB warmup, BA, AB, BA.
The HDC trial alternates old 26ca149a7 and new archives. The test trial
alternates a changed CGA success literal on a scratch TU and original.
Product uses fixed objects. Check SHA-256 after masking PE timestamp
and checksum in memory only. Every A/B pair matched, both edited inputs
changed the result independently, and reverting recovered original bytes.

| Case | Warmup | BA | AB | BA |
| --- | --- | --- | --- | --- |
| HDC | 35975/32984 32791/31375 | 31241/29843 1361/1125 | 33694/32234 1318/1125 | 32155/29906 1378/1109 |
| Test | 34257/32375 33875/32187 | 35331/33671 1579/1093 | 36949/34796 1613/1265 | 34654/32734 1358/1078 |
| Product | 35806/33468 34756/32546 | 35353/33578 1541/1109 | 32983/31421 1411/1109 | 34726/33000 1603/1312 |

Initial scratch script syntax, process argument and product pre-link
parser failures preceded timing. Retained locally. No release inference
from these link-only probes. Next compare tools/build.cmd nxvm --no-pause
in both widths with real stamp work. Require three alternating warm pairs,
a median wall gain over 10 percent and at least two wins. Keep cold
transition costs separate. Accept only with complete Windows verification.
P3 Shared root policy, P4 through P7 separate receivers, P8 evidence.

### S2 P8 acceptance

GCC 16.1, Kitware 4.4.1, default NXVM product command above with
x64 Soft and WHP then x86 Soft. Eight successive complete invocations
under the same eight-slot ceiling, A ordinary, B private LTRANS,
changing only the link policy. All linked three outputs and refreshed
both stamp objects. Process tree CPU from Windows job accounting.
Warmup includes the product-only configuration transition and first
fill. Elapsed and CPU in ms.

| Order | Ordinary | Incremental |
| --- | ---: | ---: |
| Warm AB | 106013 / 91781 | 113397 / 104203 |
| BA | 114631 / 105046 | 35362 / 30406 |
| AB | 104235 / 98218 | 27971 / 25750 |
| BA | 91410 / 86765 | 27610 / 25187 |

Three wins, warm wall median down 73.2 percent. Configuration reported
the unused headless switch in the initial product-only lane. The GCC
serial and no-lock notices remain visible. Isolate by Ninja tree, GCC
version and executable, with 32 entries requested per cache. Final graph
audit found 145 distinct paths, no native-only overlap, no RunOS cache,
74 populated and 294109641 bytes. No independent graph or source change.
No dependency, compiler, LTO, PGO or receipt checks removed.

Shared 0b0dfb8a4. NXVM 3fd692c99, MyNES c8adbcff7, MyRaidenII
f5cfba445, runos 44275b82b. Checked each exact remote parent and push.
From dece68989, Windows build run-568b8232-c0f9-4800-b64a-997321e21606
867.447 s including 843.872 s assembly with 175 links and 26 compiles.
Mixed first fills, different inputs from the HDC baseline. Publication
run-0081e3bb-6997-4b93-8193-dcc8ba49d47e 24.898 s, all 19 and preview.
First full run-ea62715a-4a9a-4b79-9201-5bb30979062f failed final input
check at 1881.582 s. Concurrent governance draft set aside and missing
tracked sample restored for qualification only. Confirmed the exact
published input digest before rerunning, no rebuild or republication.
Full run-b7b6eb0f-fefa-4515-8df2-ff9b58d3f369 1784.786 s, all 2734
passed. Eight trees unchanged from a73dfd127. No Linux. Test time
alone exceeds 600 s. No matching full series or repository speed claim.
Keep the T open for the remaining integration and unit costs.

Cleanup owner S2 removed 161 temporary probe files (21159221 bytes)
and verified the RunOS fixture pass across the two current attempts
and the expired S3 delivery (162 files, 7294956234 bytes). Keep run IDs
and publication receipts as evidence. Transfer build/t601s2 records,
the owner's pending hygiene patch and cleanup inventory to the immediately
following governance and cleanup work. Remove scratch on reconciliation.

## S3 test output hygiene

Owner directed cleanup after the S2 rollout and Td S200. P1 admission,
P2 restrict explicit test-output cleanup and exercise real tool boundaries.
P3 to P6 qualify receivers by target including RunOS scratch routing.
P7 reconcile the backlog and close this step. Keep build state protected.
Verify both direct and normal entry paths. Keep test coverage and names.
This S addresses the cost of accumulating disk copies. It cannot establish
the time goal. Continue to record whole Windows gates.

### S3 P7 acceptance

Shared 982db787d, NXVM fa3301da1, MyNES 8a3f0aa33, MyRaidenII
faabb81d5 and RunOS 420bb2e08 pushed separately. Windows full from
3ab8ec569, build run-39ee819b-4adf-4401-8089-cf0d347d0e32
409.302 s, publish run-36e0f165-ba70-40ea-ad12-f4f836e2ad41
20.512 s. MyPC110 and MyOB300 desktop cleanup exited 3221225786
in run-a8d155f5-6f5a-4a18-95a8-e97a77c8bc0f. Same inputs without
concurrent cleanup passed 2734 in run-4419c608-c1b2-4d68-8dbe-3c802c85fe6e
(1825.043 s). Keep both receipts. Cause unresolved. No time goal claim.
Verified all 19 and RunOS, frozen eight unchanged from a73dfd127.

Preflight blocked a changed MyNES snapshot. Reviewed again after exit.
Removed two abandoned lease sets (10 files, 4225417972 bytes), two
rounds of generated fixtures (92 each, 1937478 bytes per round) and
temporary CTest logs (146 then 21). No cache disk remains. Reconciled
553 copies (1759210592 bytes), 4107 expired probes and compiler files
(1655757190), 54 RunOS temporary files (2431652330), 12 matched PC
media copies and expired signed DOS comparison. Retired the old preview
hard link after pointing local Overlay previews at the same assets file.
No physical savings for the alias. Directory scan 9923947914 bytes
before retry. Preserve build state, verified receipts and test inputs.

Coordinator retires t601s2 and t601s3 scripts at delivery. RunOS owns
t8s19/trial.vhd (2111865344 bytes) until the owner's replacement login
test passes. Direct substitution into the old raster test timed out at
123437 ms. Its temporary guest directory (843754 bytes) was removed.

## S4 acceptance

Owner admission 4b342e111 through 91f1faa84. Compared the thin entry,
single discovery, exact CTest/JUnit and separate stamped delivery in
SoftPC 53b0781e. No imports. P4 Shared and P5 NXVM partitioned builds,
tests and PC support. P6–P9 deployed 19 Windows variants plus RunOS.
No guest, ABI, media, deadline, frozen tree or Linux change.

Accepted base 32455a03e. Windows four-job build run-d75e26ee-7e0e-48f4-9eb8-a729289537f6
353.749 s, publication run-3cc3fcf1-3aef-436f-a7f4-ce3e4c50cc48
18.809 s, test run-327968f1-794a-4a4d-aa0b-037085c2a50b
1680.408 s. Total 2052.966 s before Git. All 2516 units, 186
integrations and 34 checks passed plus both specialized gates and
Model 40 self-tests. Exact identity diff against run-4419c608-c1b2-4d68-8dbe-3c802c85fe6e
retained 2734 and added repository.application on both widths.

Seconds below. Build is a separate cached candidate measurement with
test support, not a share of formal build time. Other columns sum test
durations from this formal run. Overlap prevents addition as wall time.
Shared rows split aggregate and independent units. Integrations include
both. XT, AT and Model 40 add profile boot coverage.

| Owner | Build | Aggregate units | Independent units | Integration |
| --- | ---: | ---: | ---: | ---: |
| lib | — | 114.83 | 107.04 | 30.91 |
| emulator | — | 23.72 | 25.31 | — |
| x86-debug | — | 25.36 | 20.16 | — |
| x86-ibmpc | — | 8.15 | 7.07 | — |
| x86-core-base | — | 2.46 | 1.40 | — |
| x86-core-soft | — | 337.55 | 209.81 | — |
| x86-core-whp | — | 0.68 | 0.37 | 16.30 |
| x86-nxvm | — | 144.09 | 62.27 | 0.11 |
| Repository | — | 2.62 | — | — |
| NXVM | 24.30 | 16.88 | — | 153.78 |
| My5160 | 24.95 | 0.32 | — | 49.70 |
| My5170 | 33.49 | 0.95 | — | 47.54 |
| MyDeskPro386 | 47.29 | 4.80 | — | 125.65 |
| MyPC110 | 22.99 | 1.74 | — | 311.09 |
| MyOB300 | 24.44 | 0.30 | — | 108.83 |
| MyNES | 17.56 | 65.85 | — | 227.47 |
| MyRaidenII | 81.05 | 12.40 | — | 7.33 |
| RunOS | 15.45 | 2.02 | — | 66.49 |

Public run-75747bdf-4c0e-43bc-a2e8-03eb08fe62a7 took 619.943 s
including 47.233 s build. No App targets. 2228 units and 31 checks.
RunOS run-8a390b2b-11ec-4c89-a52e-39311ef5f1cc took 121.587 s
incremental. Stack My5160 run-c5396fac-e952-43d2-9a82-8c538a64fe7f
took 682.896 s. Moved long CPU packages first after 68 s queue delay.
Retained failed common guest requirement and PC110 missing fixture
diagnostics. Corrected scope and shared PC session linkage.
All nine candidate inventories checked. No serial nine-stack timing
or repeatable target pass. Do not credit same names across distinct
links. Next address outward-only qualification and composition stamp
ownership with the upstream maintainer. Removed spent generated test
media and copies after exit. Retained logs, screenshots and receipts
for T601 review with the NXVM owner. Unrelated RunOS drafts excluded.

## S5 acceptance

Admitted c3c8114d9 after [S201](../states/CURRENT.md#m5-td-s201-governance).
SoftPC 4861876239bf0b67414d08430801ae4f95270afd supplied all eight trees
verbatim. Verified the former 05ced949 IDs before import and all new IDs
against [the pin](../../../tools/nxvm/shared_baseline.json) after it.
Two trees unchanged, six updated. The App passes build_timestamp through
product composition. Both definition layouts and the PC entry changed,
so rebuild callers together. No fork, external runtime dependency or Linux build.
The new lib headers have four explicit allowed users in the outer verifier.

Use the [layer commands](../../../tools/README.md#focused-and-outward-commands).
SoftPC's ordered suffix becomes a consumer graph. Keep App and backend
test dependencies and standalone versus aggregate contracts distinct.
A component command isolates the owner. An outward selection includes
consumer products as units of release, including their backend variants.
This is still broader than individual executable or symbol reach.
Global selection changes require the Windows union.

- Base component run-17f31170-bbdd-4768-abbe-c2863af67475 passed in
  17.765 s. Both production Ninja plans were empty. Corrected CMD shift
  to retain script location. RunOS warm App unit round took 29.121 s,
  compiling main only and linking the product and two App checks.
- First WHP diagnostic compared a pending pin to HEAD. Reserve that
  check for scoped publication. Independently compared imported tree IDs.
  WHP unit selection passed in 328.143 s but inherited lib test targets.
  Removed inherited dependencies from the outward request. Rechecked
  Ninja commands and 1094 selected tests in 219.148 s. All 13 C commands
  built App main. Different cache states preclude a speed ratio.
- Run run-451983d3-6b1f-47e5-bb9f-845da773acd3 failed lib.test-boundaries.
  Explicit fixture ownership and negative tests passed after the fix.
  Combined run-03e2d346-e027-4956-90a2-7126d35c239d passed units but the
  MyOB300 desktop probe exited 0xC000013A after 25.65 s. A quoted filter
  selected nothing and earned no credit. Exact isolated CTest replay
  took 108.92 s and passed unchanged. Cause of interruption unknown.
  Combined failure left no successful stage receipt. Preserve this
  recovery cost for follow-up. No timeout or assertion changed.

### Build measurements

From the interrupted run's successful 343.706 s warm build stage,
CMake configure and generate consumed 52.0 and 44.2 s across 24 trees.
Nine profile graphs consumed 79.2 s of that total and independent
packages 17.0 s. Initial and second build windows from receipt seconds
were approximately 227 s total. The remaining 20.5 s includes stamp
waits, hashing, command and standalone no-op overhead. EXE links fell
from 110 in S4 to 42. C compilations rose from 28 (26 composition and
two diagnostic) to 34, all App entries. Different inputs and cache
states. No throughput claim. MyRaidenII's four links lack the PC
incremental LTO flag. Test isolated reuse before changing release flags.

Seconds by owner. Ninja entry compile and product EXE link totals from
that build combine architectures and overlap. Test columns sum JUnit
case durations of the final staged rerun, including standalone and
aggregate. Dashes indicate no separate figure. Shared configuration of
Apps is charged to graphs above. Do not add across columns for wall time.

| Owner | Independent configure and generate | Entry compile | EXE link 1 | EXE link 2 | Unit | Integration | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lib | 2.40 | — | — | — | 230.37 | 31.69 | — |
| emulator | 1.50 | — | — | — | 50.99 | — | — |
| x86-debug | 1.10 | — | — | — | 46.43 | — | — |
| x86-ibmpc | 1.20 | — | — | — | 15.97 | — | — |
| x86-core-base | 1.40 | — | — | — | 3.58 | — | — |
| x86-core-soft | 3.80 | — | — | — | 548.58 | — | — |
| x86-core-whp | 0.80 | — | — | — | 0.88 | 16.57 | — |
| x86-nxvm | 4.80 | — | — | — | 204.67 | 0.10 | — |
| repo | — | — | — | — | 1.96 | — | 68.75 |
| nxvm | — | 8.54 | 6.71 | 5.46 | 13.70 | 141.22 | — |
| my5170 | — | 4.99 | 5.50 | 3.30 | 0.78 | 38.80 | — |
| my5160 | — | 4.57 | 5.10 | 3.19 | 0.43 | 51.69 | — |
| mydeskpro386 | — | 5.05 | 5.44 | 3.48 | 3.32 | 105.95 | — |
| mypc110 | — | 8.38 | 6.89 | 5.28 | 1.47 | 317.42 | — |
| myob300 | — | 8.26 | 6.67 | 4.30 | 0.30 | 115.87 | 0.23 |
| mynes | — | 7.80 | 1.89 | 1.47 | 64.00 | 226.27 | — |
| myraidenii | — | 5.02 | 73.26 | 71.94 | 10.28 | 7.28 | — |
| runos | 5.80 | 8.11 | 1.84 | 1.12 | 1.95 | 59.33 | 0.16 |

### Staged qualification

Four-slot build run-cffe87ca-5900-4519-98d6-224a86f65c23 303.126 s,
publication run-615c798f-e4a4-4eee-bf6f-10c9d0ffbc33 18.800 s and
test run-2b9d1dd5-6591-4961-816c-96cca30c79a9 1640.159 s.
Total 1962.085 s before Git. All 2736 original registrations in the final
selection, 2516 units, 34 checks, 186 integrations. Both specialized
gates, Model 40 probes, link checks and stamp pairs passed. Deployed
19 releases and RunOS. No speed target claimed. Keep linked receipts
and diagnostic logs with NXVM through T601 review. Removed generated
guest copies and staging directories after exit. Separate RunOS drafts
remain with their author.

### Follow-up sequence

Owner requests independent recovery and four-slot operation.
Separate Td for unchanged stamp proof reuse. S6 assigns per-owner
work, component self-tests, measurement and build costs including
isolated MyRaidenII LTO and CMake configuration reuse. S7 scopes
continuation to verified results with input invalidation. S8 schedules
across owners under resource locks. S9 checks equivalent work against
distinct ABI and standalone contracts and records actual costs. The owner cancelled separate benchmark controls. Use existing measurements only.
Each step preserves all coverage, original failure evidence and limits.

## S6 acceptance

P1 admitted one coordinated Windows delivery. P2 Shared introduced an
owner plan, resource leases, discovery and configuration keys, stamp proof
reuse and incremental MyRaidenII LTO. P3 NXVM, P4 MyNES, P5 MyRaidenII
and P6 RunOS delivered the 19 receivers and preview, including RunOS
integration output placement. P7 records acceptance. No ABI or synchronized
tree changes. No separate control runs.

Build run-ed687eb7-ed5e-4fef-a8f6-19d3fbac08d4 took 317.676 s (284.991 s command),
publication run-fbf94201-ed5c-4eb2-b3aa-e4dc15223004 34.616 s and successful test
run-8498492b-628f-4a52-b528-6209ed8d8c25 1559.395 s. Successful stages total
1911.687 s before Git. Checks 36, units 2516, integrations 186.
74 independent owner batches, 2729 executions and nine equivalent lib
self-test registrations. All 2738 accounted for, both specialized gates
and Model 40 probes passed. The default x64 graph's 77 integrations
are now eight owners, no mixed execution. Four worker slots remain
underused by broad desktop locks, phase barriers and one writer per tree.

Failed run-f4827c85-4df3-46ca-8e75-e14a92df33af cost another 1323.203 s. RunOS
lease saw VGA on the ATA PASS line. Both generators wrote stdout.
An unchanged retry passed but cannot close that defect. All 74 task
input identities matched and 67 completed receipts reconciled. System
hash changed. Two independent launcher environments differed only by
CODEX_TOOL_CALL_ID. This correctly refused replay under the original
strict fingerprint but wasted every prior successful batch. S7 must
isolate the invocation ID and prove cross-command recovery.

Seconds below are accumulated, including both architectures. Compile and
link cover entry and receiver edges in both commissioning passes. Publish
is receiver staging and installation only. Verifier time is a subset of
unit time. A dash indicates no attributed edge. Shared preparation,
configuration and proof validation remain in stage clocks. Never sum
concurrent edges as wall time.

| Owner | Executed | Covered by probe | Compile | Link | Publish | Unit | Of which verifier cases | Integration | Checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 92 | 0 | — | — | — | 56.844 | 48.385 | — | — |
| lib | 311 | 9 | — | — | — | 89.187 | 62.109 | 30.657 | — |
| my5160 | 8 | 0 | 4.060 | 7.902 | 0.035 | 0.663 | — | 55.004 | — |
| my5170 | 18 | 0 | 4.611 | 7.762 | 0.034 | 1.069 | — | 46.881 | — |
| mydeskpro386 | 63 | 0 | 4.989 | 8.728 | 0.037 | 2.280 | — | 135.671 | — |
| mynes | 124 | 0 | 9.254 | 3.410 | 0.021 | 54.389 | — | 225.098 | — |
| myob300 | 5 | 0 | 10.205 | 11.553 | 0.052 | 1.430 | — | 114.762 | 0.733 |
| mypc110 | 41 | 0 | 9.883 | 14.019 | 0.077 | 1.631 | — | 341.238 | — |
| myraidenii | 30 | 0 | 6.735 | 67.967 | 0.028 | 6.694 | — | 9.125 | — |
| nxvm | 128 | 0 | 10.350 | 13.207 | 0.051 | 10.207 | — | 107.872 | — |
| repository | 37 | 0 | — | — | — | 2.871 | — | — | 93.589 |
| runos | 27 | 0 | 7.112 | 2.847 | 0.013 | 2.941 | — | 63.046 | 0.417 |
| x86-core-base | 44 | 0 | — | — | — | 5.282 | — | — | — |
| x86-core-soft | 777 | 0 | — | — | — | 445.769 | 19.777 | — | — |
| x86-core-whp | 21 | 0 | — | — | — | 1.272 | — | 18.514 | — |
| x86-debug | 48 | 0 | — | — | — | 47.982 | 41.544 | — | — |
| x86-ibmpc | 40 | 0 | — | — | — | 18.607 | 14.733 | — | — |
| x86-nxvm | 915 | 0 | — | — | — | 179.176 | 86.758 | 0.399 | — |

MyRaidenII cold to warm links were 33.728 to 1.250 s (x64) and
31.598 to 1.391 s (x86). The changed mechanism populated graph and
stamp proofs. No performance target claimed. Of 1096 same-name
registrations, 963 invoked different binaries and 133 were script
invocations. Names alone cannot establish equivalence. No matching
PE normalization is used for acceptance.

Removed 173 generated files or directories (823901882 bytes), including
the failed lease fixture. Second inspection found zero matching outputs.
NXVM retains logs, receipts and selected test evidence through T601
review. S7 takes the remaining recovery, scheduling and equivalence work
originally spread across S7 to S9 in one delivery, with automatic baseline
selection and deterministic RunOS trace isolation. Preserve separate
owner commits and existing test limits.

## S7 acceptance

P1 admission and owner approval for automatic selection. P2 Shared
automates acceptance lookup and recovery and schedules work by owner,
dependency and resource. P3 NXVM, P4 MyNES, P5 MyRaidenII and P6 RunOS
deliver 19 release files plus the preview. P6 also isolates firmware
diagnostics and adds a deterministic integration regression. P7 records
the coordinated qualification and updates the task plan.

### Windows receipts

- Build run-1e420650-8247-4d60-a6eb-8d6400d06441 132.955 s with 24/24
  configuration hits. S6 configured 24 times. C objects 34 to 18,
  including 17 outer timestamp objects and one changed firmware object,
  zero inner compiles. EXE links 42 to 23 including 20 receivers and
  three RunOS tests. Reused commissioned stamp evidence for all profiles.
- Publication run-d4a646e2-0e46-4309-8476-1c19d420d513 15.490 s.
- Tests run-3d08b0e5-ded0-47d9-88b7-996734fe5a21 1109.361 s versus
  S6 1559.395 s. All 21 inventories reused. Same selection SHA-256
  99989aba81d1fad8f6ab01384db9075a49599317365b877358bc766550120a97.
  2687 executed plus 51 equivalent registrations = 2738. Units 2516,
  integrations 186, checks 36. Both specialized gates, Model 40 probes,
  WHP and original physical desktop requirements passed.
- Successful stage sum 1257.806 s. First receipt start through final
  test completion 1270.987 s including inter-command gaps, excluding Git.
  Integration span about 661 s versus 893 s, task sums 1147.48 versus
  1148.27 s. Span estimates use batch file completion and elapsed times.
  No separate preparation or configure stopwatch per owner. The overall interval uses receipt wall clocks, not an external monotonic timer. No serial comparison run. No inference of repeatability, peak memory
  or host CPU savings.

### Scope and evidence

With NXVM_ACCEPTED_BASE unset the first run had no verified record and
reported the reason for full scope. On subsequent delivery the local
build/.tools/accepted index requires this checkout, branch, origin,
ancestor, successful full-depth pushed receipt and matching selection.
The last technical push advances the base only after pending technical
files are gone. Docs and push alone never establish a qualification.
Explicit bases remain available for cumulative S/T review. The impact
fixture covers missing evidence, private and shared edits, cumulative
commits, failed and partial records and changed proof bytes.

The launcher invocation ID no longer affects worker identity. Two
independent command processes replayed a fixture with one successful
repository unit receipt and one pending receipt. Only the former was
reusable. The owner test also invalidated changed environment, command
and log. No synthetic evidence counted in acceptance. The resume unit
is a successful homogeneous batch. Failed batches repeat their members,
not just one case. Specialized gates are rechecked. Preserve serial
fallback via NXVM_JOBS=1. Run tools/delivery.cmd build, publish with
its ID, then test with the published ID and full. Use the staged
[workflow](../../../tools/README.md) for recovery.

### Measurement by owner

Seconds. Occupied estimates the union of test intervals per owner.
Verifier cases are included in units. Other columns are sums of
individual actions, including receiver entry compilation, changed
firmware, receiver links and file staging and installation. Shared
preparation, graph lookup, specialized checks and cross-owner waits
remain in stage times. Dashes denote no attributed work. These are not
standalone App acceptance timings.

| Owner | Executed | Covered by probe | Compile | Link | Publish | Unit | Of which verifier cases | Integration | Checks | Occupied |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 86 | 6 | — | — | — | 17.277 | 10.602 | — | — | 17.277 |
| lib | 308 | 12 | — | — | — | 79.973 | 53.210 | 31.664 | — | 111.637 |
| my5160 | 8 | 0 | 6.446 | 8.356 | 0.036 | 0.648 | — | 54.210 | — | 54.858 |
| my5170 | 18 | 0 | 10.951 | 7.597 | 0.030 | 0.933 | — | 48.983 | — | 49.916 |
| mydeskpro386 | 63 | 0 | 5.847 | 6.825 | 0.035 | 2.221 | — | 144.573 | — | 146.794 |
| mynes | 124 | 0 | 9.420 | 2.417 | 0.019 | 54.046 | — | 226.368 | — | 262.685 |
| myob300 | 4 | 1 | 10.457 | 9.094 | 0.051 | 0.799 | — | 113.380 | 0.492 | 114.671 |
| mypc110 | 41 | 0 | 10.433 | 12.726 | 0.069 | 1.473 | — | 323.415 | — | 324.888 |
| myraidenii | 30 | 0 | 9.310 | 5.646 | 0.027 | 6.920 | — | 8.399 | — | 15.319 |
| nxvm | 128 | 0 | 10.431 | 11.738 | 0.047 | 8.126 | — | 105.234 | — | 113.360 |
| repository | 26 | 11 | — | — | — | 2.594 | — | — | 73.514 | 76.108 |
| runos | 27 | 0 | 21.846 | 2.213 | 0.012 | 2.320 | — | 70.796 | 0.884 | 74.000 |
| x86-core-base | 44 | 0 | — | — | — | 3.931 | — | — | — | 3.931 |
| x86-core-soft | 771 | 6 | — | — | — | 600.105 | 8.365 | — | — | 205.446 |
| x86-core-whp | 21 | 0 | — | — | — | 1.227 | — | 20.068 | — | 21.295 |
| x86-debug | 42 | 6 | — | — | — | 16.258 | 9.293 | — | — | 16.258 |
| x86-ibmpc | 37 | 3 | — | — | — | 13.743 | 11.283 | — | — | 13.743 |
| x86-nxvm | 909 | 6 | — | — | — | 107.967 | 31.332 | 0.390 | — | 106.482 |

### Review and remaining costs

1. Preserve strict ATA checkpoints, guest deadlines and nonzero exits.
   Port 402h now emits complete short lines under one stdio call.
   The 1024-byte bound, parked reporting and reset may flush fragments.
   The test puts a VGA marker between ATA and PASS and requires actual
   keyboard release. Lease 4.02 s including translated disk verification.
   POST 2.18 s with no banner repair. An older missing ID remains
   unclassified, without evidence of a disk protocol defect.
2. Shared scheduling consumes the owner graph. No new App dependency,
   backend interface or frozen tree change. Verified against ec9b0b7fd.
3. Removed duplicate hash scans within handoff and folded only audited
   source probes. Keep different executables, ABI and standalone proofs.
4. Selection, equivalence and availability are separate decisions.
   No new execution backend or mutable shared product state.
5. Every batch names a single owner and records ordered members, claims
   and logs. Retain failure evidence and the old S6 system mismatch.
6. Four Soft batches occupied 205.45 s, cumulative 600.11 s versus
   445.77 s. Parallel contention is material. The desktop sequence,
   same-tree writer constraint and timed firmware still dominate.
   The under-600 s and four-worker 180–240 s targets are missed.
   Common 60 s and single-App 120 s are unproven. Do not relax gates.
7. The new sector fixture belongs to the existing firmware integration
   family. No duplicated product suite. Kept independent package tests.
   Cleanup after exit removed 88 items (387017219 bytes), second scan
   zero. NXVM retains linked receipts and diagnostic evidence through
   T601 disposition. Keep the unrelated RunOS roadmap drafts separate.

Verified automatic base after P6: b3d1a52e0621dec95edf3fd90e846f5469e9a5a7. Push steps P2 to P6 in seconds (including input and remote checks): 14.24, 16.039, 11.674, 11.453, 12.091. P3 initially stopped before push on changed planning documents. Saved those bytes, restored the tested input, verified and pushed the same commit, then restored the approved drafts for governance. No repeated technical suite.

T601 closes on this coordinated acceptance under the revised proposal. No separate S8 or S9. Further opportunities include shortening the desktop critical path without changing guest work and reducing graph writer contention. No new task admitted.

## S8 acceptance

The owner declined T closure after S7. S8 is a continuation using S7 as
history, with three contributors, one coordinated Windows qualification
and no control or warmup. P1 admission, P2 Shared, P3 NXVM receivers,
P4 MyNES, P5 MyRaidenII, P6 RunOS preview and P7 evidence. No ABI change.

- Build run-f72835bc-97d4-47e9-a887-d24b266c5264 159.627 s. Two lanes of two
  slots took 147.585 and 125.678 s concurrently. Driver 147.793 s.
  The changed CMake inputs invalidated all 24 graph and stamp keys.
  34 entry compilations, 42 EXE links including commissioning. S6 with
  the same action counts took 317.676 s. S7 with warm proofs took
  132.955 s. These different cache states cannot prove a warm speedup.
- Publish run-02898908-58ef-4076-bf79-13432a662677 8.360 s for 19 plus preview,
  down from 15.490 s. Seven technical input scans of 5697 paths cost
  3.419, 3.735, 2.977, 3.076, 2.854, 2.956 and 4.654 s. Fixed work
  includes path enumeration and byte hashing across the checkout even
  when few targets change. No single-App run or standalone time claim.
- Test run-180c3f76-52da-42ae-beb1-b1c6c65c959e 1133.040 s. 77 single-owner
  batches, 2678 executions plus 60 audited mappings. All 2738 planned
  registrations match S7 selection hash exactly. Full scope, specialized
  gates and original media and WHP checks passed. No failed batch.
  Receipt interval 1312.956 s including gaps, versus 1270.987 s in S7.
  Both 600 s and 180–240 s targets missed.

### Review

1. Verification self-tests exercise the verifier on known inputs.
   They are useful tests of tooling, not runtime defensive branches.
   SoftPC 48618762 also filters units by owner. Private App work should
   exclude unchanged component units. Retain applicable repository checks.
2. Delivery owns the shared budget. CMake locks each width. Both lanes
   must exit successfully before merging evidence. LTO caches have
   separate roots per tree and target. No changes in frozen trees.
3. Three further lib checks each cover four registrations. Their source
   inputs match and only disposable work paths may differ. No new
   equivalence for compiled or product tests.
4. Cartridge and PC media resources are classified at partition time.
   The scheduler retains one writer per graph, shared media leases,
   desktop isolation and existing timeouts.
5. Input reads use bounded concurrency, keeping sorted path, length and
   byte order. Receipts identify timings, plans and commands. Use
   NXVM_JOBS=1 for serial operation when necessary.
6. MyNES cartridges x64 110.320 to 56.369 s and x86 110.549 to
   56.398 s. Integration span 661.04 to 657.06 s, so cartridge savings
   overlapped other work. Soft CPU longest batch 205.44 to 216.81 s,
   PC110 integrations 323.42 to 341.38 s. Total test time rose 23.68 s.
   Keep the observed local gains without claiming a repository speedup.
7. Tests live alongside existing tooling checks. No benchmark reruns.
   Removed 88 disposable items (387017219 bytes), second scan zero.
   NXVM retains receipts through T601 review. Unrelated RunOS drafts
   remain with their author.

Seconds below use S7 definitions with both stamp passes in build counts.
Shared preparation and generation are included in stage totals only.
Occupied is estimated from the union of receipt intervals per owner.

| Owner | Executed | Covered by probe | Compile | Link | Publish | Unit | Of which verifier cases | Integration | Checks | Occupied |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 86 | 6 | — | — | — | 19.943 | 11.925 | — | — | 19.943 |
| lib | 299 | 21 | — | — | — | 92.836 | 75.572 | 32.696 | — | 125.532 |
| my5160 | 8 | 0 | 4.909 | 8.240 | 0.035 | 0.716 | — | 55.304 | — | 56.020 |
| my5170 | 18 | 0 | 4.627 | 8.245 | 0.032 | 1.079 | — | 50.604 | — | 51.683 |
| mydeskpro386 | 63 | 0 | 4.517 | 9.256 | 0.033 | 2.379 | — | 149.348 | — | 151.727 |
| mynes | 124 | 0 | 4.579 | 4.079 | 0.023 | 55.159 | — | 118.587 | — | 173.746 |
| myob300 | 4 | 1 | 5.691 | 11.167 | 0.054 | 0.942 | — | 120.337 | 0.496 | 121.775 |
| mypc110 | 41 | 0 | 7.938 | 11.854 | 0.073 | 1.679 | — | 341.380 | — | 343.059 |
| myraidenii | 30 | 0 | 4.834 | 8.539 | 0.026 | 6.684 | — | 8.822 | — | 15.506 |
| nxvm | 128 | 0 | 8.440 | 10.677 | 0.059 | 10.181 | — | 110.379 | — | 120.560 |
| repository | 26 | 11 | — | — | — | 4.600 | — | — | 76.061 | 80.661 |
| runos | 27 | 0 | 8.282 | 2.601 | 0.014 | 2.929 | — | 71.814 | 0.866 | 75.609 |
| x86-core-base | 44 | 0 | — | — | — | 5.399 | — | — | — | 5.399 |
| x86-core-soft | 771 | 6 | — | — | — | 632.808 | 10.694 | — | — | 216.810 |
| x86-core-whp | 21 | 0 | — | — | — | 1.510 | — | 20.205 | — | 21.715 |
| x86-debug | 42 | 6 | — | — | — | 18.718 | 10.536 | — | — | 18.718 |
| x86-ibmpc | 37 | 3 | — | — | — | 18.019 | 14.704 | — | — | 18.019 |
| x86-nxvm | 909 | 6 | — | — | — | 126.746 | 38.570 | 0.415 | — | 119.871 |

Verified automatic base after P6: afb80e24840a65d885c46d9afe47533d74acfd32. Push steps P2 to P6 in seconds (including input and remote checks): 12.223, 13.599, 9.435, 9.691, 8.618.

## S9 acceptance

S9 targets three qualification costs. Historical S8 receipts are the only reference. No control suite, discarded samples, altered guest timing or timeout increases. Three contributors worked in parallel. No runtime source, public ABI or pinned tree changed.

- Soft fixtures reuse only Core-produced same-profile opcode traits. Each vector resets dynamic state. Block transfer restores touched data and instruction bytes while retaining full 1 MiB comparisons. x64 aggregate block transfer, software entry and emulation changed from 12.57/22.81/29.38 s to 2.27/7.19/6.10 s.
- The shared OB300/PC110 desktop probe reuses PNG encoding of identical frames, writes each requested capture and accounts for processing within polling cadence. Both PC110 Soft firmware groups keep their shared firmware exclusion without reserving desktop or WHP.
- DeskPro limits concurrent work to the overlay matrix and private desktop setup. Other probes keep serialization and the outer media lock.
- S8 and S9 selections match across graph-qualified test names and mapped cases (SHA256 3f03ce6ec69ade011b7c65987bc6530c4dd86cf2a581c91d44de05b60430c03d). 79 batches instead of 77. No skipped failures.

### S9 recovery

- run-bfd70ba7-f583-4d6f-9bb7-a492bd92fcde, run-86ee88db-d886-4c62-8dda-aef75525f1f3, run-5b48db10-6d70-4f20-81f3-0319b30f6c3a: 214.356/7.676/119.101 s. Repository owner fixture lacked command metadata. Corrected the fixture and checked ownership.
- run-fc51d3fe-217f-484f-9cf8-f47c7dc84307, run-3bc0f970-1ebd-4f69-a30b-07f3b5c8c89f, run-b7eb70dc-a1ab-4d78-b47c-d9d62480180a: 52.940/8.277/174.379 s. Automation check exceeded 60 s. CTest enumeration alone completed in 164.026 s, with items 401-500 taking 63.25 s. Trigger unresolved. Same publication resumed in run-e842c41b-814d-4e99-a288-50945166fa01 (345.600 s). Automation passed within its original limit. All four Soft graphs reported the same stale test manifest. Updated both hashes and verified the manifest.
- Changed inputs required new receipts. The final x64 standalone x86-nxvm batch reported 122.08 s case sum versus 229.82 s CTest wall. Timing variability and non-case overhead remain open.
- Final build run-86e53562-3c4d-4d6b-ab40-ade9fe36b2e2 39.696 s (24 configurations reused, 17 C objects and 22 executable links), publish run-cd1f0775-a3fb-463f-b464-5d0e8f83db31 6.842 s, test run-92039be9-c64d-4cc8-8af4-885d66c47d17 1093.225 s. RunOS guest-sp2 timed out after detecting the boot menu without a confirmed 800x600 login. Overlay hashes held. run-d87bfe60-1ccb-4f04-a4f5-71949246e8b8 184.981 s reused 70 validated batches, passed SP2 in 22.04 s under original limits, and finished the remaining work. First failure cause unconfirmed. All 2738 covered, including 60 proven mappings. No unverified success.

### S9 observations

Windows Large including all 19 formal receivers and RunOS. Build to passing test wall including SP2 recovery 1353.369 s vs 1312.956 s in S8. From first build including all corrections, diagnostics and gaps 2662.621 s. No overall speedup demonstrated. The four-process target remains unmet. Do not infer isolated App or guest speed from shared acceptance.

| Qualification wall seconds | S8 | S9 |
| --- | ---: | ---: |
| Soft four batches, union | 216.810 | 107.550 |
| PC110 integration, union | 341.380 | 235.611 |
| DeskPro integration | 149.348 | 83.491 |

PC110 integration accumulated 337.011 s. The desktop case changed from 148.44 to 140.94 s. Firmware overlapped the other ABI. DeskPro setup and matrix started together and took 74.09 and 65.71 s. Selected passing integration intervals occupied 591.591 s across a span of 738.860 s. Individual savings overlap and cannot be added.

Seconds below use actual original receipts for reused batches. Compile and link count the latest Ninja receiver entry and executable edges. Publish uses per-target timing. Unit, integration and checks sum successful batch durations. Occupied merges overlapping batch intervals per owner. Blank costs are unassigned. Shared configuration, specialized gates and recovery overhead remain in overall time.

Hygiene: qualified processes exited. Removed 141 private test files (706804939 bytes), rescan zero. Keep delivery evidence including failures for T601 review, persistent Ninja caches for incremental builds and pre-existing RunOS planning drafts for their owner. S9 scratch retired after P7. Frozen trees unchanged against ec9b0b7fd. No extra benchmark or T closure.

| Owner | Executed | Covered by probe | Compile | Link | Publish | Unit | Of which verifier cases | Integration | Checks | Occupied |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 86 | 6 | — | — | — | 27.380 | 13.760 | — | — | 27.380 |
| lib | 299 | 21 | — | — | — | 91.958 | 62.970 | 31.956 | — | 123.914 |
| my5160 | 8 | 0 | 1.986 | 3.157 | 0.027 | 1.151 | — | 55.658 | — | 56.809 |
| my5170 | 18 | 0 | 1.870 | 3.388 | 0.026 | 2.638 | — | 49.697 | — | 52.335 |
| mydeskpro386 | 63 | 0 | 1.849 | 3.187 | 0.026 | 20.564 | — | 83.491 | — | 104.055 |
| mynes | 124 | 0 | 2.279 | 1.339 | 0.014 | 55.540 | — | 119.336 | — | 113.335 |
| myob300 | 4 | 1 | 3.055 | 4.182 | 0.037 | 1.591 | — | 108.859 | 0.511 | 110.961 |
| mypc110 | 41 | 0 | 3.717 | 6.149 | 0.058 | 6.077 | — | 337.011 | — | 241.688 |
| myraidenii | 30 | 0 | 2.356 | 2.896 | 0.019 | 9.298 | — | 7.661 | — | 16.959 |
| nxvm | 128 | 0 | 3.666 | 6.537 | 0.041 | 43.084 | — | 111.106 | — | 154.190 |
| repository | 26 | 11 | — | — | — | 3.674 | — | — | 75.381 | 79.055 |
| runos | 27 | 0 | 3.897 | 1.101 | 0.012 | 4.079 | — | 60.049 | 0.519 | 64.647 |
| x86-core-base | 44 | 0 | — | — | — | 9.812 | — | — | — | 9.812 |
| x86-core-soft | 771 | 6 | — | — | — | 360.827 | 8.868 | — | — | 107.550 |
| x86-core-whp | 21 | 0 | — | — | — | 2.901 | — | 23.116 | — | 26.017 |
| x86-debug | 42 | 6 | — | — | — | 21.116 | 9.982 | — | — | 21.116 |
| x86-ibmpc | 37 | 3 | — | — | — | 16.368 | 12.903 | — | — | 16.368 |
| x86-nxvm | 909 | 6 | — | — | — | 454.240 | 33.006 | 1.074 | — | 272.061 |

Verified automatic base after P6: 16cf72edd8ac360be5bb34a4284600b8d1152a79. Push steps P2 to P6 in seconds (including input and remote checks): 9.657, 11.378, 7.574, 7.535, 7.52.

## S10 acceptance

Owner requested resource scheduling instead of more fixture tuning. Listing delivered command reuse, cost isolated writers and asynchronous launch, verifier audited script equivalence. Main integrated, corrected the service lock after review and owns the receipts. Listing independently reviewed cross-writer risks. No frozen tree, guest behavior, timeout or ABI change.

- Earlier build run-dee5ca15-8859-4fe3-8a59-74cac10ae46d 209.960 s, publish run-6232fd4f-7035-47d8-b4e7-973f8d3585e3 8.618 s and test run-e18de8f1-276f-415d-b83b-7a4edd3974ad 93.531 s. Owner concurrency assertion caught an unnecessary RunOS service exclusion. Removed the lock after tracing independent machines and pipes. Confirmed the original assertion and isolated root and nested CTest working directories before the corrected delivery. First build through accepted test including recovery 1068.76 s.
- Full S9 selection preserved, no benchmark series. Both automation gates consumed decoded command snapshots, 2.007 and 2.351 s. Same-graph checks overlapped units. S9 to S10 successful unit interval union 446.671 to 234.84 s and integration 591.591 to 360.91 s. Private CTest invocations allow overlapping writers. S10 still guarded independent native desktops. Long desktop tail and per-invocation cleanup move to S11.
- All 19 formal receivers plus RunOS preview. 24 warm configurations, 17 entry objects and 22 links in the corrected build. 409 private targets removed (389811170 bytes), disposable synthetic graph removed. Preserve failure and delivery receipts, cache, RunOS drafts and main-owned build/t601fin until S11 close. Technical commits P3 through P7 pushed and remote checked. Accepted head cc776ce6a033a5371d052e0855e114aeefede2e4.

Build, publication and final test seconds by receipt

- run-48caab7d-1008-4fe3-88ab-f6503b8769ad 47.938 s
- run-9e7f67df-7bf8-47e9-a857-7303dd9fe70f 7.349 s
- run-64d791dd-7508-49a7-a44c-64aeb7853fa8 644.508 s

Build start to test finish 707.94 s. 303 scheduling units, 2604 executions and 134 equivalences. Selection 99989aba81d1fad8f6ab01384db9075a49599317365b877358bc766550120a97. Selected work accumulated 2225.45 s over 591.27 s of occupied intervals. Per-owner columns sum elapsed seconds by phase and merge overlapping intervals for occupied time. Other gates and publication are outside these intervals.

|Owner|Executed|Equivalent|Checks|Unit|Integration|Occupied|
|---|---:|---:|---:|---:|---:|---:|
| emulator | 80 | 12 | 0 | 38.78 | 0 | 38.78 |
| lib | 290 | 30 | 0 | 148.99 | 33.49 | 120.62 |
| my5160 | 8 | 0 | 0 | 0.78 | 56.34 | 57.12 |
| my5170 | 18 | 0 | 0 | 1.27 | 53.78 | 55.06 |
| mydeskpro386 | 63 | 0 | 0 | 3.9 | 151.62 | 104.64 |
| mynes | 124 | 0 | 0 | 67.04 | 236.94 | 170.15 |
| myob300 | 4 | 1 | 0.46 | 0.92 | 115.06 | 116.43 |
| mypc110 | 41 | 0 | 0 | 2.38 | 348.18 | 196.57 |
| myraidenii | 30 | 0 | 0 | 13 | 8.13 | 21.13 |
| nxvm | 128 | 0 | 0 | 18.03 | 177.02 | 133.49 |
| repository | 26 | 11 | 95.62 | 4.53 | 0 | 35.43 |
| runos | 27 | 0 | 1.03 | 3.29 | 74.49 | 57.02 |
| x86-core-base | 38 | 6 | 0 | 5.07 | 0 | 5.07 |
| x86-core-soft | 744 | 33 | 0 | 352.5 | 0 | 150.4 |
| x86-core-whp | 21 | 0 | 0 | 1.75 | 21.81 | 18.35 |
| x86-debug | 36 | 12 | 0 | 20.52 | 0 | 20.52 |
| x86-ibmpc | 28 | 12 | 0 | 10.72 | 0 | 10.72 |
| x86-nxvm | 898 | 17 | 0 | 157.62 | 0.38 | 73.03 |

## S11 acceptance

The owner approved continuing S10 through S11 and closing T601 with this coordinated Windows acceptance. Main integrated resource scheduling and test-only inputs. Cost handled failed unit evidence. Listing isolated slot roots. Verifier independently reviewed dependencies and produced the complexity inventory. No new controls or pilot.

- Scheduler dispatches one case per integration or governance task, preserves CTest dependencies and independent bounded unit suites. Four private CTest roots replaced 303. A slot is reassigned only after supervisor closure. Each task owns its log, JUnit, name file and receipt. Independently named Win32 desktops can overlap. Portable probes took 155.208 and 128.313 s, with 155.21 s combined occupation vs 261.13 s in S10. Shared native input, firmware, mutable profile and MIDI leases remain. RunOS completed 20 integration cases in 42.83 occupied seconds, including SP2 in 28.212 s.
- Explicit full continuation of an unchanged all-product publication can distinguish edits to named test scripts and non-frozen test manifests. Same checkout, stable names and fixed inputs, intact graphs and output identities remain required. Source-scanning gates and affected checks rerun. Manifest changes invalidate the owning unit set. Unrecognized changes require a build. One failed unit shard can supply individual passes only with matching complete selection, JUnit, command and log evidence. Dependencies, untrusted data, timeouts or chained partial retries require a fresh affected suite. No fabricated aggregate pass. Shared media digests are computed once per path within the session.
- Initial build run-1dd91b25-7593-4097-84a2-9a99a973384f refreshed configuration after changing GraphCache and cost 245.217 s. Publish run-fcd9ff3a-1992-40c1-a3f7-2b00bc365c95 took 9.183 s. Test run-7447de9e-5ba4-4396-a9c6-9d6189c35368 stopped at 267.643 s. A negative fixture rejected the changed diagnostic for nonzero failures. Restored the existing error and moved repository unit checks ahead of long suites. The verifier itself changed, so the original receipt was ineligible. The parser identified the one actual failure separately from the other passing case in that log. First build through corrected acceptance took 1292.063 s.
- Technical delivery 97ded8c1b, 33f8ebd7c, 2ed7a1c9f, 44409a1c0 and d7ede534f verified against origin/master. Automatic accepted base d7ede534fd14dca29566598463403037cc4107ee via run-113c26c3-aee3-4713-a3b7-dfcfb05a8027. No source or frozen changes in S10/S11 outside test and build tooling. After process exit removed 96 disposable targets (387302463 bytes), rescan zero. Retain failure and handoff receipts for audit and persistent build caches. Main retires build/t601fin after archive push. Seven unrelated RunOS planning files remain with their original owner.

Build, publication and final test seconds by receipt

- run-e269ee86-f6c3-42af-843f-a48f763e9f64 72.47 s
- run-5a2a7884-bd33-4166-adf4-f7d8936f18bd 8.008 s
- run-98a0cdb4-b706-4b29-a21f-dd59caa6ad5b 651.046 s

Build start to test finish 740.41 s. 303 scheduling units, 2604 executions and 134 equivalences. Selection 99989aba81d1fad8f6ab01384db9075a49599317365b877358bc766550120a97. Selected work accumulated 2377.25 s over 597.69 s of occupied intervals. Per-owner columns sum elapsed seconds by phase and merge overlapping intervals for occupied time. Other gates and publication are outside these intervals.

|Owner|Executed|Equivalent|Checks|Unit|Integration|Occupied|
|---|---:|---:|---:|---:|---:|---:|
| emulator | 80 | 12 | 0 | 44.68 | 0 | 44.68 |
| lib | 290 | 30 | 0 | 189.69 | 37.23 | 144.31 |
| my5160 | 8 | 0 | 0 | 0.91 | 57.07 | 57.98 |
| my5170 | 18 | 0 | 0 | 1.39 | 52.36 | 53.75 |
| mydeskpro386 | 63 | 0 | 0 | 4.63 | 151.98 | 110.25 |
| mynes | 124 | 0 | 0 | 72.33 | 241.32 | 251.35 |
| myob300 | 4 | 1 | 0.41 | 1.22 | 128.31 | 129.95 |
| mypc110 | 41 | 0 | 0 | 3.13 | 363.59 | 204.1 |
| myraidenii | 30 | 0 | 0 | 13.71 | 9.79 | 23.49 |
| nxvm | 128 | 0 | 0 | 20.76 | 182.16 | 92.79 |
| repository | 26 | 11 | 103.47 | 5.65 | 0 | 34.98 |
| runos | 27 | 0 | 1.17 | 4.72 | 75.45 | 48.72 |
| x86-core-base | 38 | 6 | 0 | 8.44 | 0 | 8.44 |
| x86-core-soft | 744 | 33 | 0 | 366.94 | 0 | 159.81 |
| x86-core-whp | 21 | 0 | 0 | 2.59 | 21.27 | 16.47 |
| x86-debug | 36 | 12 | 0 | 25.18 | 0 | 25.18 |
| x86-ibmpc | 28 | 12 | 0 | 14.94 | 0 | 14.94 |
| x86-nxvm | 898 | 17 | 0 | 170.06 | 0.72 | 80.33 |

### T601 cumulative review

Scope begins at the parent of dc316df97. Account for M5 T601 commits through the S11 technical snapshot, separating other products' interleaved tasks and Td. The changed-function inventory below includes the final pending source bytes used in qualification. The same Windows Release evidence serves S11 and task closure.

1. Boundary checks pass. Git ancestry and impact own scope. Changed manifest entries fail before assembly. Full package checks still own directory completeness. Publication verifies identity before install and journal rollback. See test/tools/impact.js, publication.js and handoff.js. No retry loop, timeout increase or guest fallback.
2. Layering passes. App entries provide timestamps to the imported composition contract. Guest firmware owns complete debug lines. Tool entry owns handoff, graph and qualification. Qualification consumes owner selection, scheduling, coverage and recovery. No application depends on the delivery tool, no Soft-to-WHP dependency. The reviewed 48618762 sync remains intact.
3. Redundancy review passes with tool growth disclosed. From T-only numstat including pending files the churn is +2012/-340 in tools/shared, +791/-144 in test/tools and +784/-229 in cmake. These are cumulative edits, not net product size. Shared result recording serves sync and async child lifetimes. Inventory and source checks reuse exact proven inputs. Independent ABI, executable, package and fixture behavior retains separate proof.
4. Complexity review retains explicit costs. The deployed boot probe adds real receiver scenarios (C peak 68 to 72). JS now covers staged delivery, journal recovery, scope and handoff, with entry main at 59. CMake build_graph at 39 handles graph combinations, proof and cache state. Removed the former checks loop and duplicated command enumeration. Scheduling decisions remain centralized. High entry complexity is a maintenance cost. Avoid extending this dispatcher for new App features.
5. Traceability passes. See S1 through S10 above, including S7 firmware trace handling and S9 failures. S11 worker closure precedes slot release. Failure drains running children and persists the ledger. Untouched source receipts distinguish actual execution, inherited cases and rejected evidence. Final checks preserve strict compiler, static, manifest, negative, dual ABI and native product requirements.
6. Performance evidence passes with unmet targets. Single coordinated Windows Release per stage with four slots, history only per owner. Build to success 1312.956 s S8, 1353.369 s S9 including SP2 recovery, 707.94 s S10 and 740.41 s S11 for final inputs. S11 vs S10 build +24.532 s, unit occupation +24.72 s, integration occupation -21.87 s. Four slots busy 2377.25 / (4 x 597.69) = 99.44% during occupied intervals. This measures concurrent waits as well as execution, not CPU utilization. S11 case work alone would require 594.31 s at the same observed task durations and perfect packing. Ten-minute full and three-to-four-minute four-slot goals remain unmet. No inference about standalone App, common-only times or actual guest speed. Host CPU, spread and repeated-run statistics unavailable under the no-benchmark directive. Prior failures and recovery costs remain in the record.
7. Coverage passes. test/tools/owners.js includes partial.js, coverage.js checks concurrent writers and slot reuse, handoff.js exercises leaf invalidation and impact.js checks changed manifest entries. Every required graph/group/name matched the historical selection exactly once by actual execution or approved mapping. Full release inventory, both ABI units, standalone graphs, integrations, existing PGO configuration on both default Release graphs and negative gates, 550 direct strict rows and original guest assertions retained. No skips. Formal publisher and preview came from the checked inputs, verification scoped to Windows. Further optimization should target actual per-case costs and configure invalidation, not more slots alone.

### T601 changed functions

From dc316df97 parent through ca8c0e098, 107 M5 T601 commits. Other commits excluded (93). Discontinuous file versions form separate intervals. WT denotes pending technical inputs. Changes cancelled within an interval are omitted. No build or benchmark.

WT inputs `cmake/GraphCache.cmake`, `test/tools/coverage.js`, `test/tools/handoff.js`, `test/tools/owners.js`, `tools/shared/coverage.js`, `tools/shared/entry.js`, `tools/shared/handoff.js`, `tools/shared/qualification.js`, `tools/shared/recovery.js`, `tools/shared/schedule.js`, `test/tools/partial.js`.

Fixed source method (all branches, no preprocessing or execution). C counts one plus if, for, while including do conditions, nondefault case, ternary and short-circuit operators. JS Acorn AST adds catches, optional chains and logical assignments, counting nested functions separately. CMake counts one plus if, elseif and loops. CMD counts one plus line-leading if and for and logical operators. Top-level script rows exclude named function decisions. Anonymous callbacks pair by enclosing function, inferred name and occurrence. C and CMake are lexical estimates. A dash marks absence.

| Changed paths | Decisions | Peak | Highest |
| --- | ---: | ---: | --- |
| Before All | 1169 | 124 | cmake/nxvm/NxvmProduct.cmake (file) |
| Before C | 474 | 68 | test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c main |
| Before JS | 234 | 39 | test/app-myob300/integration/desktop_probe.js observe |
| Before CMake | 11 | 6 | cmake/PublishProducts.cmake repository_publish_product |
| After All | 2142 | 128 | cmake/nxvm/NxvmProduct.cmake (file) |
| After C | 555 | 72 | test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c main |
| After JS | 943 | 59 | tools/shared/entry.js main |
| After CMake | 69 | 39 | cmake/BuildProducts.cmake build_graph |

| Path | Function | Before | After |
| --- | --- | ---: | ---: |
| `CMakeLists.txt (S1 P21 to S2 P3)` | `(file)` | 28 | 34 |
| `CMakeLists.txt (S4 P4 to S6 P2)` | `(file)` | 35 | 53 |
| `CMakeLists.txt (S4 P4 to S6 P2)` | `repository_common_directory` | — | 4 |
| `app-runos/CMakeLists.txt` | `(file)` | 3 | 4 |
| `app-runos/test/CMakeLists.txt (S1 P23 to S1 P23)` | `(file)` | 13 | 15 |
| `app-runos/test/CMakeLists.txt (S3 P6 to S3 P6)` | `(file)` | 17 | 18 |
| `app-runos/test/integration/product/native.c` | `interact` | 16 | 21 |
| `app-runos/test/integration/product/native.c` | `wmain` | 16 | 19 |
| `app-runos/test/integration/product/native.c` | `prepared` | — | 15 |
| `app-runos/test/integration/product/native.c` | `boot_sp2` | — | 11 |
| `app-runos/test/integration/product/windows.cjs` | `(module)` | — | 1 |
| `app-runos/test/integration/product/windows.cjs` | `run` | — | 1 |
| `app-runos/test/integration/product/windows.cjs` | `main` | — | 10 |
| `app-runos/test/integration/product/windows.cjs` | `catch` | — | 1 |
| `app-runos/tools/firmware.cmake` | `(file)` | 9 | 9 |
| `cmake/BuildEnvironment.cmake` | `(file)` | 6 | 6 |
| `cmake/BuildEnvironment.cmake` | `repository_cache_lto` | — | 5 |
| `cmake/BuildProducts.cmake` | `(file)` | 13 | 20 |
| `cmake/BuildProducts.cmake` | `build_graph` | — | 39 |
| `cmake/CommonTests.cmake` | `(file)` | — | 8 |
| `cmake/GraphCache.cmake` | `graph_key` | — | 3 |
| `cmake/GraphCache.cmake` | `configure_graph` | — | 3 |
| `cmake/GraphCache.cmake` | `(file)` | — | 4 |
| `cmake/OwnerMedia.cmake` | `owner_media` | — | 2 |
| `cmake/OwnerMedia.cmake` | `(file)` | — | 12 |
| `cmake/PublishProduct.cmake` | `(file)` | 2 | 2 |
| `cmake/PublishProducts.cmake` | `repository_publish_product` | 6 | 9 |
| `cmake/PublishProducts.cmake` | `(file)` | 1 | 1 |
| `cmake/QualificationTargets.cmake (S1 P21 to S1 P24)` | `(file)` | — | 9 |
| `cmake/QualificationTargets.cmake (S4 P4 to S5 P2)` | `(file)` | 9 | 14 |
| `cmake/WindowsToolchainVersion.cmake` | `(file)` | — | 4 |
| `cmake/nxvm/NxvmProduct.cmake` | `nxvm_product_request` | 1 | — |
| `cmake/nxvm/NxvmProduct.cmake` | `nxvm_select_service` | 2 | — |
| `cmake/nxvm/NxvmProduct.cmake` | `nxvm_add_service_integration` | 2 | 2 |
| `cmake/nxvm/NxvmProduct.cmake` | `project_add_console_integration_test` | 1 | 3 |
| `cmake/nxvm/NxvmProduct.cmake` | `(file)` | 124 | 128 |
| `cmake/nxvm/NxvmProductProfile.cmake` | `nxvm_require_profile_asset` | 3 | — |
| `cmake/nxvm/NxvmProductProfile.cmake` | `nxvm_require_manifest` | 3 | — |
| `cmake/nxvm/NxvmProductProfile.cmake` | `(file)` | 5 | 4 |
| `cmake/nxvm/NxvmRepositoryTests.cmake` | `(file)` | 1 | 2 |
| `cmake/nxvm/NxvmTimingTests.cmake` | `(file)` | 7 | 8 |
| `cmake/nxvm/PcPolicy.cmake` | `nxvm_product_request` | — | 1 |
| `cmake/nxvm/PcPolicy.cmake` | `nxvm_select_service` | — | 2 |
| `cmake/nxvm/PcPolicy.cmake` | `(file)` | — | 1 |
| `cmake/nxvm/PcTestSession.cmake` | `(file)` | — | 2 |
| `cmake/nxvm/PortableProbe.cmake` | `(file)` | — | 5 |
| `cmake/nxvm/ProfileAssets.cmake` | `nxvm_require_profile_asset` | — | 3 |
| `cmake/nxvm/ProfileAssets.cmake` | `nxvm_require_manifest` | — | 3 |
| `cmake/nxvm/ProfileAssets.cmake` | `(file)` | — | 2 |
| `cmake/nxvm/tests/verify_registration_formats.cmake` | `check` | — | 4 |
| `cmake/nxvm/tests/verify_registration_formats.cmake` | `(file)` | — | 3 |
| `cmake/nxvm/verify_unit_test_registration.cmake` | `(file)` | 19 | 19 |
| `src/app-my5160/main.c` | `main` | 1 | 1 |
| `src/app-my5170/main.c` | `main` | 1 | 1 |
| `src/app-mydeskpro386/main.c` | `main` | 1 | 1 |
| `src/app-mynes/product/composition.c` | `app_composition_run` | 6 | 6 |
| `src/app-mynes/product/main.c` | `main` | 2 | 2 |
| `src/app-myob300/main.c` | `main` | 1 | 1 |
| `src/app-mypc110/main.c` | `main` | 1 | 1 |
| `src/app-myraidenii/product/composition.c` | `myraidenii_product_run` | 9 | 9 |
| `src/app-myraidenii/product/main.c` | `main` | 3 | 3 |
| `src/app-nxvm/main.c` | `main` | 1 | 1 |
| `src/app-runos/firmware/firmware.c` | `reset` | 1 | 1 |
| `src/app-runos/firmware/firmware.c` | `debug_write` | 2 | 3 |
| `src/app-runos/firmware/firmware.c` | `runos_firmware_report` | 5 | 5 |
| `src/app-runos/firmware/firmware.c` | `flush_trace` | — | 2 |
| `src/app-runos/product/main.c` | `interactive` | 2 | 2 |
| `src/emulator/product/CMakeLists.txt` | `(file)` | 1 | 1 |
| `src/emulator/product/composition.c` | `emulator_product_run` | 18 | 19 |
| `src/x86-ibmpc/product/entry.c` | `x86_ibmpc_product_run` | 6 | 6 |
| `src/x86-nxvm/product/startup.c` | `x86_nxvm_product_run` | 9 | 9 |
| `test/app-mynes/unit/product/composition_smoke.c` | `main` | 1 | 1 |
| `test/app-myob300/CMakeLists.txt` | `(file)` | 7 | 3 |
| `test/app-myob300/integration/desktop_native.c` | `visit_window` | 5 | 6 |
| `test/app-myob300/integration/desktop_native.c` | `wmain` | 36 | 37 |
| `test/app-myob300/integration/desktop_probe.js` | `(module)` | 2 | 2 |
| `test/app-myob300/integration/desktop_probe.js` | `options` | 15 | 15 |
| `test/app-myob300/integration/desktop_probe.js` | `observe` | 39 | 46 |
| `test/app-myob300/integration/desktop_probe.js` | `observe.wait#4` | 1 | 3 |
| `test/app-myob300/integration/desktop_probe.js` | `observe.wait#5` | 1 | 1 |
| `test/app-myob300/integration/desktop_probe.js` | `observe.wait#6` | 2 | 1 |
| `test/app-myob300/integration/desktop_probe.js` | `observe.wait#7` | 1 | 2 |
| `test/app-myob300/integration/desktop_probe.js` | `observe.wait#8` | 2 | 1 |
| `test/app-myob300/integration/desktop_probe.js` | `run` | 11 | 23 |
| `test/app-myob300/integration/desktop_probe.js` | `observe.wait#9` | — | 2 |
| `test/app-myob300/integration/desktop_probe.js` | `run.some` | — | 1 |
| `test/app-myraidenii/unit/product/composition_smoke.c` | `main` | 29 | 29 |
| `test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c` | `boot_monitor_prompt` | 7 | 7 |
| `test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c` | `main` | 68 | 72 |
| `test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c` | `expect_console` | — | 6 |
| `test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c` | `qualify_guest` | — | 27 |
| `test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c` | `qualification` | — | 7 |
| `test/app-nxvm/diagnostic/product/private_desktop.c` | `wmain` | — | 9 |
| `test/app-runos/integration/product/lease.cjs` | `(module)` | 1 | 2 |
| `test/app-runos/integration/product/lease.cjs` | `exercise` | 4 | 4 |
| `test/app-runos/integration/product/lease.cjs` | `launch` | 9 | 12 |
| `test/app-runos/integration/product/post.cjs` | `(module)` | 2 | 2 |
| `test/app-runos/integration/product/post.cjs` | `exercise` | 10 | 9 |
| `test/app-runos/integration/product/windows.cjs` | `(module)` | 1 | 2 |
| `test/emulator/product/composition_smoke.c` | `composition_run_formats_app_opening` | 6 | 3 |
| `test/lib/base/linux/sync_smoke.c` | `main` | 24 | 25 |
| `test/lib/base/win32/sync_smoke.c` | `main` | 18 | 19 |
| `test/lib/console-broker/win32/broker_blocking_gate_smoke.c` | `tracked_create` | 3 | — |
| `test/lib/console-broker/win32/broker_blocking_gate_smoke.c` | `tracked_destroy` | 2 | — |
| `test/lib/console-broker/win32/broker_blocking_gate_smoke.c` | `tracked_enter` | 2 | — |
| `test/lib/console/console_blocking_gate_smoke.c` | `tracked_create` | 3 | — |
| `test/lib/console/console_blocking_gate_smoke.c` | `tracked_destroy` | 2 | — |
| `test/lib/console/console_blocking_gate_smoke.c` | `tracked_enter` | 2 | — |
| `test/lib/fixtures/blocking_gate_interface.h` | `tracked_create` | — | 3 |
| `test/lib/fixtures/blocking_gate_interface.h` | `tracked_destroy` | — | 2 |
| `test/lib/fixtures/blocking_gate_interface.h` | `tracked_enter` | — | 2 |
| `test/lib/fixtures/keyboard_capture_interface.h` | `capture_event` | — | 8 |
| `test/lib/fixtures/keyboard_capture_interface.h` | `key_sequence` | — | 2 |
| `test/lib/fixtures/keyboard_capture_interface.h` | `no_failure` | — | 1 |
| `test/lib/fixtures/keyboard_capture_interface.h` | `no_join` | — | 1 |
| `test/lib/fixtures/keyboard_capture_interface.h` | `no_dispose` | — | 1 |
| `test/lib/kvm-console/win32/console_keyboard_lifetime_smoke.c` | `capture_event` | 8 | — |
| `test/lib/kvm-console/win32/console_keyboard_lifetime_smoke.c` | `key_sequence` | 2 | — |
| `test/lib/kvm-console/win32/console_keyboard_lifetime_smoke.c` | `no_failure` | 1 | — |
| `test/lib/kvm-console/win32/console_keyboard_lifetime_smoke.c` | `no_join` | 1 | — |
| `test/lib/kvm-console/win32/console_keyboard_lifetime_smoke.c` | `no_dispose` | 1 | — |
| `test/lib/kvm-window/win32/window_keyboard_lifetime_smoke.c` | `capture_event` | 8 | — |
| `test/lib/kvm-window/win32/window_keyboard_lifetime_smoke.c` | `key_sequence` | 2 | — |
| `test/lib/kvm-window/win32/window_keyboard_lifetime_smoke.c` | `no_failure` | 1 | — |
| `test/lib/kvm-window/win32/window_keyboard_lifetime_smoke.c` | `no_join` | 1 | — |
| `test/lib/kvm-window/win32/window_keyboard_lifetime_smoke.c` | `no_dispose` | 1 | — |
| `test/lib/storage/storage_read_smoke.c` | `changed` | 3 | 4 |
| `test/lib/storage/storage_read_smoke.c` | `main` | 6 | 8 |
| `test/lib/storage/storage_read_smoke.c` | `tail` | — | 2 |
| `test/tools/CMakeLists.txt` | `(file)` | 5 | 8 |
| `test/tools/application.js` | `(module)` | — | 6 |
| `test/tools/application.js` | `filter` | — | 1 |
| `test/tools/application.js` | `filter#2` | — | 1 |
| `test/tools/build_cleanup.js` | `(module)` | 9 | 9 |
| `test/tools/coverage.js` | `(module)` | — | 5 |
| `test/tools/coverage.js` | `entry` | — | 1 |
| `test/tools/coverage.js` | `parse` | — | 1 |
| `test/tools/coverage.js` | `map` | — | 1 |
| `test/tools/coverage.js` | `map#2` | — | 1 |
| `test/tools/coverage.js` | `map#3` | — | 1 |
| `test/tools/coverage.js` | `throws` | — | 1 |
| `test/tools/coverage.js` | `throws#2` | — | 1 |
| `test/tools/coverage.js` | `isolatedWriters` | — | 6 |
| `test/tools/coverage.js` | `isolatedWriters.run` | — | 1 |
| `test/tools/coverage.js` | `catch` | — | 1 |
| `test/tools/handoff.js` | `(module)` | — | 1 |
| `test/tools/handoff.js` | `exercise` | — | 1 |
| `test/tools/handoff.js` | `exercise.act` | — | 1 |
| `test/tools/handoff.js` | `exercise.rejects` | — | 1 |
| `test/tools/handoff.js` | `exercise.rejects#2` | — | 1 |
| `test/tools/handoff.js` | `exercise.rejects#3` | — | 1 |
| `test/tools/handoff.js` | `exercise.rejects#4` | — | 1 |
| `test/tools/handoff.js` | `exercise.rejects#5` | — | 1 |
| `test/tools/handoff.js` | `finally` | — | 1 |
| `test/tools/impact.js (S1 P32 to S1 P32)` | `(module)` | — | 2 |
| `test/tools/impact.js (S1 P32 to S1 P32)` | `write` | — | 1 |
| `test/tools/impact.js (S1 P32 to S1 P32)` | `throws` | — | 1 |
| `test/tools/impact.js (S7 P2 to S10 P3)` | `(module)` | 3 | 3 |
| `test/tools/impact.js (S7 P2 to S10 P3)` | `throws#2` | — | 1 |
| `test/tools/owner_media.js` | `(module)` | — | 4 |
| `test/tools/owner_media.js` | `run` | — | 1 |
| `test/tools/owner_media.js` | `nes` | — | 6 |
| `test/tools/owner_media.js` | `desktop` | — | 15 |
| `test/tools/owner_media.js` | `desktop.some` | — | 1 |
| `test/tools/owner_media.js` | `guest` | — | 5 |
| `test/tools/owner_media.js` | `guest.filter` | — | 1 |
| `test/tools/owner_media.js` | `guest.map` | — | 1 |
| `test/tools/owners.js` | `(module)` | — | 1 |
| `test/tools/owners.js` | `map` | — | 1 |
| `test/tools/owners.js` | `map#2` | — | 1 |
| `test/tools/owners.js` | `checkEquivalence` | — | 1 |
| `test/tools/owners.js` | `checkEquivalence.map` | — | 2 |
| `test/tools/owners.js` | `checkEquivalence.map#2` | — | 1 |
| `test/tools/owners.js` | `check` | — | 2 |
| `test/tools/owners.js` | `check.map` | — | 1 |
| `test/tools/owners.js` | `check.map#2` | — | 1 |
| `test/tools/owners.js` | `check.map#3` | — | 1 |
| `test/tools/owners.js` | `check.schedule` | — | 1 |
| `test/tools/owners.js` | `check.schedule.Promise` | — | 1 |
| `test/tools/owners.js` | `check.map#4` | — | 1 |
| `test/tools/owners.js` | `check.schedule#2` | — | 1 |
| `test/tools/owners.js` | `check.schedule#2.Promise` | — | 1 |
| `test/tools/owners.js` | `check.schedule#3` | — | 1 |
| `test/tools/owners.js` | `check.schedule#3.Promise` | — | 1 |
| `test/tools/owners.js` | `check.start` | — | 1 |
| `test/tools/owners.js` | `check.resume` | — | 1 |
| `test/tools/owners.js` | `finally` | — | 1 |
| `test/tools/partial.js` | `(module)` | — | 2 |
| `test/tools/partial.js` | `map` | — | 1 |
| `test/tools/partial.js` | `start` | — | 1 |
| `test/tools/partial.js` | `fresh` | — | 1 |
| `test/tools/partial.js` | `fixture` | — | 5 |
| `test/tools/publication.js` | `(module)` | — | 1 |
| `test/tools/publication.js` | `file` | — | 1 |
| `test/tools/publication.js` | `put` | — | 1 |
| `test/tools/publication.js` | `read` | — | 1 |
| `test/tools/publication.js` | `map` | — | 1 |
| `test/tools/publication.js` | `linkSync` | — | 2 |
| `test/tools/publication.js` | `throws` | — | 1 |
| `test/tools/publication.js` | `throws#2` | — | 1 |
| `test/tools/publication.js` | `throws#3` | — | 1 |
| `test/tools/publication.js` | `throws#3.map` | — | 1 |
| `test/tools/publication.js` | `throws#4` | — | 1 |
| `test/tools/publication.js` | `throws#5` | — | 1 |
| `test/tools/publication.js` | `throws#6` | — | 1 |
| `test/tools/publication.js` | `throws#7` | — | 1 |
| `test/tools/publication.js` | `throws#8` | — | 1 |
| `test/tools/verify_automation.cmake` | `(file)` | 5 | 8 |
| `test/tools/verify_line_endings.cmake` | `(file)` | 6 | 6 |
| `test/tools/verify_windows.js` | `(module)` | — | 2 |
| `test/tools/verify_windows.js` | `map` | — | 1 |
| `test/tools/verify_windows.js` | `throws` | — | 1 |
| `test/tools/verify_windows.js` | `throws#2` | — | 1 |
| `test/tools/verify_windows.js` | `throws#3` | — | 1 |
| `test/tools/verify_windows.js` | `throws#4` | — | 1 |
| `test/verify_test_boundaries.cmake` | `(file)` | 43 | 43 |
| `test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c` | `v30_block_prepare` | 2 | 2 |
| `test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c` | `v30_block_cases` | 44 | 44 |
| `test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c` | `v30_block_pattern` | — | 1 |
| `test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c` | `v30_block_restart_cpu` | — | 1 |
| `test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c` | `v30_block_restore` | — | 2 |
| `test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c` | `v30_block_restore_case` | — | 3 |
| `test/x86-core-soft/cpu/support/cpu_v30_memory_fixture.h` | `v30_memory_restart` | 1 | 4 |
| `test/x86-debug/xasm32/xasm32_bounds_smoke.c` | `main` | 18 | 9 |
| `test/x86-debug/xasm32/xasm32_bounds_smoke.c` | `scan_map` | — | 6 |
| `test/x86-debug/xasm32/xasm32_smoke.c` | `main` | 32 | 32 |
| `test/x86-ibmpc/product/entry_smoke.c` | `emulator_product_run` | 12 | 13 |
| `test/x86-ibmpc/product/entry_smoke.c` | `main` | 17 | 17 |
| `test/x86-nxvm/product/startup_smoke.c` | `x86_ibmpc_product_run` | 14 | 15 |
| `test/x86-nxvm/product/startup_smoke.c` | `main` | 45 | 45 |
| `tools/build.cmd` | `(file)` | 12 | 12 |
| `tools/delivery.cmd` | `(file)` | — | 2 |
| `tools/mynes/measure_performance.js` | `(module)` | 3 | 3 |
| `tools/mynes/measure_performance.js` | `measure` | 19 | 19 |
| `tools/mynes/verify_shared_standalone.cmake` | `(file)` | 19 | 19 |
| `tools/myraidenii/selected_set_startup_probe.js` | `(module)` | 1 | 1 |
| `tools/myraidenii/selected_set_startup_probe.js` | `supervisor` | 3 | 3 |
| `tools/nxvm/research/bochx/bochx_manifest_check.cmake` | `(file)` | 16 | 16 |
| `tools/nxvm/verification_audit.js` | `(module)` | 3 | 3 |
| `tools/nxvm/verification_audit.js` | `readCases` | 17 | — |
| `tools/nxvm/verification_audit.js` | `readCases.map` | 1 | — |
| `tools/nxvm/verification_audit.js` | `readCases.every` | 1 | — |
| `tools/nxvm/verification_pair.js` | `(module)` | 4 | 4 |
| `tools/nxvm/verification_pair.js` | `plan` | 7 | 7 |
| `tools/nxvm/verification_pair.js` | `run` | 8 | 8 |
| `tools/nxvm/verification_pair_test.js` | `(module)` | 3 | 3 |
| `tools/nxvm/verification_parallel.js` | `(module)` | 3 | 3 |
| `tools/nxvm/verification_parallel.js` | `trial` | 15 | 15 |
| `tools/nxvm/verification_preflight.cmake` | `(file)` | 7 | 7 |
| `tools/nxvm/verification_preflight.js` | `(module)` | 3 | 3 |
| `tools/nxvm/verification_preflight.js` | `run` | 17 | 17 |
| `tools/nxvm/verification_review.js` | `(module)` | 1 | 1 |
| `tools/nxvm/verification_review.js` | `review` | 12 | 12 |
| `tools/nxvm/verification_static.cmake` | `(file)` | 2 | 2 |
| `tools/shared/application.js` | `(module)` | — | 1 |
| `tools/shared/application.js` | `owns` | — | 15 |
| `tools/shared/application.js` | `graphsForApp` | — | 4 |
| `tools/shared/application.js` | `graphsForApp.applies` | — | 1 |
| `tools/shared/application.js` | `graphsForApp.applies.find` | — | 1 |
| `tools/shared/baseline.js` | `(module)` | — | 1 |
| `tools/shared/baseline.js` | `recordPath` | — | 1 |
| `tools/shared/baseline.js` | `read` | — | 1 |
| `tools/shared/baseline.js` | `empty` | — | 1 |
| `tools/shared/baseline.js` | `selectBase` | — | 23 |
| `tools/shared/baseline.js` | `recordPush` | — | 17 |
| `tools/shared/baseline.js` | `recordPush.map` | — | 1 |
| `tools/shared/baseline.js` | `recordPush.some` | — | 1 |
| `tools/shared/build_widths.js` | `(module)` | — | 2 |
| `tools/shared/build_widths.js` | `build` | — | 1 |
| `tools/shared/build_widths.js` | `build.Promise` | — | 1 |
| `tools/shared/build_widths.js` | `build.Promise.once` | — | 2 |
| `tools/shared/build_widths.js` | `assemble` | — | 7 |
| `tools/shared/build_widths.js` | `catch` | — | 1 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `(module)` | — | 1 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `read` | — | 1 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `identity` | — | 4 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `candidates` | — | 1 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `candidates.map` | — | 13 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `candidates.map.every` | — | 2 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `matrix` | — | 7 |
| `tools/shared/candidates.js (S1 P21 to S1 P21)` | `matrix.map` | — | 1 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `(module)` | 1 | 1 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `matrix` | 7 | 3 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `refresh` | — | 17 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `refresh.filter` | — | 2 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `refresh.filter#2` | — | 1 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `refresh.map` | — | 1 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `refresh.map.find` | — | 1 |
| `tools/shared/candidates.js (S6 P2 to S6 P2)` | `refresh.flatMap` | — | 1 |
| `tools/shared/clear_build.js` | `(module)` | 3 | 3 |
| `tools/shared/clear_build.js` | `argumentsFrom` | 13 | 14 |
| `tools/shared/clear_build.js` | `inspect` | 10 | 14 |
| `tools/shared/clear_build.js` | `clearBuild` | 23 | 26 |
| `tools/shared/clear_build.js` | `runtimeFile` | — | 4 |
| `tools/shared/cmake.cmd` | `(file)` | — | 11 |
| `tools/shared/cmake.js` | `(module)` | — | 4 |
| `tools/shared/cmake.js` | `find` | — | 1 |
| `tools/shared/coverage.js` | `(module)` | — | 1 |
| `tools/shared/coverage.js` | `sha` | — | 1 |
| `tools/shared/coverage.js` | `read` | — | 1 |
| `tools/shared/coverage.js` | `seconds` | — | 1 |
| `tools/shared/coverage.js` | `check` | — | 2 |
| `tools/shared/coverage.js` | `readCases` | — | 33 |
| `tools/shared/coverage.js` | `readCases.map` | — | 1 |
| `tools/shared/coverage.js` | `readCases.every` | — | 3 |
| `tools/shared/coverage.js` | `readCases.map#2` | — | 1 |
| `tools/shared/coverage.js` | `readCases.every#2` | — | 1 |
| `tools/shared/coverage.js` | `reconcile` | — | 3 |
| `tools/shared/coverage.js` | `reconcile.some` | — | 1 |
| `tools/shared/coverage.js` | `reconcile.sort` | — | 1 |
| `tools/shared/coverage.js` | `execute` | — | 5 |
| `tools/shared/coverage.js` | `executeBatch` | — | 1 |
| `tools/shared/coverage.js` | `executeBatch.Promise` | — | 1 |
| `tools/shared/coverage.js` | `executeBatch.Promise.once` | — | 1 |
| `tools/shared/coverage.js` | `executeBatch.Promise.once#2` | — | 1 |
| `tools/shared/coverage.js` | `record` | — | 9 |
| `tools/shared/coverage.js` | `inventory` | — | 10 |
| `tools/shared/coverage.js` | `inventory.applies` | — | 1 |
| `tools/shared/coverage.js` | `inventory.map` | — | 1 |
| `tools/shared/coverage.js` | `inventory.filter` | — | 1 |
| `tools/shared/coverage.js` | `select` | — | 10 |
| `tools/shared/entry.js` | `(module)` | — | 1 |
| `tools/shared/entry.js` | `read` | — | 1 |
| `tools/shared/entry.js` | `save` | — | 1 |
| `tools/shared/entry.js` | `prior` | — | 6 |
| `tools/shared/entry.js` | `bindTests` | — | 7 |
| `tools/shared/entry.js` | `bindTests.filter` | — | 1 |
| `tools/shared/entry.js` | `check` | — | 7 |
| `tools/shared/entry.js` | `checkGraph` | — | 3 |
| `tools/shared/entry.js` | `graphFiles` | — | 5 |
| `tools/shared/entry.js` | `graphFiles.map` | — | 1 |
| `tools/shared/entry.js` | `graphFiles.map#2` | — | 1 |
| `tools/shared/entry.js` | `assemble` | — | 7 |
| `tools/shared/entry.js` | `common` | — | 2 |
| `tools/shared/entry.js` | `common.map` | — | 1 |
| `tools/shared/entry.js` | `build` | — | 7 |
| `tools/shared/entry.js` | `build.filter` | — | 1 |
| `tools/shared/entry.js` | `build.filter#2` | — | 1 |
| `tools/shared/entry.js` | `build.tool` | — | 1 |
| `tools/shared/entry.js` | `scopeOf` | — | 14 |
| `tools/shared/entry.js` | `scopeOf.some` | — | 1 |
| `tools/shared/entry.js` | `scopeOf.every` | — | 1 |
| `tools/shared/entry.js` | `recover` | — | 3 |
| `tools/shared/entry.js` | `recover.some` | — | 1 |
| `tools/shared/entry.js` | `recover.filter` | — | 1 |
| `tools/shared/entry.js` | `acquire` | — | 9 |
| `tools/shared/entry.js` | `acquire.some` | — | 1 |
| `tools/shared/entry.js` | `main` | — | 59 |
| `tools/shared/entry.js` | `main.some` | — | 1 |
| `tools/shared/entry.js` | `start` | — | 9 |
| `tools/shared/entry.js` | `start.some` | — | 1 |
| `tools/shared/entry.js` | `catch` | — | 1 |
| `tools/shared/handoff.js` | `(module)` | — | 1 |
| `tools/shared/handoff.js` | `git` | — | 1 |
| `tools/shared/handoff.js` | `head` | — | 1 |
| `tools/shared/handoff.js` | `branch` | — | 1 |
| `tools/shared/handoff.js` | `remote` | — | 1 |
| `tools/shared/handoff.js` | `readInput` | — | 4 |
| `tools/shared/handoff.js` | `testInputs` | — | 7 |
| `tools/shared/handoff.js` | `testInputs.map` | — | 1 |
| `tools/shared/handoff.js` | `inputs` | — | 10 |
| `tools/shared/handoff.js` | `inputs.map` | — | 1 |
| `tools/shared/handoff.js` | `inputs.filter` | — | 2 |
| `tools/shared/handoff.js` | `reviewed` | — | 5 |
| `tools/shared/handoff.js` | `reviewed.some` | — | 1 |
| `tools/shared/handoff.js` | `handoff` | — | 21 |
| `tools/shared/headless_run.cmake` | `(file)` | 9 | 9 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `(module)` | — | 1 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `split` | — | 1 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact` | — | 10 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact.filter` | — | 1 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact.some` | — | 1 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact.every` | — | 1 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact.filter#2` | — | 2 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact.filter#3` | — | 1 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `impact.map` | — | 2 |
| `tools/shared/impact.js (S1 P32 to S1 P32)` | `protect` | — | 4 |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `(module)` | 1 | 1 |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `impact` | 10 | 12 |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `impact.some` | 1 | — |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `impact.every` | 2 | — |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `impact.filter#2` | 2 | 2 |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `preflight` | — | 8 |
| `tools/shared/impact.js (S5 P2 to S10 P3)` | `preflight.map` | — | 1 |
| `tools/shared/layers.js` | `(module)` | — | 4 |
| `tools/shared/layers.js` | `filter` | — | 1 |
| `tools/shared/layers.js` | `outward` | — | 5 |
| `tools/shared/layers.js` | `affected` | — | 16 |
| `tools/shared/owners.js` | `(module)` | — | 1 |
| `tools/shared/owners.js` | `owner` | — | 9 |
| `tools/shared/owners.js` | `owner.map` | — | 1 |
| `tools/shared/owners.js` | `owner.filter` | — | 2 |
| `tools/shared/owners.js` | `purpose` | — | 4 |
| `tools/shared/owners.js` | `map` | — | 1 |
| `tools/shared/owners.js` | `equivalence` | — | 12 |
| `tools/shared/owners.js` | `equivalence.find` | — | 1 |
| `tools/shared/owners.js` | `equivalence.filter` | — | 1 |
| `tools/shared/owners.js` | `equivalence.filter#2` | — | 1 |
| `tools/shared/owners.js` | `lane` | — | 7 |
| `tools/shared/owners.js` | `partition` | — | 6 |
| `tools/shared/owners.js` | `partition.find` | — | 1 |
| `tools/shared/publication.js` | `(module)` | — | 1 |
| `tools/shared/publication.js` | `sha` | — | 1 |
| `tools/shared/publication.js` | `hash` | — | 1 |
| `tools/shared/publication.js` | `inspect` | — | 15 |
| `tools/shared/publication.js` | `verify` | — | 5 |
| `tools/shared/publication.js` | `sameFile` | — | 2 |
| `tools/shared/publication.js` | `rollback` | — | 11 |
| `tools/shared/publication.js` | `publish` | — | 8 |
| `tools/shared/publication.js` | `publish.map` | — | 1 |
| `tools/shared/publication.js` | `publish.map#2` | — | 1 |
| `tools/shared/publication.js` | `publish.map#3` | — | 7 |
| `tools/shared/qualification.js` | `(module)` | — | 3 |
| `tools/shared/qualification.js` | `graphs` | — | 15 |
| `tools/shared/qualification.js` | `graphs.anonymous` | — | 1 |
| `tools/shared/qualification.js` | `graphs.anonymous.find` | — | 1 |
| `tools/shared/qualification.js` | `graphs.applies` | — | 2 |
| `tools/shared/qualification.js` | `graphs.applies#2` | — | 2 |
| `tools/shared/qualification.js` | `graphs.applies#3` | — | 1 |
| `tools/shared/qualification.js` | `graphs.applies#3.find` | — | 1 |
| `tools/shared/qualification.js` | `graphs.applies#3.some` | — | 2 |
| `tools/shared/qualification.js` | `pool` | — | 3 |
| `tools/shared/qualification.js` | `pool.lane` | — | 2 |
| `tools/shared/qualification.js` | `pool.lane.Promise` | — | 1 |
| `tools/shared/qualification.js` | `pool.lane.Promise.once` | — | 2 |
| `tools/shared/qualification.js` | `discoverTree` | — | 5 |
| `tools/shared/qualification.js` | `discoverTree.filter` | — | 1 |
| `tools/shared/qualification.js` | `discoverTree.map` | — | 1 |
| `tools/shared/qualification.js` | `discover` | — | 43 |
| `tools/shared/qualification.js` | `discover.map` | — | 1 |
| `tools/shared/qualification.js` | `discover.map#2` | — | 1 |
| `tools/shared/qualification.js` | `discover.every` | — | 1 |
| `tools/shared/qualification.js` | `discover.some` | — | 1 |
| `tools/shared/qualification.js` | `discover.filter` | — | 1 |
| `tools/shared/qualification.js` | `validate` | — | 6 |
| `tools/shared/qualification.js` | `validate.some` | — | 1 |
| `tools/shared/qualification.js` | `privateRoot` | — | 1 |
| `tools/shared/qualification.js` | `batch` | — | 4 |
| `tools/shared/qualification.js` | `batch.flatMap` | — | 1 |
| `tools/shared/qualification.js` | `batch.filter` | — | 1 |
| `tools/shared/qualification.js` | `batch.filter#2` | — | 1 |
| `tools/shared/qualification.js` | `prove` | — | 12 |
| `tools/shared/qualification.js` | `prove.run` | — | 1 |
| `tools/shared/qualification.js` | `prove.filter` | — | 1 |
| `tools/shared/qualification.js` | `prove.schedule` | — | 5 |
| `tools/shared/recovery.js` | `(module)` | — | 1 |
| `tools/shared/recovery.js` | `digest` | — | 1 |
| `tools/shared/recovery.js` | `stream` | — | 2 |
| `tools/shared/recovery.js` | `media` | — | 5 |
| `tools/shared/recovery.js` | `media.map` | — | 1 |
| `tools/shared/recovery.js` | `media.filter` | — | 1 |
| `tools/shared/recovery.js` | `media.map#2` | — | 2 |
| `tools/shared/recovery.js` | `media.map#2.once` | — | 1 |
| `tools/shared/recovery.js` | `proof` | — | 12 |
| `tools/shared/recovery.js` | `completed` | — | 1 |
| `tools/shared/recovery.js` | `recoverCases` | — | 2 |
| `tools/shared/recovery.js` | `recoverCases.filter` | — | 1 |
| `tools/shared/recovery.js` | `recoverCases.filter#2` | — | 1 |
| `tools/shared/recovery.js` | `independent` | — | 5 |
| `tools/shared/recovery.js` | `independent.every` | — | 1 |
| `tools/shared/recovery.js` | `independent.every.some` | — | 1 |
| `tools/shared/recovery.js` | `session` | — | 14 |
| `tools/shared/recovery.js` | `session.map` | — | 1 |
| `tools/shared/recovery.js` | `session.once` | — | 2 |
| `tools/shared/recovery.js` | `session.identity` | — | 8 |
| `tools/shared/recovery.js` | `session.identity.map` | — | 1 |
| `tools/shared/recovery.js` | `session.identity.once` | — | 1 |
| `tools/shared/recovery.js` | `session.identity.map#2` | — | 1 |
| `tools/shared/recovery.js` | `session.identity.map#2.once` | — | 1 |
| `tools/shared/recovery.js` | `session.needs` | — | 1 |
| `tools/shared/recovery.js` | `session.retry` | — | 2 |
| `tools/shared/recovery.js` | `session.failed` | — | 4 |
| `tools/shared/recovery.js` | `session.done` | — | 3 |
| `tools/shared/recovery.js` | `session.save` | — | 1 |
| `tools/shared/schedule.js` | `(module)` | — | 1 |
| `tools/shared/schedule.js` | `resources` | — | 25 |
| `tools/shared/schedule.js` | `resources.find` | — | 1 |
| `tools/shared/schedule.js` | `resources.some` | — | 2 |
| `tools/shared/schedule.js` | `split` | — | 1 |
| `tools/shared/schedule.js` | `split.flatMap` | — | 11 |
| `tools/shared/schedule.js` | `split.flatMap.find` | — | 1 |
| `tools/shared/schedule.js` | `split.flatMap.flatMap` | — | 1 |
| `tools/shared/schedule.js` | `split.flatMap.filter` | — | 1 |
| `tools/shared/schedule.js` | `split.flatMap.map` | — | 1 |
| `tools/shared/schedule.js` | `priority` | — | 11 |
| `tools/shared/schedule.js` | `schedule` | — | 9 |
| `tools/shared/schedule.js` | `schedule.sort` | — | 1 |
| `tools/shared/schedule.js` | `schedule.filter` | — | 1 |
| `tools/shared/schedule.js` | `schedule.map` | — | 2 |
| `tools/shared/schedule.js` | `schedule.ready` | — | 2 |
| `tools/shared/schedule.js` | `schedule.ready.every` | — | 2 |
| `tools/shared/schedule.js` | `schedule.from` | — | 1 |
| `tools/shared/schedule.js` | `schedule.findIndex` | — | 2 |
| `tools/shared/schedule.js` | `schedule.findIndex.every` | — | 1 |
| `tools/shared/schedule.js` | `schedule.then` | — | 1 |
| `tools/shared/schedule.js` | `schedule.catch` | — | 2 |
| `tools/shared/schedule.js` | `schedule.then#2` | — | 2 |
| `tools/shared/train_core_pgo.cmake` | `(file)` | 19 | 19 |
| `tools/shared/verify_documentation_governance.cmake` | `(file)` | 10 | 10 |
| `tools/test.cmd` | `(file)` | — | 2 |

## S12 acceptance

Build, publication and final test seconds by receipt

- run-dae196c9-b254-453f-87c4-199db1ead22f 187.157 s
- run-fcc5b13f-6c51-4f3b-bc02-195ed0104bdc 9.756 s
- run-a461120e-8759-47ca-8ccc-64e868c2588e 684.729 s

Build start to test finish 891.34 s. 248 scheduling units, 2604 executions and 134 equivalences. Selection 99989aba81d1fad8f6ab01384db9075a49599317365b877358bc766550120a97. Selected work accumulated 2410.78 s over 608.51 s of occupied intervals. Per-owner columns sum elapsed seconds by phase and merge overlapping intervals for occupied time. Other gates and publication are outside these intervals.


Occupancy seconds at zero through four slots 0, 6.23, 0.78, 3, 598.5. CTest sum 2338.85 s. Compile and link are summed Ninja log task seconds for this build. Shared graph preparation, configuration, release and post-build gates lack per-owner clocks. Occupied is the union of owner test intervals only.

|Owner|Executed|Equivalent|Compile|Link|Checks|Unit|Integration|Occupied|
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| emulator | 80 | 12 | 0 | 0 | 0 | 69.82 | 0 | 65.61 |
| lib | 290 | 30 | 0 | 0 | 0 | 235.52 | 36.79 | 156.94 |
| my5160 | 8 | 0 | 7.64 | 11.76 | 0 | 1 | 56.14 | 57.14 |
| my5170 | 18 | 0 | 6.16 | 10.41 | 0 | 1.68 | 53.12 | 54.8 |
| mydeskpro386 | 63 | 0 | 6.32 | 10.45 | 0 | 5.15 | 153.29 | 96.96 |
| mynes | 124 | 0 | 10.51 | 4.71 | 0 | 22.3 | 235.14 | 160.17 |
| myob300 | 4 | 1 | 13.65 | 10.63 | 0.58 | 1.22 | 122.2 | 124 |
| mypc110 | 41 | 0 | 9.16 | 12.47 | 0 | 3.49 | 359.32 | 219.19 |
| myraidenii | 30 | 0 | 6.74 | 7.17 | 0 | 14.2 | 9.28 | 23.48 |
| nxvm | 128 | 0 | 9.63 | 13.6 | 0 | 22.16 | 178.27 | 99.47 |
| repository | 26 | 11 | 0 | 0 | 156.59 | 7.95 | 0 | 59.44 |
| runos | 27 | 0 | 9.55 | 6.19 | 1.36 | 7.78 | 85.56 | 53.61 |
| x86-core-base | 38 | 6 | 0 | 0 | 0 | 9.4 | 0 | 9.41 |
| x86-core-soft | 744 | 33 | 14.78 | 6.21 | 0 | 319.85 | 0 | 134.9 |
| x86-core-whp | 21 | 0 | 0 | 0 | 0 | 2.71 | 18.61 | 21.32 |
| x86-debug | 36 | 12 | 0 | 0 | 0 | 32.08 | 0 | 32.08 |
| x86-ibmpc | 28 | 12 | 0 | 0 | 0 | 21.84 | 0 | 21.84 |
| x86-nxvm | 898 | 17 | 0 | 0 | 0 | 165.94 | 0.44 | 79.5 |

Technical sequence e77bbc052, ac2443e45, 6180ef170, 9fd0ce053, 9364bfb95 pushed and verified. Accepted base points to P6. Removed 92 transient entries (387131899 bytes), zero on rescan. Coordinator scratch retained through S13 delivery.

### S12 review

1. Correctness and recovery. No guest or release fallback. Real cases from independent failed batches count only with intact selection, XML, console, receipt, identity, publication and ordered residual history. Linked or contended suites remain indivisible. Synthetic follow-up includes a second failure, singleton retry, interrupted dispatch, tampering and broken ancestry. No invented successful batch. Focused owners, impact and board mutation probes passed before delivery. Original failures remain above.
2. Layering. Component fixtures and native test helpers only, no production ABI or timing changes. Frozen eight paths remain at 48618762. S12 adds opt-in verifier history for staged full delivery with --reuse-verifiers. Only intact lib mutation receipts from a verified pushed acceptance sharing input, commands, properties, environment and tool identity qualify. The default runs fresh. Source gates remain separate.
3. Redundancy. Cost retained complete oracle memory and replaced repeated seeding by restoring modeled word destinations and instruction bytes after full comparisons. All fault cases remain. Negative probes now mutate the extracted chip factory and run the real package verifier. Full source verification remains separate. Listing retained every ALU power reset and ran all four instructions from CPU RAM with immutable NROM entry. No mapper or ROM integration test removed. Verifier implemented residual replay. Main reviewed changes and integrated the short suites, selftest identity and acceptance.
4. Complexity. See changed-function appendix. JS entry main 59 to 61, recovery costs include 19 decisions for reconstructing evidence. Native capture 28 to 35 for image ownership. These are maintenance costs. No second test runner.
5. Traceability. Short WHP and media cases keep per-case CTest output. No native desktop or long ROM probes folded into these groups. All 830 captures read live DIBs. Matched dimensions and bytes avoided 459454880 bytes of writes and the same in rereads. Every observed frame still goes through guest checks. The release and history use actual receipt IDs.
6. Against S11, V30 stack plus transfer across four graphs fell from 78.53 to about 41.80 seconds, board negative 20.32 to 6.52, MyNES exhaustive 55.70 to 4.18. MyPC110 desktop batch 155.208 to 147.378, MyOB300 128.313 to 122.199. Desktop timing is observational. The full 20000-slice MyNES heartbeat, original firmware POST, distinct DeskPro setup and boot matrix, private SP2 overlay and cold and resume lifetimes remain. 5160 and 5170 need their separate boot geometry, RaidenII retains original graphics and machine checks. No throughput assertion from name equality, especially across ABI or independently compiled packages.
7. Release. 19 formal receivers and separate RunOS preview. Strict 550 and 525 rows, x64 integrations, both unit widths and independent packages. 24 fresh configurations caused by a runtime-only CMake verifier. 87.6 s configure and 49.1 s generate summed, 45 object and 53 EXE edges. New proof for all nine product graphs. The 114.687 s build delta includes fixture changes and load. This unintentional invalidation and near-timeout verifier costs require S13, authorized during the run.

### S12 changed functions

Same lexical and AST approach as S11. JS file and enclosing rows include changes in their callbacks but count their own decisions only.

| Path | Function | Before | After |
| --- | --- | ---: | ---: |
| test/app-mynes/unit/core/alu_exhaustive_smoke.c | run_case | 7 | 7 |
| test/app-mynes/unit/core/alu_exhaustive_smoke.c | main | 6 | 6 |
| test/app-mynes/unit/core/alu_exhaustive_smoke.c | file | 1 | 1 |
| test/app-myob300/integration/desktop_native.c | capture | 28 | 35 |
| test/app-myob300/integration/desktop_native.c | close_probe | 13 | 14 |
| test/app-myob300/integration/desktop_native.c | file | 17 | 17 |
| test/app-myob300/integration/desktop_probe.js | file 1 | 2 | 2 |
| test/app-myob300/integration/desktop_probe.js | observe 1 | 46 | 47 |
| test/tools/impact.js | file 1 | 3 | 3 |
| test/tools/owners.js | file 1 | 1 | 1 |
| test/tools/owners.js | check 1 | 2 | 2 |
| test/tools/owners.js | check 1 callback 4 | 1 | 1 |
| test/tools/owners.js | check 1 callback 4 callback 1 | 1 | - |
| test/tools/owners.js | check 1 callback 5 | 1 | 1 |
| test/tools/owners.js | check 1 callback 6 | 1 | 1 |
| test/tools/owners.js | check 1 callback 7 | 1 | 1 |
| test/tools/owners.js | check 1 callback 7 callback 1 | 1 | - |
| test/tools/owners.js | slices 1 | - | 1 |
| test/tools/owners.js | check 1 callback 8 | - | 1 |
| test/tools/owners.js | check 1 callback 8 callback 1 | - | 1 |
| test/tools/owners.js | check 1 callback 9 | - | 1 |
| test/tools/owners.js | check 1 callback 9 callback 1 | - | 1 |
| test/tools/partial.js | file 1 | 2 | 1 |
| test/tools/partial.js | fixture 1 | 5 | 2 |
| test/tools/partial.js | fixture 1 callback 1 | - | 2 |
| test/tools/partial.js | fixture 1 callback 2 | - | 2 |
| test/tools/partial.js | fail 1 | - | 1 |
| test/tools/partial.js | file 1 callback 2 | - | 1 |
| test/tools/partial.js | file 1 callback 3 | - | 1 |
| test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c | v30_block_cases | 44 | 44 |
| test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c | v30_block_overlap | 13 | 13 |
| test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c | v30_block_failures | 29 | 29 |
| test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c | v30_block_restart | 18 | 18 |
| test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c | v30_block_bus_tail_and_counter | 7 | 7 |
| test/x86-core-soft/cpu/cpu_v30_block_transfer_smoke.c | file | 1 | 1 |
| test/x86-core-soft/cpu/cpu_v30_stack_smoke.c | v30_stack_prepare | 4 | 2 |
| test/x86-core-soft/cpu/cpu_v30_stack_smoke.c | v30_stack_records | 29 | 29 |
| test/x86-core-soft/cpu/cpu_v30_stack_smoke.c | v30_stack_check | 37 | 41 |
| test/x86-core-soft/cpu/cpu_v30_stack_smoke.c | file | 1 | 1 |
| test/x86-core-soft/cpu/cpu_v30_stack_smoke.c | stack_pattern | - | 1 |
| test/x86-core-soft/cpu/cpu_v30_stack_smoke.c | stack_restore | - | 4 |
| test/x86-nxvm/verify_negative.cmake | expect_rejected | 2 | 2 |
| test/x86-nxvm/verify_negative.cmake | expect_source_rejected | 3 | 3 |
| test/x86-nxvm/verify_negative.cmake | file | 10 | 10 |
| tools/shared/baseline.js | file 1 | 1 | 1 |
| tools/shared/baseline.js | selectBase 1 | 23 | 26 |
| tools/shared/coverage.js | file 1 | 1 | 1 |
| tools/shared/coverage.js | readCases 1 | 33 | 33 |
| tools/shared/entry.js | file 1 | 1 | 1 |
| tools/shared/entry.js | bindTests 1 | 7 | 7 |
| tools/shared/entry.js | main 1 | 59 | 61 |
| tools/shared/handoff.js | file 1 | 1 | 1 |
| tools/shared/handoff.js | inputs 1 | 10 | 13 |
| tools/shared/qualification.js | file 1 | 3 | 3 |
| tools/shared/qualification.js | prove 1 | 12 | 15 |
| tools/shared/qualification.js | verifierProofs 1 | - | 11 |
| tools/shared/qualification.js | verifierProofs 1 callback 1 | - | 3 |
| tools/shared/qualification.js | verifierProofs 1 callback 2 | - | 3 |
| tools/shared/recovery.js | file 1 | 1 | 1 |
| tools/shared/recovery.js | recoverCases 1 | 2 | 19 |
| tools/shared/recovery.js | recoverCases 1 callback 1 | 1 | 1 |
| tools/shared/recovery.js | recoverCases 1 callback 2 | 1 | 1 |
| tools/shared/recovery.js | independent 1 | 5 | 6 |
| tools/shared/recovery.js | session 1 | 14 | 12 |
| tools/shared/recovery.js | needs 1 | 1 | 3 |
| tools/shared/recovery.js | failed 1 | 4 | 3 |
| tools/shared/recovery.js | matched 1 | - | 10 |
| tools/shared/recovery.js | session 1 callback 2 | - | 1 |
| tools/shared/schedule.js | file 1 | 1 | 1 |
| tools/shared/schedule.js | split 1 | 1 | 1 |
| tools/shared/schedule.js | split 1 callback 1 | 11 | 10 |
| tools/shared/schedule.js | laneKey 1 | - | 9 |
| test/x86-core-soft/cpu/support/cpu_v30_ram.h | file | 1 | 1 |
| test/x86-core-soft/cpu/support/cpu_v30_ram.h | v30_ram_differs | - | 2 |

## S13 acceptance

Build, publication and final test seconds by receipt

- run-80ea6fd8-eba9-49f9-b6ea-6fe5581eab02 197.475 s
- run-bff17321-28ec-41ef-b46c-a5a8b849298d 10.415 s
- run-7f223d55-3c25-4bb4-9aa9-2cdb7763ca52 684.026 s

Build start to test finish 905.62 s. 250 scheduling units, 2604 executions and 134 equivalences. Selection 99989aba81d1fad8f6ab01384db9075a49599317365b877358bc766550120a97. Selected work accumulated 2279.41 s over 577.51 s of occupied intervals. Per-owner columns sum elapsed seconds by phase and merge overlapping intervals for occupied time. Other gates and publication are outside these intervals.


Occupancy seconds at zero through four slots 0, 8.11, 0.65, 4.98, 563.76. CTest sum 2218.88 s. Compile and link are summed Ninja log task seconds for this build. Shared graph preparation, configuration, release and post-build gates lack per-owner clocks. Occupied is the union of owner test intervals only.

|Owner|Executed|Equivalent|Compile|Link|Checks|Unit|Integration|Occupied|
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| emulator | 80 | 12 | 0 | 0 | 0 | 31.92 | 0 | 31.92 |
| lib | 290 | 30 | 0 | 0 | 0 | 173.17 | 38.52 | 159.54 |
| my5160 | 8 | 0 | 6.84 | 10.35 | 0 | 0.76 | 56.87 | 57.63 |
| my5170 | 18 | 0 | 5.65 | 9.9 | 0 | 1.22 | 56.15 | 57.38 |
| mydeskpro386 | 63 | 0 | 7.62 | 12.23 | 0 | 3.85 | 171.42 | 102.18 |
| mynes | 124 | 0 | 9.57 | 4.83 | 0 | 16.49 | 243.42 | 218.45 |
| myob300 | 4 | 1 | 10.59 | 12.22 | 0.74 | 0.95 | 130.14 | 131.83 |
| mypc110 | 41 | 0 | 11.71 | 14.44 | 0 | 2.37 | 389.94 | 215.83 |
| myraidenii | 30 | 0 | 8.45 | 8.72 | 0 | 12.39 | 9.05 | 21.44 |
| nxvm | 128 | 0 | 11.89 | 15.34 | 0 | 19.1 | 172.43 | 90.74 |
| repository | 26 | 11 | 0 | 0 | 139.87 | 7.08 | 0 | 54.04 |
| runos | 27 | 0 | 11.19 | 7.15 | 1.59 | 2.91 | 86.48 | 54.3 |
| x86-core-base | 38 | 6 | 0 | 0 | 0 | 6.04 | 0 | 6.04 |
| x86-core-soft | 744 | 33 | 0 | 0 | 0 | 308.82 | 0 | 135.98 |
| x86-core-whp | 21 | 0 | 0 | 0 | 0 | 1.9 | 20.79 | 22.69 |
| x86-debug | 36 | 12 | 0 | 0 | 0 | 19.43 | 0 | 19.43 |
| x86-ibmpc | 28 | 12 | 0 | 0 | 0 | 10.68 | 0 | 10.68 |
| x86-nxvm | 898 | 17 | 0 | 0 | 0 | 142.48 | 0.43 | 77.93 |

### Cumulative case seconds

JUnit durations summed over separately executed graphs and ABIs for each name. No historical replay.

| Case | S10 | S11 | S12 | S13 |
| --- | ---: | ---: | ---: | ---: |
| mypc110.integration/desktop | 145.8 | 154.73 | 146.98 | 166.92 |
| myob300.integration/desktop | 114.79 | 127.68 | 121.89 | 129.87 |
| mydeskpro386.integration/setup | 73.96 | 74.96 | 74.53 | 82.52 |
| mypc110.integration/real-firmware-resume-boot-handoff | 74.84 | 76.36 | 75.37 | 77.73 |
| integration.vm-profile-floppy-boot-matrix.compaq-deskpro-386-model-40-1200k.ini | 67.5 | 67.2 | 66.63 | 77.61 |
| lib.types-layout-selftest | 62.98 | 75.53 | 109.53 | 77.4 |
| mypc110.integration/real-firmware-cold-boot-handoff | 64.11 | 63.53 | 63.91 | 73.2 |
| mynes.integration/NROM | 40.1 | 40.81 | 40.98 | 41.75 |
| mynes.integration/MMC3_TMNT3 | 37.11 | 37.23 | 37.13 | 37.18 |
| my5160.integration/setup | 36.83 | 37.04 | 36.8 | 36.85 |
| mynes.integration/MMC1 | 36.09 | 36.49 | 36.44 | 36.35 |
| mynes.integration/MMC3_SMB3 | 35.81 | 35.98 | 35.86 | 35.91 |
| mynes.integration/UXROM | 35.67 | 35.9 | 35.79 | 35.81 |
| mynes.integration/MMC3 | 35.62 | 35.85 | 35.76 | 35.79 |
| x86-core-soft.cpu/cpu_v30_stack | 46.55 | 47 | 25.08 | 23.73 |
| x86-core-soft.cpu/cpu_v30_block_transfer | 31.54 | 31.52 | 16.73 | 16.12 |
| x86-nxvm.verifier-negative | 18.3 | 20.32 | 6.52 | 7.02 |
| mynes.core.alu-exhaustive-smoke | 54.13 | 55.7 | 4.18 | 3.23 |
| repository.impact | 20.61 | 22 | 42.33 | 16.8 |
| emulator.verifier-negative | 30.29 | 32.24 | 53.91 | 23.48 |
| runos.guest-sp2 | 24.94 | 27.67 | 25.69 | 32.34 |

### S13 review and final task disposition

S11 originally closed the study. The owner requested a follow-up, then specifically identified configuration, stamp, negative suite and concurrency costs during S12. No extra benchmark, preheat or comparison build. One coordinated Windows Large for each corrective delivery. No Linux targets. Seven RunOS planning paths are unrelated.

1. Boundary correctness. Cost used the native Ninja RERUN_CMAKE edge rather than an exclusion list. The sidecar binds actual files, generated graph, arguments, toolchain and configuration environment. A missing sidecar commissions the graph. Generated glob verification catches additions before release selection. Explicit CMake dependencies cover configure-time opcode source inspection. The small x64 graph in repository.build-environment confirms a cache hit on a runtime script change and invalidation on arguments, includes, deleted dependency and added glob member. No invented cache hit for the full build.
2. Ownership. Listing separated stamp evidence from graph identity using selected targets, entry contents, touch, compile and link recipes, Release wiring, tools and publisher. The proof unit is a selected graph. A change to one product mechanism in a combined graph can still commission the other selected entries there. Every delivery still links each selected variant. The 24 manifests exclude the S12 negative script, ALU test, V30 stack test and owners.js. MyNES product and OB300 CMakeLists appear in two each, lib in 24. Scope controls which graphs are visited. A runtime script edit no longer forces CMake, but it can still select affected releases.
3. Redundancy. Verifier moved path combinations to the production receiver selector. Three Git impact calls instead of twelve retain real ancestry, pending files and staged cross-owner moves. One query checks pinned tree objects. Main integrated mutation isolation, verifier history, regression coverage and the release audit. Frozen source checks do not inherit historical passes from negative probes. A fresh run executes all six negative suites once each. All six share the pinned input and harness key. Matching scope requires the verified ancestor, command, environment, identities and intact output. A changed verifier harness conservatively invalidates this key.
4. Complexity. See incremental appendix. Graph selection falls from 39 to 37 decisions, accepted proof selection rises from 26 to 28, resources from 25 to 27. CMake generated metadata and supervised CTest remain authoritative. The stamp parser depends on the pinned Release Ninja format. Missing expected wiring fails commissioning. No alternative runner.
5. Readability and analysis. The preparation, stamp and verification contracts are recorded in tools/README.md. Link phases include all observed EXE links. Runtime script-only changes and the pinned graph tests are separate from cache commissioning. A single-object build fixture now requests one slot, the isolation regression reserves two slots when available. Two high-process-count mutations do not overlap. Their CMake command loops run sequential child processes, not nested compiler pools. No claim of measured host disk contention.
6. Performance. Build preparation and postchecks 12.794 s outside 184.681 s build process. 24 new manifests, 89.2 s configuration and 57.3 s generation summed across lanes. 34 entry compiles and 42 EXE links including commissioning. No subsequent warm or serial control. Test time outside occupied intervals 106.516 s includes 60.820 s strict gates and input scans, discovery and evidence work. CTest versus supervised overhead 60.53 accumulated seconds. Average 3.947 lanes, 98.67% occupancy, four busy 97.62% of occupied time. Reservations and tail leave 30.63 slot seconds unused, not a measurement of host CPU. Slot rounding and timestamp granularity apply.
7. Scope. All 2738 names reconciled once against the selection, 2394 unit, 24 governance and 186 integration executions plus 134 equivalences. No historical test reuse or failed attempts in S12 or S13. 16 inventory hits in S13 are discovery metadata only. New proof formats required an initial and final Release for all nine product graphs. All 19 formal and one preview passed including dual-width unit, independent packages, inherited PGO, manifest, strict gates and real x64 guest coverage.

### Historical limits

| S | Build through test s | Work s | Executed plus mapped | Notes |
| --- | ---: | ---: | --- | --- |
| S8 | 1312.956 | 2159.64 | 2678 + 60 | Older batch schedule |
| S9 | 1353.369 | 2197.72 | 2678 + 60 | Includes recovery. 70 accepted batches inherited, 184.981 s continuation |
| S10 | 707.940 | 2225.45 | 2604 + 134 | Final chain |
| S11 | 740.410 | 2377.25 | 2604 + 134 | Final chain. Including earlier failure 1292.063 s |
| S12 | 891.340 | 2410.78 | 2604 + 134 | Runtime script invalidated every graph |
| S13 | 905.620 | 2279.41 | 2604 + 134 | New graph and proof formats commissioned |

Work sums successful supervised batches, including waits, not CPU or measured serial time. S8 and S9 used different grouping and internal concurrency. S13 saved 131.37 s vs S12 but remained 53.96 s above S10. Integration alone cost 1375.63 s. At the observed durations four lanes need at least 569.85 s for all selected work before other phases. No claim of reaching 1200 or 720 to 840 s work, 10 minutes serial or 3 to 4 minutes parallel. A cold commissioning run cannot establish daily warm times. No isolated App, common-only, documentation-only or incremental full measurement in this correction. Focused impact took 8.71 s, not an App qualification. Historical verifier eligibility covers at most 163.32 s here before overlap. Further reductions require faster real guest execution, especially PC110 firmware and desktop, actual ROM pacing and upstream mutation process costs. No change to guest checkpoints, no upstream edits. Do not infer standalone times from the shared table.

Technical pushes cb5d60f77, 94b51e09b, c68aebbc3, 575f5e9ba and fe5a3182b verified on origin/master. Automatic accepted base fe5a3182b. Readback against the verified acceptance and captured system identity matched six of six original proofs, five after changing one registration identity and zero for an obsolete key. This targeted check is not an incremental wall measurement. Removed 92 transient entries (387128574 bytes) with no further matches and the 17-file isolated CMake fixture. Coordinator scratch retained only until this history push. Keep Ninja, ccache, proof, failure and receipt records.

### S13 changed functions

Same lexical and AST approach as S12. JS file and enclosing rows include changes in their callbacks but count their own decisions only.

| Path | Function | Before | After |
| --- | --- | ---: | ---: |
| cmake/BuildProducts.cmake | build_graph | 39 | 37 |
| cmake/GraphCache.cmake | graph_key | 3 | 6 |
| cmake/GraphCache.cmake | configure_graph | 3 | 4 |
| cmake/GraphCache.cmake | file | 4 | 4 |
| cmake/GraphCache.cmake | record_graph_inputs | - | 5 |
| cmake/nxvm/NxvmProduct.cmake | project_verify_undefined_opcode_dispositions | 15 | 15 |
| cmake/nxvm/NxvmProduct.cmake | project_verify_undefined_opcode_unit_test_inventory | 6 | 6 |
| test/tools/build_environment.cmake | file | 20 | 21 |
| test/tools/impact.js | file 1 | 3 | 4 |
| test/tools/owners.js | file 1 | 1 | 1 |
| test/tools/owners.js | check 1 | 2 | 3 |
| test/tools/owners.js | check 1 callback 6 | 1 | 1 |
| test/tools/owners.js | check 1 callback 6 callback 1 | 1 | - |
| test/tools/owners.js | check 1 callback 7 | 1 | 1 |
| test/tools/owners.js | check 1 callback 8 | 1 | 1 |
| test/tools/owners.js | check 1 callback 9 | 1 | 1 |
| test/tools/owners.js | check 1 callback 9 callback 1 | 1 | - |
| test/tools/owners.js | check 1 callback 10 | - | 1 |
| test/tools/owners.js | check 1 callback 10 callback 1 | - | 1 |
| test/tools/owners.js | check 1 callback 11 | - | 1 |
| test/tools/owners.js | check 1 callback 11 callback 1 | - | 1 |
| test/tools/owners.js | check 1 callback 12 | - | 2 |
| test/tools/owners.js | check 1 callback 12 callback 1 | - | 1 |
| tools/shared/baseline.js | file 1 | 1 | 1 |
| tools/shared/baseline.js | recordPath 1 | 1 | 1 |
| tools/shared/baseline.js | selectBase 1 | 26 | 28 |
| tools/shared/baseline.js | recordPush 1 | 17 | 17 |
| tools/shared/candidates.js | file 1 | 1 | 2 |
| tools/shared/candidates.js | refresh 1 | 17 | 17 |
| tools/shared/candidates.js | stampMechanism 1 | - | 1 |
| tools/shared/candidates.js | stampMechanism 1 callback 1 | - | 4 |
| tools/shared/candidates.js | stampMechanism 1 callback 1 callback 1 | - | 1 |
| tools/shared/candidates.js | stampMechanism 1 callback 1 callback 2 | - | 2 |
| tools/shared/candidates.js | stampMechanism 1 callback 1 callback 3 | - | 5 |
| tools/shared/handoff.js | file 1 | 1 | 1 |
| tools/shared/handoff.js | inputs 1 | 13 | 13 |
| tools/shared/impact.js | file 1 | 1 | 1 |
| tools/shared/impact.js | impact 1 | 12 | 9 |
| tools/shared/impact.js | impact 1 callback 1 | 1 | 1 |
| tools/shared/impact.js | impact 1 callback 2 | 2 | 1 |
| tools/shared/impact.js | impact 1 callback 3 | 1 | 1 |
| tools/shared/impact.js | impact 1 callback 4 | 2 | 1 |
| tools/shared/impact.js | receivers 1 | - | 5 |
| tools/shared/impact.js | receivers 1 callback 1 | - | 2 |
| tools/shared/impact.js | impact 1 callback 5 | - | 1 |
| tools/shared/impact.js | impact 1 callback 6 | - | 1 |
| tools/shared/impact.js | impact 1 callback 7 | - | 1 |
| tools/shared/impact.js | impact 1 callback 8 | - | 2 |
| tools/shared/owners.js | file 1 | 1 | 1 |
| tools/shared/qualification.js | file 1 | 3 | 3 |
| tools/shared/qualification.js | verifierProofs 1 | 11 | 11 |
| tools/shared/qualification.js | verifierProofs 1 callback 1 | 3 | 2 |
| tools/shared/schedule.js | file 1 | 1 | 1 |
| tools/shared/schedule.js | resources 1 | 25 | 27 |
| tools/shared/schedule.js | laneKey 1 | 9 | 8 |
| tools/shared/schedule.js | priority 1 | 11 | 12 |
| tools/shared/schedule.js | schedule 1 | 9 | 9 |
| tools/shared/schedule.js | schedule 1 callback 5 | 2 | 3 |
| tools/shared/schedule.js | schedule 1 callback 8 | 2 | 2 |
| tools/shared/schedule.js | weight 1 | - | 2 |
| test/tools/graph_cache.cmake | file | 1 | 2 |

## S14 acceptance

The owner approved one execution per cartridge and ABI with both output
checks at the final PPU revision. The running driver owns the core. The
existing conversion fixture borrows it for the text check without advancing
time or destroying the owner. Production frame conversion is used twice.
Each frame must be produced with the expected kind and dimensions (256 by
240 or 80 by 25). Mapper, trap, audio shutdown, ROM hash, input latch
and separate native lifecycle tests remain. No production or frozen change.

Windows MyNES scope on 9fdead926 plus S14 admission. The isolated checkout
avoided an unrelated RunOS qualification in the main checkout. Explicit
accepted S13 base fe5a3182b. Two slots, cold build 481.904 s including
463.976 s build work, publication 17.143 s, full test 114.988 s. All 88
unit and 36 integration cases passed across 20 batches. No historical
test substitution. The reviewed MyNES files alone transfer to master.
Local verification and commit only per owner. No remote claim.

| Evidence | Run |
| --- | --- |
| S13 reference | run-7f223d55-3c25-4bb4-9aa9-2cdb7763ca52 |
| Build | run-172191d1-fe0e-479c-9abd-c570c5bfe43f |
| Publish | run-43fbe2e5-20b9-4e9e-b550-084a82457ce4 |
| Test | run-621db6cb-c66b-4fc4-adfc-c29d25b6d940 |
| Review | run-79120a56-bb4a-4a75-b947-88f42e7b1be6 |

| Cartridge case | S13 x64 s | S14 x64 s | S13 x86 s | S14 x86 s |
| --- | ---: | ---: | ---: | ---: |
| NROM | 20.103 | 10.930 | 21.648 | 11.168 |
| MMC1 | 18.077 | 9.232 | 18.273 | 9.152 |
| UXROM | 17.891 | 9.030 | 17.917 | 9.036 |
| MMC3 | 17.964 | 9.007 | 17.831 | 8.992 |
| MMC3_SMB3 | 17.982 | 9.055 | 17.928 | 9.075 |
| MMC3_TMNT3 | 18.587 | 9.380 | 18.594 | 9.373 |

CTest summed time fell from 222.794 to 113.431 s (49.1 percent).
Supervised sums fell from 228.031 to 116.615 s. Neither sum is wall time.
All 24 graphics and text observation lines match S13 verbatim. The 12
owner runs each executed 20000 slices for 240000 instead of 480000
slices in this probe. No broad speed claim for emulation or cold builds.

## S15 acceptance

Owner approved MyNES Monitor speed on master without INI changes. P1
4da39b97e admitted the packet. P2 1a80c4d45 implements Standard at launch
and speed query or selection through the existing extension provider.
Only stopped or paused sessions may change speed. Machine owns the flag,
Standard clock rebase and muted Turbo audio consumption. No Core, Emulator,
frozen path, snapshot schema, scheduling or guest timing change.

MyNES Windows full at baseline 4ed8afb62, four slots. Build run-87650a26-cc04-4ebd-b70d-6aca2c6b199a
99.792 s, publish run-fef0df55-ebc3-4775-b39b-007acd5e5c15 7.954 s, test
run-f25a8768-c70b-40bc-8725-b0a2ad327a29 39.543 s. Reviewed tree
8fb2ead0d61f4d404e38459b8b1b9fa8276d35a4 in run-3ec923f6-fa71-41d0-acde-6a59092adc92.
All 88 unit and 36 integration cases passed including Standard pacing, Turbo
reset and resume, command output and both Windows releases. Local path-only
commits per owner, no push. No separate manual listening test.

| ROM | x64 seconds | x86 seconds |
| --- | ---: | ---: |
| NROM | 4.807 | 4.899 |
| MMC1 | 2.919 | 2.619 |
| UXROM | 2.544 | 2.333 |
| MMC3 | 2.372 | 2.362 |
| MMC3_SMB3 | 2.999 | 2.930 |
| MMC3_TMNT3 | 3.580 | 3.454 |

All 24 output records matched S14 exactly across 12 runs of 20000 slices.
Summed CTest time 113.431 to 37.817 s (66.7 percent less), supervised
116.615 to 40.742 s. S14 used two slots, so overall wall time is not
an isolated Turbo measurement. Build through test took 147.289 s, over
the two minute goal. No extra control run. Removed four CTest slot trees
and twelve cartridge scratch directories after review. Kept logs, receipts,
Ninja and compiler caches.

## S16 acceptance

Corrective review after S15, at owner request. P1 41ef94033 follows the
authorized fast-forward through f6e6c3e8e. T12 run-cf48d3d9-df4d-41d8-b921-d9b2f31ab8b5
spent 1158.223 s in the build, 1171.319 s including checks, with 1501 C
compile actions and 941 EXE links for 16 published artifacts. Default
here denotes a mixed build graph, not app-nxvm. Of 294 and 284 links
there, 291 and 281 respectively depended on the HDC archive. Another
167 per width came from standalone x86-nxvm, 164 per width with HDC.
Graph membership is not exclusive application cost.

### S16 change and limits

- Split FDC, HDC and concrete topology declarations. Board pointers need
  no device layouts. Actual by-value consumers include their own definitions.
  Keep construction, reset and teardown of the actual HDC in full Board.
  Support-only users now link the narrower archive. Nine targets per default
  graph no longer have HDC in the link line. No shadow device or ABI change.
- In each of four x86-nxvm graphs, 114 eligible cases share 14 links.
  215 test executables become 115, including 81 with HDC. Across four
  graphs this removes 400 link targets. Each of 221 names per graph
  matches run-cea3b5b8-6bb3-46a1-99aa-2d82a692cb71. Each invocation
  gets a new process, original working directory, labels and deadline.
  Direct inclusion and allocation injection cases keep independent links.
  The registration audit checks dispatch arguments and generated entries.
- Do not merge aggregate and standalone links by name. GCC section
  collection and LTO options differ and 118 of 167 historical pairs per
  width had different archive lists or order. The shared cache can still
  serve identical compiler inputs. Default graph unit closures are 538
  and 536 executables on x64 and x86. Only 35 per width are in
  build-nxvm-units. Per-target LTO directories are distinct.
- Select PC unit support only when explicitly appropriate. Sixteen
  combinations of width, profile and required support passed. Full still
  requires integration support. The generated firmware data now compiles
  once per ABI and is absent from both default configure-input lists.
  Use ccache directly with the repository directory and cap. Concurrent
  width builds share the job budget. These are build changes only.

### S16 evidence

- First build run-92edb813-ac0f-4d37-913a-38eeb18ad55a failed after
  1142.764 s. Changing the compiler launcher invalidated compile commands
  across graphs. 4307 compiler actions, 1636 EXE links, two extra CMake
  invocations due to generated firmware. RunOS ata.c needed complete
  topology for RTC access. Fixed that include and consolidated firmware.
  Six old x86 diagnostic dependency records were outside the selected
  build. All six original translation units passed syntax checks after
  preserving the compiler's quoted definitions.
- run-847b352c-17cd-4005-b488-7d560fc046de built in 397.222 s, 749 compiler
  actions, 348 links, all seven completed x86 packages reported no work.
  run-f7c857e0-ffe2-488c-ae9c-2e0e552af992 published in 7.804 s.
  run-eee5d2c7-df1a-4273-a117-ffbcd17cc446 stopped at x64 registration
  after 225.742 s including 207.03 s enumerating x64-default. Updated
  the checker for shared runners, retaining route counts, uniqueness and
  missing-case detection. Targeted registration passed 344 and 339.
- The gate is a fixed qualification input. Final build
  run-7cab66b0-b6e9-432c-bf32-050e52fb74dd took 57.020 s including checks.
  All 24 configuration records reused, 17 application entry compilations,
  22 links including RunOS Soft and Monitor test receivers. Publication
  run-a1a5f4f3-10ed-4f27-bd14-342a1a8075b5 took 8.671 s.
- run-df53f6a7-f191-40ae-a117-bf5c0638e9a7 took 727.551 s. 2603
  passed and one failed. MyPC110 reached desktop first, then stopped
  at POST 102 after reset (cycle/frame-0091.png, d92cec49 or 481bc974).
  run-4ab86633-1b7c-4c54-bb0d-2f1187a03f21 isolated that one test and
  passed the unchanged fresh and lifecycle checks at frames 29, 49, 76
  of the cycle. The batch took 160.532 s. End-of-run input binding
  rejected the run after 240.774 s due to new Queue and proposal drafts.
  The earlier 327.337 s failed case remains evidence, not a passed case.
- Isolated both drafts to restore the exact published input set.
  run-fb45f6e2-4614-40cc-979a-af5600bcbbdd completed in 50.885 s,
  including 13.030 and 13.358 s for width checks. All 250 batches
  trace to the preceding recovery. Selection
  641d46fc40d9e84d02f09a7bbc70c4dd97b03dbad3605dde55c51a4e597fc204.
  2738 selected, 2604 concrete cases, 134 equivalent, no final skips
  or failures. 2605 actual case starts including the failed attempt.
  Accepted JUnit time 2142.660 s, slowest MyPC110 159.976, MyOB300
  115.432, DeskPro setup 67.990. The 50.885 s recovery is not full
  execution time. Do not infer a fix for POST 102.
- P2 Shared 201bccc2b, P3 NXVM bfb873425, P4 MyNES 04512fe17,
  P5 MyRaidenII f128ffd77 and P6 RunOS 4848c84ca delivered 19
  Windows products plus preview. Verified each actual master tip.
  Accepted push run-8324e2f7-864b-45db-93b9-e56baebc7839.
  P7 5cda1caf6 reconciled both planning drafts. The packet, history,
  pin, owner ledger and queue agree. S17 and S18 remain queued only.
- Cleanup owner removed 87 private fixture copies (408292162 bytes)
  and spent scripts and staging drafts. No selected fixture remains.
  NXVM retains build/t601s16 logs (220283 bytes), run receipts,
  screenshots, journals and diagnostic evidence until evidence retirement.
  The nine build, publish and test run directories above total
  211199499 logical bytes including hard-linked publication files.
  Preserve Ninja and ccache for incremental delivery.

### S16 task audit addendum

This extends the earlier T601 closeout and S14/S15 corrections. Review
covers the S16 delta from f6e6c3e8e. Keep the intermittent PC110 POST
102 issue in [TODO](../states/TODO.md). No change to guest timing.

1. Necessary checks retained. Registration verifies the actual driver
   entry. Unit support selection may omit only unselected integration
   executables. Missing selected commands and disabled cases still fail.
2. Dependencies narrowed. Board support has no reverse machine dependency.
   Device layouts are explicit only at concrete consumers. Frozen tree
   IDs match tools/nxvm/shared_baseline.json with clean tracked paths.
3. Repetition reduced. One generated driver template and one test firmware
   object per graph replace per-case link work and duplicate data compiles.
4. Complexity reviewed. The generated C driver has one loop and two
   decisions (cyclomatic 4). Product C edits change includes and type
   placement only. The registration checker adds one suite branch with
   name, argument, entry and membership checks at build time.
5. Readability reviewed. Names identify topology, device configuration and
   test family. Scope hints and conservative staging defaults documented
   in tools/README.md.
6. Performance qualified with limits. Structural link savings are shown
   above. No equal-input timing claim, no old-version run and no inferred
   application speedup. Compiler actions include cache hits. No per-run
   compiler miss counter. Full acceptance exceeds the four-minute target.
7. Source and test boundaries preserved. Suite objects still compile
   the original cases. CTest retains separate results and processes.
   Standalone contracts, both supported ABIs, real media and lifecycle
   assertions remain required.

## S17 acceptance

P1 d976ad5b0 followed S16 at 1380a628b. Verified the prior tree IDs
against SoftPC 4861876239bf0b67414d08430801ae4f95270afd and the pin.
Imported exactly the same eight src and test paths from SoftPC
ac7526e368b64cca326df4df96b13a76a6d57551 under the existing project
authorization and license. Included test/verify_diagnostic.cmake
unchanged. Verified every changed blob and the eight resulting Git
tree IDs, covering all file names, modes and manifests. No local edits
in the eight trees. No guest code, production C source or ABI change.

Adapted the outer CMake probes, preserving the extra Core/Board edges,
host sources, fixture ownership, direct and indirect link rejection.
Disposable cases use the upstream first-error collector. Registration
uses three child configurations instead of eight. Type layout retains
one CLI check instead of a child at each of at least 37 direct calls,
before loop expansion. These launch counts follow script control flow,
not machine-wide process telemetry. Verified helper changes invalidate
both probe and fixed proofs. No verifier history reused.

| JUnit seconds | S16 | S17 |
| --- | ---: | ---: |
| lib registration | 4.394 | 3.398 |
| lib test boundaries | 20.592 | 1.520 |
| lib types layout | 61.302 | 8.453 |
| lib test types boundary | 11.931 | 1.196 |
| emulator negative | 21.885 | 3.823 |
| x86-debug negative | 10.308 | 2.377 |
| x86-ibmpc negative | 5.576 | 0.748 |
| Sum | 135.988 | 21.516 |

Windows build run-d0ac7f69-2974-4e1a-b1e3-08276c44f3ae took 133.255 s
including checks. Publication run-0903d700-af71-4b25-9cc7-ce1e55b6bbaf
took 8.433 s. The 24 Ninja graphs all consume test/register.cmake.
Discovery of x64-default took 187.698 s. Keep this cost distinct from
verifier savings.

Test run-56f38fef-4f42-4ce6-acb3-1c5fe9ee7525 took 670.465 s.
2738 covered, 2604 executed and 134 equivalent. All 250 batches
passed once. Cumulative supervisor time 1672.784 s over about 424 s.
S18 fresh cumulative seconds by owner were MyPC110 336.046, NXVM
156.381, MyDeskPro386 127.158 and MyOB300 117.009. No POST 102 this run.
Retain the S16 failure and the four unresolved integration budgets.

P2 to P6 verified against origin/master in order: 2ea796835, ac6267e09, 05634519c, 7464566af, f21a8c546.
Preserve Windows receipts and diagnostics. Coordinator released 92 entries (387182404 bytes) of spent
test fixtures and slots. Keep build/t601end scripts for S18/S19 only.

## S18 acceptance

P1 4df08559d. Windows only. Six affected PC products, 15 receivers.
No shared production code change. Same upstream tree IDs. No RunOS,
MyNES or MyRaidenII publication. Desktop status and capture share one
window lookup. Reuse CRC only after complete pixel equality. Preserve
title, liveness and identity. Linear verification compares all pixels
without per-byte division. Wait for actual window paint inside the
existing allowance. Require echo then a prompt without the stale X
after reset. Keep resume, stop and restart.

Build run-53a5391e-2871-4c62-a7f4-7ed4145ee7ee 145.458 s, publish
run-06c390ac-bf22-479a-9965-b75cc2cdfbae 7.829 s and failed test
run-d75af682-94c6-4bf1-9998-8d823b7aea88 96.790 s. Isolated x64
control lifecycle reproduced the prompt timeout at 16.80 s. Delimiter
offset 3 followed by glyph 0, not ASCII space. Accept both blank glyphs
and require x or X for echo. Same timeouts. Binary change prevented
continuation. Non-RunOS pending assets widened the next build
run-d9dd3774-b633-4a7b-a6b4-b36ad0e10ebf to all (165.977 s). No
publication or test of that build. Matched all 15 files to failed
candidate and release hashes, restored only these outputs, kept the
failed receipts. Recovery overhead before the corrected delivery
416.054 s of gate work plus diagnosis and coordination.

Corrected build run-de69c548-c37d-43e8-a884-0a1654309c19 134.666 s,
publish run-1e6d0657-702b-48d9-9467-6764cb7ea2cb 13.800 s and test
run-55053a19-c35a-40ca-85ae-56299c611e6c 267.526 s. Receipt interval
430.093 s. 86 batches, 838.317 supervisor seconds, 263 executions,
one equivalent, no historical reuse. No POST 102. No control runs.

| Integration | Batches | S17 sum | S18 sum | S18 active union estimate |
| --- | ---: | ---: | ---: | ---: |
| NXVM | 31 | 156.381 | 102.097 | 65.867 |
| MyDeskPro386 | 7 | 127.158 | 135.061 | 68.962 |
| MyPC110 | 21 | 336.046 | 345.382 | 162.925 |
| MyOB300 | 1 | 117.009 | 114.610 | 114.610 |

All four miss 100 cumulative seconds. Carry each forward. NXVM control
14.602/15.175 to 5.495/5.646. Window probes 7.43–7.79 to 1.289–1.973.
Linear software and hardware 10.687/11.157 to 4.766/4.990. No attribution
of unrelated service variation. Debug pause boundaries remain about 9 s
each. DeskPro setup and independent cold floppy boot took 66.194 and
59.390. PC110 desktop 153.961 to 153.127 plus separate ABI firmware
handoffs. Portable savings are small and host variation is unresolved.
Do not assume a speedup from two runs. Keep standard timing and all
independent boot evidence. No additional retest for these targets.

P2 09a58d73c verified on origin/master. Coordinator cleaned 43 entries
(68533290 bytes) after process exit. Zero matching leftovers. Preserve
receipts and caches. Retire build/t601end at S19.

## S19 evidence and closure

Owner requested a build decision from existing runs. Preserve S1–S16
acceptance, including the S16 POST 102 failure and later successful
recovery. No control runs. No historical pass counted as fresh.

| Stage | Scope and measured time in seconds |
| --- | --- |
| S8 | 1312.956 receipt interval |
| S9 | 1353.369 including recovery |
| S10 | 707.94 full, 2225.45 cumulative |
| S11 | 740.41 full |
| S12 | 891.34 full, 2410.78 cumulative |
| S13 | 905.62 full, 2279.41 cumulative |
| S14 | MyNES only, cold build 481.904, publish 17.143, test 114.988 |
| S15 | MyNES only, 147.289 build through test |
| S16 | Warm 57.020 build and 8.671 publish, failed test 727.551, final continuation 50.885, see intermediate failure above |
| S17 | 825.356 full receipt interval, 812.153 stage sum, 1672.784 cumulative |
| S18 | Six PC consumers only, see S18 including failed attempts |

### Full Windows workload

Use S17 for comparable coverage. Build gate 133.255 including 121.962
driver time, 24 graphs with 74.8 configure and 39.4 generate cumulative.
17 C compiles, 22 EXE links. Shared graph receipts do not isolate
preparation, compile or link seconds by owner. Do not divide mixed graph
wall time or infer separate durations from compacted Ninja logs.
Publish 8.433 including common work. Stage and install below are per
receiver timings summed within owner. Test 670.465 including discovery
(x64-default alone 187.698). Group columns use supervisor seconds.
Active is the approximate union using completion file times and batch
durations. Concurrent rows overlap. Zero means no own charge in that group.

| Owner | EXEs | Stage and install | Checks | Unit | Integration | Work | Active |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| emulator | 0 | 0.000 | 0 | 10.923 | 0 | 10.923 | 10.923 |
| lib | 0 | 0.000 | 0 | 53.845 | 34.587 | 88.432 | 70.653 |
| my5160 | 2 | 0.035 | 0 | 0.683 | 52.631 | 53.314 | 53.314 |
| my5170 | 2 | 0.048 | 0 | 0.985 | 51.209 | 52.194 | 52.194 |
| mydeskpro386 | 2 | 0.040 | 0 | 3.103 | 127.158 | 130.261 | 81.510 |
| mynes | 2 | 0.025 | 0 | 14.532 | 48.405 | 62.937 | 62.937 |
| myob300 | 3 | 0.054 | 0.475 | 0.724 | 117.009 | 118.208 | 118.208 |
| mypc110 | 3 | 0.098 | 0 | 1.962 | 336.046 | 338.008 | 179.245 |
| myraidenii | 2 | 0.028 | 0 | 10.709 | 7.926 | 18.635 | 18.635 |
| nxvm | 3 | 0.062 | 0 | 15.596 | 156.381 | 171.977 | 81.914 |
| repository | 0 | 0.000 | 93.485 | 6.101 | 0 | 99.586 | 31.187 |
| runos | 1 | 0.011 | 0.798 | 3.111 | 74.751 | 78.660 | 44.736 |
| x86-core-base | 0 | 0.000 | 0 | 4.322 | 0 | 4.322 | 4.322 |
| x86-core-soft | 0 | 0.000 | 0 | 280.169 | 0 | 280.169 | 117.122 |
| x86-core-whp | 0 | 0.000 | 0 | 1.872 | 16.033 | 17.905 | 17.905 |
| x86-debug | 0 | 0.000 | 0 | 8.176 | 0 | 8.176 | 7.263 |
| x86-ibmpc | 0 | 0.000 | 0 | 4.901 | 0 | 4.901 | 4.386 |
| x86-nxvm | 0 | 0.000 | 0 | 133.806 | 0.370 | 134.176 | 63.394 |

Approximate active span 423.89 s, four occupied slots for 412.98 s,
3.95 average slots. Partial occupancy includes the tail of long cases.
Sub-millisecond timestamp differences can make adjacent intervals
overlap. Only dispatch records govern the four-slot limit. With ideal
packing, 1672.784 / 4 = 418.196 seconds even before discovery, build
and publication. Work fell 24.8 percent since S10, still above 1200 and
720–840. The 180–240 s parallel goal and 600 s serial goal remain open.
No fresh isolated one-file, common-only or per-App timing claims.

### Decision on further builds

S16's launcher transition (4307 compiler and 1636 link actions, failed)
is cold. S16's accepted warm build reused all 24 configurations. S17
needed registration changes, 15 graphs had no subsequent Ninja work.
S18 modified no listed configure inputs. The actual default product
set shrank from five to three. Both widths kept identical product
declarations and wiring for the common three. Products and commands in
the graph stamp differed, triggering nine initial binaries. No initial
binaries in S17. The six profile graphs each received the same outward
list even though only default consumes build-outward. Profile stamp
inputs remained stable. Reconfiguration cannot all be charged to
test source changes. Evidence supports scoping outward selection to
default and proving stamp pairs per unchanged recipe, subject to
toolchain, wiring, output, ordering and freshness verification. Do not
ignore changed arguments in GraphCache or copy stamp proofs by name.

Recovery also needs a receipt-aware way to identify unmodified pending
outputs from failed publication tests. Treat unknown asset changes
conservatively. No production cache edits at this evidence gate. These
opportunities need a future scoped delivery covering both directions
of selection, cold and changed toolchain cases, tampered publications,
and all consumers. No measured savings credited in advance. The current
RunOS-only graph does not use the PC default or profiles.

### Extension quality review

Use the earlier T reviews through S16. Delta from 1380a628b covers
the exact upstream import, outer verification and PC test edits.
No new production API, device, CPU timing or dependency. Frozen content
matches ac7526e3 byte for byte. No second validator. Check real diagnostics
once per caller, retain negative semantics and isolate disposable setup.
PC probes remain test-only. Keep the window identity and liveness checks
on capture. Compare every pixel before reusing CRC. Retain all guest
transitions and both blank glyph encodings. No parallel boot path.
Growth in capture decisions comes from polling for actual paint, in
observation from handling unchanged full frames, in matrix verification
from format dispatch and in prompt matching from excluding stale echo.
The existing long observation loop remains a maintenance cost. Avoid
duplicating the fixture for each guest. Report complexity for outer
files below, synchronized files governed upstream. No new test aliases
or production test hooks. Preserve all 19 Windows releases and the x64
RunOS preview. Keep diagnostic versus actual gates distinct. No Linux.

### S17 and S18 changed functions

Same lexical and AST approach as S11. JS file and enclosing rows include changes in their callbacks but count their own decisions only.

| Path | Function | Before | After |
| --- | --- | ---: | ---: |
| test/app-myob300/integration/desktop_native.c | capture | 35 | 35 |
| test/app-myob300/integration/desktop_native.c | wmain | 37 | 36 |
| test/app-myob300/integration/desktop_native.c | file | 17 | 17 |
| test/app-myob300/integration/desktop_native.c | window_status | - | 2 |
| test/app-myob300/integration/desktop_probe.js | file 1 | 2 | 2 |
| test/app-myob300/integration/desktop_probe.js | observe 1 | 47 | 49 |
| test/app-nxvm/diagnostic/linear/matrix.c | verify | 8 | 10 |
| test/app-nxvm/diagnostic/linear/surface.c | linear_copy | 18 | 18 |
| test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c | boot_capture_window | 17 | 24 |
| test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c | qualify_guest | 27 | 27 |
| test/app-nxvm/diagnostic/product/nxvm_deployed_boot_probe.c | main | 72 | 72 |
| test/app-nxvm/integration/dos/nxvm_control_lifecycle_smoke.c | wait_for_prompt | 11 | 12 |
| test/app-nxvm/integration/dos/nxvm_control_lifecycle_smoke.c | main | 24 | 24 |
| test/register.cmake | shared_check_test_links | 10 | 10 |
| test/register.cmake | shared_verify_test_registration | 5 | 5 |
| test/register.cmake | file | 1 | 1 |
| test/registration_selftest.cmake | file | 14 | 6 |
| test/registration_selftest.cmake | probe | - | 1 |
| test/test_boundaries_selftest.cmake | check | 4 | 1 |
| test/test_boundaries_selftest.cmake | file | 6 | 4 |
| test/tools/handoff.js | file 1 | 1 | 1 |
| test/tools/handoff.js | exercise 1 | 1 | 1 |
| test/types_boundary_selftest.cmake | check_source | 5 | 2 |
| test/types_boundary_selftest.cmake | file | 6 | 6 |
| test/verify_diagnostic.cmake | file | 1 | 1 |
| test/verify_diagnostic.cmake | shared_capture_diagnostic | - | 2 |
| test/verify_diagnostic.cmake | shared_verify | - | 4 |
| test/verify_test_boundaries.cmake | file | 43 | 42 |
| test/verify_types_boundary.cmake | file | 9 | 9 |

P1 994bbc918. P2 closes T601. Release coordinator scratch after push
(preview 1116440 bytes before final command). Keep all referenced
receipts, failed diagnostics, Ninja trees and ccache. Return to RunOS.
