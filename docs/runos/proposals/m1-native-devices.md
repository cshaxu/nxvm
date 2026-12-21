# Native Windows 2000 and XP device performance

[Queue](../states/QUEUE.md#m1-candidates-after-t12) owns admission.
Start after [WHP I/O and VGA execution](m1-whp-io-vga.md) and before the cross-guest
optimization study. Retain all T23 driver, DMA and desktop checks.
This task delivers working host device paths for both accepted x86
guests, with display first. It includes clean display qualification through normal Setup. It does not qualify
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

## Display decision ledger

T25 S1 starts from the [GPU survey](../etc/gpu-virtualization.md).
Follow the [S1 design](../etc/gpu-virtualization.md#s1-virtual-gpu-selection) for probe order and host rendering limits. The survey reports package availability. Recheck the exact media and
record each guest separately. All stock binding and rendering cells
remain open. RunOS owns S1 evidence, S2 binding, S3 drawing and S5
regression. S4 retains the other devices below.

| Interface | Evidence at admission | Decision and next proof |
| --- | --- | --- |
| VGA and RunVid | The [legacy INF](../history/M1-T21-display.md#s1-evidence) bound 5255:0004 to runvid.sys and framebuf. | Record actual service and active surface per installed disk. Preserve firmware VGA, Setup, reset and power transitions. |
| ATI 1002:4749 | [Both media](../etc/rage-pro-pci.md) match. | First stock candidate. Require real BIOS, hardware and guest evidence. |
| Cirrus 1013:00B8 | Both media report matching models. | Alternate if S3 cannot qualify. Determine BARs, VGA extensions, banking, linear aperture, available memory, pitches and blitter operations from the driver contract. Check visible modes against the existing desktop before choosing. |
| S3 5333:8811 | Common model match across five inspected packages. | Alternate after ATI. See [Trio64V+ 765 REV_40](../etc/trio64v-plus.md), retaining 764 as an alternate. Verify revision, resources, legacy VGA handoff, mode table, clock, banking, FIFO, cursor and overlap behavior. Record the exact driver and residuals per guest. |
| RV350 and paravirtual 3D | XP-only package lead for RV350. No common stock path shown. | Exclude from the M1 common choice pending new evidence. Keep Aero and host rendering proposals for M2 review. |

Record offline selection, service start, programmed mode and hardware
operations separately. Require matching pixels, observed command or
linear traffic and host cost per completed workload. Never infer a
blitter from a fast copy. Require [display independence](../etc/gpu-virtualization.md#display-independence) with and without storage.
A stock path that loses the current desktop or requires replacing a
driver needs explicit disposition before adoption.

The [per-system review](../etc/gpu-virtualization.md#s1-feasibility-by-operating-system)
retains a single boot display. Dual controllers remain an [optional experiment](../etc/gpu-virtualization.md#optional-dual-controller-experiment),
with no automatic promotion assumption or storage input.

[Optional game acceleration](../etc/trio64v-plus.md#classic-game-acceleration)
needs separate admission. Keep the stock installation independent of
all game clients and require a unique display owner.

## Candidate sequence

Each row is one candidate S. Allocate P by target at delivery. Give
each S a brief, matching tests, affected verification, real guest
checkpoints and the [hand-testable preview](../README.md#preview-delivery).
Keep the [performance protocol](../design/PERFORMANCE.md#qualification-gates)
and the seven-gate audit at T closure.

| S | Candidate P groups | Exit evidence |
| --- | --- | --- |
| S1 | T22/T23 inventory → driver binding and fallback traces → paired baselines | On separate private overlays establish both guests' original paths and RunVid where available. Inventory display, PCI, IDE, input, HAL, interrupts and power. Predeclare comparable workloads, targets and modes. |
| S2 | Remove IDE gating from PCI display enumeration and verify power and slot ownership -> stock display probe → adapter contract and implementation → binding tests | Choose the smallest accurately emulated interface supported by the observed drivers. Prove enumeration, resources, register behavior, mode set, stride, palette or pixel masks, framebuffer bounds and first visible desktop independently on both guests. |
| S3 | Hot-path attribution → measured host display improvements → correctness replay | Verify coherent linear access where supported. Check fills, overlapping copies, text, scrolling, windows, cursor and full repaint against reference pixels. Implement additional device operations only with actual driver use and measured benefit. Retain VGA and planar behavior. RunVid may be retired or rewritten and installed samples may be rebuilt through normal Setup. No upgrade compatibility requirement. See [setup coverage](../etc/rage-pro-pci.md#nt4-and-9x-setup). |
| S4 | Other device transactions → measured fixes → concurrent activity | Prove real IDE DMA versus PIO, completion, interrupt acknowledgement and disk integrity under drawing. Verify keyboard and pointer response, timer progress, idle wake and power transitions. Reuse valid T23 evidence and recheck changed paths. Record unsupported features explicitly. |
| S5 | Matched releases → lifecycle and failure checks → audit and handoff | Exercise mode changes, pause, resume, reset, shutdown, restart and independent cold boot. Recheck DOS and Setup VGA, both Windows desktops and fallback recovery. Hand verified profiles, raw metrics and residual bottlenecks to the paired study. |

## Automatic first desktop

Follow the [firmware and monitor contract](../etc/display-firmware.md).
Apply the [NT6 gates](../etc/display-firmware.md#vista-and-windows-7) in M2.


The owner requires both outcomes on the same clean offline installation.
Apply to 2000 SP2 and XP SP3 in M1 and independently to each earlier
guest at its own qualification. A partial result remains open.

1. Setup selects and starts the correct display driver from its original
   media without an extra package, manual selection or driver prompt.
   Record the hardware ID, provider, service and loaded files.
2. The first interactive desktop already uses high resolution and true
   color without opening display settings. Use 1280x1024x32 at 60 Hz as
   the current M1 design target. Verify actual guest dimensions, masks,
   stride and scanout, then persistence on normal cold boot. Log any
   system confirmation separately. A required display prompt is not
   zero-touch. Preserve boot VGA and genuine low-resolution game modes.

For the stock SP2 OEM first desktop only, the owner accepts 1280x1024
RGB565 on the [documented system policy](../history/M1-T25-native.md#s4-stock-sp2-depth-selection).
Keep true color available and require 32-bit for XP.

Expose stable DDC/EDID and valid timings on the same fixed hardware.
A preferred timing, available mode, saved setting or enlarged host window
cannot establish the first desktop result. No OS detection, disk-specific
selection, answer file, injected guest settings or forced host mode.
If Windows overrides the preferred timing, record its decision and
investigate before claiming success. See [stock defaults](../etc/rage-pro-pci.md#nt4-and-9x-setup).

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
