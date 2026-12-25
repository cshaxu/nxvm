#include "lib/types/memory_interface.h"
#include "x86-core-soft/cpu/cpu_instructions.h"
#include "x86-core-soft/cpu/cpu_timing.h"

void x86_core_soft_cpu_bus_complete_memory_lock(x86_core_base_machine_cpu_execution_context *context,
    lib_bool commit)
{
    if (!context->instructions->data.memory_lock_active) return;
    x86_core_soft_cpu_bus_drain(context, LIB_FALSE);
    context->instructions->data.memory_lock_active = LIB_FALSE;
    if (context->bus->complete_memory_lock != LIB_NULL)
        context->bus->complete_memory_lock(context->bus_context, commit);
}

/* Intel 273021-001 3.1.4--3.1.6, with the explicit atomic L2 service model.
 * These slots contain latency/ordering only. Functional writes keep their
 * sole synchronous provider and are never replayed during advancement. */
static lib_bool x86_core_soft_cpu_bus_observes(const x86_core_base_machine_cpu_execution_context *context)
{
    return context != LIB_NULL && context->cpu != LIB_NULL &&
        context->instructions != LIB_NULL &&
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->timing_bus_active && !context->preview_mode &&
        !context->bus_timing.invalid;
}

static lib_bool x86_core_soft_cpu_bus_add(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 *total, lib_u64 ticks)
{
    if (ticks > LIB_UINT64_MAX - *total) {
        context->bus_timing.invalid = LIB_TRUE;
        return LIB_FALSE;
    }
    *total += ticks;
    return LIB_TRUE;
}

static void x86_core_soft_cpu_bus_service(x86_core_soft_cpu_bus_timing *bus, lib_u64 ticks)
{
    while (ticks != 0u && bus->count != 0u) {
        x86_core_soft_cpu_write_buffer *write = &bus->writes[bus->head];

        if (ticks < write->ticks) {
            write->ticks -= ticks;
            bus->write_active = LIB_TRUE;
            return;
        }
        ticks -= write->ticks;
        *write = (x86_core_soft_cpu_write_buffer){0};
        bus->head = (bus->head + 1u) % X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY;
        --bus->count;
        bus->write_active = LIB_FALSE;
    }
}

static void x86_core_soft_cpu_bus_account(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 ticks, lib_bool service_writes)
{
    if (!x86_core_soft_cpu_bus_add(context, &context->bus_timing.service_credit, ticks) ||
        !x86_core_soft_cpu_bus_add(context, &context->instructions->data.access_timing.bus_service_ticks, ticks))
        return;
    if (service_writes) x86_core_soft_cpu_bus_service(&context->bus_timing, ticks);
}

static void x86_core_soft_cpu_bus_wait_head(x86_core_base_machine_cpu_execution_context *context,
    lib_bool stalled)
{
    const lib_u64 ticks = context->bus_timing.writes[context->bus_timing.head].ticks;

    if (stalled && !x86_core_soft_cpu_bus_add(context,
            &context->instructions->data.access_timing.bus_stall_ticks, ticks)) return;
    x86_core_soft_cpu_bus_account(context, ticks, LIB_TRUE);
}

void x86_core_soft_cpu_bus_reset(x86_core_base_machine_cpu_execution_context *context)
{
    if (context == LIB_NULL) return;
    lib_memory_set(&context->bus_timing, 0u, sizeof(context->bus_timing));
    if (context->instructions != LIB_NULL)
        context->instructions->data.access_timing = (x86_core_soft_cpu_access_timing){0};
}

