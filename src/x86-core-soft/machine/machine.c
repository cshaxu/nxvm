#include "lib/types/types_interface.h"

#include "x86-core-soft/machine/machine.h"
#include "x86-core-soft/cpu/cpu_interface.h"

lib_u32 x86_core_machine_linear_pc(const x86_core_machine *machine)
{
    return x86_core_cpu_linear_pc(machine->executor_cpu_execution);
}

static lib_i32 x86_core_machine_retirement_qualification_contains(
    const x86_core_machine *machine);

lib_bool x86_core_machine_retirement_time_is_qualified(const x86_core_machine *machine)
{
    return machine != LIB_NULL &&
        (machine->retirement_time_contract != X86_CORE_MACHINE_RETIREMENT_TIME_PHYSICAL ||
        (machine->time_axis.kind == X86_CORE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL &&
         !x86_core_cpu_capture_timing(machine->executor_cpu_execution).
             source_timing_unallocated &&
         x86_core_machine_retirement_qualification_contains(machine)));
}

static void x86_core_machine_begin_retirement_wait(x86_core_machine *machine,
    lib_u64 wait_ticks, lib_u64 completion_ticks, lib_u64 source_ticks,
    lib_bool retires)
{
    machine->cpu_retirement_wait_pending = LIB_TRUE;
    machine->cpu_retirement_wait_ticks = wait_ticks;
    machine->cpu_retirement_completion_ticks = completion_ticks;
    machine->cpu_retirement_source_ticks = source_ticks;
    machine->cpu_retirement_wait_retires = retires;
}

/* A board may consume shutdown through its one owned reset.  Otherwise Core
 * returns the established shutdown boundary without publishing more time. */
static lib_bool x86_core_machine_finish_shutdown(x86_core_machine *machine,
    x86_core_machine_run_result *result)
{
    if (!x86_core_cpu_is_system_waiting(machine->executor_cpu_execution) &&
        machine->attachment.shutdown_reset != LIB_NULL &&
        machine->attachment.shutdown_reset(machine->attachment.context)) {
        return LIB_FALSE;
    }
    result->detail = VCPUINS_EXCEPT_SHUTDOWN;
    return LIB_TRUE;
}

static lib_u32 x86_core_machine_resolve_ticks_per_instruction(lib_u32 ticks)
{
    return ticks == 0u ? 1u : ticks;
}

static void x86_core_machine_resolve_instruction_timing(
    x86_core_cpu_instruction_timing *out_timing,
    const x86_core_cpu_instruction_timing *timing, lib_u32 legacy_base)
{
    *out_timing = *timing;
    if (out_timing->base_ticks == 0u) {
        out_timing->base_ticks = x86_core_machine_resolve_ticks_per_instruction(
            legacy_base);
    }
}

