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