void x86_core_soft_cpu_execution_advance_bus(
    x86_core_base_machine_cpu_execution_context *context, lib_u64 elapsed_ticks,
    lib_bool bus_available, lib_u64 invalidation_cycles)
{
    if (context == LIB_NULL || context->cpu == LIB_NULL || context->instructions == LIB_NULL ||
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
        context->preview_mode || !context->clock_running || context->stop_granted ||
        context->bus_timing.invalid || elapsed_ticks == 0u) return;
    /* PRM E-2 note 9. Atomic execution supplies a conservative resource-use
     * interval, not the exact internal-cache port arbitration of a pipeline. */
    if (invalidation_cycles != 0u && (context->cpu->data.cr0 & X86_CORE_BASE_VCPU_CR0_NW) == 0u &&
        (context->instructions->data.timing_cache_used ||
         context->bus_timing.service_credit != 0u || context->bus_timing.count != 0u)) {
        if (!x86_core_soft_cpu_bus_add(context, &context->instructions->data.access_timing.bus_invalidation_ticks,
                invalidation_cycles < elapsed_ticks ? invalidation_cycles : elapsed_ticks))
            return;
    }
    if (!bus_available ||
        (context->bus_timing.count == 0u && context->bus_timing.service_credit == 0u)) return;
    const lib_u64 reconciled = elapsed_ticks < context->bus_timing.service_credit ?
        elapsed_ticks : context->bus_timing.service_credit;

    context->bus_timing.service_credit -= reconciled;
    x86_core_soft_cpu_bus_service(&context->bus_timing, elapsed_ticks - reconciled);
}

void x86_core_soft_cpu_bus_drain(x86_core_base_machine_cpu_execution_context *context, lib_bool stalled)
{
    if (!x86_core_soft_cpu_bus_observes(context)) return;
    while (context->bus_timing.count != 0u && !context->bus_timing.invalid)
        x86_core_soft_cpu_bus_wait_head(context, stalled);
}

void x86_core_soft_cpu_bus_invalidate(x86_core_base_machine_cpu_execution_context *context)
{
    if (context == LIB_NULL || context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
        context->preview_mode) return;
    for (lib_u8 index = 0u; index < context->bus_timing.count; ++index)
        context->bus_timing.writes[(context->bus_timing.head + index) %
            X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY].cache_hit = LIB_FALSE;
}

void x86_core_soft_cpu_bus_prepare_read(x86_core_base_machine_cpu_execution_context *context,
    lib_bool ordered)
{
    if (!x86_core_soft_cpu_bus_observes(context) || context->bus_timing.count == 0u) return;
    if (ordered || (context->cpu->data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) != 0u) {
        x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
        return;
    }
    /* A read cannot preempt a write already on the external bus. */
    if (context->bus_timing.write_active) x86_core_soft_cpu_bus_wait_head(context, LIB_TRUE);
    for (lib_u8 index = 0u; index < context->bus_timing.count; ++index) {
        if (!context->bus_timing.writes[(context->bus_timing.head + index) %
                X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY].cache_hit) {
            x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
            return;
        }
    }
    x86_core_soft_cpu_bus_invalidate(context);
}

void x86_core_soft_cpu_bus_prepare_write(x86_core_base_machine_cpu_execution_context *context)
{
    if (!x86_core_soft_cpu_bus_observes(context)) return;
    if ((context->cpu->data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) != 0u)
        x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
    else if (context->bus_timing.count == X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY)
        x86_core_soft_cpu_bus_wait_head(context, LIB_TRUE);
}

void x86_core_soft_cpu_bus_read_complete(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 address, lib_u8 bytes, lib_u64 wait_ticks)
{
    lib_u64 duration = 1u + ((address & 3u) + bytes + 3u) / 4u;

    if (!x86_core_soft_cpu_bus_observes(context) || bytes == 0u) return;
    if (!x86_core_soft_cpu_bus_add(context, &context->instructions->data.timing_transfer_ticks, duration))
        return;
    if (!x86_core_soft_cpu_bus_add(context, &duration, wait_ticks) ||
        !x86_core_soft_cpu_bus_add(context, &context->instructions->data.access_timing.bus_wait_ticks, wait_ticks))
        return;
    /* The external read owns the bus; queued writes cannot use its clocks. */
    x86_core_soft_cpu_bus_account(context, duration, LIB_FALSE);
}

