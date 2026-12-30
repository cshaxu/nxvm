#include "lib/types/scalar_interface.h"

#include "x86-core-base/machine/runtime_interface.h"

#define X86_CORE_BASE_MACHINE_L1_COMPATIBILITY_MAXIMUM_STEPS 16u

lib_status x86_core_base_machine_set_dma_bus_ready(x86_core_base_machine_context *machine, lib_i32 ready)
{
    if (!x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !machine->transaction_contract.dma_cycle_bus_ready_gate_enabled) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    machine->dma_cycle_bus_ready = ready ? LIB_TRUE : LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_set_cpu_bus_ready(x86_core_base_machine_context *machine, lib_i32 ready)
{
    if (!x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !machine->transaction_contract.cpu_cycle_bus_ready_gate_enabled) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    machine->cpu_cycle_bus_ready = ready ? LIB_TRUE : LIB_FALSE;
    return LIB_STATUS_OK;
}

static inline void x86_core_base_machine_select_deadline(const x86_core_base_machine_context *machine,
    x86_core_base_machine_attachment_deadline_observation *deadline)
{
    lib_u8 row;
    lib_bool immediate_due = LIB_FALSE;
    lib_u64 source_ticks = x86_core_base_machine_processor_clock.deadline == LIB_NULL ?
        0u : x86_core_base_machine_processor_clock.deadline(machine, &immediate_due);

    *deadline = (x86_core_base_machine_attachment_deadline_observation){0};
    if (source_ticks > LIB_UINT64_MAX - machine->elapsed_ticks) source_ticks = 0u;
    /* The row stays asserted until completion. Only an ungranted request
     * needs one-tick service; an occupied bus has its own deadline. */
    if (machine->refresh_cycle_ticks_remaining != 0u) {
        if (source_ticks == 0u || machine->refresh_cycle_ticks_remaining < source_ticks)
            source_ticks = machine->refresh_cycle_ticks_remaining;
    } else if (machine->attachment.refresh_request != LIB_NULL &&
        machine->attachment.refresh_request(machine->attachment.context, &row)) {
        source_ticks = 1u;
    }
    if (machine->attachment.deadline != LIB_NULL)
        machine->attachment.deadline(machine->attachment.context,
            machine->elapsed_ticks, deadline);
    if (immediate_due) deadline->immediate_due = LIB_TRUE;
    if (source_ticks != 0u &&
        (deadline->source_ticks == 0u || source_ticks < deadline->source_ticks))
        deadline->source_ticks = source_ticks;
}

void x86_core_base_machine_capture_time_observation_private(const x86_core_base_machine_context *machine,
    x86_core_base_machine_time_observation *out_observation)
{
    if (machine == LIB_NULL || out_observation == LIB_NULL) return;
    x86_core_base_machine_attachment_deadline_observation deadline;
    x86_core_base_machine_select_deadline(machine, &deadline);
    *out_observation = x86_core_base_machine_clock_observe(machine->time_axis,
        machine->elapsed_ticks, deadline);
}

static inline lib_bool x86_core_base_machine_dma_hold_supported(const x86_core_base_machine_context *machine)
{
    return (machine->retirement_time_contract == X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE ||
        machine->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286 ||
        machine->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80386 ||
        machine->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV ||
        machine->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX);
}

static lib_bool x86_core_base_machine_dma_grant_advance(x86_core_base_machine_context *machine,
    lib_u64 dma_ticks)
{
    if (x86_core_base_machine_transaction_hold_request(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA, 0u) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (x86_core_base_machine_transaction_hold_acknowledge(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA) == LIB_STATUS_OK &&
        machine->attachment.dma_advance != LIB_NULL)
        machine->attachment.dma_advance(machine->attachment.context, dma_ticks);
    x86_core_base_machine_transaction_hold_release(&machine->transaction,
        X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA);
    return LIB_TRUE;
}

lib_bool x86_core_base_machine_refresh_hold_advance(x86_core_base_machine_context *machine, lib_u64 source_ticks)
{
    lib_u8 address;

    if (machine == LIB_NULL) return LIB_FALSE;
    const lib_bool occupied = machine->refresh_cycle_ticks_remaining != 0u;
    const lib_bool pending = (!occupied || source_ticks != 0u) &&
        machine->attachment.refresh_request != LIB_NULL &&
        machine->attachment.refresh_request(machine->attachment.context, &address);
    if (occupied) {
        if (source_ticks < machine->refresh_cycle_ticks_remaining) {
            machine->refresh_cycle_ticks_remaining -= (lib_u32)source_ticks;
            return pending;
        }
        machine->refresh_cycle_ticks_remaining = 0u;
        x86_core_base_machine_transaction_commit(&machine->transaction);
        if (machine->attachment.refresh_complete != LIB_NULL)
            machine->attachment.refresh_complete(machine->attachment.context);
        x86_core_base_machine_transaction_hold_release(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_REFRESH);
        return pending;
    }
    if (!pending) return LIB_FALSE;
    if (x86_core_base_machine_transaction_hold_request(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_REFRESH, address) !=
        LIB_STATUS_OK) return pending;
    if (x86_core_base_machine_transaction_hold_acknowledge(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_REFRESH) == LIB_STATUS_OK &&
        x86_core_base_machine_transaction_begin(&machine->transaction,
            X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_REFRESH,
            X86_CORE_BASE_MACHINE_TRANSACTION_REFRESH_MEMORY_CYCLE,
            address, 0u, 0u) == LIB_STATUS_OK) {
        /* Core models bus occupation, not DRAM charge retention. */
        machine->refresh_cycle_ticks_remaining =
            machine->transaction_contract.refresh_cycle_source_ticks;
        if (machine->refresh_cycle_ticks_remaining != 0u) return pending;
        x86_core_base_machine_transaction_commit(&machine->transaction);
        if (machine->attachment.refresh_complete != LIB_NULL)
            machine->attachment.refresh_complete(machine->attachment.context);
    }
    x86_core_base_machine_transaction_hold_release(&machine->transaction,
        X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_REFRESH);
    return pending;
}

static void x86_core_base_machine_arbitration_advance(x86_core_base_machine_context *machine,
    lib_u64 source_ticks)
{
    lib_u64 dma_ticks;
    lib_bool refresh_pending;
    lib_bool observed_idle = LIB_FALSE;
    lib_bool refresh_occupied;
    lib_bool bus_used;

    machine->bus_invalidation_cycles = 0u;
    dma_ticks = machine->attachment.dma_ticks != LIB_NULL ?
        machine->attachment.dma_ticks(machine->attachment.context, source_ticks) : 0u;
    refresh_occupied = machine->refresh_cycle_ticks_remaining != 0u;
    refresh_pending = x86_core_base_machine_refresh_hold_advance(machine, source_ticks);
    refresh_occupied = refresh_occupied || machine->refresh_cycle_ticks_remaining != 0u;
    bus_used = refresh_pending || refresh_occupied;
    if (refresh_occupied) {
        /* The clock still advances; occupied intervals cannot become a later
         * DMA grant or advance a DMA service phase. */
    } else if (machine->transaction_contract.dma_cycle_wait_quanta != 0u && dma_ticks != 0u) {
        lib_u64 remaining_ticks = dma_ticks;
        while (remaining_ticks != 0u && machine->attachment.dma_request != LIB_NULL &&
            machine->attachment.dma_request(machine->attachment.context)) {
            const lib_u32 wait_ticks = machine->transaction_contract.dma_cycle_wait_quanta -
                machine->dma_cycle_wait_remaining;
            bus_used = LIB_TRUE;
            if (machine->transaction_contract.dma_cycle_bus_ready_gate_enabled &&
                !machine->dma_cycle_bus_ready)
                break;

            /* Only a service callback can change the attached request during
             * this slice. Accumulate the wait clocks before the next grant. */
            if (remaining_ticks <= wait_ticks) {
                machine->dma_cycle_wait_remaining += (lib_u32)remaining_ticks;
                break;
            }
            remaining_ticks -= (lib_u64)wait_ticks + 1u;
            machine->dma_cycle_wait_remaining += wait_ticks;
            if ((!x86_core_base_machine_dma_hold_supported(machine) ||
                 !x86_core_base_machine_dma_grant_advance(machine, 1u)) &&
                machine->attachment.dma_advance != LIB_NULL) {
                machine->attachment.dma_advance(machine->attachment.context, 1u);
            }
            machine->dma_cycle_wait_remaining = 0u;
        }
        /* No refresh or DMA service intervened between the two idle observations. */
        observed_idle = !bus_used;
    } else if (dma_ticks != 0u && x86_core_base_machine_dma_hold_supported(machine) &&
        machine->attachment.dma_request != LIB_NULL) {
        if (machine->attachment.dma_request(machine->attachment.context)) {
            if (x86_core_base_machine_dma_grant_advance(machine, dma_ticks)) {
                bus_used = LIB_TRUE;
            } else if (machine->attachment.dma_advance != LIB_NULL) {
                machine->attachment.dma_advance(machine->attachment.context, dma_ticks);
            }
        }
    } else {
        if (machine->attachment.dma_advance != LIB_NULL)
            machine->attachment.dma_advance(machine->attachment.context, dma_ticks);
    }
    if (x86_core_base_machine_processor_clock.bus != LIB_NULL)
        x86_core_base_machine_processor_clock.bus(machine, source_ticks, bus_used,
            refresh_pending, observed_idle);
    if (dma_ticks != 0u) {
        x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_DMA_ADVANCE,
            0u, (lib_u32)dma_ticks, 0u);
    }
}

static void x86_core_base_machine_advance_scheduler(x86_core_base_machine_context *machine,
    lib_u64 elapsed_ticks)
{
    const lib_u64 target_tick = machine->elapsed_ticks + elapsed_ticks;
    while (machine->elapsed_ticks < target_tick) {
        lib_u64 due_tick = target_tick;
        lib_u64 source_ticks;

        if (machine->transaction_contract.refresh_cycle_source_ticks != 0u)
            x86_core_base_machine_refresh_hold_advance(machine, 0u);
        /* No reported deadline can shorten a one-tick advance. */
        if (due_tick - machine->elapsed_ticks > 1u) {
            x86_core_base_machine_attachment_deadline_observation deadline;
            x86_core_base_machine_select_deadline(machine, &deadline);
            if (deadline.l1_compatibility || deadline.fast_advance_blocked) {
                /* A conservative owner limits this causal advance to one tick. */
                due_tick = machine->elapsed_ticks + 1u;
            } else if (!deadline.immediate_due && deadline.source_ticks != 0u &&
                deadline.source_ticks < due_tick - machine->elapsed_ticks) {
                due_tick = machine->elapsed_ticks + deadline.source_ticks;
            }
        }
        source_ticks = due_tick - machine->elapsed_ticks;
        machine->elapsed_ticks = due_tick;
        x86_core_base_machine_arbitration_advance(machine, source_ticks);
        if (machine->attachment.before_internal_advance != LIB_NULL)
            machine->attachment.before_internal_advance(machine->attachment.context,
                source_ticks, due_tick);
        if (x86_core_base_machine_processor_clock.advance != LIB_NULL)
            x86_core_base_machine_processor_clock.advance(machine, source_ticks);
        if (machine->attachment.after_internal_advance != LIB_NULL)
            machine->attachment.after_internal_advance(machine->attachment.context,
                source_ticks, due_tick);
    }
    if (machine->execution_provider != LIB_NULL &&
        machine->execution_provider->advance_time != LIB_NULL) {
        const lib_u64 provider_ticks = x86_core_base_machine_clock_domain_advance(
            &machine->provider_clock, elapsed_ticks);
        machine->execution_provider->advance_time(
            machine->execution_provider_context, provider_ticks);
    }
}

lib_status x86_core_base_machine_publish_elapsed_ticks(x86_core_base_machine_context *machine,
    lib_u64 elapsed_ticks, x86_core_base_machine_time_publication_origin origin)
{
    if (machine == LIB_NULL || elapsed_ticks == 0u ||
        LIB_UINT64_MAX - machine->elapsed_ticks < elapsed_ticks) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* A partial instruction duration requires the same source qualification
     * as its final retirement. Event and external-wait origins stay closed. */
    if (machine->retirement_time_contract == X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL &&
        origin != X86_CORE_BASE_MACHINE_TIME_PUBLICATION_CPU_RETIREMENT &&
        origin != X86_CORE_BASE_MACHINE_TIME_PUBLICATION_DEADLINE &&
        (origin != X86_CORE_BASE_MACHINE_TIME_PUBLICATION_CPU_EXECUTION ||
         x86_core_base_machine_processor_clock.qualified == LIB_NULL ||
         !x86_core_base_machine_processor_clock.qualified(machine))) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (origin == X86_CORE_BASE_MACHINE_TIME_PUBLICATION_CPU_RETIREMENT) {
        x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_CPU_RETIRE,
            x86_core_base_machine_linear_pc(machine), (lib_u32)(machine->maximum_instruction_ticks ==
                0u ? machine->cpu_retirement_source_ticks :
                elapsed_ticks), 0u);
    } else {
        x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_EXTERNAL_TIME,
            0u, (lib_u32)elapsed_ticks, 0u);
    }
    x86_core_base_machine_advance_scheduler(machine, elapsed_ticks);
    return machine->lifecycle == X86_CORE_BASE_MACHINE_FAULTED ?
        LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
}

