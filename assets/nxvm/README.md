# NXVM backend

Select `nxvm32.dll` or `nxvm64.dll` or `nxvmwhp.dll` in [vm] of `assets/nxvm.ini`.
Use the matching width of the [frontend](../../README.md#quick-start).
Adapt the [sample](../../test/app-nxvm/integration/nxvm.ini) to the installed INI directory.

The WHP build requires Windows x64 with a functioning Windows Hypervisor Platform.
It exposes host ISA and x87. Use software for the modeled 80386 without an FPU.
See [controls and differences](../../docs/nxvm/design/UI.md#nxvm).
