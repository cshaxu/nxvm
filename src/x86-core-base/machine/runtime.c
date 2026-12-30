#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "x86-core-base/machine/memory.h"
#include "x86-core-base/machine/yield_interface.h"
#include "x86-core-base/machine/runtime_interface.h"

lib_bool x86_core_base_machine_cpu_bus_interrupt_pending(void *opaque)
{
    const x86_core_base_machine_context *machine = opaque;

    return machine->attachment.interrupt_pending != LIB_NULL &&
        machine->attachment.interrupt_pending(machine->attachment.context);
}

lib_status x86_core_base_machine_cpu_bus_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle, lib_bool *acknowledged)
{
    x86_core_base_machine_context *machine = opaque;
    lib_bool ready = LIB_TRUE;
    lib_status status;

    if (machine == LIB_NULL || acknowledged == LIB_NULL ||
        cycle < X86_CORE_BASE_CPU_SPECIAL_HALT || cycle > X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT)
        return LIB_STATUS_INVALID_ARGUMENT;
    *acknowledged = LIB_FALSE;
    if (machine->transaction.owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE) {
        if (machine->transaction.hold_owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE)
            return LIB_STATUS_OK;
        status = x86_core_base_machine_transaction_begin(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU, X86_CORE_BASE_MACHINE_TRANSACTION_CPU_SPECIAL_CYCLE,
            cycle == X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT ? 0x10u : 0u,
            (lib_u32)cycle, cycle == X86_CORE_BASE_CPU_SPECIAL_SHUTDOWN ? 0x0eu : 0x0bu);
        if (status != LIB_STATUS_OK) return status;
    } else if (machine->transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU ||
        machine->transaction.kind != X86_CORE_BASE_MACHINE_TRANSACTION_CPU_SPECIAL_CYCLE ||
        machine->transaction.value != (lib_u32)cycle) return LIB_STATUS_INVALID_STATE;
    if (machine->attachment.special_cycle != LIB_NULL) {
        status = machine->attachment.special_cycle(machine->attachment.context, cycle, &ready);
        if (status != LIB_STATUS_OK) return status;
    }
    if (!ready || (machine->transaction_contract.cpu_cycle_bus_ready_gate_enabled &&
        !machine->cpu_cycle_bus_ready)) return LIB_STATUS_OK;
    if (machine->attachment.complete_special_cycle != LIB_NULL)
        machine->attachment.complete_special_cycle(machine->attachment.context, cycle, LIB_TRUE);
    x86_core_base_machine_transaction_commit(&machine->transaction);
    *acknowledged = LIB_TRUE;
    return LIB_STATUS_OK;
}

void x86_core_base_machine_cpu_bus_cancel_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle)
{
    x86_core_base_machine_context *machine = opaque;

    if (machine == LIB_NULL || machine->transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU ||
        machine->transaction.kind != X86_CORE_BASE_MACHINE_TRANSACTION_CPU_SPECIAL_CYCLE ||
        machine->transaction.value != (lib_u32)cycle) return;
    if (machine->attachment.complete_special_cycle != LIB_NULL)
        machine->attachment.complete_special_cycle(machine->attachment.context, cycle, LIB_FALSE);
    x86_core_base_machine_transaction_cancel(&machine->transaction);
}

