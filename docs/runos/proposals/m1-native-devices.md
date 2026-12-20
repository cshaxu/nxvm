# Native Windows 2000 and XP device performance

[Queue](../states/QUEUE.md#m1-candidates-after-t12) owns admission.
Start after [WHP I/O and VGA execution](m1-whp-io-vga.md) and before the cross-guest
optimization study. Retain all T23 driver, DMA and desktop checks.
This task delivers working host device paths for both accepted x86
guests, with display first. It does not reopen installation or qualify
Vista, Aero, 3D, host integration or new peripheral classes.

## What counts as native

Start with unmodified drivers supplied by the accepted Windows 2000 SP2
and XP SP3 media. Record separately any original vendor driver, the
[RunVid control](../history/M1-T21-display.md#s1-evidence), generic
fallback and firmware-only path. A generic driver counts only for the
operations and performance actually proved. A custom miniport or a
working boot screen alone cannot satisfy native display acceptance.
If a stock driver cannot provide the required path, document the
missing interface, alternatives and owner decision before substituting
a different driver. Follow the [source policy](../etc/operations/policy/source-policy.md).
Keep guest binaries and media out of Git.

For each exposed device on each guest, record bus identity and resources,
matched INF, service, provider, version, loaded files, start status,
negotiated capabilities, actual transactions and fallback reason.
Correlate guest evidence with host register, memory, interrupt and
completion traces. A PCI match or a Device Manager label alone is
insufficient. Advertise only identities and features with implemented
semantics. Do not patch the guest, force a fake match or branch on OS,
driver name, application or instruction address in a production device.

## Candidate sequence

Each row is one candidate S. Allocate P by target at delivery. Give
each S a brief, matching tests, affected verification, real guest
checkpoints and the [hand-testable preview](../README.md#preview-delivery).
Keep the [performance protocol](../design/PERFORMANCE.md#qualification-gates)
and the seven-gate audit at T closure.

| S | Candidate P groups | Exit evidence |
| --- | --- | --- |
| S1 | T22/T23 inventory → driver binding and fallback traces → paired baselines | On separate private overlays establish both guests' original paths and RunVid where available. Inventory display, PCI, IDE, input, HAL, interrupts and power. Predeclare comparable workloads, targets and modes. |
| S2 | Stock display probe → adapter contract and implementation → binding tests | Choose the smallest accurately emulated interface supported by the observed drivers. Prove enumeration, resources, register behavior, mode set, stride, palette or pixel masks, framebuffer bounds and first visible desktop independently on both guests. |
| S3 | Hot-path attribution → measured host display improvements → correctness replay | Verify coherent linear access where supported. Check fills, overlapping copies, text, scrolling, windows, cursor and full repaint against reference pixels. Implement additional device operations only with actual driver use and measured benefit. Retain VGA, planar and existing RunVid paths. |
| S4 | Other device transactions → measured fixes → concurrent activity | Prove real IDE DMA versus PIO, completion, interrupt acknowledgement and disk integrity under drawing. Verify keyboard and pointer response, timer progress, idle wake and power transitions. Reuse valid T23 evidence and recheck changed paths. Record unsupported features explicitly. |
| S5 | Matched releases → lifecycle and failure checks → audit and handoff | Exercise mode changes, pause, resume, reset, shutdown, restart and independent cold boot. Recheck DOS and Setup VGA, both Windows desktops and fallback recovery. Hand verified profiles, raw metrics and residual bottlenecks to the paired study. |

## Ownership and acceptance

RunOS owns composition, profile policy, guest tests and workload
observation. Use existing shared device owners for reusable behavior,
Machine for ordering and time, WHP for proven mapping mechanics and
the existing Emulator exchange for presentation. Preserve the frozen
eight, Soft/WHP contract, one consumer and historical profiles. Admit
shared changes by ownership. Keep register effects out of direct RAM
mappings. Check revocation, aliasing, cache coherence and stale frames
across mode changes and teardown.

Report both systems separately at matched resolution, depth, workload
and host conditions. Include 800×600 XRGB where supported and one
higher common mode when available. Record unsupported modes without
counting them as passes. Compare each guest with its own accepted
baseline. Measure completed drawing work, visible frames, latency,
process CPU, guest progress, VP exits, mapped bytes, conversion,
publication and host paint. Separate guest work from host costs.
Use distinct changed frames and end-to-end input response, including
busy storage and desktop idle. Apply the existing [challenge scorecard](../design/PERFORMANCE.md#challenge-scorecard).

Require a functioning native display path on each guest and a repeatable
gain on a predeclared interactive workload or proof that the baseline
already meets its performance objective. Publish raw and normalized
results, control paths and failures. Missing driver or device evidence,
corrupt pixels, lost completions, hidden fallback, unexplained regression
or unsupported performance claims block closure. Keep unmet challenges
visible for the following performance task. Do not defer native takeover
or its performance proof to that task.
