# NXVM Product Tools

These scripts and ledgers serve only the NXVM product.  Shared tooling lives
under `tools/shared/`; do not add a MyNES route here.

## Fresh Product Build

Supply lawful BYOB assets outside this repository.  The current local default
is `O:/repos.hobby/nxvm-assets/profiles-nxvm`.  A product-only configuration
keeps MyNES targets out of the generated build graph:

```powershell
cmake -S . -B build/.ninja/gcc-x64-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DREPOSITORY_BUILD_MYNES=OFF `
  -DNXVM_PROFILE_ASSETS_ROOT=O:/repos.hobby/nxvm-assets/profiles-nxvm `
  -DNXVM_PRODUCT_PROFILE=default-pc-at-80386-1440k-hdd
cmake --build build/.ninja/gcc-x64-release --target run-unit-tests --parallel 8
cmake --build build/.ninja/gcc-x64-release --target run-integration-tests --parallel 8
```

For x86, use `build/.ninja/gcc-x86-release` with the supported x86 compiler
and `-DPROJECT_ARTIFACT_ARCHITECTURE=x86`.  Select exactly one of the four
documented fixed profiles through `NXVM_PRODUCT_PROFILE`; CMake validates the
matching manifest, hashes and firmware slots before it builds.

Cache and temporary-output ownership follow
[Build Tree Hygiene](../../docs/rules/EXECUTION.md#build-tree-hygiene).
Enable optional ccache with `-DREPOSITORY_USE_CCACHE=ON` or a cache-enabled
preset; disabled presets clear the launcher in the same build tree.
The obsolete T196-only POSIX script has no current targets and is retired;
historical task records are not supported build instructions.

The four PC Apps deploy directly in `assets/my5160/`, `assets/my5170/`,
`assets/mydeskpro386/` and `assets/nxvm/`, without profile subdirectories.
Each pair remains beside its existing
owner-maintained `<app>.ini`. These PC Apps share this tool tree and task/version
sequence; they do not share private App composition sources.
Deployment never rewrites that INI. Runtime media paths in that INI
refer to the external `nxvm-assets/media-nxvm` archive; no protected asset is
copied into this repository.

## Script Classes

- `RunTestAggregate.ps1` is the bounded CTest runner used by the two product
  aggregate targets.
- `Verify-*.ps1` and the CPU timing/decoder ledgers are repository-only
  correctness checks.  Their names record their hardware or contract owner;
  they are not a second product launch route.
- `New-DosProbe.ps1` creates a temporary probe for an explicitly admitted
  integration investigation.  Do not version generated media or logs.
- `prepare_ob300_disk.py` restores an owner-supplied OmniBook C backup to
  a new external disk image. See the [MyOB300 asset guide](../../assets/myob300/README.md).
- [`desktop_probe.py`](../../test/app-myob300/integration/desktop_probe.py)
  observes the real MyOB300 Window on a private, unswitched desktop. Supply
  `--exe`, `--ini`, `--card`, `--disk`, `--cmos`, and a new `--work` directory
  inside the admitted task's scratch area. It copies inputs, uses overlay disk
  writes, captures client images, and verifies pause/resume/exit and original
  input hashes. `--seconds` bounds observation to 1-300 seconds; native calls
  still require the task runner's external lifetime budget. Run it hidden.
  Optional `--complete-crc` selects a previously visually verified icon-region
  endpoint. `--sample-rip` samples the x64 CPU-active native thread and changes
  timing; report that run separately from unprofiled receiving. Neither pixel
  equality nor host-PC samples prove identical guest work or inclusive costs.