void x86_core_soft_cpu_bus_write_complete(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 address, lib_u8 bytes, lib_u64 wait_ticks, lib_bool cache_hit,
    lib_bool buffered)
{
    const lib_u64 transfer_ticks = 2u * (((address & 3u) + bytes + 3u) / 4u);

    if (!x86_core_soft_cpu_bus_observes(context) || bytes == 0u) return;
    if (!x86_core_soft_cpu_bus_add(context, &context->instructions->data.timing_transfer_ticks, transfer_ticks))
        return;
    if (!buffered) {
        lib_u64 duration = transfer_ticks;

        if (!x86_core_soft_cpu_bus_add(context, &duration, wait_ticks) ||
            !x86_core_soft_cpu_bus_add(context, &context->instructions->data.access_timing.bus_wait_ticks, wait_ticks))
            return;
        x86_core_soft_cpu_bus_account(context, duration, LIB_FALSE);
        return;
    }
    for (lib_u8 done = 0u; done < bytes && !context->bus_timing.invalid;) {
        lib_u8 part = 4u - ((address + done) & 3u);
        lib_u64 duration = 2u;

        if (part > bytes - done) part = bytes - done;
        if (context->bus_timing.count == X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY)
            x86_core_soft_cpu_bus_wait_head(context, LIB_TRUE);
        if (!x86_core_soft_cpu_bus_add(context, &duration, done == 0u ? wait_ticks : 0u) ||
            context->bus_timing.invalid) return;
        context->bus_timing.writes[(context->bus_timing.head + context->bus_timing.count) %
            X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY] = (x86_core_soft_cpu_write_buffer){duration, cache_hit};
        ++context->bus_timing.count;
        /* At most one 32-bit write can be accepted per issue clock. */
        x86_core_soft_cpu_bus_account(context, 1u, LIB_TRUE);
        done += part;
    }
}

void x86_core_soft_cpu_bus_clear_observation(x86_core_base_machine_cpu_execution_context *context)
{
    context->instructions->data.access_timing.bus_wait_ticks = 0u;
    context->instructions->data.access_timing.bus_stall_ticks = 0u;
    context->instructions->data.access_timing.bus_service_ticks = 0u;
    context->instructions->data.access_timing.bus_invalidation_ticks = 0u;
}

lib_bool x86_core_soft_cpu_80486_bus_scope_cost(
    const x86_core_base_machine_cpu_execution_context *context, lib_u64 baseline_ticks,
    lib_u64 *out_ticks)
{
    lib_u64 ticks = baseline_ticks;

    if (context == LIB_NULL || context->cpu == LIB_NULL || context->instructions == LIB_NULL ||
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX || out_ticks == LIB_NULL ||
        context->bus_timing.invalid) return LIB_FALSE;
    const x86_core_soft_cpu_instruction_data *data = &context->instructions->data;

    if (data->timing_external_wait_overflow ||
        data->access_timing.bus_wait_ticks > LIB_UINT64_MAX - ticks) return LIB_FALSE;
    ticks += data->access_timing.bus_wait_ticks;
    if (data->access_timing.bus_stall_ticks > LIB_UINT64_MAX - ticks) return LIB_FALSE;
    ticks += data->access_timing.bus_stall_ticks;
    if (ticks < data->access_timing.bus_service_ticks) ticks = data->access_timing.bus_service_ticks;
    if (data->access_timing.bus_invalidation_ticks > LIB_UINT64_MAX - ticks) return LIB_FALSE;
    ticks += data->access_timing.bus_invalidation_ticks;
    *out_ticks = ticks;
    return LIB_TRUE;
}

lib_bool x86_core_soft_cpu_80486_bus_instruction_cost(
    const x86_core_base_machine_cpu_execution_context *context, lib_u64 baseline_ticks,
    lib_u64 *out_ticks, lib_bool *out_modeled)
{
    if (context == LIB_NULL || context->instructions == LIB_NULL || baseline_ticks == 0u ||
        context->stop_requested || context->instruction_fault_delivered || context->instruction_wait_stall ||
        context->instructions->data.except != 0u || context->instructions->data.oplen == 0u ||
        !x86_core_soft_cpu_80486_bus_scope_cost(context, baseline_ticks, out_ticks)) return LIB_FALSE;
    if (out_modeled != LIB_NULL) *out_modeled = context->instructions->data.access_timing.bus_service_ticks != 0u ||
        context->instructions->data.access_timing.bus_invalidation_ticks != 0u;
    return LIB_TRUE;
}
