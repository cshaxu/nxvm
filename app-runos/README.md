# runos

[Product guide](../docs/runos/README.md) · [Design](../docs/runos/design/ARCHITECTURE.md)

The planned command is `runos.exe system.vhd`. See the [performance plan](../docs/runos/design/PERFORMANCE.md).

This App currently supplies documentation and a repository check. No
runos.exe is built yet. From the repository root on Windows, run

```cmd
cmake -S . -B build/.ninja/runos -G Ninja -DCMAKE_BUILD_TYPE=Release -DREPOSITORY_BUILD_RUNOS=ON -DREPOSITORY_BUILD_NXVM=OFF -DREPOSITORY_BUILD_MYNES=OFF -DREPOSITORY_BUILD_MYRAIDENII=OFF
ctest --test-dir build/.ninja/runos -R runos[.] --no-tests=error --output-on-failure
```

For the documentation check alone use
`cmake -P app-runos/tools/check.cmake`. No compiler or guest media is needed.
