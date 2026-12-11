#include "lib/types/types_interface.h"

#include "x86-core/machine/machine.h"

lib_status x86_core_machine_set_dma_bus_ready(x86_core_machine *machine, lib_i32 ready)
{
    if (machine == LIB_NULL || !x86_core_machine_mutable_operation_is_allowed(machine) ||
        !machine->transaction_contract.dma_cycle_bus_ready_gate_enabled) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    machine->dma_cycle_bus_ready = ready ? LIB_TRUE : LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_set_cpu_bus_ready(x86_core_machine *machine, lib_i32 ready)
{
    if (machine == LIB_NULL || !x86_core_machine_mutable_operation_is_allowed(machine) ||
        !machine->transaction_contract.cpu_cycle_bus_ready_gate_enabled) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    machine->cpu_cycle_bus_ready = ready ? LIB_TRUE : LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_u8 x86_core_machine_deadline_consider_absolute(const x86_core_machine *machine,
    lib_u64 due_tick, lib_u64 *io_source_ticks)
{
    lib_u64 source_ticks;

    if (machine == LIB_NULL || io_source_ticks == LIB_NULL) return LIB_FALSE;
    if (due_tick <= machine->elapsed_ticks) return LIB_TRUE;
    source_ticks = due_tick - machine->elapsed_ticks;
    if (*io_source_ticks == 0u || source_ticks < *io_source_ticks) {
        *io_source_ticks = source_ticks;
    }
    return LIB_FALSE;
}

static inline void x86_core_machine_select_deadline(const x86_core_machine *machine,
    x86_core_machine_attachment_deadline_observation *deadline)
{
    *deadline = (x86_core_machine_attachment_deadline_observation){0};
    lib_u64 source_ticks = 0u;
    lib_u64 device_ticks;
    lib_u8 immediate_due = LIB_FALSE;

    if (x86_fpu_ticks_until_completion(machine->fpu, &device_ticks) ==
        LIB_STATUS_OK) {
        if (device_ticks <= LIB_UINT64_MAX - machine->elapsed_ticks &&
            x86_core_machine_deadline_consider_absolute(machine,
                machine->elapsed_ticks + device_ticks, &source_ticks)) {
            immediate_due = LIB_TRUE;
        }
    }
    /* NEC's initial POLL sample belongs to the completing instruction; its
     * next idle deadline starts only after that retirement is published. */
    if (!(machine->cpu_profile == X86_CORE_CPU_PROFILE_V30 &&
          (machine->cpu_retirement_source_ticks != 0u ||
           machine->cpu_retirement_wait_pending)) &&
        x86_core_cpu_execution_wait_poll_ticks(
            machine->executor_cpu_execution, &device_ticks) == LIB_STATUS_OK) {
        if (device_ticks <= LIB_UINT64_MAX - machine->elapsed_ticks &&
            x86_core_machine_deadline_consider_absolute(machine,
                machine->elapsed_ticks + device_ticks, &source_ticks)) {
            immediate_due = LIB_TRUE;
        }
    }
    if (machine->refresh_cycle_ticks_remaining != 0u &&
        (source_ticks == 0u || machine->refresh_cycle_ticks_remaining < source_ticks))
        source_ticks = machine->refresh_cycle_ticks_remaining;
    if (machine->attachment.deadline != LIB_NULL)
        machine->attachment.deadline(machine->attachment.context,
            machine->elapsed_ticks, deadline);
    if (immediate_due) deadline->immediate_due = LIB_TRUE;
    if (source_ticks != 0u &&
        (deadline->source_ticks == 0u || source_ticks < deadline->source_ticks))
        deadline->source_ticks = source_ticks;
}

void x86_core_machine_capture_time_observation_private(const x86_core_machine *machine,
    x86_core_machine_time_observation *out_observation)
{
    if (machine == LIB_NULL || out_observation == LIB_NULL) return;
    *out_observation = (x86_core_machine_time_observation){
        .elapsed_ticks = machine->elapsed_ticks,
        .progress_disposition = X86_CORE_MACHINE_TIME_PROGRESS_IDLE};
    if (machine->time_axis.kind == X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
        machine->time_axis.kind == X86_CORE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL) {
        out_observation->pacing_ticks_per_second = machine->time_axis.ticks_per_second;
        out_observation->pacing_time_available = LIB_TRUE;
    }
    if (machine->time_axis.kind == X86_CORE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL) {
        out_observation->physical_ticks_per_second = machine->time_axis.ticks_per_second;
        out_observation->physical_time_available = LIB_TRUE;
    }
    x86_core_machine_attachment_deadline_observation deadline;
    x86_core_machine_select_deadline(machine, &deadline);
    if (deadline.immediate_due) {
        out_observation->progress_disposition = X86_CORE_MACHINE_TIME_PROGRESS_IMMEDIATE;
        return;
    }
    if (deadline.l1_compatibility) {
        /* An unsourced owner may change before an unrelated deadline. */
        out_observation->progress_disposition = X86_CORE_MACHINE_TIME_PROGRESS_L1_COMPATIBILITY;
        return;
    }
    if (deadline.source_ticks != 0u) {
        out_observation->progress_disposition = X86_CORE_MACHINE_TIME_PROGRESS_DEADLINE;
        if (!deadline.fast_advance_blocked &&
            deadline.source_ticks <= LIB_UINT64_MAX - machine->elapsed_ticks) {
            out_observation->next_deadline_tick = machine->elapsed_ticks + deadline.source_ticks;
            out_observation->next_deadline_valid = LIB_TRUE;
        }
    }
}

static inline lib_bool x86_core_machine_dma_hold_supported(const x86_core_machine *machine)
{
    return (machine->cpu_profile == X86_CORE_CPU_PROFILE_80286 ||
        machine->cpu_profile == X86_CORE_CPU_PROFILE_80386 ||
        machine->cpu_profile == X86_CORE_CPU_PROFILE_AM386SXLV ||
        machine->cpu_profile == X86_CORE_CPU_PROFILE_80486SX);
}

static lib_bool x86_core_machine_dma_grant_advance(x86_core_machine *machine,
    lib_u64 dma_ticks)
{
    if (x86_core_machine_transaction_hold_request(&machine->transaction,
            X86_CORE_MACHINE_TRANSACTION_OWNER_DMA, 0u) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (x86_core_machine_transaction_hold_acknowledge(&machine->transaction,
            X86_CORE_MACHINE_TRANSACTION_OWNER_DMA) == LIB_STATUS_OK &&
        machine->attachment.dma_advance != LIB_NULL)
        machine->attachment.dma_advance(machine->attachment.context, dma_ticks);
    x86_core_machine_transaction_hold_release(&machine->transaction,
        X86_CORE_MACHINE_TRANSACTION_OWNER_DMA);
    return LIB_TRUE;
}

lib_bool x86_core_machine_refresh_hold_advance(x86_core_machine *machine, lib_u64 source_ticks)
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
        x86_core_machine_transaction_commit(&machine->transaction);
        if (machine->attachment.refresh_complete != LIB_NULL)
            machine->attachment.refresh_complete(machine->attachment.context);
        x86_core_machine_transaction_hold_release(&machine->transaction,
            X86_CORE_MACHINE_TRANSACTION_OWNER_REFRESH);
        return pending;
    }
    if (!pending) return LIB_FALSE;
    if (x86_core_machine_transaction_hold_request(&machine->transaction,
            X86_CORE_MACHINE_TRANSACTION_OWNER_REFRESH, address) !=
        LIB_STATUS_OK) return pending;
    if (x86_core_machine_transaction_hold_acknowledge(&machine->transaction,
            X86_CORE_MACHINE_TRANSACTION_OWNER_REFRESH) == LIB_STATUS_OK &&
        x86_core_machine_transaction_begin(&machine->transaction,
            X86_CORE_MACHINE_TRANSACTION_OWNER_REFRESH,
            X86_CORE_MACHINE_TRANSACTION_REFRESH_MEMORY_CYCLE,
            address, 0u, 0u) == LIB_STATUS_OK) {
        /* Core models bus occupation, not DRAM charge retention. */
        machine->refresh_cycle_ticks_remaining =
            machine->transaction_contract.refresh_cycle_source_ticks;
        if (machine->refresh_cycle_ticks_remaining != 0u) return pending;
        x86_core_machine_transaction_commit(&machine->transaction);
        if (machine->attachment.refresh_complete != LIB_NULL)
            machine->attachment.refresh_complete(machine->attachment.context);
    }
    x86_core_machine_transaction_hold_release(&machine->transaction,
        X86_CORE_MACHINE_TRANSACTION_OWNER_REFRESH);
    return pending;
}
static void x86_core_machine_arbitration_advance(x86_core_machine *machine,
    lib_u64 source_ticks)
{
    lib_u64 dma_ticks;
    lib_bool refresh_pending;
    lib_u8 refresh_address;
    lib_bool refresh_occupied;
    lib_bool bus_used;

    if (machine == LIB_NULL || source_ticks == 0u) return;
    machine->bus_invalidation_cycles = 0u;
    dma_ticks = machine->attachment.dma_ticks != LIB_NULL ?
        machine->attachment.dma_ticks(machine->attachment.context, source_ticks) : 0u;
    refresh_occupied = machine->refresh_cycle_ticks_remaining != 0u;
    refresh_pending = x86_core_machine_refresh_hold_advance(machine, source_ticks);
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
            if ((!x86_core_machine_dma_hold_supported(machine) ||
                 !x86_core_machine_dma_grant_advance(machine, 1u)) &&
                machine->attachment.dma_advance != LIB_NULL) {
                machine->attachment.dma_advance(machine->attachment.context, 1u);
            }
            machine->dma_cycle_wait_remaining = 0u;
        }
    } else if (dma_ticks != 0u && x86_core_machine_dma_hold_supported(machine) &&
        machine->attachment.dma_request != LIB_NULL) {
        if (machine->attachment.dma_request(machine->attachment.context)) {
            if (x86_core_machine_dma_grant_advance(machine, dma_ticks)) {
                bus_used = LIB_TRUE;
            } else if (machine->attachment.dma_advance != LIB_NULL) {
                machine->attachment.dma_advance(machine->attachment.context, dma_ticks);
            }
        }
    } else {
        if (machine->attachment.dma_advance != LIB_NULL)
            machine->attachment.dma_advance(machine->attachment.context, dma_ticks);
    }
    x86_core_cpu_execution_advance_bus(machine->executor_cpu_execution, source_ticks,
        !bus_used && (!machine->transaction_contract.cpu_cycle_bus_ready_gate_enabled ||
            machine->cpu_cycle_bus_ready) &&
        machine->transaction.owner == X86_CORE_MACHINE_TRANSACTION_OWNER_NONE &&
        machine->transaction.hold_owner == X86_CORE_MACHINE_TRANSACTION_OWNER_NONE,
        machine->cpu_retirement_source_ticks != 0u || machine->cpu_retirement_wait_pending ?
            machine->bus_invalidation_cycles : 0u);
    if (machine->transaction_contract.cpu_prefetch_reservation_enabled && !refresh_pending &&
        (machine->attachment.refresh_request == LIB_NULL ||
         !machine->attachment.refresh_request(machine->attachment.context,
             &refresh_address)) &&
        (machine->attachment.dma_request == LIB_NULL ||
         !machine->attachment.dma_request(machine->attachment.context)) &&
        machine->transaction.owner == X86_CORE_MACHINE_TRANSACTION_OWNER_NONE &&
        machine->transaction.hold_owner == X86_CORE_MACHINE_TRANSACTION_OWNER_NONE) {
        x86_core_cpu_execution_advance_prefetch_reservation(
            machine->executor_cpu_execution);
    }
    if (dma_ticks != 0u) {
        x86_core_machine_trace_record(machine, X86_CORE_MACHINE_TRACE_DMA_ADVANCE,
            0u, (lib_u32)dma_ticks, 0u);
    }
}