lib_status x86_core_base_machine_neutral_create(const x86_core_base_machine_executor_config *config,
    x86_core_base_machine_context **out_machine)
{
    if (out_machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    if (!x86_core_base_machine_neutral_config_is_valid(config)) return LIB_STATUS_INVALID_ARGUMENT;
    if ((config->required_capabilities & ~x86_core_base_machine_execution_capabilities()) != 0u ||
        !x86_core_base_machine_supports_execution(config)) return LIB_STATUS_UNSUPPORTED;

    x86_core_base_machine_context *machine = lib_allocate_zero(1u, sizeof(*machine));
    if (machine == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    machine->lifecycle = X86_CORE_BASE_MACHINE_INITIALIZED;
    machine->cpu_profile = config->cpu_profile;
    machine->retirement_time_contract = config->retirement_time_contract;
    machine->transaction_contract = config->transaction_contract;
    machine->time_axis = config->time_axis;
    machine->l1_compatibility_policy = config->l1_compatibility_policy;
    machine->dma_cycle_bus_ready = LIB_TRUE;
    machine->cpu_cycle_bus_ready = LIB_TRUE;
    if (x86_core_base_machine_clock_domain_initialize(&machine->provider_clock,
            &config->provider_clock) != LIB_STATUS_OK) {
        lib_release(machine);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_atomic_i32_initialize(&machine->stop_requested, 0);
    lib_atomic_i32_initialize(&machine->yield_budget, 0);
    lib_atomic_i32_initialize(&machine->destroy_pending, 0);
#if X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED
    x86_core_base_machine_transaction_bind_trace(&machine->transaction,
        x86_core_base_machine_transaction_trace, machine);
#endif
    lib_status status = x86_core_base_machine_initialize_processor(machine, config);
    if (status != LIB_STATUS_OK) {
        /* Construction has not bound firmware or devices, or started execution. */
        x86_core_base_machine_destroy(machine);
        return status;
    }
    *out_machine = machine;
    return LIB_STATUS_OK;
}

lib_i32 x86_core_base_machine_configuration_is_open(const x86_core_base_machine_context *machine)
{
    return x86_core_base_machine_mutable_operation_is_allowed(machine) &&
        machine->lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED &&
        !machine->execution_provider_frozen;
}

lib_i32 x86_core_base_machine_mutable_operation_is_allowed(const x86_core_base_machine_context *machine)
{
    if (machine == LIB_NULL ||
        lib_atomic_i32_load_explicit(&machine->destroy_pending, LIB_MEMORY_ORDER_ACQUIRE)) return LIB_FALSE;
    const x86_core_base_machine_firmware_phase phase = x86_core_base_machine_firmware_state(machine->firmware_binding);
    return phase == X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND || phase == X86_CORE_BASE_MACHINE_FIRMWARE_IDLE;
}

lib_status x86_core_base_machine_bind_attachment(x86_core_base_machine_context *machine,
    const x86_core_base_machine_attachment *attachment)
{
    if (machine == LIB_NULL || attachment == LIB_NULL ||
            attachment->context == LIB_NULL ||
            attachment->finalize_devices == LIB_NULL ||
            ((attachment->special_cycle == LIB_NULL) !=
             (attachment->complete_special_cycle == LIB_NULL)) ||
            (attachment->smm_window != LIB_NULL &&
             (attachment->system_management_active == LIB_NULL ||
              attachment->read_smm_memory == LIB_NULL)) ||
            ((attachment->read_smm_memory == LIB_NULL) !=
             (attachment->write_smm_memory == LIB_NULL))) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!x86_core_base_machine_configuration_is_open(machine) ||
            machine->attachment.context != LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    machine->attachment = *attachment;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_bind_execution_provider(x86_core_base_machine_context *machine,
    const x86_core_base_machine_execution_provider *provider, void *context)
{
    if (!x86_core_base_machine_configuration_is_open(machine)) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (provider != LIB_NULL && provider->reset == LIB_NULL &&
        provider->advance_time == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    machine->execution_provider = provider;
    machine->execution_provider_context = context;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_freeze_execution_providers(x86_core_base_machine_context *machine)
{
    if (!x86_core_base_machine_configuration_is_open(machine)) {
        return LIB_STATUS_INVALID_STATE;
    }
    machine->execution_provider_frozen = 1;
    x86_core_base_machine_memory_freeze_mappings(machine->executor_memory);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_get_cpu_profile(
    const x86_core_base_machine_context *machine, x86_core_base_cpu_profile *out_profile)
{
    if (machine == LIB_NULL || out_profile == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (machine->retirement_time_contract == X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE)
        return LIB_STATUS_UNSUPPORTED;
    *out_profile = machine->cpu_profile;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_get_memory_bytes(
    const x86_core_base_machine_context *machine, lib_size *out_memory_bytes)
{
    if (machine == LIB_NULL || out_memory_bytes == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_memory_bytes = machine->executor_memory->connect.installed_bytes;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_get_elapsed_ticks(
    const x86_core_base_machine_context *machine, lib_u64 *out_elapsed_ticks)
{
    if (machine == LIB_NULL || out_elapsed_ticks == LIB_NULL ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_elapsed_ticks = machine->elapsed_ticks;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_get_callback_ticks(
    const x86_core_base_machine_context *machine, lib_u64 *out_elapsed_ticks)
{
    if (machine == LIB_NULL || out_elapsed_ticks == LIB_NULL ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED) return LIB_STATUS_INVALID_STATE;
    *out_elapsed_ticks = machine->elapsed_ticks;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_get_lifecycle(
    const x86_core_base_machine_context *machine,
    x86_core_base_machine_lifecycle *out_lifecycle)
{
    if (machine == LIB_NULL || out_lifecycle == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    *out_lifecycle = machine->lifecycle;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_report_fault(
    x86_core_base_machine_context *machine,
    lib_u32 detail)
{
    if (!x86_core_base_machine_mutable_operation_is_allowed(machine)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (machine->lifecycle != X86_CORE_BASE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_BASE_MACHINE_PAUSED &&
        machine->lifecycle != X86_CORE_BASE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }

    machine->fault_detail = detail;
    machine->lifecycle = X86_CORE_BASE_MACHINE_FAULTED;
    x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_FAULT, 0u, 0u, detail);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_bind_firmware_provider(x86_core_base_machine_context *machine,
    const x86_core_base_machine_firmware_provider *provider, void *provider_context)
{
    if (!x86_core_base_machine_configuration_is_open(machine))
        return LIB_STATUS_INVALID_ARGUMENT;
    const x86_core_base_machine_firmware_bus bus = {
        machine, machine->executor_memory,
        x86_core_base_machine_port_read_byte, x86_core_base_machine_port_write_byte
    };
    return x86_core_base_machine_firmware_bind(&machine->firmware_binding, &bus, provider,
        provider_context, machine->attachment.firmware, machine->attachment.context);
}

lib_status x86_core_base_machine_cold_reset(x86_core_base_machine_context *machine)
{
    lib_status status;
    if (machine->resetting) return LIB_STATUS_INVALID_STATE;
    status = x86_core_base_machine_reset_processor(machine);
    if (status != LIB_STATUS_OK) return status;
    machine->resetting = LIB_TRUE;
    machine->port_value = 0u;
    x86_core_base_machine_memory_reset(machine->executor_memory);
    if (machine->attachment.reset_devices != LIB_NULL) {
        machine->attachment.reset_devices(machine->attachment.context);
    }

    lib_atomic_i32_store_explicit(&machine->stop_requested, 0, LIB_MEMORY_ORDER_RELEASE);
    machine->fault_detail = 0u;
    machine->elapsed_ticks = 0u;
    machine->dma_cycle_wait_remaining = 0u;
    machine->refresh_cycle_ticks_remaining = 0u;
    machine->dma_cycle_bus_ready = LIB_TRUE;
    machine->cpu_cycle_bus_ready = LIB_TRUE;
    machine->external_cycle_round_ticks = 0u;
    machine->bus_invalidation_cycles = 0u;
    machine->cpu_retirement_wait_ticks = 0u;
    machine->cpu_retirement_completion_ticks = 0u;
    machine->cpu_retirement_source_ticks = 0u;
    machine->cpu_retirement_wait_retires = LIB_FALSE;
    machine->external_cycle_round_overflow = LIB_FALSE;
    machine->cpu_retirement_wait_pending = LIB_FALSE;
    machine->retirement_eligibility_key_valid = LIB_FALSE;
    x86_core_base_machine_transaction_reset(&machine->transaction);
    if (machine->attachment.reset_clocks != LIB_NULL) {
        machine->attachment.reset_clocks(machine->attachment.context);
    }
    x86_core_base_machine_clock_domain_reset(&machine->provider_clock);
    machine->entry_plan_applied = LIB_FALSE;
    machine->cpu_diagnostic = (x86_core_base_machine_cpu_diagnostic_state){0};
    machine->retirement_observation.pending = LIB_FALSE;
    if (machine->execution_provider != LIB_NULL &&
        machine->execution_provider->reset != LIB_NULL) {
        machine->execution_provider->reset(machine->execution_provider_context);
    }
    status = x86_core_base_machine_firmware_reset(machine->firmware_binding);
    if (status != LIB_STATUS_OK) {
        machine->resetting = LIB_FALSE;
        machine->lifecycle = X86_CORE_BASE_MACHINE_INITIALIZED;
        return status;
    }
    machine->lifecycle = X86_CORE_BASE_MACHINE_STOPPED;
    x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_RESET, 0u, 0u, 0u);
    machine->resetting = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_reconfigure_memory(x86_core_base_machine_context *machine,
    lib_size memory_bytes)
{
    lib_status status;

    if (!x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !machine->execution_provider_frozen ||
        machine->lifecycle != X86_CORE_BASE_MACHINE_STOPPED ||
        machine->resetting || memory_bytes == 0u) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (machine->attachment.memory_admission != LIB_NULL) {
        status = machine->attachment.memory_admission(machine->attachment.context,
            memory_bytes);
        if (status != LIB_STATUS_OK) return status;
    }
    status = x86_core_base_machine_memory_allocate_for(machine->executor_memory, memory_bytes);
    return status == LIB_STATUS_OK ? x86_core_base_machine_cold_reset(machine) : status;
}

lib_status x86_core_base_machine_reset(x86_core_base_machine_context *machine)
{
    if (machine == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (!x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !machine->execution_provider_frozen ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }

    return x86_core_base_machine_cold_reset(machine);
}

lib_status x86_core_base_machine_destroy(x86_core_base_machine_context *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    if (machine->resetting || machine->finalizing || machine->lifecycle == X86_CORE_BASE_MACHINE_RUNNING ||
        (!lib_atomic_i32_load_explicit(&machine->destroy_pending, LIB_MEMORY_ORDER_ACQUIRE) &&
         !x86_core_base_machine_mutable_operation_is_allowed(machine)))
        return LIB_STATUS_INVALID_STATE;
    machine->finalizing = LIB_TRUE;
    lib_atomic_i32_store_explicit(&machine->destroy_pending, 1, LIB_MEMORY_ORDER_RELEASE);
    lib_status status = x86_core_base_machine_quiesce_processor(machine);
    if (status != LIB_STATUS_OK) {
        machine->finalizing = LIB_FALSE;
        return status;
    }
    {
        x86_core_base_machine_firmware_binding *firmware = machine->firmware_binding;
        machine->firmware_binding = LIB_NULL;
        if (machine->attachment.finalize_devices != LIB_NULL) {
            machine->attachment.finalize_devices(machine->attachment.context);
        }
        x86_core_base_machine_firmware_destroy(firmware);
        x86_core_base_machine_release_processor(machine);
        x86_core_base_machine_port_map_destroy(machine->executor_port);
        x86_core_base_machine_memory_map_destroy(machine->executor_memory);
    }
    lib_release(machine);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_run(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_budget budget, x86_core_base_machine_run_result *result)
{
    if (result == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(machine))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->resetting) return LIB_STATUS_INVALID_STATE;

    const lib_u64 start = machine->elapsed_ticks;
    *result = (x86_core_base_machine_run_result){
        .elapsed_ticks = start,
        .linear_pc = x86_core_base_machine_linear_pc(machine)
    };
    lib_status status = LIB_STATUS_INTERNAL_ERROR;
    if (machine->lifecycle != X86_CORE_BASE_MACHINE_FAULTED) {
        if (!x86_core_base_machine_is_stopped_or_paused(machine)) return LIB_STATUS_INVALID_STATE;
        if (budget.instructions == 0u && budget.ticks == 0u) return LIB_STATUS_INVALID_ARGUMENT;
        if (budget.instructions != 0u &&
            machine->retirement_time_contract == X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE)
            return LIB_STATUS_UNSUPPORTED;
        lib_atomic_i32_store_explicit(&machine->yield_budget, 0, LIB_MEMORY_ORDER_RELEASE);
        status = x86_core_base_machine_execute_budget(machine, budget, result);
        if (machine->lifecycle != X86_CORE_BASE_MACHINE_FAULTED) return status;
    }

    /* Preserve a specific service failure. A device can also latch a fault
     * without failing its callback. Never report success for that slice. */
    result->reason = X86_CORE_BASE_MACHINE_STOP_FAULT;
    result->detail = machine->fault_detail;
    result->ticks = machine->elapsed_ticks - start;
    result->elapsed_ticks = machine->elapsed_ticks;
    result->linear_pc = x86_core_base_machine_linear_pc(machine);
    return status == LIB_STATUS_OK ? LIB_STATUS_INTERNAL_ERROR : status;
}

lib_status x86_core_base_machine_complete_run_boundary(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_result *result, x86_core_base_machine_stop_reason reason)
{
    machine->lifecycle = X86_CORE_BASE_MACHINE_PAUSED;
    result->reason = reason;
    result->linear_pc = x86_core_base_machine_linear_pc(machine);
    result->elapsed_ticks = machine->elapsed_ticks;

    if (x86_core_base_machine_firmware_after_run(machine->firmware_binding) != LIB_STATUS_OK) {
        (void)x86_core_base_machine_report_fault(machine, 0x46575245u);
        result->reason = X86_CORE_BASE_MACHINE_STOP_FAULT;
        result->detail = machine->fault_detail;
        return LIB_STATUS_INTERNAL_ERROR;
    }
    if (lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_ACQUIRE)) {
        result->reason = X86_CORE_BASE_MACHINE_STOP_REQUESTED;
    }
    x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_RUN_BOUNDARY,
        result->linear_pc, (lib_u32)result->executed,
        (lib_u32)result->reason);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_stop_run(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_result *result)
{
    lib_status status = x86_core_base_machine_cold_reset(machine);
    if (status != LIB_STATUS_OK) return status;
    result->reason = X86_CORE_BASE_MACHINE_STOP_REQUESTED;
    result->linear_pc = x86_core_base_machine_linear_pc(machine);
    x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_STOP, 0u, 0u,
        (lib_u32)result->reason);
    return LIB_STATUS_OK;
}

lib_bool x86_core_base_machine_take_clean(x86_core_base_machine_context *machine,
    lib_u32 address, lib_uptr backing, lib_size bytes)
{
    return x86_core_base_machine_mutable_operation_is_allowed(machine) &&
        x86_core_base_machine_processor.take_clean &&
        x86_core_base_machine_processor.take_clean(machine->executor_cpu_execution, address, backing, bytes);
}

lib_status x86_core_base_machine_set_session_active(x86_core_base_machine_context *machine, lib_bool active)
{
    if (!x86_core_base_machine_mutable_operation_is_allowed(machine)) return LIB_STATUS_INVALID_STATE;
    if (!x86_core_base_machine_processor.set_session_active) return LIB_STATUS_OK;
    return x86_core_base_machine_processor.set_session_active(machine->executor_cpu_execution, active);
}

void x86_core_base_machine_yield_budget(x86_core_base_machine_context *machine)
{
    lib_atomic_i32_store_explicit(&machine->yield_budget, 1, LIB_MEMORY_ORDER_RELEASE);
    if (x86_core_base_machine_processor.wake)
        x86_core_base_machine_processor.wake(machine->executor_cpu_execution);
}

lib_status x86_core_base_machine_request_stop(x86_core_base_machine_context *machine)
{
    if (machine == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!x86_core_base_machine_mutable_operation_is_allowed(machine)) return LIB_STATUS_INVALID_STATE;

    lib_atomic_i32_store_explicit(&machine->stop_requested, 1, LIB_MEMORY_ORDER_RELEASE);
    return LIB_STATUS_OK;
}
