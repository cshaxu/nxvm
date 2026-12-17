# runos

[Product guide](../docs/runos/README.md) · [Design](../docs/runos/design/ARCHITECTURE.md)

Run [runos.exe](../assets/runos/runos.exe) directly on Windows x64 with WHP.
No arguments, configuration, ROM file or disk are needed. This M0 preview
boots an internal interrupt monitor on a diskless AT board. It has no PC BIOS, VGA or OS yet.

Use one command per line. Press **p** to pause and inspect CS, EIP, halt
state and elapsed guest ticks. Press **r** to resume. From running, press
**b** to reset into pause, then **r** to execute the bootstrap again.
Press **q** to stop. Wait two seconds before pausing. Look for IRQ0 (about 100 per second),
IRQ8 (about two per second) and CMOS=0700. Reset restarts the counters. Use **a** for A make/break (1E 9E) and **m**
for a rightward PS/2 packet (08 05 00). A20=A55A confirms distinct
memory above 1 MiB after enabling A20.

Pause or stop after at least 100 ms to see average guest seconds per
unpaused host second since reset. PIT and RTC rates count delivered
interrupts per guest second. HOST_SERVICE does not expose an instruction
retirement guarantee. Clock speed is not instruction throughput.
Host CPU is active process time as a percentage of one logical processor.
DMA=6655 TC=1 confirms transfer through cascaded 8237 channels.

From the repository root on Windows x64 with MinGW GCC, run

```cmd
cmake -S . -B build/.ninja/runos -G Ninja -DCMAKE_BUILD_TYPE=Release -DREPOSITORY_BUILD_RUNOS=ON -DREPOSITORY_BUILD_WHP=ON -DREPOSITORY_BUILD_NXVM=OFF -DREPOSITORY_BUILD_MYNES=OFF -DREPOSITORY_BUILD_MYRAIDENII=OFF
cmake --build build/.ninja/runos --target runos runos-soft-check runos-cleanup-check runos-service-check runos-control-check runos-probe-check runos-resources-check
ctest --test-dir build/.ninja/runos -R runos --no-tests=error --output-on-failure
```

For the documentation check alone use
`cmake -P app-runos/tools/check.cmake`. No compiler or guest media is needed.

For T2 qualification only, run build/.ninja/runos/app-runos/test/runos-control-check.exe --qualify in isolation. Routine tests use one functional pair.
