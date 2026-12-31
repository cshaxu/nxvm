# NXVM

Neko's x86 Virtual Machine has one Windows frontend per bitness.
Choose a native App module by filename in `assets/nxvm.ini`. The frontend
displays the NXVM version and its build time followed by the current
machine and execution mode. The backend owns machine-specific settings.

The available backends include five PC models, [RunOS](docs/runos/README.md),
[NES](docs/mynes/README.md) and [Raiden II](docs/myraidenii/README.md).
RunOS uses the 64-bit frontend and WHP.

## Introduction

NXVM emulates an Intel 80386 PC with the machine services needed for the
current product: RAM, DMA, PIC, floppy and hard disks, keyboard, display, BIOS
behavior, and a debugger. It is useful both as a bootable virtual machine and
as a controlled environment for examining legacy x86 software.

The screenshots below are historical NXVM product captures retained from the
original project README. They illustrate the product's lineage; they are not
current compatibility claims and include no guest media or executables.

![MS-DOS running in HMA](assets/readme/msdos_hma_w32c.jpg)

![NXVM running on Microsoft Surface RT](assets/readme/nxvm_on_surface_rt_arm.jpg)

## Platform

### Windows

NXVM provides Console and application-window presentation paths. The windowed
path keeps the NXVM control Console separate from the guest display.

![MS-DOS running in the Win32 Console](assets/readme/msdos_w32c.jpg)

![Windowed bitmap-font display](assets/readme/edit_w32a.jpg)

![Windowed display](assets/readme/pv12_w32a.jpg)

### Linux

Linux support uses the terminal presentation path. It remains a development
and verification surface; see the project documentation for current support
boundaries.

![MS-DOS running in a Linux terminal](assets/readme/msdos_linux.jpg)

![MS-DOS Editor in a Linux terminal](assets/readme/edit_linux.jpg)

## Build

The supported Windows development path is 64-bit MinGW-w64 GCC, CMake and CTest 4.4.1,
and Ninja on Windows. Ensure `gcc`, `ninja` and Node.js are available on `PATH`, then
from the repository root run:

```cmd
call tools\shared\cmake.cmd || exit /b 1
cmake --preset mingw-gcc-x64-release
cmake --build --preset current-gcc
```

Use the [Windows entries](tools/README.md#windows-root-verification).
`tools\build.cmd --no-pause` builds candidates, `tools\test.cmd` tests
independently and `tools\delivery.cmd` publishes and verifies the complete
matrix. Git review, commit and push require explicit actions.

```cmd
call tools\shared\cmake.cmd || exit /b 1
cmake "-DREPOSITORY_ROOT=." -DPRODUCT=nxvm -P tools/shared/verify_documentation_governance.cmake
```

The optional ccache presets use the stable repository-local cache at
`build/.ccache`. Plain presets work without ccache. The Windows entries use
ccache. See the [tool guide](tools/nxvm/README.md) for explicit verified
headless-run installation before running the bounded test aggregates.

Visual Studio is not required for the supported development path. The legacy
manual-project, Autotools, and Makefile instructions are retired.

## Quick Start

1. Build and publish NXVM using the commands above.
2. In `assets/nxvm.ini` set `[common]` → `backend=default64.dll` and start
   `assets/nxvm64.exe`. For x86 use `default32.dll` with `nxvm32.exe`.
   Choose a matching DLL by its complete filename. WHP requires x64.
   Only backend, console_control and initial_full_screen belong in [common].
   Start in Console by default. Graphics use Window automatically.
   Keep [default], [5160], [5170], [ob300], [pc110], [runos], [nes] and [raidenii] together.
   Only the selected DLL reads its own section.
   See the [release matrix](docs/rules/EXECUTION.md#required-release-variants).
   For MyNES select nes64.dll and set [nes] with a single
   `rom=../../nxvm-assets/roms-mynes/tmnt3.nes` entry for your own ROM.
   Resolve paths relative to the installed INI, including when adapting
   examples from test/app-*/integration.
3. In the NXVM Console, use `help` to inspect available commands.
4. Supply only your own legally obtained boot media when experimenting with a
   guest; the repository does not provide or distribute guest media.
5. Use the Console and debugger to inspect machine state, then start, stop,
   and resume the session as supported by the current command surface.

The exact current product and media boundaries are maintained in the
[documentation guide](docs/nxvm/README.md) and its linked authorities.

## Components

### Console and machine

NXVM combines a bootable machine composition, firmware/profile behavior,
platform presentation, and the retained Console/debugger experience. The
shared `core` foundation owns reusable guest-machine behavior; NXVM owns the
current product composition and user experience.

![NXVM status information](assets/readme/vminfo_w32c.jpg)

### Debugger

NXVM includes an integrated debugger for examining guest registers, memory,
ports, breakpoints, watchpoints, and instruction execution. Its assembler and
disassembler remain part of that debugging experience.

![NXVM internal debugger](assets/readme/debugger_w32c.jpg)

## Historical application captures

These original NXVM captures are retained for project history and visual
context, not as a claim that every displayed application is currently tested
or supported.

![MS-DOS UMB capture](assets/readme/msdos_uma_w32c.jpg)

![QBasic](assets/readme/qbasic_w32c.jpg)

![Turbo C 2.0](assets/readme/tc2_w32c.jpg)

![MS-DOS Defrag](assets/readme/defrag_w32c.jpg)

![MS-DOS Editor for Windows 95](assets/readme/edit95_w32c.jpg)

![MS-DOS Anti Virus](assets/readme/msav_w32c.jpg)

![Type Tutor start screen](assets/readme/tt_start_w32c.jpg)

![Type Tutor execution](assets/readme/tt_exec_w32c.jpg)

![Tetris start screen](assets/readme/nyet_start_w32c.jpg)

![Tetris execution](assets/readme/nyet_exec_w32c.jpg)

## Start Here

- [Documentation Guide](docs/README.md) is the contributor and agent entry
  point.
- [Project Goals](docs/design/GOAL.md), [System Architecture](docs/design/ARCHITECTURE.md),
  and [Roadmap](docs/design/ROADMAP.md) describe the current NXVM-first,
  two-product direction.
- [Contributing](CONTRIBUTING.md) describes the change and review process.

## Project Boundary

NXVM emulates whole machines, not a DOS/VDM application host. Source, firmware, guest media,
research, and distribution constraints are defined by the local documentation
authorities. Read [AGENTS.md](AGENTS.md) before changing the repository.

## References

The project is informed by Intel 80386 architecture documentation, IBM PC/AT
technical references, and other documented research sources. See the
[documentation guide](docs/README.md) for the current source and research
boundaries.

## Machine state

Keep machine files beside the hosts in `assets`. PC110 stores firmware settings in
`pc110.cmos` for software and `pc110whp.cmos` for WHP. Complete firmware Setup
on first use. Both [OB300 variants](tools/nxvm/README.md#myob300-external-inputs)
use `ob300.cmos`. Exit normally to save. CMOS files stay local.

For NES, run from `assets` and use `load nes.snapshot` while stopped.
From another working directory pass the path to the snapshot. Use
`save <file>` with a new filename to preserve the supplied snapshot.

## Native App names

Use the exact platform filename in [common], for example backend=nes64.dll
on Windows or backend=nes.so on Linux. The host never adds a suffix or
selects a width. Build a single Windows App with `tools\build.cmd app-nes --no-pause`.
For native Linux CMake graphs use REPOSITORY_PRODUCTS_ONLY=ON and a
dedicated absolute temp.ini Path ending in /nxvm outside the repository.
WHP and RunOS require Windows. Linux module support is unqualified and
does not provide interactive Console or Window support yet.