lib_status x86_core_base_machine_capture_time_observation(const x86_core_base_machine_context *machine,
    x86_core_base_machine_time_observation *out_observation)
{
    if (machine == LIB_NULL || out_observation == LIB_NULL ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_INITIALIZED ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_RUNNING) {
        return LIB_STATUS_INVALID_STATE;
    }
    x86_core_base_machine_capture_time_observation_private(machine, out_observation);
    return LIB_STATUS_OK;
}

static lib_status x86_core_base_machine_advance_bounded(x86_core_base_machine_context *machine,
    lib_u64 limit, lib_u8 *out_reached)
{
    x86_core_base_machine_time_observation observation;
    lib_status status;

    if (out_reached == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !x86_core_base_machine_is_stopped_or_paused(machine)) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_reached = LIB_FALSE;
    x86_core_base_machine_capture_time_observation_private(machine, &observation);
    if (!observation.next_deadline_valid || limit <= observation.elapsed_ticks ||
        observation.next_deadline_tick <= observation.elapsed_ticks) {
        return LIB_STATUS_OK;
    }
    if (limit < observation.next_deadline_tick)
        return x86_core_base_machine_publish_elapsed_ticks(machine, limit - observation.elapsed_ticks,
            X86_CORE_BASE_MACHINE_TIME_PUBLICATION_EXTERNAL_WAIT);
    status = x86_core_base_machine_publish_elapsed_ticks(machine,
        observation.next_deadline_tick - observation.elapsed_ticks,
        X86_CORE_BASE_MACHINE_TIME_PUBLICATION_DEADLINE);
    if (status != LIB_STATUS_OK) return status;
    *out_reached = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_advance_to_next_deadline(x86_core_base_machine_context *machine,
    lib_u8 *out_advanced)
{
    return x86_core_base_machine_advance_bounded(machine, LIB_UINT64_MAX, out_advanced);
}

lib_status x86_core_base_machine_settle_host_time(x86_core_base_machine_context *machine,
    lib_u64 target, lib_u8 *out_reached)
{
    if (!machine || machine->retirement_time_contract != X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE)
        return LIB_STATUS_INVALID_STATE;
    return x86_core_base_machine_advance_bounded(machine, target, out_reached);
}

lib_status x86_core_base_machine_advance_l1_compatibility(x86_core_base_machine_context *machine,
    lib_u8 *out_advanced)
{
    x86_core_base_machine_time_observation observation;
    lib_u8 step;

    if (out_advanced == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !x86_core_base_machine_is_stopped_or_paused(machine)) {
        return LIB_STATUS_INVALID_STATE;
    }
    *out_advanced = LIB_FALSE;
    if (machine->l1_compatibility_policy !=
            X86_CORE_BASE_MACHINE_L1_COMPATIBILITY_BOUNDED_PROGRESS ||
        machine->retirement_time_contract == X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL) {
        return LIB_STATUS_OK;
    }
    /* This is a host-control bound, not an emulated duration. Each iteration
     * follows the normal Core scheduler and reconsiders every known event. */
    for (step = 0u; step < X86_CORE_BASE_MACHINE_L1_COMPATIBILITY_MAXIMUM_STEPS; ++step) {
        x86_core_base_machine_capture_time_observation_private(machine, &observation);
        if (observation.progress_disposition !=
            X86_CORE_BASE_MACHINE_TIME_PROGRESS_L1_COMPATIBILITY) {
            return LIB_STATUS_OK;
        }
        if (x86_core_base_machine_publish_elapsed_ticks(machine, 1u,
                X86_CORE_BASE_MACHINE_TIME_PUBLICATION_L1_COMPATIBILITY) != LIB_STATUS_OK) {
            return LIB_STATUS_INVALID_STATE;
        }
        *out_advanced = LIB_TRUE;
    }
    return LIB_STATUS_OK;
}
