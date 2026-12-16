# Outcome roadmap

| Milestone | Acceptance observation |
| --- | --- |
| M0 | First qualify a synthetic reset and HLT guest. Then one WHP machine reaches SeaBIOS POST with VGA, input, controlled reset and clean stop. Record timing and exit baselines. |
| M1 | One fixed VHD boots DOS. Write, reboot, reopen and verify guest data, intact footer and offline host mount. |
| M2 | A preinstalled compatible Windows 2000 SP4 x86 image reaches a responsive desktop and restarts. No external drives required. |
| M3 | Enumerate host optical and floppy devices only when present. Exercise insertion, removal, access denial and absent hardware. |
| M4 | Boot host optical media, complete original Windows 2000 Setup in the guest and reopen the installed system. |
| M5 | Project selected host directories and volume roots as compatible guest data volumes without raw host writes. |
| M6 | Qualify the NT 3.1 through 6.1 matrix and additional guest families separately. |

Use [performance checks](PERFORMANCE.md) from M0. Freeze the equipment
profile with each fixture. Audit evidence and outstanding debt at closure.

Use the [ordered queue](../states/QUEUE.md) and [stage criteria](../proposals/shared-reuse.md).
A VBE linear mode is optional. Qualify its driver and owner-visible dirty
tracking before enabling it. Keep routed VGA available for initial boot.
