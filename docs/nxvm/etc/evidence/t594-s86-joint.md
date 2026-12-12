# T594 S86 - Idle bus and lexical preview qualification

Baseline 9051e83a3. [Measured results, scripts and hashes](t594-s86-joint.json).
The selected [S84 idle bus](t594-s84-idle.md) and [S85 preview](t594-s85-preview.md)
edits are integrated together. x86-core CPU +17/-16 and manifest +3/-3.
No ABI, new state, model-specific dispatch or test exception.

## What changed

Zero invalidation cycles contribute nothing. Preserve invalidation
accounting before skipping service on an unavailable bus or when both
queue and service credit are empty. A read may leave credit alone.
S84 counted 19,496,738 empty available advances in 35,900,522 calls
before PC110 DOS and matched 219,520 differential cases per width.

Lexical preview keeps CPU state and fetch inputs, including lock state.
It initializes local timing and borrows the owner's cache and TLB.
Copied bytes per preview fall from 1,108 to 465 on x64 and 1,020 to
425 on x86, with 96 bytes of timing initialized separately. S85 checked
393,216 inputs and 42 existing fixtures per width. The 486SX polling
control had zero previews. The preview reduction targets other work,
including Am386SXLV taken branches. Neither change skips a guest event.

## Before release feedback

Use apply.py against the baseline and joint.py with x64 and x86 in
build/t594-s86. The latter uses the S75 matrix and trials helpers, S83
workload and S66 observer recipe. Each width matched all ten S83 cases
including guest ticks, stop, PC, selected registers and port digest.
On private DSTN copies the order was joint, baseline, baseline, joint
on one affinity mask per width. All eight reached the full Starting PC
DOS frame 67ceedb2 and passed pause, resume, exit and input checks.

| Width | Arm | Wall seconds | Process CPU seconds |
| --- | --- | ---: | ---: |
| x64 | Joint | 27.134 | 25.234 |
| x64 | Base | 26.338 | 24.453 |
| x64 | Base | 26.412 | 24.906 |
| x64 | Joint | 27.077 | 25.266 |
| x86 | Joint | 31.190 | 29.688 |
| x86 | Base | 33.461 | 31.250 |
| x86 | Base | 33.516 | 31.141 |
| x86 | Joint | 33.545 | 31.359 |

Mean wall time increased 2.8% on x64 and decreased 3.3% on x86.
The second x86 pair differs by 29 ms. Both directions reverse the
small S84 comparison. Retain the measured reductions in work. There
is no stable whole-machine speedup established by these pairs. Track
the x64 cost against fixed-work controls separately.

## Delivery and follow-up

Shared 8e9ddf12f. Reused both Ninja/ccache graphs, trained fresh feedback,
verified 497 strict rows per width and 16 PE identities, versions and
deployment hashes in a1f85b804, 627ef175e and 8e9da9917. Non-EXE asset
hashes unchanged. See qualify.py, retry.py, pair.py, pin.py, last.py and
receipt.py in the record. retry.py preserves the first failed suite
before resuming qualification. Only use it on that exact failure.

x64 passed 718 unit and 48 integration tests. x86 passed 717 unit.
The first x86 integration run passed 47 of 48. MyNES native Window
failed at native_window_smoke.c line 205 waiting 3 seconds for runtime
delivery. Six callers share that assertion. The test links MyNES,
Emulator and Lib without the changed CPU. No specific transition or
root cause established. Same graph, same timeout, full x86 integration
rerun 48/48 including native Window in 0.27 s. No skipped cases.
Preserve the initial suite log and XML hashes and failing assertion
under first_failure. No MyNES source change or stability claim.

Private-desktop measurements of deployed PC110 executables, seconds
from launch to DOS and then to the pen calibration screen (cumulative).
Base is extracted from 9051e83a3. The release and baseline have separate
feedback builds. The first two rows are the qualification launches.

| Scheduling | Width | Build | DOS | Pen |
| --- | --- | --- | ---: | ---: |
| Default | x64 | New | 25.109 | 44.663 |
| Default | x86 | New | 33.846 | 58.097 |
| Default | x64 | Base | 24.043 | 42.844 |
| Default | x64 | New | 22.227 | 40.145 |
| Default | x86 | Base | 29.021 | 53.422 |
| Default | x86 | New | 32.153 | 60.901 |
| Pinned | x86 | New | 42.257 | 73.412 |
| Pinned | x86 | Base | 32.980 | 60.083 |
| Pinned | x86 | Base | 30.714 | 72.916 |
| Pinned | x86 | New, fresh copy | 27.403 | 50.372 |

The last scheduled x86 sample exited 0xc000013a before DOS. Keep it
as an interruption, separate from the final fresh copy. All six files
matched their original hashes. Completed observations matched the pen
CRC 68a22286 and passed pause, resume, exit and input checks. No
interactive RDP verification.

The slower default x86 pair warranted a fixed-affinity check. Even on
one processor the same new binary varied from 48.344 to 65.328 process
CPU seconds and 96.7 to 129.9 billion process cycles to pen. Host
descheduling alone cannot account for this spread. Neither a consistent
material regression nor a repeatable startup gain was demonstrated.
Next compare fixed-work retirement and host cycles separately from screen
milestones. Keep control, device, refresh, DMA and READY ordering intact.
