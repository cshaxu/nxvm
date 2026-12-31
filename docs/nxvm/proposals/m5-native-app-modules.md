# Native App modules

Owner-approved architecture delivered in [T623 S42 through S46](../history/M5-T623-S42-S46-apps.md). Baseline
5fa1075fe5. Keep the shared exe-nxvm host and its product-independent
loader. Apply each rename together to src, test and the primary target.

| Current | Planned |
| --- | --- |
| dll-nxvm | app-default |
| dll-5160 | app-5160 |
| dll-5170 | app-5170 |
| dll-ob300 | app-ob300 |
| dll-pc110 | app-pc110 |
| dll-nes | app-nes |
| dll-raidenii | app-raidenii |
| dll-runos | app-runos |

Keep Windows DLL filenames. Build eligible Linux Apps as native ELF
shared objects. The backend key in [common] supplies the exact filename
(nes64.dll on Windows, nes.so on Linux). Never derive a suffix or width
or consult an App map. Retain per-App configuration ownership.

Use CMake MODULE with shared App sources. Keep platform loading behind
Lib's platform boundary. Use dlopen and dlsym on Linux with PIC, explicit
exports and ELF validation. Keep WHP and RunOS Windows-only.
Preserve the common C ABI, nxvm_backend_query, version and layout
checks, the single host A service set, allocator-owned releases and
module residency until process exit. Coordinate shared changes upstream.

## Migration and evidence

1. Inventory each App's artifacts, supported widths and consumers.
   Change source and test paths, references, build and packaging rules,
   selection, manifests, gates, documentation and independent delivery
   together. Check every mapping against the existing Windows filenames.
2. Verify host loading, incompatible module diagnostics, ABI and lifetime,
   selected App delivery and full Windows foundation and L0 through L3.
3. Keep Linux builds excluded under the current owner instruction.
   When authorized, verify ELF loading and service binding separately
   from interactive operation. Track unsupported Linux Console and Window
   capabilities explicitly. Loading alone cannot establish usability.