static void x86_core_machine_internal_advance(x86_core_machine *machine,
    lib_u64 source_ticks)
{
    if (machine == LIB_NULL || source_ticks == 0u) return;
    x86_fpu_advance(machine->fpu, source_ticks);
    if (machine->cpu_profile != X86_CORE_CPU_PROFILE_V30 ||
        (machine->cpu_retirement_source_ticks == 0u &&
         !machine->cpu_retirement_wait_pending))
        x86_core_cpu_execution_advance_wait(machine->executor_cpu_execution,
            source_ticks);
}

static void x86_core_machine_advance_scheduler(x86_core_machine *machine,
    lib_u64 elapsed_ticks)
{
    lib_u64 target_tick;

    if (machine == LIB_NULL || elapsed_ticks == 0u ||
        LIB_UINT64_MAX - machine->elapsed_ticks < elapsed_ticks) {
        return;
    }
    target_tick = machine->elapsed_ticks + elapsed_ticks;
    while (machine->elapsed_ticks < target_tick) {
        lib_u64 due_tick = target_tick;
        lib_u64 source_ticks;

        if (machine->transaction_contract.refresh_cycle_source_ticks != 0u)
            x86_core_machine_refresh_hold_advance(machine, 0u);
        /* No reported deadline can shorten a one-tick advance. */
        if (due_tick - machine->elapsed_ticks > 1u) {
            x86_core_machine_attachment_deadline_observation deadline;
            x86_core_machine_select_deadline(machine, &deadline);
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
        x86_core_machine_arbitration_advance(machine, source_ticks);
        if (machine->attachment.before_internal_advance != LIB_NULL)
            machine->attachment.before_internal_advance(machine->attachment.context,
                source_ticks, due_tick);
        x86_core_machine_internal_advance(machine, source_ticks);
        if (machine->attachment.after_internal_advance != LIB_NULL)
            machine->attachment.after_internal_advance(machine->attachment.context,
                source_ticks, due_tick);
    }
    if (machine->execution_provider != LIB_NULL &&
        machine->execution_provider->advance_time != LIB_NULL) {
        const lib_u64 provider_ticks = x86_core_machine_clock_domain_advance(
            &machine->provider_clock, elapsed_ticks);
        machine->execution_provider->advance_time(
            machine->execution_provider_context, provider_ticks);
    }
}

lib_status x86_core_machine_publish_elapsed_ticks(x86_core_machine *machine,
    lib_u64 elapsed_ticks, x86_core_machine_time_publication_origin origin)
{
    if (machine == LIB_NULL || elapsed_ticks == 0u ||
        LIB_UINT64_MAX - machine->elapsed_ticks < elapsed_ticks) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* A partial instruction duration requires the same source qualification
     * as its final retirement. Event and external-wait origins stay closed. */
    if (machine->retirement_time_contract == X86_CORE_MACHINE_RETIREMENT_TIME_PHYSICAL &&
        origin != X86_CORE_MACHINE_TIME_PUBLICATION_CPU_RETIREMENT &&
        origin != X86_CORE_MACHINE_TIME_PUBLICATION_DEADLINE &&
        (origin != X86_CORE_MACHINE_TIME_PUBLICATION_CPU_EXECUTION ||
         !x86_core_machine_retirement_time_is_qualified(machine))) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (origin == X86_CORE_MACHINE_TIME_PUBLICATION_CPU_RETIREMENT) {
        x86_core_machine_trace_record(machine, X86_CORE_MACHINE_TRACE_CPU_RETIRE,
            x86_core_machine_linear_pc(machine), (lib_u32)(machine->maximum_instruction_ticks ==
                0u ? machine->cpu_retirement_source_ticks :
                elapsed_ticks), 0u);
    } else {
        x86_core_machine_trace_record(machine, X86_CORE_MACHINE_TRACE_EXTERNAL_TIME,
            0u, (lib_u32)elapsed_ticks, 0u);
    }
    x86_core_machine_advance_scheduler(machine, elapsed_ticks);
    return machine->lifecycle == X86_CORE_MACHINE_FAULTED ?
        LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
}
