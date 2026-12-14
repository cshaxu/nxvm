# Candidate packages

Ordered for review. No numeric task is allocated.

1. **Machine integration**. Reconcile the [shared review](../etc/components.md)
   with the current upstream binding. Prove one hardware executor, bounded
   stop and wake, one clock owner and a link free of software CPU and FPU.
2. **Firmware and board**. Qualify the SeaBIOS build, ROM layout, CMOS,
   PS/2, PIC, timer and VGA path through POST without optional drives.
3. **Fixed VHD**. Prove a bounded disk view, exclusive access and PIO
   persistence on disposable images. Container tests can proceed independently.
4. **Guest boot**. Verify the DOS and Windows 2000 checkpoints in order.
   Measure cold boot, busy computation, idle wake, I/O and presentation.
5. **Host devices**. After isolated boot, evaluate host-backed removable
   devices, Setup and filesystem projection separately.
