# Shared X86 Core Base

Build `shared-x86-core-base` and `shared-test-x86-core-base` with Lib Types.
The plan describes a borrowed frozen memory map and I/O callbacks. The executor owns its
processor and host resources. Processor configuration and copied observations
cross the Machine boundary without exposing decoder or native state.

Machine consumers use the opaque contracts in `machine/`. The selected
implementation owns lifecycle and scheduling. Base owns the opaque physical
map and port routes. Storage geometry alone does not authorize guest mappings.
After registration freezes, enumerate direct runs with
`x86_core_memory_map_next`. The page proof checks raw reset windows before
address masking, and preserves read-only ROM and write observers. Dynamic
devices, existing parity faults and ambiguous aliases require dispatch.
The executor must refresh mappings on a changed route revision before entry
and synchronize dirty parity banks before device dispatch and return.
Do not resize or release borrowed storage until the executor is destroyed.

The host service interval requests a VP exit. Convert measured service
directly to the Machine's nominal tick rate with one fractional carry.
A blocked halt or fractional result may return zero ticks. Machine alone
advances devices for positive intervals. An IF-clear halt needs an unmasked non-maskable interrupt or
reset. Standalone Base needs neither profile counters nor a virtualization
runtime.
