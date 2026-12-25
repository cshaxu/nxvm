#ifndef X86_CORE_SOFT_MACHINE_H
#define X86_CORE_SOFT_MACHINE_H
#include "lib/types/scalar_interface.h"

#include "x86-core-soft/cpu/cpu_interface.h"
#include "x86-core-soft/fpu/fpu_interface.h"

#include "x86-core-base/machine/runtime_interface.h"

lib_bool x86_core_soft_machine_retirement_time_is_qualified(const x86_core_base_machine_context *machine);
void x86_core_soft_machine_retirement_observation_capture_instruction(x86_core_base_machine_context *machine,
    const x86_core_soft_cpu_instruction_observation *observation);
void x86_core_soft_machine_retirement_observation_capture_eligibility_key(
    x86_core_base_machine_context *machine);
void x86_core_soft_machine_retirement_observation_publish(x86_core_base_machine_context *machine,
    lib_u64 source_ticks);

extern const x86_core_soft_cpu_bus_provider x86_core_soft_machine_cpu_bus;
void x86_core_soft_machine_cpu_bus_snoop_write(void *opaque, lib_u32 physical, lib_size bytes);
lib_u64 x86_core_soft_machine_cpu_external_cycle_trace(void *opaque,
    x86_core_soft_cpu_external_cycle_phase phase,
    x86_core_base_cpu_external_cycle_space space, lib_u32 address,
    lib_u8 bytes, lib_u8 write,
    x86_core_base_cpu_memory_access_provenance provenance);
void x86_core_soft_machine_cpu_diagnostic_capture(const x86_core_base_machine_context *machine,
    x86_core_base_cpu_diagnostic *out_diagnostic);
extern const x86_core_soft_cpu_execution_diagnostic_provider
    x86_core_soft_machine_cpu_diagnostic_provider;
/* Production always retains fault and delivered-exception snapshots for the
 * runtime debugger.  Per-retirement capture is installed only when an
 * observer or a physical retirement contract actually needs it. */
extern const x86_core_soft_cpu_execution_diagnostic_provider
    x86_core_soft_machine_cpu_fault_diagnostic_provider;
#endif
