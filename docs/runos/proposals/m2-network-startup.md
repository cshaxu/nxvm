# M2 T38 network startup

Owner selects [installed Windows cold boot](../design/PERFORMANCE.md#installed-windows-cold-boot-and-shutdown).
Use one Intel NIC, outbound NAT, no host DVD, current installed Overlay
guests, normal animation, Start and X. The [dual vCPU candidate](m2-dual-vcpu.md) follows this work before Windows 7.
Challenge 10/7/10 s for 2000/XP/Vista. Preserve networking and exit.
Mounted media penalties are accepted outside the baseline.

1. S1 attribute device initialization, register activity, service cost,
   wire events and Start using private diagnostics and existing timings.
2. S2 partition EEPROM and PHY execution, then check DHCP, ARP, NetBIOS, DNS and route readiness against traces.
3. S3 isolate NT5 driver and login waits. Change only proved host costs.
4. S4 isolate Vista service dependencies and preserve fast shutdown.
5. S5 review remaining execution costs and qualify cumulative changes.

Attribute intervals separately from CPU time. No summing overlapping
intervals, driver swaps, time distortion, deferred enumeration, disabling
services or removal of the NIC for a score. Keep the selected guest and
host configuration. Reject claims based on a single timing difference.
Use Windows RunOS delivery for implementation and preserve Shared scope
rules. No changes to unrelated Apps or frozen trees.

S6 reopens the S5 decision. Measure elapsed partitions and overlapping
guest activity on the current three disks. Optimize demonstrated causes
and qualify the complete candidate once. Use existing history only for
comparison. Keep unresolved causes open.

[S8 closure](../history/M2-T38-startup.md#s8-final-disposition) supersedes the candidate S sequence below. The owner accepts the remaining gaps for handoff.

Owner extension during S6. Target ten seconds to a visibly responding
Start menu for each guest and stretch five. Retain the XP seven-second
reference. Run parallel analysis but serialize all guest timings.
Candidate S7 covers the Windows 2000 enumeration and notification path,
S8 Vista foreground and panel activation, S9 common execution costs and
XP retention, S10 a single cumulative qualification. Each needs its own
evidence before credit. No early completion based on the fastest sample.

S6 host inventory extension. Mirror supported present ports on their
actual bus at startup. Omit absent legacy devices. Model USB CDC ACM
on OHCI with the host COM number as stable identity. Check guest port
assignment independently in Overlay. No physical serial I/O.

S7 combines the two guest investigations at owner request. Parallel
read-only analysis, serial guest measurement. Revisit S8 scope from
the findings. Keep XP image tuning separate from fresh-install results.

### USB serial acceptance scope

COM numbers in examples are not an allowlist. For the current one-byte
identity, exercise every COM1 through COM255 in discovery and descriptor
tests. Cover zero, one, nonconsecutive and reordered ports, duplicates,
an ISA and USB COM1 collision, the OHCI slot limit and overflow. Include
COM1 with COM4 and transitions between hosts. Do not substitute ISA ports
for USB. Report unsupported services, invalid names and capacity limits.

Verify guest PnP binding, device status and actual Ports assignment
separately from USB serial identity. Exercise fresh and already configured
guests, removal, reattachment, number changes and a busy guest number.
Never displace another guest device. Check that adding a matching device
after one driver package installation requires no repeated manual setup.
Report any wizard or mismatch. Startup discovery does not establish
live hot-plug support or physical data transfer. Keep those claims
separate. This is a verification plan, not a record of passing cases.
