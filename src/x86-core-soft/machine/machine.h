#ifndef X86_CORE_MACHINE_H
#define X86_CORE_MACHINE_H
#include "lib/types/types_interface.h"

#include "x86-core-soft/cpu/cpu_interface.h"
#include "x86-core-soft/fpu/fpu_interface.h"

#include "x86-core-base/machine/runtime.h"

void x86_core_machine_cpu_diagnostic_initialize(x86_core_machine *machine);
void x86_core_machine_cpu_diagnostic_reset(x86_core_machine *machine);
void x86_core_machine_retirement_observation_initialize(x86_core_machine *machine);
void x86_core_machine_retirement_observation_reset(x86_core_machine *machine);
void x86_core_machine_retirement_observation_capture_instruction(x86_core_machine *machine,
    const x86_core_cpu_instruction_observation *observation);
void x86_core_machine_retirement_observation_capture_eligibility_key(
    x86_core_machine *machine);
void x86_core_machine_retirement_observation_publish(x86_core_machine *machine,
    lib_u64 source_ticks);
typedef struct x86_core_machine_memory_test_allocation {
    lib_u8 fail;
    lib_size attempts;
} x86_core_machine_memory_test_allocation;

/* Private fault injection; production composition uses neutral_create. */
lib_status x86_core_machine_neutral_create_with_test_allocation(
    const x86_core_machine_executor_config *config,
    x86_core_machine_memory_test_allocation *test_allocation,
    x86_core_machine **out_machine);

extern const x86_core_cpu_bus_provider x86_core_machine_cpu_bus;
void x86_core_machine_cpu_bus_snoop_write(void *opaque, lib_u32 physical, lib_size bytes);
lib_u64 x86_core_machine_cpu_external_cycle_trace(void *opaque,
    x86_core_cpu_external_cycle_phase phase,
    x86_core_cpu_external_cycle_space space, lib_u32 address,
    lib_u8 bytes, lib_u8 write,
    x86_core_cpu_memory_access_provenance provenance);
void x86_core_machine_cpu_diagnostic_capture(const x86_core_machine *machine,
    x86_core_cpu_diagnostic *out_diagnostic);
void x86_core_machine_cpu_diagnostic_initialize(x86_core_machine *machine);
void x86_core_machine_cpu_diagnostic_reset(x86_core_machine *machine);
extern const x86_core_cpu_execution_diagnostic_provider
    x86_core_machine_cpu_diagnostic_provider;
/* Production always retains fault and delivered-exception snapshots for the
 * runtime debugger.  Per-retirement capture is installed only when an
 * observer or a physical retirement contract actually needs it. */
extern const x86_core_cpu_execution_diagnostic_provider
    x86_core_machine_cpu_fault_diagnostic_provider;
lib_bool x86_core_machine_retirement_time_is_qualified(const x86_core_machine *machine);
/* Deterministic Core-test helper. Product execution advances through the
 * CPU/event boundary or x86_core_machine_advance_to_next_deadline(). */
lib_status x86_core_machine_advance_time(x86_core_machine *machine,
    lib_u64 source_ticks);
#endif
