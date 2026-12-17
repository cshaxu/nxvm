# M0 T3 hardware profile

[Proposal](../proposals/m0-hardware-profile.md) after ced2caa46.

| Stage | Result |
| --- | --- |
| S1 interactive preview | Accepted bf9afcbfd |
| S2 resource checks | Active |

## S1 delivery

The owner requires runnable previews each implementation round. Launch
[runos.exe](../../../assets/runos/runos.exe) directly. The fixed bootstrap
is internal, with no INI, media, argument or path parser. The controller
uses Emulator and the same Machine consumer object as the Soft link gate.
This is a diskless console, not a PC BIOS or OS qualification.

A supplied session lifetime and controls, B the interaction scenario. Main
removed the interim configurable ROM, INI and product switches, integrated
and published. C identified early Running before the VP executed. Wait for
the bootstrap HLT and surface join errors. Replace this readiness condition
when boot firmware changes. Do not generalize HLT to normal OS readiness.

Scoped x64 Release Large passed 12/12 including both links, cleanup, wake,
controls and actual console execution. The stripped AMD64 PE imports kernel32,
msvcrt, WinHvEmulation and WinHvPlatform. Version 0.0.0003 preview SHA-256
2c5431a56a4003a5065626c01d09d7acaa19588a9a17fa444386b204c555d522.
The deployed copy accepted p, r, b, r, q on separate lines and reported
FF00:0000000A halted on pause, reset and stop. CMD echo with trailing
spaces was rejected as malformed input. A clean input file passed.
P57 unchanged. Resource conflict checks remain for S2.
