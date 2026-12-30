# MyRaidenII Releases

Select `myraidenii32.dll` or `myraidenii64.dll` in [vm] of `assets/nxvm.ini`.
Use the matching width of the [frontend](../../README.md#quick-start).
Adapt the [sample](../../test/app-myraidenii/integration/nxvm.ini) to the installed INI directory.

The `0.0.0007` x64 and x86 DLLs are development previews. Both pass the
selected-set startup and lifecycle smoke, but complete gameplay, desktop input,
audible audio, and the pause/resume input ordering remain unqualified.

Place the owner-supplied individual ROM files in the sibling
`nxvm-assets/media-myraidenii/raiden2/roms/raiden2/` directory, or edit the shared
`nxvm.ini` to point to them. Paths are relative to the INI directory.
The program does not read ZIP archives. The expected original US set and
individual file hashes are described in the product's ROM inventory; ROMs
are not included in this repository.

Game, protection,
graphics and sound ROMs remain external and are never embedded or committed.
