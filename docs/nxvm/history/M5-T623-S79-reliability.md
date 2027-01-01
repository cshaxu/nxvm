# T623 S79 Windows reliability and shared boundaries

## Admission

| Field | Record |
| --- | --- |
| Identifier Mode | Continuation after S78 at b5d458ceb6. P1 admission. |
| Admission And Approval | Owner approved five follow-ups and parallel review through verified delivery. |
| Original Owner Request | Fix PC110 resume, interrupted slots, launch routing, host error tests and Emulator parity. |
| Objective | Reliable Windows verification with the same product obligations and independent App scope. |
| Non-goals | No Linux, sibling writes, timeout relaxation or automatic retries. |
| Reference Baseline | [S78](M5-T623-S78-launcher.md) and read-only SoftPC b23aecea. |
| Candidate Proposal | Shared owns Emulator checker and manifest, qualification, launcher and lease gates. NXVM owns PC110 and frontend integration, pin and task records. |
| Files And ABI | Separate Shared and NXVM changes. NXVM, MyNES, MyRaidenII and runos own their qualified receivers. No ABI change. |
| Applicable Rules | Product guides, execution, architecture, coding, source policy, layout and documentation. |
| Exact Verification | Isolated targeted failure and success cases, selection and evidence review, Windows delivery full all with timing, reviewed P commits and remote checks. |
| Expected Markers | Real PC110 suspend and resume, safe lease recovery, valid private launch commands, error exits and unchanged public checks. |
| Asset Needs | Existing local Windows media and receivers. |
| Reporting Requirements | Eight checks, coverage and timing, unresolved limits. |
| Stop Conditions | No weakening of assertions, removal of unknown data or desktop fallback. |
| Exit Criteria | All five reviewed, qualified and pushed. Clean master. Keep T623 open. |
| Similar Issue Sweep | Nested probes, discovery cache, interrupted chains, both widths and standalone consumers. |

## Evidence and scope

P1 8ce5fa6621 admitted the work. Shared owns the Emulator corpus and
manifest, Windows launch checks, workspace recovery and their tests.
NXVM owns the pin, PC profile build wiring, PC110 probe and loader matrix.
All four receiver owners publish their own reviewed binaries.

The twelve public directories and the seven launcher files matched
SoftPC b23aecea2036ab6a49df1018fc554dcb0c4e0235 byte for byte (447 files).
The obsolete EMULATOR_TEST_ROOT branch had no caller. Portable unit
boundaries still run through the Lib test boundary verifier. The pin also
records the previously synchronized EXE tree. No sibling writes or Linux
builds.

The default desktop observer was armed before delivery. Its initial list
is a baseline, not an instruction to close existing desktops. Process
polling is sampled and cannot rule out every sub-sample process or assign
an unrelated system broker to a specific initiator.

## Eight checks

1. Performance. PC graphs import one cached host launcher. No duplicate
   target compilation per guest width. A proven masked halt ends the
   failed probe without spending the remaining interrupt deadlines.
2. Complexity. PC110 adds one masked-halt branch and no new function.
   Recovery separates exit checks, slot moves and progress replay.
3. Boundaries. Registration policy lives with repository qualification.
   Only the two broker geometry probes request a new hidden console.
4. Economy. Reuse existing launcher, recovery command and proof matcher.
   Added test and tool code covers new outcomes, including safe retention
   of unknown files and a torn journal. No product runtime code added.
5. Dependencies. No new public or product ABI. Independent App and cached
   discovery use the same selected command validation. CMake -D binary
   inputs participate in continuation identity.
6. Coverage. Missing, unsupported, malformed, locked, absent backend,
   missing query and bad ABI cases run on both widths with native,
   open-pipe and file input. Native checks exit and deadline. Redirected
   cases also check the diagnostic. The interactive wait is not exercised.
7. Efficiency. Recovery reuses only proven input and receipt matches.
   A changed helper, altered log or missing completion forces execution.
   PID-only legacy leases lack provenance and stay untouched.
8. Consistency. Host fixture follows the integration target prefix.
   Live owner, launcher or fixture blocks recovery. Explicit confirmation
   of worker exit is mandatory. The original rollback command is unchanged.

## Focused verification

Real PC110 WHP admission, suspend and F12 resume passed. Four concurrent
resume probes passed in 7.124 to 7.469 seconds. A single injected 4 ms
service stall during refresh polling reproduced the masked POST halt at
F000:699A with flags 46. The probe failed at iteration 675 with the same
required suspend assertions and 30000 limit. Above-normal scheduling
reduces exposure. It cannot prevent arbitrary host stalls or establish
the cause of every historical incident. Real service time remains active.

Isolated owner, partial, cleanup, coverage, component header and Emulator
checks passed. The new slot exercise kept another lease and unknown file,
rejected live workers and survived repeated recovery. Interrupted proof
tests included a torn tail and an unfinished staging file. Both host
widths passed the 21 error routes and existing loader checks.

## Windows qualification

The first delivery 6dd91114 took 198.659 s and failed the x64 NES native
window runtime notification deadline (3000 ms). The shared assertion
covers six transitions. Evidence does not identify which wait failed.
WerFault created two hidden objects and exited. No visible candidate
or test foreground transition was recorded. Two preexisting desktop
names disappeared. Three sampled conhosts remained under cmd and watch
parents, including an external SoftPC observer. Ownership of the entire
set was not established. No unrelated processes were stopped.

Explicit continuation 53cba9aa against publication c5d7b54d took
77.590 s. The failed batch passed in 0.460 s and the same release
reconciled all 1553. No change to NES, deadline or assertions. No
candidate, foreground event, private desktop or monitored start left
on continuation. The two timings are separate and do not constitute
a single uninterrupted success.

## Independent full delivery

Windows delivery full all 788e7324, publication c7b30eca, eight slots,
no continuation. Wall 184.689 s including build phase 13.749 s and
tests 157.239 s, excluding Git handoffs. All 1553 matched S78 by graph,
class and name. Active intervals overlap.

| Scope | Passed | Active seconds |
| --- | --- | --- |
| Foundation | 25 | 31.273 |
| L0 | 256 | 20.131 |
| L1 | 867 | 47.938 |
| L2 | 225 | 25.019 |
| L3 | 163 | 143.339 |
| Gates | 17 | 29.977 |

Against the actual CTest inventory all 16 private launcher substitutions
were rejected in a separate in-memory check. Host loader x64 4.233 s,
x86 5.178 s. NES window x64 0.422 s, x86 0.470 s. PC110 service-resume
7.128 s. No relaxation or automatic retry.

Default desktop observation recorded 192 creates, 47 shows and 11
foreground changes with zero matching test candidates. No observed
Terminal, OpenConsole or WerFault starts. All 123 observed NXVM starts
exited. All 108 directly associated conhosts exited within 110 ms of
observed client exit. After five seconds no observed starts outstanding,
private desktops or slot leases. This sample does not establish a
universal guarantee on other machines.

P2 Shared b05f7b10b5, P3 NXVM cc667e4db7, P4 MyNES 75e1a0c3c6,
P5 MyRaidenII 8439d356ef and P6 runos 580982afd7 passed reviewed
handoffs and remote checks. Sixteen Windows receivers delivered.
All twelve committed public trees match the pinned upstream trees.
P7 closes S79. T623 remains open.
