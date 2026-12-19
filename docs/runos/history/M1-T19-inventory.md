# T19 media inventory and transfer

[Original scope](M1-T19-inventory-proposal.md). The admission record was in Current.
This archive reconciles it at closure.

### S1 media prerequisite

6530bbd76 admitted this packet. Source qualification is **blocked**.
The local owner media inventory under the owner media root found only SP2POEM_EN
as Windows NT installation ISO. No XP setup tree, WIN51 tag or XP
image identified. Require owner Windows XP x86 ISO or complete original
installation directory. Record digest, edition, SP, boot prerequisites,
driver scope and license decisions on receipt. No host installer.

Read only: all three local samples are fixed VHD. The setup FAT16
partition starts at LBA 63 and spans 4124673 sectors with 32 KiB
clusters. Both FAT copies agree. 48019 free clusters provide
1573486592 bytes. IO.SYS, MSDOS.SYS, COMMAND.COM, HIMEM.SYS and
SMARTDRV.EXE are present. AUTOEXEC starts SmartDrive and points to
EWIN2K. The installed sample contains WINNT, NTLDR and RUNVID.
Neither substitutes for the XP source.

Plan one private fixed VHD outside assets with an active bootable
FAT16 source volume and separate free space for the XP partition.
Size the source, temporary files and destination from the actual media.
Test DOS source access, staging space, NT boot files, drive letters and
source survival after each reboot. Never format the source partition.
Use durable writes only on that disposable disk for independent cold
boots. Preserve all three accepted samples. No test copy created yet.

No implementation or release input changed. T18 S4 798c3db3e remains
the verified manual preview. No additional build, test or release.

## Closure audit

After f6fb5f4e6 and Td S6 ddeff5358 the owner closed S1 and T19
at the read-only inventory boundary. Transfer every unfulfilled goal to
[Windows XP](../proposals/m1-xp.md) after [three prerequisites](../proposals/m1-pre-xp.md).
This includes original media identity, licensing, layout validation,
all Setup stages, drivers, APIC and power, DMA and LBA48, cold persistence
and performance handoff. No XP acceptance, license or HAL claim.

Reviewed seven gates. No new runtime checks, dependencies, duplicate
implementations, branches or test code. The single inventory covers both
FAT copies. No performance inference or additional execution from docs.
Four product governance checks, RunOS check and diff review apply.
No preview change, generated disks or new assets. Retire coordinator
scratch after delivery. M1 remains open.
