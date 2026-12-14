# Product goal

Launch a bootable, detached fixed VHD on x64 Windows with one command.

```powershell
runos.exe system.vhd
```

The first machine has one writable disk and no host drive discovery. The
guest owns the disk layout, boot code and filesystem. The host can mount
the image offline after shutdown. No guest additions are required for boot.

Target the NT 3.1 through NT 6.1 family. First demonstrate a DOS boot, then
a preinstalled Windows 2000 Professional SP4 x86 desktop, then installation
from host optical media. DOS, Win9x and Linux provide useful additional
compatibility targets. Record actual version, architecture and results for
each stage. No compatibility claim follows from a shared boot interface.

Favor the fastest correct execution. There is no historical CPU rate,
Standard/Turbo selector or speed option. This decision applies only to runos.
See [the machine design](ARCHITECTURE.md) and [acceptance stages](ROADMAP.md).
