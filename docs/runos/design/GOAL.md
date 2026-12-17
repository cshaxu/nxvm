# Product goal

Start on x64 Windows without command-line configuration.

```cmd
runos.exe
```

M0 boots diskless with fixed firmware. From M1, select the detached fixed VHD
through [media] fixed_disk0 in the adjacent runos.ini. The first disk machine
has one writable disk and no host drive discovery. The
guest owns the disk layout, boot code and filesystem. The host can mount
the image offline after shutdown. No guest additions are required for boot.

Target the NT 3.1 through NT 6.1 family. First demonstrate a DOS boot, then
a preinstalled Windows 2000 Professional SP2 OEM x86 desktop, then installation
inside the VM from staged files on one VHD. This path still requires
proof. Test optional host optical Setup separately in M3. Win9x and Linux provide additional
compatibility targets. Record actual version, architecture and results for
each stage. No compatibility claim follows from a shared boot interface.

Favor the fastest correct execution. There is no historical CPU rate,
Standard/Turbo selector or speed option. This decision applies only to runos.
See [the machine design](ARCHITECTURE.md) and [acceptance stages](ROADMAP.md).
