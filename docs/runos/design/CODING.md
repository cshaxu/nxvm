# RunOS code quality and layout

Use C11 under app-runos/. The App selects hardware and connects public
interfaces. The repository owns shared implementations and their tests.

| Planned path | Product responsibility |
| --- | --- |
| src/product | CLI, instance validation, errors, equipment selection and shutdown |
| src/machine | Compose public Machine and Board services with Emulator, including wake and frame handling |
| src/board | Declare the runos equipment, memory and port layout, CMOS and IRQ choices |
| src/firmware | Verify and map approved firmware and option ROM inputs |
| src/storage | Select bounded VHD media and, later, host device policy |
| test | Product checks, disposable media fixtures and performance measurements |
| cmake and tools | App registration and product-specific verification |

Create modules only for actual responsibilities. Consume x86-core-base and
x86-core-whp through the common Machine integration. Do not create a private
WHP backend, second clock or device copies. Keep platform types private.
The current root options REPOSITORY_BUILD_RUNOS and REPOSITORY_BUILD_WHP
are independent. Enable both for the x64 engineering executable.
The same consumer object links a test-only Soft capability check.

[Shared review](../etc/components.md) · [Candidate packages](../proposals/shared-reuse.md)

## RunOS test layout

Within app-runos, mirror each `src/<owner>/<subpath>` in `test/<owner>/<subpath>`
for unit cases. Place product scenarios under `test/integration/<owner>/`
and map each to its source entry point and participating modules. For
example, storage units check VHD sector bounds. A machine integration
case proves persistence through IDE and restart.

Use the [shared test plan](../../rules/EXECUTION.md#test-ownership-and-execution).
The runos.governance case includes both App structure and shared RunOS
documentation checks.
