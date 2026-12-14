# runnt

[Product guide](../docs/runnt/README.md) · [Design](../docs/runnt/design/ARCHITECTURE.md)

This App currently supplies documentation and a repository check. No
runnt.exe is built yet. From the repository root on Windows, run

```powershell
cmake -S . -B build/.ninja/runnt -G Ninja -DREPOSITORY_BUILD_RUNNT=ON -DREPOSITORY_BUILD_NXVM=OFF -DREPOSITORY_BUILD_MYNES=OFF -DREPOSITORY_BUILD_MYRAIDENII=OFF
ctest --test-dir build/.ninja/runnt -R '^runnt\.' --output-on-failure
```

For the documentation check alone use
`cmake -P app-runnt/tools/check.cmake`. No compiler or guest media is needed.
