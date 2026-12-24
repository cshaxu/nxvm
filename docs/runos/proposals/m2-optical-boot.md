# M2 transparent optical boot and handoff

Queue after [shared storage controllers](../history/M2-T33-storage.md) and before Vista installation.
Allocate the T at admission. Keep [T31 evidence](../history/M2-T31-optical.md)
and the current [user contract](../README.md#host-optical-drives) distinct
from the following targets.

## Boot contract

T31 observed no PCscsi selection on stock diskless POST. Vista x86 reached
Setup over IDE. NT5 SCSI file reads after disk boot do not prove SCSI boot.
The default ACPI profile must select transport independently of VHD presence,
sector signature or installed OS. Preserve the explicit legacy IDE profile.
Do not expose a second IDE copy or change controllers during Setup or reset.

Keep the host in charge of mounting and physical eject. Discover before POST.
Use stable host device identity across letter changes and check replacements.
Map startup virtual/SCSI DVDs to AMD PCscsi, USB drives to OHCI bulk-only
storage and conventional optical drives to ATAPI. Preserve one owner per
drive, deterministic ordering and documented overflow and hotplug behavior.
No raw disk, arbitrary USB passthrough or guest helper.

## Configurable boot order

Add one optional setting to runos.ini. The example shows the default
when the key is absent. Keep the existing fixed_disk0 and access mode.

```ini
[machine]
boot_sequence=usb,cdrom,fdd,hdd
```

Try device classes from left to right. Each device belongs to one class.

| Token | Boot candidates |
| --- | --- |
| usb | Non-optical USB mass storage exposed by the board |
| cdrom | All optical drives, including ATAPI, AMD PCscsi, USB optical and Windows-mounted ISO media |
| fdd | Attached floppy drives |
| hdd | The configured fixed VHD |

Skip absent devices, empty trays and failed boot attempts. Keep a stable
order within each class and retain individual boot-menu entries. The
order affects boot priority only. It must never hide devices from the
guest, change their transport or assign guest letters. The usb and fdd
positions can be empty. They do not authorize new host disk or floppy
projection. Test their ordering with fixtures until devices are available.

Product parses the preference. Board supplies the actual boot targets.
Firmware translates the ordered targets into SeaBIOS device paths in
the [bootorder file](https://github.com/coreboot/seabios/blob/master/docs/Runtime_config.md)
using the existing fw_cfg interface. Rebuild the order at firmware boot
from the current inventory. Keep the VHD attached throughout. Remove
the 55 AA routing heuristic. Boot priority cannot supply a missing
controller driver, so prove each firmware path independently.

## Candidate S sequence

1. Capture T31 routing, actual firmware capabilities, bus IDs and boot menu
   order using the shared controller inventory. Trace each selected target from reset to first OS read.
   Review firmware provenance and redistribution before changing any image.
2. Enable AMD Am53C974 boot. Evaluate SeaBIOS controller support first,
   then a PCI option ROM if needed. Preserve standard El Torito prompts,
   multiple selectable targets, VHD boot order and the T32 display ROM.
3. Prove OHCI enumeration before POST completes, USB mass storage reads,
   controller reset and driver takeover. UHCI/EHCI strings alone prove
   nothing about OHCI. Verify removal, reinsertion and stale transfer cleanup.
4. Integrate VHD-independent routing once both paths work. Reuse the
   shared controllers and MMC engine. Keep host discovery, board wiring
   and policy in RunOS. Implement boot_sequence and fw_cfg bootorder.
   Test mixed buses, empty trays, capacity and deterministic ordering.
5. Qualify the release and document exact guest and controller limits.
   Update the guide and architecture from evidence. Keep full Vista and
   Windows 7 installation and recovery in their own following tasks.

## Acceptance

Verify omitted and explicit defaults, reordered classes, absent classes,
nonbootable media and multiple DVDs. Check actual firmware selection
against generated paths. Count a USB DVD only once under cdrom.
With an installed VHD in Overlay, verify normal disk boot without a DVD.
Mount a bootable Windows DVD before launch without editing fixed_disk0.
Where the original media prompts, pressing a key must reach Setup with
the VHD visible. Letting the prompt expire must allow disk boot. Verify
hdd before cdrom boots the installed disk with the DVD still readable.
Keep the ISO mounted and the INI unchanged across a Setup reboot on
disposable state. Preserve the original media's own prompts and timeout.

For each bus prove firmware enumeration and selection, El Torito reads,
stock Setup boot and continued access to the same source after native
driver takeover. Record controller, target or port, media identity and a
post-handoff file read. Check DVD-only, blank and installed disk cases,
including reset across the first disk write using approved disposable
state. Never write to the installed baselines. Verify default VHD boot,
NT5 SP2 and XP SP3 Overlay reads, Vista x86 Setup, simultaneous drives,
media change, USB hotplug and safe release. Distinguish actual physical
USB evidence from virtual media. Report any missing driver or hardware
proof explicitly. No silent transport substitution counts as a pass.

Follow [queue scope](../states/QUEUE.md) and the [five-disk rule](../etc/operations/policy/source-policy.md#local-test-disks).
Measure POST to boot selection, Setup source readiness, sustained reads,
idle overhead and hotplug latency. Use existing evidence where applicable.
Block closure on identity changes, missing required handoff, unexplained
regressions or unsafe media access.
