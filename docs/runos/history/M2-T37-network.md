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

## S2 Driver matrix

Read only, x86. Inspected model sections, qualifiers and package filenames
in local Chinese 95/98/Me setup cabinets, English SP2POEM_EN and GRTMPVOL_EN
I386 sources, Chinese LRMCFRE_CN_DVD Ultimate index 4 and GRMCULFRER_CN_DVD
Ultimate index 5. NT6 evidence is installed-image DriverStore metadata,
not boot.wim. Windows mounted the optical sources read-only. CAB and INF
decompression used Setup APIs. WIM extraction via WIMGAPI failed (161/1314),
so a local archive reader enumerated the mounted install.wim as data.
No driver executed or imported. No claim for other releases including
98 SE, other service packs, SKUs or architectures.

G = generic PCI model match. Q = qualified model only or qualified example.
Dash = no matching entry found in inspected sources. Neither G nor Q proves
PnP ranking, install without prompts, silicon revision or packet transfer.

| Source | PCnet 1022:2000 | RTL 10EC:8139 | Intel 8086:1229 | 8086:1004 | 8086:100E | 10EC:8169 |
| --- | --- | --- | --- | --- | --- | --- |
| 95 | G | - | - | - | - | - |
| 98 | G | - | Q | - | - | - |
| Me | G | G | Q | - | - | - |
| 2000 SP2 | G | G | Q | - | - | - |
| XP SP3 | G | G | Q | Q | - | - |
| Vista RTM | - | G | Q | - | G | Q |
| 7 RTM | - | G | Q | - | G | Q |

- NETAMD PCIpcnet.ndi uses pcntn3.vxd on 95, pcntn4m.sys on 98 and
  pcntn5m.sys on Me/2000. XP NETAMD2 lists pcntpci5.sys. Prove the
  selected PCnet revision, PCI bus and PHY before claiming that profile.
- 98 NETRTF lists 10EC:8129, not 8139. Me through XP NETRTSNT uses
  RTL8139.ndi and rtl8139.sys. NT6 netrtl32 uses RTL8139x.ndi and
  Rtnicxp.sys. Only [S27](M2-T36-vista.md#s27-isolated-ethernet) gives
  installed system evidence here for 2000, XP and Vista including IRQ,
  DMA and local echo. Me and 7 remain candidates.
- The two 82557C subsystem examples SUBSYS_1200103C (HP) and
  SUBSYS_005C1014 (IBM) match across 98 through 7. NET557 has PCIHPTXC
  and PCIIBMFEC on 98 (e100bnt.sys), HPTX and IBMFE on Me/2000
  (e100bnt5.sys), E100B on XP and netefe32 E100B on NT6 (e100b325.sys).
  Revision-only matches on 98 and NT6 differ. An arbitrary 1229 or
  impersonating an OEM board does not establish compatibility.
- XP NETE1000 has qualified 1004 entries including REV_02. The 2000
  file instead identifies qualified 1000. NT6 nete1g32 matches 100E
  and 100F (E1G60I32.sys). NT6 NETRTX32 qualifies 8169 by revision
  or subsystem. A gigabit label gives no universal inbox solution.

### Earlier systems

DOS and Windows 1.x/2.x/3.x can run offline. A DOS packet driver,
ODI or NDIS stack requires separate proof per application. The local
plain 3.1 filename survey found no PCnet or NE2000 package by name.
Windows for Workgroups needs its own audit. No early NT discs verified.
[NT 3.x installation notes](https://www.os2museum.com/wp/installing-windows-nt-3-x-in-virtualbox/)
report no bundled PCnet for 3.1. [Archived KB Q130209](https://jeffpar.github.io/kbarchive/kb/130/Q130209/)
lists AMD and NE2000 setup options for 3.5. Check 3.51 independently.
[IBM NT4 Server notes](https://www.ibm.com/support/pages/node/839016)
identify AMDPCN.SYS on CD for a specific board. These leads do not
prove PCI installation across versions or NT4 Workstation.
[Oracle's virtual NIC guidance](https://docs.oracle.com/en/virtualization/virtualbox/7.1/user/networkingdetails.html)
also distinguishes the XP and Vista Intel models.
