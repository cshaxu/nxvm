# T594 S35 - Retained desktop observation and hotspot reassessment

Status: coordinator-accepted research delivery `b5e6e6e6c`, verified on remote
master. Production baseline is S34 closure `1049378a4`. No production source
or published executable has changed. S36 receives the selected DMA reduction.

## Measurement owner and scope

The retained observer is
`test/app-myob300/integration/desktop_probe.py`. It runs the real published
executable on a private Win32 desktop without switching the user's desktop.
System Card, disk, CMOS and INI inputs are copied into a new owned directory;
disk writes use overlay mode. Original input hashes are verified after exit.
This is an opt-in external-media observation, not a unit test or another guest
executor. It does not establish physical RDP responsiveness.

The observer samples every 300 ms and saves changed client images. Its CRC32
region is x=[0,640), y=[80,440) in a 640x480 frame. This differs from the old
S31 region/hash implementation. Historical CRC values must not be reused.
Visual review of the final image establishes the complete-icon checkpoint;
image equality alone does not prove equal guest instruction counts or ticks.

## Native capture correction

Initial probe attempts hid the child through STARTF_USESHOWWINDOW/SW_HIDE.
That affected the child's first ShowWindow and yielded blank captures. The
correct observer leaves the window visible on its private desktop and uses
PrintWindow with full-content/client flags, followed by GdiFlush before DIB
reads. BitBlt from the off-input desktop was unsuccessful and is not retained
as an alternative capture path. Empty desktop enumeration returned false with
last-error zero in an isolated check; the observer treats that as no windows,
not a native failure. These are probe corrections, not product defects.

The three-second corrected smoke captured real VGA BIOS text and the blinking
cursor, then passed pause/resume/exit with original inputs unchanged. Earlier
blank-image trials are not performance or rendering qualification.

## Current x64 release observation

Published executable SHA-256:
`d64de3faf13a563fadb3a18997e186f3fd2d0192fc15a7060e7a6859b03156ff`.
Observer SHA-256:
`8837ef45b42a40d63201daa9064efdb3af6727ff5803e88850316b66ede1b775`.
Counters are relative to immediately before submitting start.

| Visually inspected capture | Wall ms | Process CPU ms |
| --- | ---: | ---: |
| First inspected 640x480 blank graphics frame | 39922 | 38875.00 |
| Partly painted desktop wallpaper | 42176 | 41093.75 |
| Program Manager, client still empty | 46808 | 45531.25 |
| Main group with complete icons | 63325 | 61437.50 |

The last region CRC is `302f07c5`. The Program Manager-to-complete observation
spans 16517 wall ms and 15906.25 process CPU ms. This is a concrete remaining
desktop interval, not a claim that rendering itself consumes all that CPU.
The run continued to its 120-second observation limit and passed pause/resume
of the same window and normal exit. All original input hashes stayed unchanged.

These are PGO release observations, not a matched source optimization result.
The CMOS seed also differs from S31, so old and new total boot times cannot
establish S34's causal gain. Current hotspot attribution remains outstanding.
No new optimization candidate is accepted by this record.

## Current x86 release observation

Published executable SHA-256:
`df10a1a5b6ac607235440a8dbc778efc26afedba22c4a1aa27d36463b4300288`.
The same observer and input seeds reach the visually reviewed complete image
and the same `302f07c5` region CRC at 93998 wall ms / 91593.75 process CPU ms.
The empty Program Manager checkpoint `ffdbee79` occurs at 69529 wall ms /
67890.625 CPU ms. Its icon interval is therefore 24469 wall ms / 23703.125
CPU ms. Pause/resume/exit and unchanged original input hashes pass. Native
process inspection after completion finds no surviving probe or MyOB300 child.

Both widths still spend substantial process CPU time between these observable
desktop endpoints. The numbers justify investigating that interval, but do not
identify an opcode or device as its cause. They are one receiving run per
architecture, not a stable speed ratio or a no-PGO comparison. Full raw samples
and hashes are retained in `t594-s35-desktop-observations.json`.

## Current native-PC sampling

A separate x64 run uses the optional `host_samples.py` observer. It selects
the owned process thread with the largest accumulated CPU time after three
seconds, then briefly suspends it, reads AMD64 RIP, and resumes it in a finally
path. No thread context or guest memory is written. The AMD64 CONTEXT and
THREADENTRY32 offsets used by the observer pass compile-time assertions against
the installed compiler's Windows headers. There is no new sampling thread.

The symbol-bearing build executable and deployed executable have identical
`.text` SHA-256 `800f2cc63f3f7f510c369b9af34929412ee7d7de0b4f6c2374ffe71db35c8fd7`.
Samples are normalized to the actual module base before symbol lookup. LTO
inlining and symbol ranges limit interpretation: these are native PC locations,
not inclusive costs or guest opcode counts.

