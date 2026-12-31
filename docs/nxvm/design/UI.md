# Product UX

XT, AT, default PC/AT, PC110 and OmniBook 300 share one NXVM
interaction model. At T618 cutover all use the same adjacent nxvm.ini and host pair.

## NXVM

Only exe-nxvm reads [common]. Apps receive neither the INI filename nor
its host options. The EXE selects a literal platform module filename and applies console_control
and initial_full_screen. These are the only three keys. Console is the default.
Graphics use Window. Set initial_full_screen=1 to start in full-screen Window.
Leave one blank line after Current Machine, then print
`Type 'help' to view available commands and hotkeys.`
Show the full list on request. Each PC App reads only its own section ([default], [5160], [5170], [pc110] or [ob300]) and supplies startup memory, floppy/hard-disk paths and their independent
readonly/direct/overlay modes, using separate path and mode keys. Firmware,
CMOS seed, video ROM and font derive only from the build-fixed Profile and its
build-provided BYOB asset root. Lib INI reads section names and key/value pairs. Start comments
with a semicolon on a separate line. Hash and inline semicolon are literal.
Double quotes around a value preserve whitespace. Drive A commands use
the shared IBM PC help and response text. Absolute paths work; relative paths resolve from the INI directory.
INI boolean values accept only `0` (false) or `1` (true), including
`console_control`; textual true/false and other numeric values are rejected.
PC settings cannot override profile, startup action or boot order. BIOS/CMOS remain
responsible for boot. CPU tables remain a Core capability, not an unrestricted
replacement menu. Preserve physical media-slot order, not DOS drive letters.

Among the five traditional PCs, Default, MyOB300 and MyPC110 have a hardware
variant. My5160 and My5170 use their software builds.

The default AT hardware build uses the same nxvm.ini and controls.
Select defaultwhp.dll with nxvm64.exe. The info command reports
host ISA and x87 compatibility separately from the configured 80386.
The original software configuration has no coprocessor. On the host
variant x87 instructions can detect one even though the firmware
equipment word is unchanged. Exact instruction stepping and execution
breakpoints are unavailable. A failed start never selects software.

PC Apps share memory_kib, floppy_disk0 and fixed_disk0 keys. Omitted memory uses the
selected board default; explicit unsupported memory/media produces a clear
error. The parser must support XT sub-MiB memory without rounding it to MiB;
freeze the single memory-unit syntax during implementation planning. Firmware
roles are selected-profile facts, with external asset resolution through the
build-fixed root, never an embedded fallback, INI key or second YAML loader.

## PC110

`info` identifies the separate host ISA and x87 configuration. It uses
strict segment reload, so a zero descriptor can fault. Repeated input
at one instruction can defer up to 3 ms of measured time. Interrupts
and device events may become visible on a different read. The default
software configuration retains its original behavior.

PC110 uses the fixed DSTN display. The monitor has no display selector.
Firmware Setup initializes the configuration on first use. Soft saves
`pc110.cmos` and host service saves `pc110whp.cmos`.
Both files sit beside nxvm.ini. Retired display files remain untouched.

The stopped monitor accepts `pccard insert <a|b> <readonly|overlay|direct>
<common-image> <attribute-image>` and `pccard eject <a|b>`. These schedule
memory-card changes at the next start/reset; the two images are explicit.
Only the common image can be modified on disk; attribute writes use a temporary
overlay in writable modes. Card selections are not persisted.

PC110 uses the same monitor, lifecycle, input and debugger. Hardware-specific
setup belongs to its firmware and documented configuration, not another
control Console or VDM/DOS-launch interface.

The PC110 host binding reserves F12 make/break for its virtual
resume-button level. While the guest has requested firmware suspend, a new
press wakes that hardware path; it does not resume a monitor-paused machine
or send F12 to the guest. Other keys and the shared PC hotkeys retain their
normal meanings. This is an emulator binding, not an original PC110 key map;
it does not by itself qualify a working suspend toggle.

The inking-pad adapter uses host pointer movement to move a
bounded virtual pen and the left button for pen contact while the guest has
enabled the pad. The same pointer events continue to the guest's independent
PS/2 pointing device. This L2 binding is not a claim of physical pen timing;
real-driver calibration and desktop interaction remain to be validated.

## OmniBook 300

MyOB300 consumes [ob300] settings. Its fixed profile uses
2 MiB and the original System 1.0 ABA System Card. The raw System Card and
C medium stay external. The [asset guide](../../../tools/nxvm/README.md#myob300-external-inputs)
specifies their identity and placement, including the original ROM's first
startup prompt. Ctrl+Alt+O in the guest display operates the OmniBook power
switch. The guest firmware and its power setting determine whether the next
press resumes the session or starts a fresh boot.

## Presentation And Debugging

Retain Console/Window presentation, Common's existing `console_control`
behavior, lifecycle notifications, mouse policy and registered shortcuts.
Pause/resume/stop/reset remain explicit control actions. Runtime debugging and
assembly/disassembly remain in all machine builds; development trace is separate.

## Host Resources

Text cursor enable/shape and instantaneous hardware visibility are separate
Core facts. PC text frames use KVM SOURCE mode: Window draws the provided phase
without host re-blinking. Console uses native host blinking for enabled cursors
and does not promise precise hardware phase. KVM HOST mode remains available
to sources that delegate blinking; disabled cursors remain hidden.

Only supplied firmware and media enter the machine. Lib Storage owns
direct/readonly/overlay access and locking; preserve masters for overlay and
seed use. No host-drive DOS API, embedded substitute BIOS or automatic
proprietary-ROM download is introduced.
[Roadmap](ROADMAP.md) owns delivery order.
