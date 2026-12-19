# App build and acceptance performance

## Orchestration first

T605 S1 owns the delivery engine only. Bind all rows of the T604
[ledger](../history/M5-T604-deduplication.md#ledger) to ec8cd436.
Use the existing two graphs, owner inventories and publication matrix.
Measure orchestration in one Shared qualification. Individual App test
tuning, nine isolated measurements and remaining budgets below belong
to the next separate T at owner direction. No control runs.

## Scope and dependencies

Follow [owner-local registration](m5-owner-local-registration.md) and
[compilation and test deduplication](m5-build-test-deduplication.md).
Reconcile their delivered results against the evidence below. Reuse
their inventories and proofs. T604 corrective work owns Board propagation and shared tests. Address
actual guest workload and missing per-App measurements. Preserve the
[T601 record](../history/M5-T601-verification-throughput.md#s18-acceptance)
and [T602 delivery](../history/M5-T602-variant-delivery.md#s1-acceptance-and-t-closure).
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

Retain the [individual integration target](m5-verification-throughput.md)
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

At admission bind one ledger to the eight shared packages, nine Apps,
affected graphs and required ABI/backend variants. Each row records its
owner, baseline, work remaining, action, proof, disposition and receiver.
Use normal Windows acceptance and existing receipts without warmups,
control builds or archival reruns. Respect [execution scope](../../rules/EXECUTION.md#outward-deployment)
and product integration boundaries. Preserve frozen trees, timing, guest
lifecycles, timeouts, assertions, 19 releases and RunOS preview.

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
