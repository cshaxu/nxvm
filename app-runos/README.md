# runos

[Product guide](../docs/runos/README.md) · [Design](../docs/runos/design/ARCHITECTURE.md)

Run [runos.exe](../assets/runos/runos.exe) directly on Windows x64 with WHP.
No arguments. The local preview includes two pinned firmware files.
On a new checkout run this from the repository root once before launching or testing:

```cmd
cmake -P app-runos/tools/firmware.cmake
```

The helper stages verified, unchanged [Debian SeaBIOS](https://packages.debian.org/trixie/all/seabios/download)
files beside the preview and default build. Never commit or substitute ROMs.
See [firmware provenance](../docs/runos/history/M0-T5-firmware-and-vga.md).

Copy runos.example.ini to adjacent runos.ini if needed. In runos.ini leave [media] fixed_disk0= empty for diskless startup,
or supply the unquoted UTF-8 path of a detached, disposable writable fixed VHD
(relative to runos.exe or absolute). Only this setting is supported. Primary IDE PIO exposes
all payload sectors to the guest for **direct writes**. Never select an original
image. Use a disposable copy. Verify the reported sector count and wait for
Booting from Hard Disk. Quit before mounting the disk in Windows.

On the local DOS 5.00 preview press Enter at each of the date and time
prompts. Wait for C>. A blank line sends Enter to the guest. The DOS
image and private INI stay local. A clean checkout defaults to diskless.

With no disk wait for the [VGA] No bootable device line. Type **a** and press Enter
to send a key. Type **p** to pause and inspect the BIOS keyboard buffer
(1E61 for a), CPU, guest seconds per active host second and process CPU usage
as a percentage of one logical processor. **r** resumes, **b** reboots from
running into pause, **q** stops. Commands take Enter. Expect No bootable
device with no disk attached. Clock speed does not measure instructions
per second. The separate integration monitor retains T4 device counters.

From the repository root on Windows x64 with MinGW GCC, NASM and Node.js for the interaction test, run

```cmd
cmake -S . -B build/.ninja/runos -G Ninja -DCMAKE_BUILD_TYPE=Release -DREPOSITORY_BUILD_RUNOS=ON -DREPOSITORY_BUILD_WHP=ON -DREPOSITORY_BUILD_NXVM=OFF -DREPOSITORY_BUILD_MYNES=OFF -DREPOSITORY_BUILD_MYRAIDENII=OFF
cmake --build build/.ninja/runos --target runos runos-soft-check runos-cleanup-check runos-service-check runos-control-check runos-probe-check runos-resources-check runos-monitor-check runos-memory-check runos-vhd-check
ctest --test-dir build/.ninja/runos -R runos --no-tests=error --output-on-failure
```

For the documentation check alone use
`cmake -P app-runos/tools/check.cmake`. No compiler or guest media is needed.

For T2 qualification only, run build/.ninja/runos/app-runos/test/runos-control-check.exe --qualify in isolation. Routine tests use one functional pair.
