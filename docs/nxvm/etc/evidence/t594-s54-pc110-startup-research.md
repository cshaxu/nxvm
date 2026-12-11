# T594 S54 - PC110 startup work attribution

Research checkpoint; subsequent implementation and qualification are recorded in
[delivery](t594-s54-dor-readback-delivery.md). Baseline is pushed
`895e5086c`. The owner's endpoint is the actual pen-location prompt, not DIR.
The [receipts](t594-s54-pc110-startup-research.json) retain neutral I/O events,
counts, input hashes and the exact temporary instrumentation/candidate diffs.
No ROM bytes or disassembly are included.

## Confirmed mechanism

The selected PC110 U22 is SMC FDC37C665IR. The existing Board FDC stores DOR
writes but installs no DOR read route. Actual firmware reads 3F2 after prior
motor-control writes and receives zero. It tests the previous motor state;
the zero result makes repeated accesses take the motor-start wait again.
This is missing register behavior, not a reason to shorten guest waits.

The archived SMC FDC37C665IR/FDC37C666IR datasheet, SHA-256
`6BADCD602795E02168F99EA15F84B9231DB740747BEE906A57E2D99CC5EA9606`, lists
3F2 DOR as read/write. Provenance is retained in
[T580 S49](t580-s49-integrated-fdc.md). Its printed page 62 was also rendered
and visually checked for the enhanced commands below.

A temporary Board-only candidate exposes the existing DOR latch through the
existing port route, without introducing another state or changing the latch.
It is linked only into a disposable PC110 research EXE: enabling readback for
every legacy board has not been justified and is not the production design.

| Same instrumented x64 configuration | Baseline | DOR readback |
| --- | ---: | ---: |
| Native pen prompt, seconds | 75.794 | 52.262 |
| Execution rounds through normal exit | 119,667,310 | 73,287,475 |
| Port 61 reads | 10,311,880 | 2,734,194 |
| Port 3F4 reads | 2,556,030 | 2,556,030 |

Both arrive at the same 640x475 frame CRC `68a22286`, pass normal
pause/resume/exit, and preserve original INI, CMOS and media hashes. Counters
include the final pause/resume/exit tail; REP continuations count as rounds.
The reduction is approximately 46.38 million rounds and 23.53 seconds in
these observations, not a guaranteed release benchmark or an exact
endpoint-only instruction count. Instrumentation adds host work.

Only two source commands in the original graph use profile feedback; both
were rebuilt without it for both cases. Temporary object overrides precede
the same unchanged libraries. Neither stable graph, PGO data nor assets was
rewritten. This is an actual native private-desktop run, not manual RDP
acceptance or completion of pen calibration. No x86 candidate run yet.

## Independent enhanced-command gap

The same trace proves BIOS writes command 12h, then MSR becomes D0h. The
current 8272 command decoder treats it as invalid and produces result 80h;
firmware is waiting for input readiness to send the parameter instead.
SMC's page 62 defines 12h as a two-byte Perpendicular Mode command with no
result phase. Its parameter/reset semantics are on pages 74-75.

The BIOS command-ready loop executes its 3x65,536 exhaustion path thirteen
times. The loop-count evidence is independent of host elapsed time. DOR
readback leaves this count unchanged, so these are separate defects. A 14h
Unlock command is also rejected as 80h; the same manual defines its result
as the lock state. Do not implement fake success or a generic ignored-command
case: configuration, reset, and readback semantics need a bounded chip-model
design and existing-fixture tests before production adoption.

## Selected next implementation boundary

First retain the independently proved DOR improvement: Board configuration
declares whether its DOR latch is readable; PC110 opts in using the documented
SMC fact. The existing Board owns the latch, port route and reset. Legacy
configurations default to their existing write-only route. No CPU, Lib or
Emulator change is needed, and no App name belongs in Shared code.

Expected scope: `board-base/controller_interface.h`, `board-base/fdc.c`,
`app-mypc110/pc110_plan.c`, existing Board FDC and App construction tests,
affected manifests. Estimate approximately +35-65/-2-8 source/test lines.
Test both readable and legacy routes, reset readback and actual App wiring.
Then qualify dual-width actual startup and the required complete cached
tests/sixteen-EXE publication. The temporary unconditional research patch
must not be copied as the final implementation.

Separately finish the enhanced-command model design from the manual: preserve
Intel command legality, avoid a second controller or Board command parser,
and retain the single FDC state/IRQ/reset path. Full SMC media/FIFO semantics
must not be claimed merely because two startup opcodes are accepted.

## Current limits

At the research checkpoint, production, test and asset hashes matched admission.
The selected permanent patch is now +21/-2 source/test lines: +9/-2 production
and +12/-0 tests, excluding four replaced manifest hashes. It adds one immutable
Board capability, no helper, function, persistent hardware state or new test
target. My5160's positional initializer explicitly retains false. PC110 is
the sole production opt-in; ordinary AT materialization preserves copied fields.

Existing Board topology tests check reset-zero, repeated readback, changed motor
selection and reset clearing. The existing media-change test checks that a
legacy write leaves the endpoint unreadable (`LIB_STATUS_UNSUPPORTED`, caller's
output unchanged). PC110 construction asserts the
actual opt-in. The selected actual guest receiver proves the firmware uses it.

The initial x64 full suite exposed an incorrect new legacy assertion: the test
used the success-only read helper and expected zero, confusing guest open-bus
behavior with the stopped inspection API. The production API correctly rejects
an absent read route. This test-only defect was corrected to the actual public
contract; production was unchanged. Retain the 715 other passed cases, rebuild
and rerun the corrected case, verify the updated test manifest, then continue
the remaining qualification. Do not describe the initial full run as passing.

At that checkpoint S54 remained open during qualification and publication.
Scratch was owned by S54. All research children had exited; the qualification
process is separately tracked in the current packet's scratch. The remaining
port-61 waits cannot all be deleted: only waits made redundant by incorrect
register behavior are targeted. Whole-boot tick/instruction identity is not an
acceptance condition for this hardware correction: truthful register reads
intentionally let the guest avoid waits. No CPU instruction timing was changed.
