#include "lib/types/types_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/runtime.h"

static const x86_core_processor_operations *const processor = &x86_core_machine_processor;

static lib_status x86_core_machine_debug_require_boundary(
    const x86_core_machine *machine, lib_bool require_complete)
{
    x86_core_machine_lifecycle lifecycle;
    lib_status status;

    status = x86_core_machine_get_lifecycle(machine, &lifecycle);
    if (status != LIB_STATUS_OK) {
        return status;
    }
    if (require_complete && machine->cpu_retirement_wait_pending &&
        lifecycle != X86_CORE_MACHINE_FAULTED)
        return LIB_STATUS_INVALID_STATE;
    return lifecycle == X86_CORE_MACHINE_PAUSED || lifecycle == X86_CORE_MACHINE_STOPPED ||
           lifecycle == X86_CORE_MACHINE_FAULTED ? LIB_STATUS_OK :
                                                LIB_STATUS_INVALID_STATE;
}

lib_status x86_core_machine_debug_read_cpu(
    const x86_core_machine *machine,
    x86_core_cpu_state *out_state)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);

    return status == LIB_STATUS_OK ?
               x86_core_machine_get_cpu_state(machine, out_state) : status;
}

lib_status x86_core_machine_debug_capture_cpu_snapshot(const x86_core_machine *machine,
    x86_core_cpu_snapshot_point point,
    x86_core_cpu_debug_cpu_snapshot *out_snapshot)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);

    if (out_snapshot == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (status != LIB_STATUS_OK) return status;
    if (processor->capture_snapshot == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->capture_snapshot(machine->executor_cpu_execution,
            point, out_snapshot);
}

lib_status x86_core_machine_debug_read_memory(
    const x86_core_machine *machine,
    lib_u32 physical,
    void *out_data,
    lib_size size)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);

    return status == LIB_STATUS_OK ?
               x86_core_machine_memory_read(machine, physical, out_data, size) :
               status;
}

lib_status x86_core_machine_debug_step(
    x86_core_machine *machine,
    x86_core_machine_run_result *out_result)
{
    const x86_core_machine_run_budget budget = { 1u, 0u };
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);

    return status == LIB_STATUS_OK ?
               x86_core_machine_run(machine, budget, out_result) : status;
}

lib_status x86_core_machine_debug_continue(
    x86_core_machine *machine,
    x86_core_machine_run_budget budget,
    x86_core_machine_run_result *out_result)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);

    return status == LIB_STATUS_OK ?
               x86_core_machine_run(machine, budget, out_result) : status;
}

lib_status x86_core_machine_debug_capture_instruction_observation(const x86_core_machine *machine,
    x86_core_cpu_debug_instruction_observation *out_observation)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);

    if (status != LIB_STATUS_OK) return status;
    if (out_observation == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->capture_instruction == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->capture_instruction(machine->executor_cpu_execution,
            out_observation);
}

/* A failed run may leave the last successful snapshot out of date. */
static lib_status require_register_state(const x86_core_machine *machine)
{
    x86_core_cpu_state state;
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);
    if (status != LIB_STATUS_OK || machine->lifecycle != X86_CORE_MACHINE_FAULTED)
        return status;
    return x86_core_machine_get_cpu_state(machine, &state);
}

lib_status x86_core_machine_debug_read_register(const x86_core_machine *machine,
    x86_core_cpu_debug_register register_id, lib_u32 *out_value)
{
    lib_status status = require_register_state(machine);

    if (status != LIB_STATUS_OK) return status;
    if (out_value == LIB_NULL || (lib_u32)register_id >= X86_CORE_CPU_DEBUG_REGISTER_COUNT)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->read_register == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->read_register(machine->executor_cpu_execution,
            register_id, out_value);
}

lib_status x86_core_machine_debug_write_register(x86_core_machine *machine,
    x86_core_cpu_debug_register register_id, lib_u32 value)
{
    x86_core_cpu_debug_register_patch patch = {0};

    if ((lib_u32)register_id >= X86_CORE_CPU_DEBUG_REGISTER_COUNT)
        return LIB_STATUS_INVALID_ARGUMENT;
    patch.mask = X86_CORE_CPU_DEBUG_REGISTER_MASK(register_id);
    patch.values[register_id] = value;
    return x86_core_machine_debug_patch_registers(machine, &patch);
}

lib_status x86_core_machine_debug_patch_registers(x86_core_machine *machine,
    const x86_core_cpu_debug_register_patch *patch)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);

    if (status != LIB_STATUS_OK) return status;
    if (patch == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->patch_registers == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->patch_registers(machine->executor_cpu_execution,
            patch);
}

