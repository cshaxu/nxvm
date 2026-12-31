# MyRaidenII Tests

MyRaidenII unit tests use synthetic inputs. From the repository root, build
the standalone tests in their own Ninja tree. Product publication belongs
to the repository build.

```cmd
cmake -S test/dll-raidenii -B build/.ninja/gcc-x64-myraidenii-tests-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/.ninja/gcc-x64-myraidenii-tests-release -j 8
ctest --test-dir build/.ninja/gcc-x64-myraidenii-tests-release --output-on-failure --no-tests=error -L myraidenii
```

Runtime units mirror real source owners. Shared external harnesses belong to setup,
owner-ROM cases to integration, opt-in probes to diagnostic. Introduce each
directory with actual tests. Use [the source map](../../docs/myraidenii/design/CODING.md),
ROM-free owned fixtures and the local unit registration helper;
never borrow private App fixtures or count an unexecuted diagnostic as a pass.

`integration/selected_set_startup_probe.c` runs both as an owner-ROM
diagnostic and inside the L2 `myraidenii.integration/window` case. The
registered case checks startup with twelve ROM inputs and exercises the
product Console. It makes no native window observation. The standalone
wrapper owns archive validation and cleanup. Probe output contains stop/checkpoint
metadata and neutral frame statistics, never ROM bytes, pixels, register values
or a raw trace.
