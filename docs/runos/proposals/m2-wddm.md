# NT6 WDDM display and recovery

T41 follows [single-VP qualification](../history/M2-T40-performance.md#t40-closure).
Target Vista Ultimate RTM and Windows 7 Ultimate SP1 x86. Preserve one
PCI adapter, VGA, VBE, RunVBE and settled resize. Establish real driver
and presentation requirements before implementation. Verify mode changes,
DWM transitions, fallback and reset on both guests. Preserve the
[offline Setup gates](../etc/display-firmware.md#vista-and-windows-7).