lib_status x86_core_machine_debug_get_code_default_size(const x86_core_machine *machine,
    lib_i32 *out_default_size)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);
    if (status != LIB_STATUS_OK || out_default_size == LIB_NULL) return
        status == LIB_STATUS_OK ? LIB_STATUS_INVALID_ARGUMENT : status;
    if (processor->get_code_default_size == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    *out_default_size = processor->get_code_default_size(
        machine->executor_cpu_execution);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_debug_get_code_base(const x86_core_machine *machine,
    lib_u32 *out_base)
{
    lib_status status = require_register_state(machine);
    if (status != LIB_STATUS_OK || out_base == LIB_NULL) return
        status == LIB_STATUS_OK ? LIB_STATUS_INVALID_ARGUMENT : status;
    if (processor->get_code_base == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    *out_base = processor->get_code_base(machine->executor_cpu_execution);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_debug_read_linear(x86_core_machine *machine, lib_u32 address,
    void *out_data, lib_u8 size)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    if (processor->read_linear == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->read_linear(machine->executor_cpu_execution, address,
        out_data, size) == 0 ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status x86_core_machine_debug_write_linear(x86_core_machine *machine, lib_u32 address,
    const void *data, lib_u8 size)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    if (processor->write_linear == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->write_linear(machine->executor_cpu_execution, address,
        data, size) == 0 ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status x86_core_machine_debug_read_real(x86_core_machine *machine, lib_u16 segment,
    lib_u16 offset, void *out_data, lib_size size)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_memory_read_real_from(machine->executor_memory, segment,
        offset, out_data, size);
}

lib_status x86_core_machine_debug_write_real(x86_core_machine *machine, lib_u16 segment,
    lib_u16 offset, const void *data, lib_size size)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_memory_write_real_to(machine->executor_memory, segment,
        offset, data, size);
}

lib_status x86_core_machine_debug_read_port(x86_core_machine *machine, lib_u16 port,
    lib_u32 *out_value)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    if (out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_machine_port_read_byte(machine, port, out_value);
}

lib_status x86_core_machine_debug_write_port(x86_core_machine *machine, lib_u16 port,
    lib_u32 value)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_port_write_byte(machine, port, value);
}

lib_status x86_core_machine_debug_set_watchpoint(x86_core_machine *machine,
    x86_core_cpu_debug_watch_kind kind, lib_u32 address)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK || (lib_u32)kind > X86_CORE_CPU_DEBUG_WATCH_EXECUTE)
        return status != LIB_STATUS_OK ? status : LIB_STATUS_INVALID_ARGUMENT;
    if (processor->set_watchpoint == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    processor->set_watchpoint(machine->executor_cpu_execution,
        (x86_core_cpu_watchpoint)kind, address);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_debug_clear_watchpoint(x86_core_machine *machine,
    x86_core_cpu_debug_watch_kind kind)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_TRUE);
    if (status != LIB_STATUS_OK || (lib_u32)kind > X86_CORE_CPU_DEBUG_WATCH_EXECUTE)
        return status != LIB_STATUS_OK ? status : LIB_STATUS_INVALID_ARGUMENT;
    if (processor->clear_watchpoint == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    processor->clear_watchpoint(machine->executor_cpu_execution,
        (x86_core_cpu_watchpoint)kind);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_debug_get_watchpoint(x86_core_machine *machine,
    x86_core_cpu_debug_watch_kind kind, lib_u8 *out_enabled,
    lib_u32 *out_address)
{
    lib_status status = x86_core_machine_debug_require_boundary(machine, LIB_FALSE);

    if (status != LIB_STATUS_OK || (lib_u32)kind > X86_CORE_CPU_DEBUG_WATCH_EXECUTE ||
        out_enabled == LIB_NULL || out_address == LIB_NULL)
        return status != LIB_STATUS_OK ? status : LIB_STATUS_INVALID_ARGUMENT;
    if (processor->get_watchpoint == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    processor->get_watchpoint(machine->executor_cpu_execution,
        (x86_core_cpu_watchpoint)kind, out_enabled, out_address);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_apply_entry_plan(x86_core_machine *machine,
    const x86_core_machine_entry_plan *plan)
{
    x86_core_cpu_prepared_entry *candidate = LIB_NULL;
    x86_core_machine_memory_route route;
    lib_size index;
    lib_u32 expected_physical;
    lib_status status;

    if (machine == LIB_NULL || plan == LIB_NULL ||
        plan->preload_count > X86_CORE_MACHINE_ENTRY_PLAN_PRELOAD_CAPACITY ||
        (plan->preload_count != 0u && plan->preloads == LIB_NULL) ||
        (plan->entry_route != X86_CORE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM &&
         plan->entry_route != X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED || machine->entry_plan_applied) {
        return LIB_STATUS_INVALID_STATE;
    }
    expected_physical = ((lib_u32)plan->state.cs << 4) + plan->state.ip;
    if (plan->entry_physical != expected_physical)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->prepare_entry == LIB_NULL || processor->finish_entry == LIB_NULL)
        return LIB_STATUS_UNSUPPORTED;
    status = processor->prepare_entry(machine->executor_cpu_execution,
        &plan->state, &candidate);
    if (status != LIB_STATUS_OK) return status;
    if (x86_core_machine_memory_query(machine,
            plan->entry_physical, 1u, X86_CORE_MACHINE_MEMORY_ACCESS_READ, &route) !=
            LIB_STATUS_OK || route != plan->entry_route) {
        goto invalid_plan;
    }
    for (index = 0u; index < plan->preload_count; ++index) {
        const x86_core_machine_entry_plan_preload *preload = &plan->preloads[index];
        lib_size prior;

        if (preload->bytes == LIB_NULL || preload->byte_count == 0u ||
            x86_core_machine_memory_query(machine, preload->physical,
                preload->byte_count, X86_CORE_MACHINE_MEMORY_ACCESS_WRITE, &route) !=
                LIB_STATUS_OK || route != X86_CORE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM) {
            goto invalid_plan;
        }
        for (prior = 0u; prior < index; ++prior) {
            const x86_core_machine_entry_plan_preload *other = &plan->preloads[prior];
            lib_u64 preload_end = (lib_u64)preload->physical + preload->byte_count;
            lib_u64 other_end = (lib_u64)other->physical + other->byte_count;

            if ((lib_u64)preload->physical < other_end &&
                (lib_u64)other->physical < preload_end) {
                goto invalid_plan;
            }
        }
    }
    processor->finish_entry(candidate, LIB_TRUE);
    for (index = 0u; index < plan->preload_count; ++index) {
        const x86_core_machine_entry_plan_preload *preload = &plan->preloads[index];

        status = x86_core_machine_memory_write(machine, preload->physical,
            preload->bytes, preload->byte_count);
        if (status != LIB_STATUS_OK) return status;
    }
    machine->entry_plan_applied = LIB_TRUE;
    return LIB_STATUS_OK;

invalid_plan:
    processor->finish_entry(candidate, LIB_FALSE);
    return LIB_STATUS_INVALID_ARGUMENT;
}

lib_status x86_core_machine_signal_soft_processor_reset(x86_core_machine *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->execution_request_soft_reset == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->execution_request_soft_reset(machine->executor_cpu_execution);
}

lib_status x86_core_machine_set_smi(x86_core_machine *machine, lib_bool asserted)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->set_smi == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->set_smi(machine->executor_cpu_execution, asserted);
}

lib_status x86_core_machine_set_stop_clock(x86_core_machine *machine, lib_bool asserted)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->set_stop_clock == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->set_stop_clock(machine->executor_cpu_execution, asserted);
}

lib_status x86_core_machine_set_clock_running(x86_core_machine *machine, lib_bool running)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->set_clock_running == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->set_clock_running(machine->executor_cpu_execution, running);
}

lib_status x86_core_machine_set_flush(x86_core_machine *machine, lib_bool asserted)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->set_flush == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    return processor->set_flush(machine->executor_cpu_execution, asserted);
}

