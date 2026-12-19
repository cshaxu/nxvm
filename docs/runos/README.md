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
before research, media or imports.

Read the [seven review gates](../rules/CODING.md#seven-review-gates),
[verification tiers](../rules/EXECUTION.md#verification-tiers) and
[performance plan](design/PERFORMANCE.md) for task acceptance. Review
[hardware research](etc/hardware.md), [shared dependencies](etc/components.md)
and the [reuse proposal](proposals/shared-reuse.md) before selecting a Board.

## Product records

[App checks](#app-checks) · [Supporting records](etc/README.md) ·
[Proposals](proposals/README.md) · [History](history/README.md)

## Preview delivery

Every implementation round publishes a directly runnable x64 WHP preview
at [assets/runos/runos.exe](../../assets/runos/runos.exe) with the current
[manual steps](#app-checks). Verify the deployed binary,
identity, architecture, dependencies, functionality and SHA-256 before
acceptance. Track replacements in Git. Record the unchanged verified hash
if inputs are unchanged. Never substitute a test harness. This preview
is separate from the 19 formal artifacts. Keep the task audit at T closure.

## App checks

Run [runos.exe](../../assets/runos/runos.exe) directly on Windows x64 with WHP.
No arguments. The local preview includes two pinned firmware files.
On a new checkout run this from the repository root once before launching or testing:

```cmd
cmake -P tools/runos/firmware.cmake
```

The helper stages verified, unchanged [Debian SeaBIOS](https://packages.debian.org/trixie/all/seabios/download)
files beside the preview and default build. Never commit or substitute ROMs.
See [firmware provenance](history/M0-T5-firmware-and-vga.md).

Edit or create runos.ini beside the executable. An empty
fixed_disk0 or missing INI boots without a disk. For the [local samples](etc/operations/policy/source-policy.md#local-test-disks), select dos.vhd, setup.vhd or installed.vhd. Choose a detached fixed
VHD using an unquoted UTF-8 path, absolute or relative to runos.exe.

```ini
[media]
fixed_disk0=installed.vhd
fixed_disk0_mode=overlay
```

The default machine uses the legacy PIC. To test the single-processor
ACPI profile, append a separate section to the same file.

```ini
[machine]
acpi=on
```

Use `acpi=off` or omit the section for the original configuration.
Keep the firmware profile used at installation for subsequent boots.
The ACPI profile requires native local APIC support. No automatic fallback.

- **overlay** opens the base read-only. Writes use private memory, survive
  guest resets and disappear on exit. There is no merge or sidecar file.
- **direct** opens the file exclusively and writes guest sectors to the VHD.
  Use a disposable copy in this mode to keep an installation across launches.
  This is the default when the mode key is omitted in an existing INI.

Primary IDE exposes the same payload in both modes. PIO remains available.
PCI bus-master transfers require guest driver support. Pause to check actual
DMA bus bytes and fault count. A controller listing alone cannot confirm DMA.
Quit before
mounting the disk in Windows.

In a Windows console, type directly into the guest. On DOS 5.00 press Enter
at the date and time prompts. At C> try **ver**, **cls** and **dir**.
On a disposable disk try **echo runos64>runos.txt** and **type runos.txt**.
Without a disk expect No bootable device.

Use **Ctrl+Alt+F** to switch between Console and Window in 80x25 text mode and **Ctrl+Alt+D** to send
Ctrl+Alt+Delete to the guest (this may restart DOS). **Ctrl+Alt+M** releases
Window mouse capture and has no effect in Console.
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
cmake -S . -B build/.ninja/runos -G Ninja -DCMAKE_BUILD_TYPE=Release -DREPOSITORY_BUILD_RUNOS=ON -DREPOSITORY_BUILD_WHP=ON -DREPOSITORY_BUILD_NXVM=OFF -DREPOSITORY_BUILD_MYNES=OFF -DREPOSITORY_BUILD_MYRAIDENII=OFF
cmake --build build/.ninja/runos --target runos runos-scanout-check runos-soft-check runos-cleanup-check runos-service-check runos-control-check runos-probe-check runos-resources-check runos-monitor-check runos-memory-check runos-vhd-check runos-native-check runos-mount-check
ctest --test-dir build/.ninja/runos -R runos --no-tests=error --output-on-failure
```

For the documentation check alone use
`cmake -P tools/runos/check.cmake`. No compiler or guest media is needed.

For T2 qualification only, run build/.ninja/runos/test/app-runos/runos-control-check.exe --qualify in isolation. Routine tests use one functional pair.

### Owner-media checks

Stage a preview beside firmware and a disposable DOS 5.00 VHD selected in
its private INI. Run runos-native-check.exe with the absolute preview path.
It reads the Windows console after ver, scrolling and cls, checks Window
pixels, checks capture release by CAM and focus loss, types Ver across a Shift focus reset in Window, verifies each painted letter and the restored Console line, executes the command, requests a DOS reboot via Ctrl+Alt+D,
pauses and exits.
 From a scratch build
directory run Node on test/app-runos/integration/storage/dos.cjs with the absolute
preview EXE and the qualified MS-DOS 5.00 raw image as arguments. This test
creates its own clone and prints the path. It sets a nonzero MBR disk
signature on that clone before boot so Windows can identify the volume
without modifying a read-only disk. The source image stays unchanged. After it exits run the helper
runos-mount-check.exe with that absolute VHD path from an elevated CMD.
It attaches read-only without a drive letter, checks RUNOS.TXT and detaches.
The product itself uses no arguments and never mounts a disk in Windows.

For the local MS-DOS 6.22 installation clone select direct and wait for the prompt, then enter
**cd ewin2k**, **cd i386**, **winnt** on separate lines. Press Enter to
confirm the displayed source directory only on a disposable disk. Setup
changes guest files. Keep the original source and a clean clone offline.
The local setup.vhd starts DOS 6.22. The ntsetup.vhd checkpoint starts
Windows text setup from disk. Copy it before use and set fixed_disk0 to
the copy. It currently stalls while starting Windows 2000.

For VGA graphics, run Node on test/app-runos/integration/product/graphics.cjs from a scratch directory with the preview EXE, qualified DOS 5 raw image and runos-native-check.exe paths. NASM creates a COM fixture on a disposable clone. The guest checks AUX motion and left press and release. The native test checks red, green and blue bands in the Window and returns to DOS with Space. No host pointer injection or installed mouse driver is required.

For pre-NT qualification run Node on test/app-runos/integration/product/qualify.cjs from a scratch directory with the preview EXE and the same DOS 5 raw image. Use a new clone per sample. The COM checks arithmetic, memory, I/O progress and disk data before entering a keyboard loop and masked halt. The controller pauses, resets and verifies the file size. Keep the printed clone directory for investigation.

### Windows 2000 Professional SP2 OEM preview

For the preinstalled desktop, use the installed fixed VHD from the
Standard PC installation. Put it beside runos.exe and the two pinned
firmware files. In the adjacent runos.ini use

```ini
[media]
fixed_disk0=installed.vhd
fixed_disk0_mode=overlay
```

Launch without arguments. Use Ctrl+Alt+F for Window, then Enter at
Microsoft Windows 2000 Professional or let the menu expire. The tested
entry uses /fastdetect /NOGUIBOOT. A blank interval precedes graphics.
Preparing network connections took about three minutes even without
a configured NIC. Sign in with the local account set during Setup.
Ctrl+Alt+P pauses. Resume from the monitor with r and Enter.
Use Shut down and wait for the safe power-off page before quitting
through the monitor with q and Enter. Only use direct on a disposable
writable copy when changes must survive process exit.

For the earlier text-mode checkpoint, point the INI at a separate copy
of the completed DOS file-copy disk. Select Windows 2000
Installation/Upgrade. At the F6 storage prompt press **F5** and choose
**Standard PC**. Automatic HAL selection remains unresolved. See the
[desktop evidence](history/M1-T8-sp2.md) for limitations.
No Windows disk, installation source or credentials ship with the preview.
