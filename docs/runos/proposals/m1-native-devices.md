# RunOS NT5 device qualification

[Queue](../states/QUEUE.md#m1-candidates-after-t12) owns admission after
[T25 display closure](../history/M1-T25-native.md#t25-closure). Keep the [source policy](../etc/operations/policy/source-policy.md)
and the five approved disks.

## NT5 hardware recognition

Separate M1 T after T25. Keep the T23 DMA, input, desktop and power
checks. Use these ordered work packages as candidate S boundaries.

1. Inventory every exposed PCI, ACPI, ISA, PnP and child function on the
   installed SP2 and SP3 guests. Join instance and hardware IDs, resources,
   status/problem code, INF, service, provider, version and loaded files to
   host functions. Record original media matches and fallback separately.
2. Resolve each unknown or failed binding with an accurate device model,
   preferring compatible inbox drivers. Document any necessary add-on.
   Never hide a function, spoof a match, disable it or install a label-only
   INF to clear Device Manager. Explain legitimate system devices without
   a function driver using the bus contract and actual guest status.
3. Exercise IDE DMA and PIO, disk integrity under drawing, interrupt
   acknowledgement, timers, idle wake, keyboard and pointer, monitor,
   restart and power. Correlate real traffic and completion with the
   inventory. Verify recovery and absence of resource conflicts.
4. Repeat enumeration after rescan, normal restart and cold boot with the
   same default board. Both guests must have zero unknown devices, zero
   unresolved errors and no missing required function. Publish per-device
   evidence and performance limits before paired trials.

## Automatic first desktop

Retain normal offline Setup, original media matching and first desktop
evidence separately from an installed add-on. Record prompts, active
driver, initial resolution, depth, pitch and persistence. The historical
1280x1024 target and [SP2 depth exception](../history/M1-T25-native.md#s4-stock-sp2-depth-selection)
apply to that stock study only. Never credit an installed RunVid desktop
as zero-touch inbox binding. Preserve [NT6 gates](../etc/display-firmware.md#vista-and-windows-7)
and qualify earlier drivers under their own milestones.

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

Require a functioning display path on each guest and a repeatable
gain on a predeclared interactive workload or proof that the baseline
already meets its performance objective. Publish raw and normalized
results, control paths and failures. Missing driver or device evidence,
corrupt pixels, lost completions, hidden fallback, unexplained regression
or unsupported performance claims block closure. Keep unmet challenges
visible for the following performance task. Do not defer native takeover
or its performance proof to that task.
