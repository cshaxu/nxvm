# runos

[Product guide](../docs/runos/README.md) · [Design](../docs/runos/design/ARCHITECTURE.md)

The planned command is `runos.exe system.vhd`. See the [performance plan](../docs/runos/design/PERFORMANCE.md).

The current x64 engineering target supports `runos.exe --check-machine`.
It checks Machine admission and destruction without starting a VP.
Use `runos.exe --check-rom` to execute a built-in test ROM twice through
the hardware VP. Each reset must produce a fresh RAM signature and halt.
Neither check opens a disk. With WHP disabled only governance is registered.
From the repository root on Windows x64 with MinGW GCC, run

```cmd
cmake -S . -B build/.ninja/runos -G Ninja -DCMAKE_BUILD_TYPE=Release -DREPOSITORY_BUILD_RUNOS=ON -DREPOSITORY_BUILD_WHP=ON -DREPOSITORY_BUILD_NXVM=OFF -DREPOSITORY_BUILD_MYNES=OFF -DREPOSITORY_BUILD_MYRAIDENII=OFF
cmake --build build/.ninja/runos --target runos runos-soft-check runos-cleanup-check runos-service-check runos-control-check
ctest --test-dir build/.ninja/runos -R runos --no-tests=error --output-on-failure
```

For the documentation check alone use
`cmake -P app-runos/tools/check.cmake`. No compiler or guest media is needed.

For T2 qualification only, run build/.ninja/runos/app-runos/test/runos-control-check.exe --qualify in isolation. Routine tests use one functional pair.
