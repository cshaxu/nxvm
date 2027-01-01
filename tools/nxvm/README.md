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
cmake --build build/.ninja/gcc-x64-release --target run-unit-tests --parallel 4
cmake --build build/.ninja/gcc-x64-release --target run-integration-tests --parallel 4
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
publication uses [the delivery entry](../README.md#windows-root-verification).

The fixed XT, AT and default Apps deploy directly in `assets/my5160/`, `assets/my5170/`,
and `assets/nxvm/`, without profile subdirectories.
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
  a new external disk image. See the [MyOB300 asset guide](#myob300-external-inputs).
- [`desktop_probe.js`](../../test/integration/pc/desktop/desktop_probe.js)
  observes the real MyOB300 Window on a private, unswitched desktop. Supply
  `--exe`, `--ini`, `--card`, `--disk`, `--cmos`, `--native-probe`, and a new `--work` directory
  inside the admitted task's scratch area. It copies inputs, uses overlay disk
  writes, captures client images, and verifies pause/resume/exit and original
  input hashes. `--seconds` bounds observation to 1-300 seconds; native calls
  run under verified headless-run with a bounded startup/cleanup allowance.
  Build `pc-test-desktop-native` explicitly and pass its EXE as `--native-probe`.
  This private diagnostic fixture retains Win32 desktop, Console, GDI and
  thread-context observation; JS owns file preparation, PNG and evidence.
  The fixture only operates on the child it launches and never switches desktops.
  Invoke the JS entry with `node test/integration/pc/desktop/desktop_probe.js`.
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
accepts `--v30` for 54 cases and `--slots=4` for a four-slot ceiling.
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

## MyOB300 external inputs

Select `ob30064.dll` or `ob300whp.dll` in [common] of `assets/nxvm.ini`.
Use the matching width of the [frontend](../../README.md#quick-start).
Adapt the [sample](../../test/app-ob300/integration/nxvm.ini) to the installed INI directory.

Build candidates with `tools/build.cmd myob300`. Use `tools/delivery.cmd` for publication.
The x64 WHP engineering preview uses the
same adjacent configuration, external System Card and disk. It requires
Windows Hypervisor Platform. Start, pause, resume and exit were exercised
through Windows 3.1 Program Manager. Debug and Ctrl+Alt+O are unavailable.
See the
[qualification record](../../docs/nxvm/etc/evidence/t594-s169-service.md).

Place the raw common-memory image from your own OmniBook 300
System 1.0 ABA card at
`../../nxvm-assets/media-nxvm/ob300/system10-aba-common.bin`
relative to the executable. The file has 16,777,216 bytes and SHA-256
`b98001a30b79f126483f823fd4d7a5ce91a973a5ab8fb35e3d76043b74a8e099`.
Extract the raw entry from the archive before launching. MyOB300
checks the full digest of the loaded bytes before creating its worker.
Keep protected card bytes outside this Git repository.

The installed equivalent of the sample path is
`../../nxvm-assets/media-nxvm/ob300/ob300-c.img`. Create that directory
in your external asset location, then run this from the repository root
with Node.js 22.15 or later and your own stored or DEFLATE-compressed
System 1.0 ABA C-drive ZIP:

```cmd
node tools/nxvm/prepare_ob300_disk.js <C-drive-backup.zip> ../nxvm-assets/media-nxvm/ob300/ob300-c.img
```

The tool restores the ZIP hierarchy into an active FAT16 partition on a raw
ATA disk with 32 cylinders, 16 heads and 63 sectors per track. It preserves
the original file contents and refuses to overwrite an existing image.
The System Card supplies DOS
boot code. The default `overlay` mode keeps writes off the C image.
Use `direct` on a disposable copy when you intend to persist guest writes.
While MyOB300 has the C image mounted, Windows denies other writes and
file removal. Close other tools or emulator instances that have an
exclusive handle on the image before launching. An unavailable C image
can make the process exit during startup.

The current model selects 2 MiB RAM. Enter `start` at the monitor. On first
boot, the original ROM may report invalid configuration information and
ask for F1. Press F1 in the guest display to continue. When done, use the
monitor's `exit` to save the guest RTC and CMOS to `ob300.cmos` beside
the EXE. The next launch loads that file, independently of the C disk's
access mode. Keep the directory writable and run one instance per directory.
If the file is damaged, move it aside while MyOB300 is closed to return to
the first-boot configuration. Forced termination can lose the latest state.
The original C backup starts Windows from the System Card. Both x86 and x64
have drawn Program Manager in a replay. The owner confirmed menu navigation,
exit to DOS and usable mouse input. Use the default overlay mode when
starting Windows. A readonly C image can show the original Windows
Cannot write to drive C. message before Program Manager appears.
For a DOS-only check, use a disposable image with the original CONFIG.SYS
and a copy of AUTOEXEC.BAT with Windows autostart removed.

With the guest display focused, press and release Ctrl+Alt+O to operate the
OmniBook power switch. Press it again to wake or restart the guest, according
to its power mode. Hold O briefly if needed so the firmware can sample the
switch. This also wakes a guest that entered HP firmware APM suspend on its
own. Leave the emulator running so the firmware can observe the switch.