static lib_i32 x86_core_machine_retirement_qualification_contains(
    const x86_core_machine *machine)
{
    lib_size index;

    if (machine == LIB_NULL || !machine->retirement_eligibility_key_valid) return 0;
    for (index = 0u; index < machine->retirement_qualification_count; ++index) {
        const x86_core_machine_retirement_eligibility_key *candidate =
            &machine->retirement_qualification[index];
        const x86_core_machine_retirement_eligibility_key *key =
            &machine->retirement_eligibility_key;
        if (candidate->cpu_profile == key->cpu_profile &&
            candidate->timing_origin == key->timing_origin &&
            candidate->source_timing_form_id == key->source_timing_form_id &&
            candidate->opcode == key->opcode &&
            candidate->escape_opcode == key->escape_opcode &&
            candidate->modrm_form == key->modrm_form &&
            candidate->modrm_extension == key->modrm_extension &&
            candidate->control_outcome == key->control_outcome &&
            candidate->next_lexeme_components == key->next_lexeme_components &&
            candidate->repeat_phase == key->repeat_phase &&
            candidate->cpl == key->cpl &&
            candidate->protected_mode == key->protected_mode &&
            candidate->virtual_8086_mode == key->virtual_8086_mode &&
            candidate->operand_size_32 == key->operand_size_32 &&
            candidate->address_size_32 == key->address_size_32 &&
            candidate->lock_prefix == key->lock_prefix &&
            candidate->repeat_prefix == key->repeat_prefix) {
            return 1;
        }
    }
    return 0;
}
lib_status x86_core_machine_get_cpu_state(
    const x86_core_machine *machine,
    x86_core_cpu_state *out_state)
{
    if (machine == LIB_NULL || out_state == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (machine->lifecycle == X86_CORE_MACHINE_INITIALIZED ||
        machine->lifecycle == X86_CORE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }
    x86_core_cpu_capture_state(machine->executor_cpu_execution, out_state);
    return LIB_STATUS_OK;
}

lib_u32 x86_core_machine_execution_capabilities(void)
{
    return X86_CORE_MACHINE_CAP_INSTRUCTION_BUDGET |
        X86_CORE_MACHINE_CAP_RETIREMENT_OBSERVATION;
}

lib_status x86_core_machine_neutral_create_with_test_allocation(
    const x86_core_machine_executor_config *config,
    x86_core_machine_memory_test_allocation *test_allocation,
    x86_core_machine **out_machine)
{
    x86_core_machine *machine;
    x86_core_cpu_instruction_timing instruction_timing;
    lib_size memory_bytes;

    if (out_machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_machine = LIB_NULL;
    if (!x86_core_machine_neutral_config_is_valid(config))
        return LIB_STATUS_INVALID_ARGUMENT;
    if ((config->required_capabilities & ~x86_core_machine_execution_capabilities()) != 0u)
        return LIB_STATUS_UNSUPPORTED;
    memory_bytes = config->memory_bytes;

    machine = (x86_core_machine *)lib_allocate_zero(1u, sizeof(*machine));
    if (machine == LIB_NULL) {
        return LIB_STATUS_NO_MEMORY;
    }

    machine->lifecycle = X86_CORE_MACHINE_INITIALIZED;
    machine->invalidate_view = x86_core_cpu_execution_invalidate_memory_view;
    machine->invalidate_prefetch = x86_core_cpu_execution_invalidate_prefetch;
    machine->cpu_profile = config->cpu_profile;
    machine->retirement_time_contract = config->retirement_time_contract;
    machine->transaction_contract = config->transaction_contract;
    machine->time_axis = config->time_axis;
    machine->l1_compatibility_policy = config->l1_compatibility_policy;
    machine->dma_cycle_bus_ready = LIB_TRUE;
    machine->cpu_cycle_bus_ready = LIB_TRUE;
    if (config->retirement_qualification != LIB_NULL) {
        machine->retirement_qualification_count =
            config->retirement_qualification->entry_count;
        lib_memory_copy(machine->retirement_qualification,
            config->retirement_qualification->entries,
            machine->retirement_qualification_count *
                sizeof(machine->retirement_qualification[0]));
    }
    machine->cpu_80386_cr_mov_ignores_mod =
        config->cpu_80386_cr_mov_ignores_mod;
    machine->protected_data_reload_policy = config->protected_data_reload_policy;
    x86_core_machine_resolve_instruction_timing(&instruction_timing,
        &config->instruction_timing, config->ticks_per_instruction);
    machine->maximum_instruction_ticks = x86_core_cpu_timing_maximum_ticks(
        machine->cpu_profile, &instruction_timing);
    if (x86_core_machine_clock_domain_initialize(&machine->provider_clock,
            &config->provider_clock) != LIB_STATUS_OK) {
        lib_release(machine);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    {
        lib_status status = x86_fpu_create(config->fpu_profile, &machine->fpu);
        if (status != LIB_STATUS_OK) {
            lib_release(machine);
            return status;
        }
    }
    lib_atomic_i32_initialize(&machine->stop_requested, 0);
    lib_atomic_i32_initialize(&machine->destroy_pending, 0);
    x86_core_machine_trace_initialize(machine);
    x86_core_machine_transaction_initialize(&machine->transaction);
#if X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED
    x86_core_machine_transaction_bind_trace(&machine->transaction,
        x86_core_machine_transaction_trace, machine);
#endif
    x86_core_machine_cpu_diagnostic_initialize(machine);
    x86_core_machine_retirement_observation_initialize(machine);

    {
        lib_status status = x86_core_cpu_create(&x86_core_machine_cpu_bus,
            machine, &machine->executor_cpu_execution);

        if (status != LIB_STATUS_OK) {
            x86_fpu_destroy(machine->fpu);
            lib_release(machine);
            return status;
        }
    }
    x86_core_cpu_execution_context_bind_profiles(
        machine->executor_cpu_execution, machine->cpu_profile,
        x86_fpu_get_profile(machine->fpu), machine->cpu_80386_cr_mov_ignores_mod,
        machine->protected_data_reload_policy,
        &instruction_timing);
    x86_core_cpu_execution_context_bind_fpu(
        machine->executor_cpu_execution, machine->fpu);
    {
        lib_bool needed = X86_CORE_MACHINE_RUNTIME_TRACE_ENABLED ||
            machine->transaction_contract.external_cycle_timing.page_bytes != 0u;
        /* Empty ranges have first > last. The zeroed machine supplies last. */
        machine->wait_range[X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY].first = LIB_UINT32_MAX;
        machine->wait_range[X86_CORE_CPU_EXTERNAL_CYCLE_SPACE_PORT].first = LIB_UINT32_MAX;
        for (lib_size i = 0u; i < X86_CORE_MACHINE_EXTERNAL_ACCESS_WAIT_WINDOW_CAPACITY; ++i) {
            const x86_core_machine_external_access_wait_window *window =
                &machine->transaction_contract.external_access_wait_windows[i];
            if (window->wait_ticks == 0u) continue;
            needed = LIB_TRUE;
            if (window->first_address < machine->wait_range[window->space].first)
                machine->wait_range[window->space].first = window->first_address;
            if (window->last_address > machine->wait_range[window->space].last)
                machine->wait_range[window->space].last = window->last_address;
        }
        x86_core_cpu_execution_context_bind_external_cycle_provider(
            machine->executor_cpu_execution,
            needed ? x86_core_machine_cpu_external_cycle_trace : LIB_NULL,
            needed ? machine : LIB_NULL);
    }
    x86_core_cpu_execution_context_bind_diagnostic_provider(
        machine->executor_cpu_execution,
        machine->retirement_time_contract == X86_CORE_MACHINE_RETIREMENT_TIME_PHYSICAL ?
            &x86_core_machine_cpu_diagnostic_provider :
            &x86_core_machine_cpu_fault_diagnostic_provider,
        machine);
    x86_core_cpu_state_initialize(machine->executor_cpu_execution);
    machine->executor_port = x86_core_port_map_create();
    if (machine->executor_port == LIB_NULL) {
        x86_core_machine_destroy(machine);
        return LIB_STATUS_NO_MEMORY;
    }
    if (test_allocation != LIB_NULL) ++test_allocation->attempts;
    if (test_allocation == LIB_NULL || !test_allocation->fail)
        machine->executor_memory = x86_core_memory_map_create(memory_bytes,
            config->address_decode, x86_core_machine_cpu_bus_snoop_write, machine);
    if (machine->executor_memory == LIB_NULL) {
        x86_core_machine_destroy(machine);
        return LIB_STATUS_NO_MEMORY;
    }
    *out_machine = machine;
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_neutral_create(
    const x86_core_machine_executor_config *config, x86_core_machine **out_machine)
{
    return x86_core_machine_neutral_create_with_test_allocation(config,
        LIB_NULL, out_machine);
}

/* An 8042 reset pulse resets the processor only.  Preserve RAM, board state
 * and scheduled device work; discard only incomplete CPU execution state. */
static lib_status x86_core_machine_processor_reset(x86_core_machine *machine,
    x86_core_cpu_reset_kind kind)
{
    lib_status status;

    if (kind == X86_CORE_CPU_RESET_SOFT) {
        status = x86_core_cpu_state_soft_reset(machine->executor_cpu_execution);
        if (status != LIB_STATUS_OK) return status;
    } else {
        x86_core_cpu_state_reset(machine->executor_cpu_execution);
    }
    machine->cpu_retirement_wait_pending = LIB_FALSE;
    machine->cpu_retirement_wait_ticks = 0u;
    machine->cpu_retirement_completion_ticks = 0u;
    machine->cpu_retirement_source_ticks = 0u;
    machine->cpu_retirement_wait_retires = LIB_FALSE;
    x86_core_machine_external_cycle_invalidate(&machine->transaction.external_cycle);
    machine->external_cycle_round_ticks = 0u;
    machine->bus_invalidation_cycles = 0u;
    machine->transaction.bus_invalidation_seen = LIB_FALSE;
    machine->external_cycle_round_overflow = LIB_FALSE;
    machine->retirement_eligibility_key_valid = LIB_FALSE;
    machine->fault_detail = 0u;
    return LIB_STATUS_OK;
}

static lib_status x86_core_machine_run_fault(x86_core_machine *machine, lib_u32 detail)
{
    const lib_status status = x86_core_machine_report_fault(machine, detail);
    return status == LIB_STATUS_OK ? LIB_STATUS_INTERNAL_ERROR : status;
}

/* Source ticks describe the whole instruction. Only the unfinished ticks
 * advance the clock here. Any following event is a separate publication. */
static lib_status x86_core_machine_retire(x86_core_machine *machine,
    x86_core_machine_run_result *result, lib_u64 ticks)
{
    if (machine->retirement_observation.provider.callback != LIB_NULL)
        x86_core_machine_retirement_observation_publish(machine,
            machine->cpu_retirement_source_ticks);
    if (!x86_core_machine_retirement_time_is_qualified(machine))
        return x86_core_machine_run_fault(machine, 0x54494d55u);

    ++result->executed;
    result->ticks += ticks;
    if (x86_core_machine_publish_elapsed_ticks(machine, ticks,
            X86_CORE_MACHINE_TIME_PUBLICATION_CPU_RETIREMENT) != LIB_STATUS_OK) {
        if (machine->cpu_retirement_wait_pending) return LIB_STATUS_INTERNAL_ERROR;
        return x86_core_machine_run_fault(machine, 0x54494d45u);
    }
    machine->cpu_retirement_source_ticks = 0u;
    result->elapsed_ticks = machine->elapsed_ticks;
    return LIB_STATUS_OK;
}

static lib_status x86_core_machine_execute_budget(
    x86_core_machine *machine,
    x86_core_machine_run_budget budget,
    x86_core_machine_run_result *result)
{
    result->reason = X86_CORE_MACHINE_STOP_NONE;
    result->executed = 0u;
    result->ticks = 0u;
    result->elapsed_ticks = machine->elapsed_ticks;
    result->linear_pc = x86_core_machine_linear_pc(machine);
    result->detail = 0u;

    if (machine->lifecycle == X86_CORE_MACHINE_FAULTED) {
        return LIB_STATUS_INTERNAL_ERROR;
    }

    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (budget.instructions == 0u && budget.ticks == 0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_ACQUIRE)) {
        return x86_core_machine_stop_run(machine, result);
    }

    machine->lifecycle = X86_CORE_MACHINE_RUNNING;
    {
        x86_core_cpu_timing_result timing_result = {0};

        /* A resumed retirement borrows the last completed CPU round. */
        if (machine->cpu_retirement_wait_pending)
            timing_result = x86_core_cpu_capture_timing(machine->executor_cpu_execution);
        while ((machine->cpu_retirement_wait_pending || budget.instructions == 0u ||
                result->executed < budget.instructions) &&
               (budget.ticks == 0u || result->ticks < budget.ticks)) {
            const lib_bool cpu_fault_pending = machine->fault_detail != 0u;

            if (machine->lifecycle == X86_CORE_MACHINE_FAULTED) {
                return LIB_STATUS_INTERNAL_ERROR;
            }
            /* Only an explicit board binding converts shutdown to CPU reset. */
            if (x86_core_cpu_is_shutdown(machine->executor_cpu_execution) &&
                machine->attachment.shutdown_reset != LIB_NULL &&
                machine->attachment.shutdown_reset(machine->attachment.context) &&
                x86_core_cpu_execution_consume_shutdown_request(
                    machine->executor_cpu_execution)) {
                machine->lifecycle = X86_CORE_MACHINE_PAUSED;
                const lib_status status = x86_core_machine_processor_reset(machine,
                    X86_CORE_CPU_RESET_HARD);
                if (status != LIB_STATUS_OK) return status;
                machine->lifecycle = X86_CORE_MACHINE_STOPPED;
                result->reason = X86_CORE_MACHINE_STOP_RESET_REQUESTED;
                result->linear_pc = x86_core_machine_linear_pc(machine);
                return LIB_STATUS_OK;
            }
            if (x86_core_cpu_execution_consume_debug_pause_request(
                    machine->executor_cpu_execution)) {
                return x86_core_machine_complete_run_boundary(machine, result,
                    X86_CORE_MACHINE_STOP_PAUSED);
            }
            if (lib_atomic_i32_load_explicit(&machine->stop_requested, LIB_MEMORY_ORDER_ACQUIRE) ||
                (!cpu_fault_pending && x86_core_cpu_execution_consume_stop_request(
                    machine->executor_cpu_execution))) {
                machine->lifecycle = X86_CORE_MACHINE_PAUSED;
                return x86_core_machine_stop_run(machine, result);
            }
            {
                const x86_core_cpu_reset_kind reset =
                    x86_core_cpu_execution_consume_reset_request(machine->executor_cpu_execution);

                if (reset != X86_CORE_CPU_RESET_NONE) {
                    const lib_status status = x86_core_machine_processor_reset(machine, reset);

                    if (status != LIB_STATUS_OK) return status;
                    machine->lifecycle = X86_CORE_MACHINE_STOPPED;
                    result->reason = X86_CORE_MACHINE_STOP_RESET_REQUESTED;
                    result->linear_pc = x86_core_machine_linear_pc(machine);
                    return LIB_STATUS_OK;
                }
            }
            if (machine->transaction_contract.refresh_cycle_source_ticks != 0u)
                x86_core_machine_refresh_hold_advance(machine, 0u);
            if (machine->refresh_cycle_ticks_remaining != 0u) {
                lib_u64 ticks = machine->refresh_cycle_ticks_remaining;

                if (budget.ticks != 0u && ticks > budget.ticks - result->ticks)
                    ticks = budget.ticks - result->ticks;
                if (LIB_UINT64_MAX - result->ticks < ticks ||
                    LIB_UINT64_MAX - machine->elapsed_ticks < ticks) {
                    return x86_core_machine_run_fault(machine, 0x54494d45u);
                }
                if (x86_core_machine_publish_elapsed_ticks(machine, ticks,
                        X86_CORE_MACHINE_TIME_PUBLICATION_DEADLINE) != LIB_STATUS_OK)
                    return LIB_STATUS_INTERNAL_ERROR;
                result->ticks += ticks;
                result->elapsed_ticks = machine->elapsed_ticks;
                continue;
            }
            const lib_bool held =
                (machine->attachment.cpu_hold_asserted != LIB_NULL &&
                 machine->attachment.cpu_hold_asserted(machine->attachment.context)) ||
                (machine->cpu_retirement_wait_pending &&
                 machine->transaction_contract.cpu_cycle_bus_ready_gate_enabled &&
                 !machine->cpu_cycle_bus_ready);
            if (held || (machine->cpu_retirement_wait_pending &&
                         machine->cpu_retirement_wait_ticks != 0u)) {
                if (result->ticks == LIB_UINT64_MAX || machine->elapsed_ticks == LIB_UINT64_MAX)
                    return x86_core_machine_run_fault(machine, 0x54494d45u);
                ++result->ticks;
                /* HOLD and an unready bus stall the retirement countdown. */
                if (!held) --machine->cpu_retirement_wait_ticks;
                if (x86_core_machine_publish_elapsed_ticks(machine, 1u,
                        X86_CORE_MACHINE_TIME_PUBLICATION_EXTERNAL_WAIT) != LIB_STATUS_OK)
                    return LIB_STATUS_INTERNAL_ERROR;
                result->elapsed_ticks = machine->elapsed_ticks;
                if (held) continue;
                if (machine->cpu_profile != X86_CORE_CPU_PROFILE_V30 &&
                    machine->cpu_retirement_wait_retires &&
                    x86_core_cpu_is_halted(machine->executor_cpu_execution))
                    return x86_core_machine_complete_run_boundary(machine, result,
                        X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
                if (machine->cpu_retirement_wait_ticks != 0u) continue;
            }
            if (machine->cpu_retirement_wait_pending) {
                const lib_u64 event_ticks = machine->cpu_retirement_wait_retires ?
                    timing_result.event_ticks : 0u;
                const lib_u64 retiring_ticks = machine->cpu_retirement_completion_ticks >= event_ticks ?
                    machine->cpu_retirement_completion_ticks - event_ticks : 0u;

                if (event_ticks > machine->cpu_retirement_completion_ticks ||
                    LIB_UINT64_MAX - result->ticks < machine->cpu_retirement_completion_ticks ||
                    LIB_UINT64_MAX - machine->elapsed_ticks <
                        machine->cpu_retirement_completion_ticks) {
                    return x86_core_machine_run_fault(machine, 0x54494d45u);
                }
                if (machine->cpu_retirement_wait_retires && budget.ticks != 0u &&
                    retiring_ticks > budget.ticks - result->ticks) {
                    if (machine->maximum_instruction_ticks == 0u &&
                        result->ticks < budget.ticks) {
                        const lib_u64 ticks = budget.ticks - result->ticks;

                        if (x86_core_machine_publish_elapsed_ticks(machine, ticks,
                                X86_CORE_MACHINE_TIME_PUBLICATION_CPU_EXECUTION) != LIB_STATUS_OK) {
                            return x86_core_machine_run_fault(machine, 0x54494d55u);
                        }
                        machine->cpu_retirement_completion_ticks -= ticks;
                        result->ticks += ticks;
                    }
                    machine->lifecycle = X86_CORE_MACHINE_PAUSED;
                    result->reason = X86_CORE_MACHINE_STOP_BUDGET;
                    result->linear_pc = x86_core_machine_linear_pc(machine);
                    result->elapsed_ticks = machine->elapsed_ticks;
                    return LIB_STATUS_OK;
                }
                if (!machine->cpu_retirement_wait_retires) {
                    lib_u64 event_ticks = machine->cpu_retirement_completion_ticks;

                    if (budget.ticks != 0u && event_ticks > budget.ticks - result->ticks)
                        event_ticks = budget.ticks - result->ticks;

                    if (event_ticks != 0u) {
                        if (x86_core_machine_publish_elapsed_ticks(machine, event_ticks,
                                X86_CORE_MACHINE_TIME_PUBLICATION_CPU_EVENT) != LIB_STATUS_OK)
                            return LIB_STATUS_INTERNAL_ERROR;
                        result->ticks += event_ticks;
                        result->elapsed_ticks = machine->elapsed_ticks;
                    }
                    machine->cpu_retirement_completion_ticks -= event_ticks;
                    if (machine->cpu_retirement_completion_ticks != 0u) continue;
                    machine->cpu_retirement_wait_pending = LIB_FALSE;
                    machine->cpu_retirement_source_ticks = 0u;
                    if (cpu_fault_pending)
                        return x86_core_machine_run_fault(machine, machine->fault_detail);
                    if (x86_core_cpu_is_shutdown(machine->executor_cpu_execution)) {
                        if (x86_core_machine_finish_shutdown(machine, result))
                            return x86_core_machine_complete_run_boundary(machine, result,
                                X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
                        continue;
                    }
                    machine->lifecycle = X86_CORE_MACHINE_PAUSED;
                    result->reason = (x86_core_cpu_is_system_waiting(machine->executor_cpu_execution) ||
                        x86_core_cpu_execution_consume_wait_stall(machine->executor_cpu_execution)) ?
                        X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT : X86_CORE_MACHINE_STOP_BUDGET;
                    result->linear_pc = x86_core_machine_linear_pc(machine);
                    result->elapsed_ticks = machine->elapsed_ticks;
                    return LIB_STATUS_OK;
                }
                const lib_status status = x86_core_machine_retire(machine, result,
                    retiring_ticks);
                if (status != LIB_STATUS_OK) return status;
                machine->cpu_retirement_completion_ticks = event_ticks;
                machine->cpu_retirement_wait_retires = LIB_FALSE;
                if (event_ticks != 0u) continue;
                machine->cpu_retirement_wait_pending = LIB_FALSE;
                if (cpu_fault_pending)
                    return x86_core_machine_run_fault(machine, machine->fault_detail);
                goto retirement_complete;
            }
            if (budget.ticks != 0u && machine->maximum_instruction_ticks >
                budget.ticks - result->ticks) {
                return x86_core_machine_complete_run_boundary(machine, result,
                    X86_CORE_MACHINE_STOP_BUDGET);
            }
            {
                lib_bool was_halted = x86_core_cpu_is_halted(
                    machine->executor_cpu_execution);

                machine->external_cycle_round_ticks = 0u;
                /* A completed instruction round cannot inherit an undeclared
                 * external-cycle overlap into the next CPU refresh. */
                x86_core_machine_external_cycle_invalidate(&machine->transaction.external_cycle);
                x86_core_cpu_execution_refresh(machine->executor_cpu_execution);
                if (machine->lifecycle == X86_CORE_MACHINE_FAULTED) {
                    return LIB_STATUS_INTERNAL_ERROR;
                }
                timing_result = x86_core_cpu_capture_timing(machine->executor_cpu_execution);
                if ((machine->fault_detail != 0u ||
                    timing_result.event_ticks != 0u ||
                    x86_core_cpu_execution_consume_instruction_fault_delivery(
                        machine->executor_cpu_execution)) &&
                    timing_result.ticks == 0u) {
                    const lib_u64 event_ticks = timing_result.event_ticks;

                    /* Committed entry did not retire the interrupted/faulting
                     * instruction. Its CPU subtotal and separate board wait use
                     * the existing pending owner without synthetic retirement. */
                    if (machine->external_cycle_round_overflow) {
                        return x86_core_machine_run_fault(machine, 0x54494d45u);
                    }
                    if (machine->external_cycle_round_ticks != 0u || event_ticks != 0u) {
                        x86_core_machine_begin_retirement_wait(machine,
                            machine->external_cycle_round_ticks, event_ticks, 0u, LIB_FALSE);
                        continue;
                    }
                    if (machine->fault_detail != 0u)
                        return x86_core_machine_run_fault(machine, machine->fault_detail);
                    if (!x86_core_cpu_is_shutdown(machine->executor_cpu_execution)) {
                        machine->lifecycle = X86_CORE_MACHINE_PAUSED;
                        result->reason = X86_CORE_MACHINE_STOP_BUDGET;
                        result->linear_pc = x86_core_machine_linear_pc(machine);
                        result->elapsed_ticks = machine->elapsed_ticks;
                        return LIB_STATUS_OK;
                    }
                }
                if (x86_core_cpu_is_shutdown(machine->executor_cpu_execution)) {
                    if (x86_core_machine_finish_shutdown(machine, result))
                        return x86_core_machine_complete_run_boundary(machine, result,
                            X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
                    continue;
                }
                /* Neither a stalled WAIT nor a still-halted CPU retired. */
                if (x86_core_cpu_execution_consume_wait_stall(machine->executor_cpu_execution) ||
                    (was_halted && x86_core_cpu_is_halted(machine->executor_cpu_execution))) {
                    return x86_core_machine_complete_run_boundary(machine, result,
                        X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
                }
                if (machine->fault_detail == 0u &&
                    machine->transaction_contract.cpu_prefetch_reservation_enabled &&
                    !x86_core_cpu_is_system_waiting(machine->executor_cpu_execution)) {
                    x86_core_cpu_execution_reserve_prefetch(
                        machine->executor_cpu_execution);
                }
            }
            {
                lib_u64 instruction_ticks;

                if (timing_result.ticks == 0u ||
                    machine->external_cycle_round_overflow) {
                    return x86_core_machine_run_fault(machine, 0x54494d45u);
                }
                instruction_ticks = timing_result.ticks;
                if (!x86_core_cpu_timing_add_ticks(&instruction_ticks, timing_result.event_ticks) ||
                    !x86_core_cpu_timing_add_ticks(&instruction_ticks,
                        machine->external_cycle_round_ticks) ||
                    LIB_UINT64_MAX - result->ticks < instruction_ticks ||
                    LIB_UINT64_MAX - machine->elapsed_ticks < instruction_ticks) {
                    return x86_core_machine_run_fault(machine, 0x54494d45u);
                }
                /* The verified-physical contract and an explicit observer
                 * consume this copied identity. Deterministic machines with
                 * no observer are already qualified by their contract. */
                if (machine->retirement_time_contract ==
                        X86_CORE_MACHINE_RETIREMENT_TIME_PHYSICAL ||
                    machine->retirement_observation.provider.callback != LIB_NULL) {
                    x86_core_machine_retirement_observation_capture_eligibility_key(machine);
                }
                if (machine->maximum_instruction_ticks == 0u ||
                    machine->external_cycle_round_ticks != 0u || timing_result.event_ticks != 0u) {
                    x86_core_machine_begin_retirement_wait(machine,
                        machine->external_cycle_round_ticks,
                        instruction_ticks - machine->external_cycle_round_ticks,
                        machine->maximum_instruction_ticks == 0u ?
                            timing_result.ticks : instruction_ticks, LIB_TRUE);
                    continue;
                }
                machine->cpu_retirement_source_ticks = instruction_ticks;
                const lib_status status = x86_core_machine_retire(machine, result,
                    instruction_ticks);
                if (status != LIB_STATUS_OK) return status;
                if (machine->fault_detail != 0u)
                    return x86_core_machine_run_fault(machine, machine->fault_detail);
            }
retirement_complete:
            if (x86_core_cpu_execution_consume_debug_pause_request(
                    machine->executor_cpu_execution)) {
                return x86_core_machine_complete_run_boundary(machine, result,
                    X86_CORE_MACHINE_STOP_PAUSED);
            }
            if (x86_core_cpu_is_halted(machine->executor_cpu_execution) ||
                x86_core_cpu_is_system_waiting(machine->executor_cpu_execution)) {
                return x86_core_machine_complete_run_boundary(machine, result,
                    X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
            }
        }
        return x86_core_machine_complete_run_boundary(machine, result,
            X86_CORE_MACHINE_STOP_BUDGET);
    }
}

lib_status x86_core_machine_run(
    x86_core_machine *machine,
    x86_core_machine_run_budget budget,
    x86_core_machine_run_result *result)
{
    lib_status status;
    lib_u64 start_tick;

    if (result == LIB_NULL || !x86_core_machine_mutable_operation_is_allowed(machine)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (machine->resetting) return LIB_STATUS_INVALID_STATE;
    start_tick = machine->elapsed_ticks;
    status = x86_core_machine_execute_budget(machine, budget, result);
    /* Include partial progress even when a device faults within a slice. */
    if (machine->lifecycle == X86_CORE_MACHINE_FAULTED) {
        result->reason = X86_CORE_MACHINE_STOP_FAULT;
        result->detail = machine->fault_detail;
        result->ticks = machine->elapsed_ticks - start_tick;
        result->elapsed_ticks = machine->elapsed_ticks;
        result->linear_pc = x86_core_machine_linear_pc(machine);
        return LIB_STATUS_INTERNAL_ERROR;
    }
    return status;
}

lib_status x86_core_machine_advance_time(x86_core_machine *machine,
    lib_u64 source_ticks)
{
    if (machine == LIB_NULL || machine->retirement_time_contract ==
        X86_CORE_MACHINE_RETIREMENT_TIME_PHYSICAL ||
        !x86_core_machine_mutable_operation_is_allowed(machine) ||
        (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED)) {
        return LIB_STATUS_INVALID_STATE;
    }
    return x86_core_machine_publish_elapsed_ticks(machine, source_ticks,
        X86_CORE_MACHINE_TIME_PUBLICATION_DETERMINISTIC_ADVANCE);
}

lib_bool x86_core_machine_signal_nmi(x86_core_machine *machine)
{
    return machine != LIB_NULL &&
        x86_core_cpu_request_nmi(machine->executor_cpu_execution);
}

void x86_core_machine_signal_processor_reset(x86_core_machine *machine)
{
    if (machine != LIB_NULL)
        x86_core_cpu_execution_request_reset(machine->executor_cpu_execution);
}

lib_status x86_core_machine_set_nmi(x86_core_machine *machine, lib_bool asserted)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_cpu_set_nmi(machine->executor_cpu_execution, asserted);
}

lib_status x86_core_machine_set_nmi_mask(x86_core_machine *machine, lib_i32 masked)
{
    if (!x86_core_machine_mutable_operation_is_allowed(machine)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    x86_core_cpu_set_nmi_mask(machine->executor_cpu_execution,
        masked ? LIB_TRUE : LIB_FALSE);
    if (!masked && machine->attachment.refresh_nmi != LIB_NULL) {
        machine->attachment.refresh_nmi(machine->attachment.context);
    }
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_get_nmi_mask(const x86_core_machine *machine,
    lib_i32 *out_masked)
{
    if (machine == LIB_NULL || out_masked == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    *out_masked = x86_core_cpu_nmi_is_masked(machine->executor_cpu_execution);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_reset_processor(x86_core_machine *machine)
{
    x86_core_cpu_state_reset(machine->executor_cpu_execution);
    x86_fpu_reset(machine->fpu);
    return LIB_STATUS_OK;
}

void x86_core_machine_reset_observers(x86_core_machine *machine)
{
    x86_core_machine_cpu_diagnostic_reset(machine);
    x86_core_machine_retirement_observation_reset(machine);
}

lib_status x86_core_machine_quiesce_processor(x86_core_machine *machine)
{
    x86_core_cpu_execution_finalize(machine->executor_cpu_execution);
    return LIB_STATUS_OK;
}

void x86_core_machine_release_processor(x86_core_machine *machine)
{
    x86_core_cpu_destroy(machine->executor_cpu_execution);
    x86_fpu_destroy(machine->fpu);
}