lib_status x86_core_machine_get_fpu_profile(
    const x86_core_machine *machine, x86_fpu_profile *out_profile)
{
    if (machine == LIB_NULL || out_profile == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (processor->fpu_profile == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    *out_profile = processor->fpu_profile(machine->fpu);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_get_fpu_state(
    const x86_core_machine *machine, x86_fpu_state *out_state)
{
    if (machine == LIB_NULL || out_state == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (processor->fpu_state == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    processor->fpu_state(machine->fpu, out_state);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_get_cpu_diagnostic(
    const x86_core_machine *machine, x86_core_cpu_diagnostic *out_diagnostic)
{
    if (machine == LIB_NULL || out_diagnostic == LIB_NULL ||
        machine->lifecycle == X86_CORE_MACHINE_INITIALIZED ||
        machine->lifecycle == X86_CORE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (processor->diagnostic == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    processor->diagnostic(machine, out_diagnostic);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_capture_observation(
    const x86_core_machine *machine, x86_core_machine_observation *out_observation)
{
    if (machine == LIB_NULL || out_observation == LIB_NULL ||
        machine->lifecycle == X86_CORE_MACHINE_INITIALIZED ||
        machine->lifecycle == X86_CORE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (processor->diagnostic == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    out_observation->lifecycle = machine->lifecycle;
    out_observation->elapsed_ticks = machine->elapsed_ticks;
    if (x86_core_machine_get_cpu_state(machine, &out_observation->cpu) !=
            LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_STATE;
    }
    processor->diagnostic(machine, &out_observation->diagnostic);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_set_retirement_observation_provider(
    x86_core_machine *machine,
    const x86_core_machine_retirement_observation_provider *provider)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED) return LIB_STATUS_INVALID_STATE;
    if (provider != LIB_NULL && provider->callback == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (processor->observe_retirement == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
    lib_memory_set(&machine->retirement_observation.provider, 0,
        sizeof(machine->retirement_observation.provider));
    if (provider != LIB_NULL) machine->retirement_observation.provider = *provider;
    machine->retirement_observation.pending = LIB_FALSE;
    processor->observe_retirement(machine, provider != LIB_NULL);
    return LIB_STATUS_OK;
}
