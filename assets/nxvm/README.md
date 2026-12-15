# NXVM Product Binaries

Each PC App deploys its versioned x64 and x86 EXE directly beside `<app>.ini`
in `assets/my5160`, `assets/my5170`, `assets/mydeskpro386` or `assets/nxvm`.
Do not add a profile subdirectory. The executable and INI are checked in
together. Retain the latest verified release for each required suffix.
The [variant rules](../../docs/rules/EXECUTION.md#required-release-variants)
define the complete delivery set.
Delete superseded EXEs in the artifact delivery commit under
[Execution](../../docs/rules/EXECUTION.md); recover old versions from Git history.
Preserve each adjacent INI and all non-EXE assets.

NXVM publishes `nxvm_<version>_x64.exe`, `nxvm_<version>_x86.exe`,
`nxvm_<version>_whp.exe` and `nxvm.ini`. The WHP build requires Windows
x64 with a functioning Windows Hypervisor Platform. It exposes host ISA
and x87. Use the software builds for the modeled 80386 without an FPU.
See [controls and differences](../../docs/nxvm/design/UI.md#nxvm). Version components use underscores. The executable loads only
its adjacent configuration; media paths are relative to that INI directory.

`build/` is not a product deployment location. Firmware, CMOS seeds, fonts,
guest media, and other protected inputs remain external BYOB assets.
