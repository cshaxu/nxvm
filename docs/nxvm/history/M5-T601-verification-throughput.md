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
