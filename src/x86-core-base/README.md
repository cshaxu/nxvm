# Shared X86 Core Base

Build `shared-x86-core-base` and `shared-test-x86-core-base` with Lib Types.
The plan describes borrowed regions and I/O callbacks. The executor owns its
processor and host resources. Processor configuration and copied observations
cross the Machine boundary without exposing decoder or native state.

Machine consumers use the opaque contracts in `machine/`. The selected
implementation owns lifecycle and scheduling. It keeps all mutable
route storage private. The rational clock operates on elapsed guest ticks.
Standalone builds need neither profile counters nor a virtualization runtime.
