#include "x86-core-soft/machine/machine.h"

static inline lib_bool x86_core_soft_machine_retiring(const x86_core_base_machine_context *machine)
{
    return machine->cpu_retirement_source_ticks != 0u ||
        machine->cpu_retirement_wait_pending;
}

/* NEC's initial POLL sample belongs to the completing instruction. Its
 * idle deadline and clock both start after retirement. */
static inline lib_bool x86_core_soft_machine_wait_active(const x86_core_base_machine_context *machine)
{
    return machine->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30 ||
        !x86_core_soft_machine_retiring(machine);
}

static inline lib_u64 x86_core_soft_machine_processor_deadline(
    const x86_core_base_machine_context *machine, lib_bool *immediate_due)
{
    lib_u64 ticks = 0u;
    lib_u64 next;

    *immediate_due = LIB_FALSE;
    if (x86_core_soft_fpu_ticks_until_completion(machine->fpu, &next) == LIB_STATUS_OK) {
        ticks = next;
        *immediate_due = next == 0u;
    }
    if (x86_core_soft_machine_wait_active(machine) &&
        x86_core_soft_cpu_execution_wait_poll_ticks(
            machine->executor_cpu_execution, &next) == LIB_STATUS_OK) {
        if (next == 0u) *immediate_due = LIB_TRUE;
        else if (ticks == 0u || next < ticks) ticks = next;
    }
    return ticks;
}

static lib_bool x86_core_soft_machine_requests_idle(const x86_core_base_machine_attachment *attachment)
{
    lib_u8 address;

    return (attachment->refresh_request == LIB_NULL ||
            !attachment->refresh_request(attachment->context, &address)) &&
        (attachment->dma_request == LIB_NULL ||
            !attachment->dma_request(attachment->context));
}

static inline void x86_core_soft_machine_processor_bus_advance(x86_core_base_machine_context *machine,
    lib_u64 source_ticks, lib_bool bus_used, lib_bool refresh_pending, lib_bool observed_idle)
{
    if (machine->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        x86_core_soft_cpu_execution_advance_bus(machine->executor_cpu_execution, source_ticks,
            !bus_used && (!machine->transaction_contract.cpu_cycle_bus_ready_gate_enabled ||
                machine->cpu_cycle_bus_ready) &&
            machine->transaction.owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE &&
            machine->transaction.hold_owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE,
            x86_core_soft_machine_retiring(machine) ?
                machine->bus_invalidation_cycles : 0u);
    }
    if (machine->transaction_contract.cpu_prefetch_reservation_enabled && !refresh_pending &&
        (observed_idle || x86_core_soft_machine_requests_idle(&machine->attachment)) &&
        machine->transaction.owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE &&
        machine->transaction.hold_owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        x86_core_soft_cpu_execution_advance_prefetch_reservation(
            machine->executor_cpu_execution);
    }
}

static void x86_core_soft_machine_internal_advance(x86_core_base_machine_context *machine,
    lib_u64 source_ticks)
{
    x86_core_soft_fpu_advance(machine->fpu, source_ticks);
    if (x86_core_soft_machine_wait_active(machine))
        x86_core_soft_cpu_execution_advance_wait(machine->executor_cpu_execution,
            source_ticks);
}

const x86_core_base_machine_processor_clock_operations x86_core_base_machine_processor_clock = {
    x86_core_soft_machine_processor_deadline,
    x86_core_soft_machine_processor_bus_advance,
    x86_core_soft_machine_internal_advance,
    x86_core_soft_machine_retirement_time_is_qualified
};