The observed empty Program Manager image is at 52337 ms (CRC `54e1211f`,
visually reviewed); it differs from the unprofiled transient image. Complete
icons still reach `302f07c5`, at 69770 ms. The run passes pause/resume/exit and
original input preservation. There are 5806 samples, zero context-read failures,
and 0.696217 seconds of cumulative suspension. Of these, 1517 samples are in
the visually bounded icon interval. Leading locations include ExecIns 128,
scheduler advance 65, primary dispatch 55, execution refresh 52, DMA signals 47,
keyboard adaptation 42 and clock-domain advance 41. The full symbol ranking is
in the receipt. These results prioritize generic execution and board work;
they do not isolate rendering as the cause or measure a new speedup.

## Bounded DMA observation candidate

`x86-core/machine/machine_scheduler.c` currently checks `attachment.dma_request`
in the wait-slice while condition and checks it again in
`x86_core_machine_dma_hold_requested` before granting that same slice. Between
these two observations it only reads the ready gate and updates Core's local
wait accounting. There is no attachment/device callback. The public attachment
contract explicitly defines request as an observation without controller time
or state advancement; callbacks run on the Core execution owner.

The proposed reduction makes the existing private helper a CPU HOLD-support
predicate. The already-admitted wait slice uses that predicate directly; the
non-wait branch keeps its explicit request observation before grant. The next
while iteration still re-observes after a service callback, so a callback may
withdraw the request. No state, API, batching interval or device order changes.
The existing executor DMA fixture already covers idle, ready gating, locking,
wait reset and request withdrawal, and counts observations. Its one-grant
withdrawal case falls from three observations to two with unchanged grant
and wait outcomes. Both reference and candidate pass the entire existing
executor fixture on x64 and x86. The scratch fixture additionally includes
AM386SXLV beside 286/386/486, with zero and nonzero wait configurations.
The candidate changes only the expected observation count and adds that AMD
profile; idle and blocked observations remain one each. READY, CPU lock,
withdrawal, wait reset and all unrelated fixture assertions remain intact.

The screen overrides only the scheduler and fixture objects in the existing
Ninja link recipe. PGO/LTO are removed from those isolated compilations;
unchanged libraries are reused. It is a semantic and work-count experiment,
not a throughput comparison. An initial recipe rewrite left an unused object
argument; the script was corrected and the final screen compiles without that
warning. All four final runs pass with empty error output.

Select this [minimal design](t594-s35-dma-observation-design.patch) for S36:
production +6/-6 (net zero), existing fixture approximately +2/-1, plus the two
manifest entries. It removes an observation, not a state machine. The private
helper is renamed to describe its now-single profile responsibility. There is
no public interface change. The receiver must keep all post-service and
non-wait observations and qualify the affected consumers and sixteen artifacts.
No whole-desktop speedup is predicted from this small reduction.

The larger keyboard snapshot and blanket deadline-cache ideas remain excluded
for the specific callback invalidation reasons established in S18/S27, not
because a microbenchmark failed to show a DIR improvement. Preview and entry
checkpoints retain their existing distinct lifetimes; this sample alone does
not justify deleting them.

## Research verification and limitations

The retained Python sources pass syntax and LF checks. CLI checks reject zero
observation time, reuse of an existing work directory, and AMD64 context sampling
of an x86 product. NXVM documentation governance, repository line endings and
whitespace checks pass. All sixteen published artifact hashes still equal the
S34 receipt; research/tooling does not require an EXE refresh. Shared production,
Shared tests, manifests and user inputs are unchanged.

Unprofiled x64/x86 receiving and sampled x64 receiving are separate observations.
No physical RDP measurement, exhaustive workload coverage or full repository
test rerun is claimed. Native capture calls are synchronous: `--seconds` bounds
the observation loop, not a stuck native call; the task runner must retain its
external lifetime budget. The helper samples one native thread and does not
provide stacks or costs inclusive of callees. The source/no-PGO DMA screen
establishes preserved assertions and fewer calls, not a measured speed ratio.

Native process inspection confirmed all task jobs and owned clients had exited.
The real cleanup tool previewed and removed 337 task files / 390245567 bytes,
including disposable copies of external media and failed probe attempts.
Results, research hashes and the selected patch remain in evidence; the reusable
observer source remains under the App's integration owner. Original inputs and
stable caches remain untouched. See `t594-s35-cleanup.json`.

Actual implementation scope: two retained App integration observation files,
+412/-0 lines; tool documentation +11/-0. Production and existing Shared tests
change by zero lines. The remaining diff is research evidence and task records,
including structured observations, not additional production or unit-test logic.
