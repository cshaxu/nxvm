# Proposals

[RunOS packages](shared-reuse.md) define the shared checks. The queue links the active hardware acceptance plan.
[Queue](../states/QUEUE.md) owns admission order. No Shared change is admitted.

[MMIO, board timing, I/O and display](../history/M1-T16-display-proposal.md#candidate-sequence) records the closed T13 through T16 package.

[WHP I/O and VGA execution](m1-whp-io-vga.md) follows [XP qualification](m1-xp.md).
[T25 display closure](../history/M1-T25-native.md#t25-closure) precedes the independent [NT5 device task](../history/M1-T26-devices-proposal.md#nt5-hardware-recognition), then paired Windows optimization.

[Paired Windows performance](m1-paired-performance.md) closed as [T28](../history/M1-T28-performance.md).

[M2 T31 host optical media](m2-optical.md) closed. [Shared SVGA device and VBE BIOS](../history/M2-T32-svga.md) closed as T32.

[Shared optical devices and storage controllers](../history/M2-T33-storage.md) closed as T33.
[Transparent optical boot and handoff](../history/M2-T34-boot.md) closed as T34.
[Host optical throughput](../history/M2-T35-throughput.md) closed.

[M2 Vista installation](../history/M2-T36-vista-proposal.md) closed as [T36](../history/M2-T36-vista.md#t36-closure).

[Network startup](m2-network-startup.md) closed at T38 S8.
[Windows 7 performance](../history/M2-T40-performance-proposal.md) [closed as T40](../history/M2-T40-performance.md#t40-closure).
[Windows 7 RTM](m2-win7.md) [closed as T39](../history/M2-T39-win7.md#t39-closure).
[Optional dual vCPU](m2-dual-vcpu.md) deferred to the M2 queue tail.

[Network adapter productization](m2-network.md) closed on [T37 S9](../history/M2-T37-network.md#t37-closure).

[T41 WDDM](m2-wddm.md).

[T42 Direct3D 9Ex runtime](../proposals/m2-9ex.md) closed at [S6](../history/M2-T42-9ex.md#s6-disposition).

[T43 desktop rendering](../proposals/m2-composition.md) closed with [dual-system rendering](../history/M2-T43-composition.md#s4-disposition).

T44 [Aero Glass, GPU performance and recovery](m2-glass.md) closed at S29.
T45 [Single-vCPU execution, clocks and scheduling](m2-single-vp-performance.md)
closed at [S8](../history/M2-T45-single-vp.md#t45-closure).

Keep one VP through combined acceptance. Allocate identifiers at admission.

T46 [WHP nested page fault reduction](m2-whp-nested-faults.md) closed at [S2](../history/M2-T46-nested.md#t46-closure).

T47 closed at [S3](../history/M2-T47-comparison.md#t47-closure). [Single-VP comparison with QEMU and VirtualBox](../history/M2-T47-comparison-proposal.md).

T48 active. [Single-VP performance gaps by return on effort](m2-performance-gaps.md).

1. [NT6 combined acceptance and M1 regression](m2-acceptance.md).
2. [Optional dual vCPU](m2-dual-vcpu.md).
