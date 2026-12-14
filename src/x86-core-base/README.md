# Shared X86 Core Base

Build `shared-x86-core-base` and `shared-test-x86-core-base` with Lib Types.
The plan describes borrowed regions and I/O callbacks. The executor owns its
processor and host resources. Processor configuration and copied observations
cross the Machine boundary without exposing decoder or native state.

Machine consumers use the opaque contracts in `machine/`. The selected
implementation owns lifecycle and scheduling. Base owns the opaque physical map and port routes. The executor owner
may access the current page-aligned RAM storage during composition.
Storage geometry does not authorize guest mappings. Use
`x86_core_memory_map_page` after freezing routes and again after decode
changes. Zero backing means a trapped page. Preserve read-only permissions
for ROM and observed writes. A verified, contiguous bank of direct parity
pages can be lent at creation. Its backing and routes stay fixed until
destruction. The executor synchronizes dirty pages before device dispatch
and return. Faulted pages and ambiguous aliases require dispatch.
Withdraw mappings before resizing or destroying their storage. The rational clock operates on elapsed guest ticks.
Standalone builds need neither profile counters nor a virtualization runtime.
