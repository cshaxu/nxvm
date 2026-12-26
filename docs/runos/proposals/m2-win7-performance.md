# Windows 7 performance

T40 after [T39](m2-win7.md). Optimize the installed Windows 7
Ultimate x86 system before changing its display stack. Keep one VP,
one Intel NAT adapter, no mounted DVD and normal graphical startup.
Use the installed disk in Overlay. Record the build, HAL, drivers, mode,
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

## Exit

Challenge ten seconds from process creation to a visibly responsive
Start menu. Report the gap even when the task improves on T39. Require
measured gains, attribution, intact T39 functionality and disposition
of any regression. Carry the qualified desktop workload into
[Aero Glass](../design/ROADMAP.md). No SMP or WDDM prerequisite.
