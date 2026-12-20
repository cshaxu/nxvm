# Source and media policy

Before using external material, establish provenance, intended use and
applicable permissions. Record source, version, license and any adaptation.
Keep comparison checkouts independent. Use owner-provided Windows media
locally. Exclude installation files, keys, disk images and private machine
state from Git. Identify test media by edition and digest where available.

## Local test disks

Keep all project VHDs in assets/runos, including transient fixtures.
Keep dos.vhd, at most two Windows 2000 disks (setup.vhd and installed.vhd)
and at most two XP disks. Prefer one 4 GiB XP disk. Do not take backups.
Keep the disks and runos.ini ignored. Use Overlay normally, Direct only on
private working media. Reserve peak space before writing and keep the host
volume above 250 GiB free. Remove spent fixtures and follow [round cleanup](../../../../rules/EXECUTION.md#build-tree-hygiene).

RunOS T12 S5 uses the installed disk directly in Overlay for the SP2
login check. Keep fixed_disk0_mode=overlay when switching fixed_disk0
between dos.vhd, setup.vhd and installed.vhd for manual trials. Changes
vanish on exit. RUNOS_SP2_VHD may point to identical bytes elsewhere.
The [installed digest](../../../history/M1-T12-ide.md#s5-p3-acceptance)
is checked before and after execution. Do not use the retired T8 path.
