# Windows 7 performance

T40 after [T39](../proposals/m2-win7.md). Optimize the installed Windows 7
Ultimate x86 system before changing its display stack. Keep one VP,
one Intel NAT adapter, no mounted DVD and normal graphical startup.
Use the installed disk in Overlay for development. Record the build, HAL, drivers, mode,
disk identity, host load and guest settings for each measurement.

T40 S3 updates the existing RTM image in Direct with Microsoft x86 SP1.
Use the servicing media only during the offline installation. Recheck
the installed profile in Overlay and record the baseline change.

## Candidate stages

1. Reuse T39's [installed Windows measurements](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown).
   Separate firmware, loader, kernel and device initialization, logon,
   Explorer, taskbar and first responsive Start. Trace service and device
   waits alongside VP execution, disk requests and interrupt delivery.
   Report overlapping intervals separately.
2. Optimize measured bottlenecks. Include storage and networking,
   input to visible response, desktop redraw, idle CPU and shutdown.
   Keep guest configuration experiments separate from product gains.
   Preserve animation, networking, normal service startup and S5.
3. Qualify the final preview on the same profile. Record wall and CPU
   time, input and frame latency, disk throughput, idle usage and both
   early and settled window-close to process-exit times. Keep failed
   and slow samples. Use historical evidence without rerunning old builds.

## Proposed follow-up after S6

Historical draft, superseded by [S11 disposition](M2-T40-performance.md#t40-closure). These are proposed continuations within T40, with
formal admission through the active packet. Keep loader, execution,
device and logon optimization in scope until the exit criteria hold.

1. **S7 SSD recognition.** Trace the fixed VHD through ATA IDENTIFY
   DEVICE (including word 217), the installed Windows 7 storage driver
   and the guest seek-penalty query. Record the actual response or
   unsupported query and establish Windows' classification with
   independent guest evidence. Correct inaccurate reporting at its
   owner. Test both disk modes, legacy consumers and unaffected
   hardware. Do not infer Windows policy from IDENTIFY alone, invent
   TRIM support or force a benchmark score.
2. **S8 ReadyBoot under normal learning.** Follow plan creation,
   persistence and consumption across normal shutdown and cold boot.
   Correlate plan timestamps, ReadyBoost Operational event 1015 where
   available, prefetch, hits, demand bytes, guest compression CPU,
   host reads and menu time. Determine whether SSD recognition changes
   policy. If Windows still prefetches, address measured execution and
   storage costs with the plan intact. Preserve services, learning and
   application prefetch. Report the measured effect of each change.
3. **S9 clean installation and release.** Use normal Windows 7 Ultimate
   x86 Setup on an authorized clean target and reach SP1 through normal
   installation or servicing. Document driver setup and first desktop
   separately. Use the same release and hardware for an ordinary cold
   launch after setup and another after Windows has learned and saved
   its normal state. Verify persistence across process exit. If Windows
   naturally omits a plan, prove that policy after a full learning
   opportunity. Retain all timings. Respect the [media limits](../etc/operations/policy/source-policy.md#local-test-disks).
   This plan grants no disk creation, overwrite or Direct permission.

## Proposed exit before S11

Require **at most 10.000 seconds** from release process creation to a
visibly responsive Start menu on both clean-install cold launches above.
Keep one VP, [2 GiB or 4 GiB](../design/PERFORMANCE.md#nt-6x-memory-profiles) fixed across both launches, Intel NAT, no optical or floppy media, normal animation
and unmodified Windows service and prefetch policy. Require SSD recognition
and ReadyBoot evidence as well as elapsed time. The [S5 prepared image](../history/M2-T40-performance.md#s5-windows-7-boot-cache)
is diagnostic evidence only. Manual or automated BootPlan deletion,
registry tuning, restoring a prepared state or discarding learning via
Overlay cannot qualify. S11 records the owner exception for missing clean evidence and missed timing.
Report the gap even when the task improves on T39. Require
measured gains, attribution, intact T39 functionality and disposition
of any regression. Carry the qualified desktop workload into
[Aero Glass](../design/ROADMAP.md). No SMP or WDDM prerequisite.
