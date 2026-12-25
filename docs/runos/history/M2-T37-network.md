# M2 T37 Network adapter productization

## S1 Zero adapters

P1 7179b15551. Owner requested a no-NIC option, inbox matrix and design
before implementation. Private Windows x64 diagnostic from the current
release graph replaced only the RunOS session object to omit registration
of the PCI NIC. The ACPI tables, IRQ routing, SCSI, USB and installed
drivers remained unchanged. Existing Vista Ultimate RTM x86 image in
Overlay, visible desktop. No change to guest services or clock.

From process launch taskbar 15.979 s, Ctrl+Esc panel 16.594 s (left
list still filling, not full paint), X 60.054 s, clean exit 72.904 s.
Shutdown 12.851 s, process CPU during shutdown 3.875 s. A boot without
the adapter works. It does not establish fresh installation behavior.
The [T36 service trace](M2-T36-vista.md#s27-isolated-ethernet) observed
21.615 s without usable binding and 5.647 s after binding at a similar
X trigger. Different software, disk and loads rule out a paired speedup
claim. Previous Workstation start overlapped the shutdown window. No
per-service probe this time, so do not assign all 12.851 s to it.
Unplugging a cable would still expose PnP and driver costs. A disconnected
NIC is not equivalent to zero devices. No IP lease is required to boot.
Keep zero devices possible but do not remove the working isolated default
on this evidence. Verify a clean profile and device removal separately.
No production delta, no preview refresh, no guest helper added.
