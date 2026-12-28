# runos documentation guide

Develop in the NXVM main worktree on master. RunOS retains its own
M/T/S/P sequence and [product plan](states/QUEUE.md). The original
runnt branch is historical.

## Task Reading Set

Read [Current](states/CURRENT.md), the active brief if present,
[Execution](../rules/EXECUTION.md) and [Contributing](../../CONTRIBUTING.md)
before changes. Use [Documentation](../rules/DOCUMENT.md) for governance,
[Queue](states/QUEUE.md) and [Roadmap](design/ROADMAP.md) for admission,
and [TODO](states/TODO.md) for unplanned debt.

For product work read [Goal](design/GOAL.md), [Architecture](design/ARCHITECTURE.md),
[Code quality and layout](design/CODING.md), [UI](design/UI.md), [shared architecture](../rules/ARCHITECTURE.md)
and [coding rules](../rules/CODING.md). Read the [source policy](etc/operations/policy/source-policy.md)
before research, media or imports. Follow the [five-disk execution rule](etc/operations/policy/source-policy.md#local-test-disks) for every test round.

Read the [eight review gates](../rules/CODING.md#eight-review-gates),
[verification tiers](../rules/EXECUTION.md#verification-tiers) and
[performance plan](design/PERFORMANCE.md) for task acceptance. Review
[hardware research](etc/hardware.md), [shared dependencies](etc/components.md)
and the [reuse proposal](proposals/shared-reuse.md) before selecting a Board.

## Product records

[App checks](#app-checks) · [Supporting records](etc/README.md) ·
[Proposals](proposals/README.md) · [History](history/README.md)

[M1 acceptance and limits](history/M1-T29-acceptance.md) cover DOS, Windows 2000 SP2 and XP SP3.

## Preview delivery

Every implementation round publishes a directly runnable x64 WHP preview
at [assets/runos/runos.exe](../../assets/runos/runos.exe) with the current
[manual steps](#app-checks). Verify the deployed binary,
identity, architecture, dependencies, functionality and SHA-256 before
acceptance. Track replacements in Git. Record the unchanged verified hash
if inputs are unchanged. Never substitute a test harness. This preview
is separate from the 17 formal artifacts. Keep the task audit at T closure.

## Isolated Ethernet

The ACPI profile defaults to one Intel 82557C compatible PCI adapter
(IBM 10/100 EtherJet PCI Adapter). Allow
Windows to finish device installation. In a guest command prompt use
`ipconfig` and `ping 10.0.2.2`. Expect 10.0.2.15/24 and echo replies.
There is no default gateway, DNS, LAN bridge or Internet access.
The isolated DHCP peer asks clients identifying as `MSFT 5.0` and
requesting option 43 to disable NetBIOS over TCP/IP on this link.
There are no other hosts to register names with. This setting affects
legacy name discovery on the isolated interface only.
An Overlay discards first-time driver installation at exit.

## Optional outbound IPv4

In [machine] select network=none to omit the adapter, network=isolated
(the ACPI default) or network=nat to use the Windows host route. Without
ACPI only omission is supported. NAT requires a local x64 host module.
Use a trusted MSYS2 mingw64 libslirp 4.9.3 installation and x64 GCC.
From repository root, with SLIRP_ROOT pointing at the mingw64 prefix, run

```cmd
cmake -DSLIRP_ROOT=%SLIRP_ROOT% -P tools/runos/network.cmake
```

This stages the optional DLL and local dependencies in assets/runos/network.
Keep those files together beside the preview. A missing module fails startup.
No guest driver package or inbound forwarding rule is installed. Outbound
traffic can reach LAN destinations. Keep untrusted guests isolated.

For explicit IPv4 source binding use network=nat:A or network=nat:A,B
where A and B are distinct local IPv4 addresses. Choose at startup.
Guest addresses use 10.0.2.0/24 and 10.0.3.0/24, gateway .2, DNS .3.
The guest chooses its default route. Address binding does not replicate
host radios, private tunnels or Ethernet broadcasts. Restart after a host
address change. Keep Windows 2000 offline outside controlled tests.

## Host optical drives

Only use trusted media. The guest can automatically run software from any
host optical drive, including a DVD mounted after startup. No ISO path
is needed. Select the controller before starting RunOS. Guest Windows assigns its own letters.

* Configure [machine] scsi_controller explicitly in every INI. Use
  pcscsi for Windows 2000 SP2 and XP SP3, lsi for Vista and Windows 7
  x86 Setup. Neither disk contents nor filenames choose the hardware.
  Startup requires runos.ini with an explicit SCSI controller.
* With ACPI, up to seven Windows virtual/SCSI DVDs use the selected
  controller. Other non-USB drives and SCSI overflow use two secondary
  ATAPI positions. OHCI handles USB drives and remaining overflow
  on eight ports. Without ACPI only two startup ATAPI positions exist.
* Optical changes are sampled every 500 ms of active guest time.
  A fixed target retains its position across media removal. A new
  device without a reserved slot appears via USB until the next launch.
  Changes shorter than a scan may coalesce. Guest PnP takes additional
  time. An emulated DVD-ROM exposes data sectors, not vendor commands.
  Host-mounted images do not prove physical USB hardware compatibility.
* The host owns mounting. Guest eject is local. No CD-ROM letter C,
  raw host hard disk, arbitrary USB device or writable optical target.

For DVD-only boot use an empty fixed_disk0 value. The optional default
boot_sequence=usb,cdrom,fdd,hdd ranks non-optical USB, all optical
devices, floppy and fixed disk respectively. Supply all four names
exactly once. The first and third classes are currently empty. SeaBIOS
retains the original media prompt. Press a key to boot Windows Setup
or let it expire. Put hdd first to prefer an installed system.
The read-only target supports single data tracks, 2048-byte blocks,
PIO and bus-master DMA, up to 1 MiB per read command. No audio tracks,
writing or physical tray control. Under [machine], memory_mib accepts 1024, 2048 (default) or 4096.
In the same section vram_mib accepts whole MiB from 16 to 256 inclusive
(default 256). Only the PCI reservation rounds up to a power of two.
The 4096 profile exposes 3584 MiB below the PCI hole, less firmware reservations.
Use 2048 for [NT 6.x reference tests](design/PERFORMANCE.md#nt-6x-memory-profiles).
The selection is independent of the disk name and controller. For the diskless
POST and floating IDE bus regression use a host with no optical drives.

## App checks

Run [runos.exe](../../assets/runos/runos.exe) directly on Windows x64 with WHP.
No arguments. The local preview includes two pinned firmware files.
On a new checkout run this from the repository root once before launching or testing:

```cmd
cmake -P tools/runos/firmware.cmake
```

The helper stages verified, unchanged [Debian SeaBIOS](https://packages.debian.org/trixie/all/seabios/download)
files beside the preview. The RunOS build stages the pair in its own output directory. Never commit or substitute ROMs.
See [firmware provenance](history/M0-T5-firmware-and-vga.md).

Create runos.ini beside the executable. Leave fixed_disk0 empty to boot
without a disk. For the [local samples](etc/operations/policy/source-policy.md#local-test-disks), bind assets/runos/media to the local five-disk directory with mklink /J. Select one of the five required filenames. Choose a detached fixed
VHD using an unquoted UTF-8 path, absolute or relative to runos.exe.

```ini
[machine]
scsi_controller=pcscsi
boot_sequence=usb,cdrom,fdd,hdd

[media]
fixed_disk0=media\win2k_installed.vhd
fixed_disk0_mode=overlay
```

Switch between dos.vhd, win2k_installed.vhd and winxp_installed.vhd
by changing only fixed_disk0. All three use the same board with ACPI,
cascaded PIC, local and I/O APIC and a drive-less SMC floppy controller
(IRQ6 and DMA2). The guest chooses its interrupt path. RunOS requires
native local APIC support and never guesses the OS from the filename.

The optional acpi=off setting in the [machine]
section disables ACPI tables and power management only. It does not
remove APIC or change the floppy controller. The installed XP guest
requires ACPI. Keep the default when changing disks.

- **overlay** opens the base read-only. Writes use private memory, survive
  guest resets and disappear on exit. There is no merge or sidecar file.
- **direct** opens the file exclusively and writes guest sectors to the VHD.
  Use only for authorized persistent changes on an installed disk.
  This is the default when the mode key is omitted in an existing INI.

Primary IDE exposes the same payload in both modes. PIO remains available.
PCI bus-master transfers require guest driver support. Pause to check actual
DMA bus bytes and fault count. A controller listing alone cannot confirm DMA.
Quit before
mounting the disk in Windows.

In a Windows console, type directly into the guest. On DOS 5.00 press Enter
at the date and time prompts. At C> try **ver**, **cls** and **dir**.
In Overlay try **echo runos64>runos.txt** and **type runos.txt**.
Without a disk or bootable optical media expect No bootable device.

Use **Ctrl+Alt+F** in Window to toggle fullscreen.
To start in fullscreen, add the following section to runos.ini.

```ini
[display]
initial_full_screen=1
```

Omit the setting or use 0 for Console startup. The ordinary window may
appear briefly before fullscreen. Ctrl+Alt+F still toggles fullscreen.

Console shows guest text and its cursor. With Window selected, Console returns to the monitor. With Console selected, graphics open Window and show status in Console. Guest APM or ACPI S5 power off closes RunOS automatically.
Click Window **X** to press the virtual ACPI power button. Windows can
ask to save work or ignore the button. Without an enabled button
(for example DOS), X pauses. Use Ctrl+Alt+P for manual control.
Use **Ctrl+Alt+I** to switch between Console and Window in text mode and **Ctrl+Alt+D** to send
Ctrl+Alt+Delete to the guest (this may restart DOS). **Ctrl+Alt+M** releases
Window mouse capture. **Ctrl+Alt+T** sends Alt+Tab to the guest.
Press **Ctrl+Alt+P** to pause and return to the monitor. Enter **r** to resume,
**b** to reset or **q** to quit. Guest seconds per active host second and
process CPU usage (one logical processor as 100%) do not measure instructions
per second.

Redirected streams retain the integration protocol only. Frame dumps have
a [VGA] prefix. A blank line sends Enter, **:ver** sends a guest line and
**p**, **r**, **b**, **q** control the machine. Do not use these prefixes
in the interactive console.

From the repository root on Windows x64 with MinGW GCC, NASM and Node.js for the interaction test, run

```cmd
tools\test.cmd app runos
```

For the documentation check alone use
`cmake -P tools/runos/check.cmake`. No compiler or guest media is needed.

For T2 qualification only, run build/.ninja/gcc-x64-release/test/app-runos/runos-control-check.exe --qualify in isolation. Routine tests use one functional pair.

### Owner-media checks

Stage a preview beside firmware and dos.vhd selected in Overlay in
its private INI. Run runos-native-check.exe with the absolute preview path.
It reads the Windows console after ver, scrolling and cls, checks Window
pixels, checks capture release by CAM and focus loss, types Ver across a Shift focus reset in Window, verifies each painted letter and the restored Console line, executes the command, requests a DOS reboot via Ctrl+Alt+D,
pauses and exits.

The DOS storage and COM tests use the verified payload of dos.vhd.
Their working fixtures are removed at exit. Never pass an external
image. For Windows 2000 setup select win2k_setup.vhd in Overlay and
enter cd \\EWIN2K\\I386 then winnt without switches.

### Windows XP Professional SP3 VL installation

Use only the [approved source](proposals/m1-xp.md). Select winxp_setup.vhd
with Overlay and default hardware. Keep it detached from the host.
At the DOS prompt enter the following commands separately.

```cmd
cd \XP\I386
winnt
```

Use no installation switches, even if a DOS banner suggests one.
Confirm the source interactively. Preserve the source partition on
every boot. Leave existing installed samples and the other guest's
firmware profile unchanged. Use winxp_installed.vhd for desktop trials.

For VGA graphics, run Node on test/app-runos/integration/product/graphics.cjs from a scratch directory with the preview EXE and runos-native-check.exe paths. NASM creates a COM fixture on a disposable clone. The guest checks AUX motion and left press and release. The native test checks red, green and blue bands in the Window and returns to DOS with Space. No host pointer injection or installed mouse driver is required.

For pre-NT qualification run Node on test/app-runos/integration/product/qualify.cjs from a scratch directory with the preview EXE only. The COM checks arithmetic, memory, I/O progress and disk data before entering a keyboard loop and masked halt. The controller pauses, resets and verifies the file size.

### Windows 2000 Professional SP2 OEM preview

The current local ACPI samples already have RunVBE installed. Put it beside runos.exe and the two pinned
firmware files. In the adjacent runos.ini use

```ini
[machine]
scsi_controller=pcscsi
boot_sequence=usb,cdrom,fdd,hdd

[media]
fixed_disk0=win2k_installed.vhd
fixed_disk0_mode=overlay
```

Launch without arguments. Use Ctrl+Alt+I for Window, then watch the
Windows 2000 startup logo and progress bar. The installed default uses
/fastdetect with zero menu timeout. The isolated local sample signs in
automatically as Administrator with a blank password. Keep it offline.
Ctrl+Alt+P pauses. Resume from the monitor with r and Enter.
The [previous Standard PC sample](history/M1-T23-xp.md#s16-installed-disk-maintenance) used APM. Current Windows 2000 and XP samples report ACPI S5 after Shut down. See the
[desktop evidence](history/M1-T8-sp2.md) for the original installation.
No Windows disk, installation source or credentials ship with the preview.

### Guest display packages

Use CMD from the repository root with Node, CMake and the 32-bit
MinGW-w64 DDK toolchain available. Stop on any error or if the
workspace check prints no path. Keep the same shell for the selected
package below.

```cmd
set "NXVM_REPO=%CD%"
set "NXVM_TEMP="
for /f "delims=" %D in ('node tools\shared\temp.js') do set "NXVM_TEMP=%D"
if defined NXVM_TEMP echo %NXVM_TEMP%
```

After confirming the configured root, prepare its working directory.

```cmd
set "TEMP=%NXVM_TEMP%/current/runos"
set "TMP=%TEMP%"
set "TMPDIR=%TEMP%"
if not exist "%TEMP%" mkdir "%TEMP%"
cd /d "%TEMP%"
```

### WDDM basic display for Vista and Windows 7 x86

Use the x86 MSVC build tools and WDK 7.1. Set `WDK_INCLUDE` to the
header directory and `WDK_LIB` to the x86 library directory for the
selected OS, including the matching displib.lib. Choose `vista` for
Vista x86 (including SP2) or `win7` for Windows 7 SP1.

```cmd
set "RUNOS_NT=win7"
cmake -DRUNOS_NT=%RUNOS_NT% "-DWDK_INCLUDE=%WDK_INCLUDE%" "-DWDK_LIB=%WDK_LIB%" -P "%NXVM_REPO%\tools\runos\runwdm.cmake"
```

With RunOS stopped, place `runwdm\%RUNOS_NT%\runvbe.img` beside the
matching preview in the temporary workspace. Both packages use this
same attachment name. Mount only one at a time. Use `scsi_controller=lsi`
and `fixed_disk0_mode=overlay` for the trial.

Inside the guest, open Device Manager and select the display adapter.
Choose Update Driver Software, Browse my computer, Let me pick, Have Disk
and `A:\runwdm.inf`. Select **RunVBE WDDM development adapter**.
Install this unsigned driver only in the intended x86 virtual machine.
Restart the guest without closing RunOS. Check the adapter status and
confirm `sc query runwdm` reports RUNNING. For an upgrade, keep the
driver image attached through the restart. Use the following commands
inside the guest. Require both comparisons to report identical files.

```cmd
fc /b A:\runumd.dll %windir%\System32\runumd.dll
fc /b A:\runwdm.sys %windir%\System32\drivers\runwdm.sys
```

A successful install dialog alone cannot identify the active build.
When distributing changed driver binaries, increase the INF DriverVer
revision. Both PE versions are generated from it.

For adaptive resizing, stop
any earlier RunGuest instance by running its existing copy again, then
start `A:\runguest.exe`. Check the actual desktop dimensions after
maximizing and restoring the window. This [basic display package](proposals/m2-wddm.md)
alone does not establish acceleration. The [9Ex probe](history/M2-T42-9ex.md#s5-disposition) accepts /hal for device creation and /reset for 1:1 drawing and recovery. Its default mode additionally requires visible Glass.

For a reproducible desktop check, add `-DRUNOS_VERIFY_ADDON=ON` to the
build above. This also builds a separate `glass.img` in the same output
directory. Use an installed WDDM guest with the matching RunOS preview.
With RunOS stopped, stage only this test image under the attachment
name `runvbe.img` beside the temporary preview. Leave the generated
driver package intact. Boot in Overlay and open a guest command prompt.

```cmd
A:\glass.exe
A:\glass.exe /recover
```

On Win7 SP1 x86 select the Windows Aero theme for initial setup.
For persistence testing start from a cold boot without reselecting it.
Expect the RunUMD hardware adapter, matching draw and blend pixels,
composition enabled, opaque zero, visible one and exit zero. Recovery
must observe composition off and on before repeating the desktop check.
Keep the matching host submission and completion evidence. A successful
windowed draw alone does not prove desktop composition. Win7 passed
the [S3 desktop checks](history/M2-T43-composition.md#s3-desktop-hardware-and-blend-gate).
Vista SP2 still fails composition. Keep its Basic fallback.

To revert the trial, shut down the guest, exit RunOS and remove the
image. Overlay discards the guest changes on process exit. For an
installed driver, use Device Manager's Roll Back Driver when available
or reinstall the previous display package and its matching helper.

### Optional RunVBE for Windows 2000 and XP

Fresh Setup uses VGA. VBE-aware clients can request linear modes.
NT5 does not automatically install RunVBE. Both maintained local samples already use RunVBE and need no floppy. Keep the same PCI card and choose
winxp_installed.vhd or win2k_installed.vhd in the example above.
Build the optional disk from the [guest package workspace](#guest-display-packages).

```cmd
cmake -P "%NXVM_REPO%\tools\runos\runvbe.cmake"
```

With RunOS stopped, put `runvbe\runvbe.img` beside runos.exe in the temporary workspace.
This adds a read-only A: on the next launch. Use Overlay for a trial.
In the guest Device Manager select the VGA controller, Driver, Update Driver.
Select the driver manually, Have Disk, A:\runvbe.inf, RunVBE Display Adapter. The unsigned x86 miniport is only for this virtual machine.
Never install it on the host. Restart Windows inside the same process.
When upgrading, stop the previous RunGuest by running it again before
replacing the Startup copy. Clear its read-only file attribute if set.
Use the matching driver and helper together. The service and viewport
channel names changed in T26 S6. For optional resizing copy A:\runguest.exe to the current user's Startup
folder and run it once, or sign in again. Both local installed samples
already include it. Run it again to stop listening. Remove it from
Startup to disable automatic launch.

RunOS windows use Adaptive from creation. Resize and release or maximize.
With RunGuest running the desktop follows the settled client size at 32 bpp
within 640x480 to 1920x1080. Notifications are interrupt driven. No mode
preference is saved. Without RunGuest the guest keeps its own resolution.
No 3D acceleration or video overlay is implied.

For the optional USB serial function, run A:\\runcom.exe inside Windows
as administrator with the device present. Accept the normal PnP prompts
if appropriate. This binds Microsoft's inbox usbser driver. Windows may
prompt for each new device. The package requests the host COM number
only if free and keeps existing assignments. Check the actual number
with mode. Only active USB usbser ports COM1 through COM255 are eligible
at startup, in numeric order up to the available OHCI slots. The device
emulates line settings, not host data transfer or live host hot-plug.

Shut down and remove runvbe.img. For a trial on a stock disk, exiting discards the Overlay installation
and the next cold boot returns to the prior driver. Removing the floppy
alone would not uninstall a driver saved to writable storage.
Use the 5.1 kit for PCI 5255:0004. See [S8](history/M1-T25-native.md#s8-standard-display).
