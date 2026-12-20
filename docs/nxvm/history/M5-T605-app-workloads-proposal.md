# App build and acceptance performance

Archived at owner closure. Historical plan follows.

T605 reopened after [S4](M5-T605-app-workloads.md#s4-qualification). T604 S9 owns all shared build, integration orchestration and tool overhead. Use its receipts to isolate App workload costs.

## Scope and dependencies

Follow [owner-local registration](../proposals/m5-owner-local-registration.md) and
[compilation and test deduplication](../proposals/m5-build-test-deduplication.md).
Reconcile their delivered results against the evidence below. Reuse
their inventories and proofs. T604 corrective work owns Board propagation and shared tests. Address
actual guest workload and missing per-App measurements. Preserve the
[T601 record](M5-T601-verification-throughput.md#s18-acceptance)
and [T602 delivery](M5-T602-variant-delivery.md#s1-acceptance-and-t-closure).
Neither closure demonstrated the nine individual App budgets.

## Build evidence and remaining work

T602 Windows build ec0c820c-0fd0-4e19-9baa-02c97b0d482a took 246.697 s
after the PIC repair, with 24 configuration hits, 104 C compilations and
617 EXE links including 19 releases and one preview. The earlier build 05114bc9 took
49.486 s with 22 links before a failed check. The 595 extra links are
an observed difference, not a savings estimate.

- Link inputs include Board base (541), observable (36), support only
  (36) and four unrelated release outputs. Trace actual symbol needs
  before narrowing dependencies. Keep full Board composition tests.
- Each of io_apic.c, pic_bus.c and machine_board.c compiled 15 times.
  board_binding_fixture.c compiled 24 times. Check object reuse by
  ABI, flags, generated inputs, instrumentation and actual dependencies.
- Per ABI, 88 standalone x86-nxvm test programs and 217 executed unit
  names also appeared in the aggregate graph. The standalone work
  across both ABIs was about 145.952 s linking and 87.266 s testing
  cumulatively. Aggregate links explicitly used -fno-lto and section
  collection. Standalone flags differed. Reconcile all 176 link pairs
  and 434 test pairs with the preceding proposal. Names alone do not
  prove equivalence. Preserve distinct package and assertion contracts.

## Integration workload

Supervisor seconds summed over required integration batches, including
both Windows ABIs where applicable. T602 test receipt
3c536556-66f3-4d47-82cc-bf4f78fe98b4 supplies the last column.

| App | T601 S17 | T601 S18 | T602 |
| --- | ---: | ---: | ---: |
| MyPC110 | 336.046 | 345.382 | 351.11 |
| MyOB300 | 117.009 | 114.610 | 114.25 |
| MyDeskPro386 | 127.158 | 135.061 | 144.79 |
| NXVM | 156.381 | 102.097 | 107.08 |

Retain the [individual integration target](../proposals/m5-verification-throughput.md)
of less than 100 cumulative seconds for each row. Concurrency cannot
satisfy this metric. Investigate and implement proven savings.

- MyPC110 desktop took 143.163 s including fresh CMOS and three lifecycle
  arrivals. Dual-ABI Soft FDC reset, resume and cold handoffs took
  31.300, 73.395 and 61.057 s. Separate execution, observation and
  device costs. Keep POST, timer, interrupt, CMOS and boot evidence.
- MyOB300 has one desktop batch with three arrivals. Measure shared
  portable staging, capture, hashing, PNG output and polling separately
  from guest time. Preserve fresh pixels, input, reset, restart and
  original media. The 235 s limit is a deadline, not a fixed wait.
- MyDeskPro386 Setup took 70.615 s and cold floppy boot 64.881 s.
  Keep Standard product interaction and Turbo Machine boot distinct.
  Investigate POST and device cost before changing waits or fixtures.
- Revisit NXVM control, window and display costs. Include My5160,
  My5170, MyNES, MyRaidenII and RunOS in the same end-to-end accounting.

## Evidence and completion

At admission bind one ledger to the eight shared packages, eight active Apps,
affected graphs and required ABI/backend variants. Each row records its
owner, baseline, work remaining, action, proof, disposition and receiver.
Use normal Windows acceptance and existing receipts without warmups,
control builds or archival reruns. Respect [execution scope](../../rules/EXECUTION.md#outward-deployment)
and product integration boundaries. Preserve frozen trees, timing, guest
lifecycles, timeouts, assertions, 17 releases and RunOS preview.

Capture preparation, configuration, compilation, archive, link, publish,
discovery, checks, unit, integration and recovery automatically. Retain
compact phase summaries before cleanup. Separate cumulative work, active
intervals and end-to-end wall time, fresh runs, equivalent coverage and
historical reuse. Never apportion mixed graph time by executable count.

On a valid shared baseline assess each App against 120 s for build,
publish and full testing. Both receipts passed functional checks. RunOS
981e8f05 met the target at 72.183 s. MyNES f25a8768 missed it at
147.289 s. Seven Apps lacked
matching isolated proof in the reviewed records. Record missing evidence
as open. Track shared 60 s and full cached four-slot 180-240 s separately.

Block completion on lost coverage, unsupported equivalence, unexplained
regressions or missing required evidence. For any remaining miss give
measured causes, work tried, constraints and an explicit owner-approved
disposition or named queued successor with scope and acceptance criteria.
A historical note alone does not discharge the work.

## S2 workload ledger

Baseline 22664a3a. Cumulative supervisor seconds across registered
Windows variants. Keep unit and integration identities throughout S3.
S4 reports each disposition and proof from the combined receipt.

| Owner | Unit | Integration | Investigation |
| --- | ---: | ---: | --- |
| lib | 44.65 | 18.44 | Preserve pin |
| emulator | 9.44 | 0 | Preserve pin |
| x86-debug | 7.92 | 0 | Preserve pin |
| x86-ibmpc | 6.48 | 0 | Preserve pin |
| x86-core-base | 4.06 | 0 | Preserve contracts |
| x86-core-soft | 159.23 | 0 | Preserve timing |
| x86-core-whp | 1.41 | 8.40 | Preserve execution |
| x86-nxvm | 146.87 | 0.52 | Review PC observation |
| mypc110 | 2.88 | 350.53 | Firmware trace and portable desktop |
| myob300 | 1.32 | 119.09 | Capture and staging |
| mydeskpro386 | 4.12 | 125.03 | Setup and floppy |
| nxvm | 18.06 | 100.79 | DOS and control |
| my5160 | 0.82 | 54.18 | Setup and floppy |
| my5170 | 1.44 | 46.83 | Setup and floppy |
| mynes | 16.66 | 55.63 | Mapper ROM and frame checks |
| myraidenii | 12.99 | 8.38 | Graphics, sound and window |
| runos | 3.63 | 80.58 | Guest checkpoint and VHD |

## Guest execution and isolated App budgets

S6 delivered through [S7 qualification](M5-T605-app-workloads.md#s7-qualification). The owner accepted the remaining limits at closure. This section records historical targets only. Retain the T605 ledger and successful
functional floor. Separate guest CPU and device service from observation
in the real portable boots, PC Setup, floppy and DOS workloads. Attribute first-use costs of relinked test programs separately from ROM and firmware work. Profile
presentation and timing costs before production changes. Keep dual ABI,
real post/reset/resume and input checkpoints. Target less than 100 s of
cumulative integrations for each named PC. Collect the next valid private
publication for each of the eight active Apps on a proven shared baseline and
record full build-to-test wall against 120 s. Track shared 60 s and
four-slot 180-240 s separately. Require complete coverage and evidence
for any miss. Keep unobserved configurations open.

## S8 scope change

Keep the historical tables intact. Retire the fixed 386 product and both release variants. Remove the two board-exclusive controller personalities and their dedicated tests. Preserve independent standard chip qualification, all remaining workloads and outstanding performance evidence. The current delivery covers seven formal products with three additional WHP variants and one separate preview.
