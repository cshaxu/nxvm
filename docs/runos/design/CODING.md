# RunOS code quality and layout

Use C11. The App selects hardware and connects public
interfaces. The repository owns shared implementations and their tests.

Use the [repository App roots](../../rules/DOCUMENT.md#authority-boundaries).
Keep build registration with the owning source and test trees.

| Destination | Product responsibility |
| --- | --- |
| src/app-runos/product | CLI, instance validation, errors, equipment selection and shutdown |
| src/app-runos/machine | Compose public Machine and Board services with Emulator, including wake and frame handling |
| src/app-runos/board | Declare the runos equipment, memory and port layout, CMOS and IRQ choices |
| src/app-runos/firmware | Verify and map approved firmware and option ROM inputs |
| src/app-runos/storage | Select bounded VHD media and, later, host device policy |
| src/app-runos/addon/common | Portable display mode and layout calculations, tested under test/app-runos/addon/common |
| src/app-runos/addon/winnt | Independently cross-built guest Miniport, OS interfaces and installation metadata |
| test/app-runos | Product checks, disposable media fixtures and performance measurements |
| cmake/runos and tools/runos | App registration and product-specific verification |

Create modules only for actual responsibilities. Consume x86-core-base and
x86-core-whp through the common Machine integration. Do not create a private
WHP backend, second clock or device copies. Keep platform types private.
The current root options REPOSITORY_BUILD_RUNOS and REPOSITORY_BUILD_WHP
are independent. Enable both for the x64 RunOS module and its Machine tests.
Select WHP at the final link. Keep the host-service capability check before
guest I/O. Soft-private changes do not select RunOS.

[Shared review](../etc/components.md) · [Candidate packages](../proposals/shared-reuse.md)

## RunOS test layout

Mirror `src/app-runos/<owner>/<subpath>` in `test/app-runos/<owner>/<subpath>`
for unit cases. Place scenarios under `test/app-runos/integration/<owner>/`
and map each to its source entry point and participating modules. For
example, storage units check VHD sector bounds. A machine integration
case proves persistence through IDE and restart.

Use the [shared test plan](../../rules/EXECUTION.md#test-ownership-and-execution).
The runos.governance case includes both App structure and shared RunOS
documentation checks.
