# Product goal

Start on x64 Windows without command-line configuration.

```cmd
runos.exe
```

M0 boots diskless with fixed firmware. From M1, select the detached fixed VHD
through [media] fixed_disk0 in the adjacent runos.ini. The system disk is the only writable drive. T31 adds read-only host optical discovery. The
guest owns the disk layout, boot code and filesystem. The host can mount
the image offline after shutdown. No guest additions are required for boot.

Target the 32-bit x86 editions of NT 3.1 through NT 6.1. RunOS excludes
x64 guests. The host remains x64 Windows with WHP. First demonstrate a DOS boot, then
a preinstalled Windows 2000 Professional SP2 OEM x86 desktop, then PCI, linear graphics
and IDE upgrades. Complete M1 with interrupt and power management, XP
installation and performance checks on both Windows guests. Qualify Vista
and Windows 7 in M2, then NT 3.x and 4.0 in M3. Qualify host optical boot in M2 before Vista. Win9x and Linux provide additional
compatibility targets. Record actual version, architecture and results for
each stage. No compatibility claim follows from a shared boot interface.

Favor the fastest correct execution. There is no historical CPU rate,
Standard/Turbo selector or speed option. This decision applies only to runos.
See [the machine design](ARCHITECTURE.md) and [acceptance stages](ROADMAP.md).
