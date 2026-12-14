# App layout

All product paths below are relative to app-runnt/. The C11 host will build
as runnt.exe on x64 Windows. Create modules with their first implementation.

| Path | Responsibility |
| --- | --- |
| src/product | CLI, instance storage selection, UI composition and lifetime |
| src/machine | In-process emulator_machine_driver implementation |
| src/whp | WHP partition, RAM, vCPU, exits, cancellation and interrupts |
| src/board | PC device wiring, time, storage and display conversion |
| src/firmware | Direct Loader profiles, BIOS services and any guest stubs |
| test | Governance, unit tests and independent guest fixtures |
| cmake | Product build and test registration |
| tools | App-specific development and validation tools |

Consume shared public interfaces in the same checkout. Keep WHP local until
another consumer justifies extraction. No sibling checkout or guest media
is required to configure the App.
