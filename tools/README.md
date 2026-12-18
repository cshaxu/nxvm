# Tool Layout

- `shared/` contains repository-wide governance and neutral maintenance tools.
- `nxvm/` contains NXVM-only build, test, research, and release tooling.
- `mynes/` contains MyNES-only build, test, and release tooling.

Product tools may consume their own product documentation and assets, but may
not define a second implementation of shared Lib, Common, or x86 behavior.

## Windows root verification

From CMD run `tools\verify.cmd verification-run-1` with a new lowercase
build subdirectory name. Use one writer and an idle desktop. Requires
the two GCC toolchains below, Ninja, ccache, Node, approved local media
and the [verified supervisor](shared/headless_run.cmake). The CMD entry
requires matching CMake and CTest 4.4.1 on PATH. Set NXVM_CMAKE_BIN to
select a specific 4.4.1 bin directory. For raw commands first run
`call tools\shared\cmake.cmd` in the current CMD session. Use that pair
for configure, build, test, script and publish commands. Reconfigure
older trees before reuse. Presets declare the minimum and Windows
configuration checks exact equality. The imported package trees keep
their upstream policy baseline. When configuring them separately pass
`"-DCMAKE_PROJECT_INCLUDE_BEFORE=%CD%/cmake/BuildEnvironment.cmake"`
from the repository root, as the standalone verifier does.

The [runner](nxvm/verify_windows.js) uses Node to join CTest plans, logs,
JUnit names and SHA-256 receipts. Each default Release tree gets one
combined Ninja build and its specialized gates. It runs the complete unit
labels at eight jobs per width in sequence, then x64 integration serially.
Inspect root.json and the [audit commands](nxvm/verification_audit.md).
A missing summary or a nonzero exit means incomplete evidence. Preserve
the failed directory for review.

The default builds x64 and x86 concurrently with four jobs each.
Append `--profiles` to also build the three isolated legacy trees with
two jobs each after root verification. The [profile runner](nxvm/verify_profiles.js)
runs two Model 40 self-tests and serial Model 40, AT and XT integrations.
Use `--serial` with either mode to build one tree at a time with eight jobs.
Neither mode publishes or replaces independent builds, RunOS, owner media
and deployed product checks required by the selected task.

## Build and publish on Windows

Double-click `build.cmd`, choose a product (or All), and wait for x86 and x64
publication to finish. The window stays open with the result. To automate:

```cmd
tools\build.cmd nxvm --no-pause
tools\build.cmd mynes --no-pause
tools\build.cmd all --no-pause
```

Products: `nxvm`, `my5160`, `my5170`, `mydeskpro386`, `mypc110`, `mynes`,
`myraidenii`. Executables go to their existing `assets/<product>/` directory;
versions come from the current product build declarations. INI and media are
never copied or overwritten. Publication also restores a missing EXE when the
compiler has no work to do. A failure returns nonzero and stops the sequence;
a preceding product/architecture may already have been published.

Windows builds require CMake and CTest 4.4.1, Ninja, x64 `gcc`, and
`i686-w64-mingw32-gcc`. `NXVM_I686_GCC` may specify the x86 compiler's full path.
ccache is optional. Existing PC BYOB inputs must be available in the sibling
`nxvm-assets/profiles-nxvm` archive or the configured `NXVM_PROFILE_ASSETS_ROOT`.
No tools or firmware are downloaded. MyNES/MyRaidenII selection does not require
PC firmware. Run only one build entry at a time: it reuses the same
`build/.ninja/gcc-x86-release` and `gcc-x64-release` trees across products.
The existing CMake cache policy fixes ccache under `build/.ccache`.

The build/publication chain uses CMD, CMake, Ninja and compiler tools only;
it does not invoke PowerShell. Independent test and governance commands are
not run by this entry. Successful compilation/publication is not a claim that
runtime or integration tests have run. All repository scripts remain LF.
