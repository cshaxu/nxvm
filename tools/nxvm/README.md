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

Install the verified headless-run v2.0.0 x64 executable once for the aggregate
test targets. Use the offline executable path in the following command. The
shipped tool version is checked when installed and before each aggregate run.

```cmd
cmake "-DHEADLESS_RUN_OFFLINE=<path-to-headless-run.exe>" -P tools/shared/headless_run.cmake
```

Set `NXVM_HEADLESS_RUN` to use a checked local executable directly. Product
publication runs through `tools\build.cmd` or an explicit `publish-<app>` target.

The four PC Apps deploy directly in `assets/my5160/`, `assets/my5170/`,
`assets/mydeskpro386/` and `assets/nxvm/`, without profile subdirectories.
Each pair remains beside its existing
owner-maintained `<app>.ini`. These PC Apps share this tool tree and task/version
sequence; they do not share private App composition sources.
Deployment never rewrites that INI. Runtime media paths in that INI
refer to the external `nxvm-assets/media-nxvm` archive; no protected asset is
copied into this repository.

## Script Classes

- `cmake/nxvm/run_test_aggregate.cmake` is the bounded CTest runner used by the two product
  aggregate targets.
- The CMake static gates and JS CPU timing/decoder ledgers are repository-only
  correctness checks.  Their names record their hardware or contract owner;
  they are not a second product launch route.
- `new_dos_probe.js` creates a temporary probe for an explicitly admitted
  integration investigation.  Do not version generated media or logs.
- `prepare_ob300_disk.js` restores an owner-supplied OmniBook C backup to
  a new external disk image. See the [MyOB300 asset guide](../../assets/myob300/README.md).
- [`desktop_probe.js`](../../test/app-myob300/integration/desktop_probe.js)
  observes the real MyOB300 Window on a private, unswitched desktop. Supply
  `--exe`, `--ini`, `--card`, `--disk`, `--cmos`, `--native-probe`, and a new `--work` directory
  inside the admitted task's scratch area. It copies inputs, uses overlay disk
  writes, captures client images, and verifies pause/resume/exit and original
  input hashes. `--seconds` bounds observation to 1-300 seconds; native calls
  run under verified headless-run with a bounded startup/cleanup allowance.
  Build `myob300-desktop-native` explicitly and pass its EXE as `--native-probe`.
  This private diagnostic fixture retains Win32 desktop, Console, GDI and
  thread-context observation; JS owns file preparation, PNG and evidence.
  The fixture only operates on the child it launches and never switches desktops.
  Invoke the JS entry with `node test/app-myob300/integration/desktop_probe.js`.
  Optional `--complete-crc` selects a previously visually verified icon-region
  endpoint. `--sample-rip` samples the x64 CPU-active native thread and changes
  timing and requires an x64 native fixture and product; report that run separately from unprofiled receiving. Neither pixel
  equality nor host-PC samples prove identical guest work or inclusive costs.

For an optional [current-tree preflight](verification_audit.md#current-tree-preflight-m5-td-s189-p5)
run `node tools/nxvm/verification_preflight.js`. Use `--manifests` alone
for a narrower check. Neither command replaces registered tests.

After paired Release units on an unchanged deployment, use the
[combined review](verification_audit.md#serial-review-after-paired-units-m5-td-s189-p7)
for receipt, deployment, manifest, frozen-tree, documentation and LF checks.

The [default specialized gate](verification_audit.md#default-static-aggregation-m5-td-s189-p11)
batches 27 source-only checks per tree. The [paired review](verification_audit.md#paired-static-review-m5-td-s189-p9)
is optional for idle trees. Use the [matrix reader](verification_audit.md#end-to-end-comparison-and-receipt-review-m5-td-s189-p10)
to compare two completed verification runs. Neither command replaces the
mandatory build or CTest jobs.

The [native scheduling pilot](verification_audit.md#native-unit-scheduling-pilot-m5-td-s189-p12)
uses 16 isolated CPU cases by default. The [V30 planner](verification_audit.md#v30-scheduling-limits-m5-td-s189-p13)
accepts `--v30` for 54 cases and `--slots=6` for a six-slot ceiling.
Omit both `--pool` and `--pilot` for a read-only estimate. Reserve live
runs for an idle diagnostic window.

Run the timing manifest checker with an explicit CPU profile:
`node tools/nxvm/verify_later_cpu_timing_manifest.js 8086` (or `80186`, `80286`, or `80386DX`) from the repository root.
An optional second argument selects another manifest.

Check the historical task ownership partitions with `node tools/nxvm/verify_later_cpu_timing_manifest.js --partition 80286` (or `80386DX`).

Verify a runtime timing result with
`node tools/nxvm/verify_cpu_timing_results.js <profile> <generated-catalog.inc> <results.json>`.
For 8088, append the corresponding 8086 result path. Use `all` for the common
provenance gate, including 80386DX coprocessor handoffs.

Run the historical 80186 recipe/ledger audit with
`node tools/nxvm/verify_80186_decoder_ledger.js [manifest [inventory [ledger]]]`.
JS retains structured axis expansion, selector lookahead and opcode/ModR/M
mask checks. Defaults intentionally select the historical 61,530-pair inventory;
the current native scanner's 61,466-pair inventory is a different baseline.

The protected-mode historical audits use
`node tools/nxvm/verify_protected_decoder_ledger.js 80286` or `80386DX`.
Optional manifest, inventory and ledger paths follow the profile. This JS entry
shares inherited instruction recipes and retains each profile's primary and
escaped masks, context selectors, frozen denominators and status accounting.

`node tools/nxvm/cpu_timing_manifest.js` checks all five canonical manifests.
Use `--emit` for full JSON records, or `--catalog <output.inc>` to generate the
native metadata catalog. Optional manifest paths follow these options.
The CMake catalog target calls this single JS owner. Structured derived-profile
joins and lookahead selectors require JS; output uses deterministic key order.
The migration preserves the legacy empty status for a derived manifest with
absent overrides. It does not reinterpret that status as runtime conformance.
