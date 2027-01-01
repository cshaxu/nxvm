#include "driver_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/win32/clock_interface.h"

#define APP_RUNOS_MACHINE_TICKS_PER_SECOND 1000000000u
#define APP_RUNOS_MACHINE_TICKS_PER_MS 1000000u

/* Measure total unpaused time from one epoch, including fractions across
 * pauses. Service already published by the Machine consumes this same time. */
static lib_u64 app_runos_machine_ticks(lib_u64 counts, lib_u64 frequency)
{
    return counts / frequency * APP_RUNOS_MACHINE_TICKS_PER_SECOND +
        counts % frequency * APP_RUNOS_MACHINE_TICKS_PER_SECOND / frequency;
}

lib_status app_runos_machine_sample_ticks(const void *context, lib_u64 *ticks)
{
    const app_runos_machine_heartbeat *clock = context;
    if (!clock->enabled) {
        *ticks = clock->target_ticks;
        return clock->status;
    }
    lib_win32_counter value;
    if (!lib_win32_query_performance_counter(&value)) return LIB_STATUS_IO_ERROR;
    *ticks = app_runos_machine_ticks(clock->active_counts + ((lib_u64)value.QuadPart - clock->anchor),
        clock->frequency);
    return LIB_STATUS_OK;
}

static lib_status app_runos_machine_sample_host(app_runos_machine_heartbeat *clock)
{
    lib_win32_counter value;
    if (!lib_win32_query_performance_counter(&value)) return LIB_STATUS_IO_ERROR;
    const lib_u64 now = (lib_u64)value.QuadPart;
    if (clock->enabled) {
        clock->active_counts += now - clock->anchor;
        clock->target_ticks = app_runos_machine_ticks(clock->active_counts, clock->frequency);
    }
    clock->anchor = now;
    return LIB_STATUS_OK;
}

lib_u64 app_runos_machine_process_time_100ns(void)
{
    FILETIME created, exited, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
        return LIB_UINT64_MAX;
    return (((lib_u64)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime) +
        (((lib_u64)user.dwHighDateTime << 32) | user.dwLowDateTime);
}

void app_runos_machine_heartbeat_set(app_runos_machine_heartbeat *clock, lib_bool enabled)
{
    if (clock->status != LIB_STATUS_OK || enabled == clock->enabled) return;
    if (!clock->frequency) {
        lib_win32_counter frequency;
        if (!lib_win32_query_performance_frequency(&frequency)) {
            clock->status = LIB_STATUS_IO_ERROR;
            return;
        }
        clock->frequency = (lib_u64)frequency.QuadPart;
        if (clock->frequency > LIB_UINT64_MAX / APP_RUNOS_MACHINE_TICKS_PER_SECOND) {
            clock->status = LIB_STATUS_LIMIT_EXCEEDED;
            return;
        }
    }
    clock->status = app_runos_machine_sample_host(clock);
    /* Sample accounting only on transitions, never on a VM exit. */
    const lib_u64 cpu = app_runos_machine_process_time_100ns();
    if (cpu == LIB_UINT64_MAX) clock->cpu_unavailable = LIB_TRUE;
    else if (enabled) clock->cpu_anchor = cpu;
    else if (!clock->cpu_unavailable) clock->cpu_active += cpu - clock->cpu_anchor;
    clock->enabled = enabled;
}

static lib_u32 app_runos_machine_delay_us(lib_u64 ticks)
{
    if (ticks >= APP_RUNOS_MACHINE_MAX_WAIT_MS * APP_RUNOS_MACHINE_TICKS_PER_MS)
        return APP_RUNOS_MACHINE_MAX_WAIT_MS * 1000u;
    return (lib_u32)((ticks + 999u) / 1000u);
}

/* Re-enter the VP between due edges so the guest can acknowledge an IRQ
 * before a second edge arrives. Never advance beyond unpaused host time. */
lib_status app_runos_machine_settle(app_runos_machine_engine *engine)
{
    app_runos_machine_heartbeat *clock = &engine->clock;
    if (clock->status != LIB_STATUS_OK || !clock->enabled) return clock->status;
    clock->status = app_runos_machine_sample_host(clock);
    if (clock->status != LIB_STATUS_OK) return clock->status;

    x86_core_base_machine_time_observation time;
    lib_status status = x86_core_base_machine_capture_time_observation(engine->core, &time);
    if (status != LIB_STATUS_OK) return status;
    lib_bool serviced = app_runos_machine_deadline_crossed(clock, time.elapsed_ticks);
    if (serviced) engine->halted = LIB_FALSE;
    while (time.next_deadline_valid && time.elapsed_ticks < clock->target_ticks) {
        /* Once an edge was serviced, only settle isolated floppy byte transfers.
         * Recheck the live deadline after each arbitration or transfer. */
        const lib_u64 due = time.next_deadline_tick;
        if (serviced && (due > clock->target_ticks ||
            !ibmpc_hardware_board_base_isolated_floppy_dma(engine->board, time.elapsed_ticks, due))) break;
        lib_u8 reached;
        status = x86_core_base_machine_settle_host_time(engine->core,
            serviced ? due : clock->target_ticks, &reached);
        if (status != LIB_STATUS_OK) return status;
        if (reached) engine->halted = LIB_FALSE;
        status = x86_core_base_machine_capture_time_observation(engine->core, &time);
        if (status != LIB_STATUS_OK) return status;
        if (!reached) break;
        serviced = LIB_TRUE;
    }

    clock->device_deadline = time.next_deadline_valid ? time.next_deadline_tick : 0u;
    clock->device_budget_us = 0u;
    clock->wait_us = APP_RUNOS_MACHINE_MAX_WAIT_MS * 1000u;
    if (!time.next_deadline_valid) return LIB_STATUS_OK;
    if (time.next_deadline_tick > time.elapsed_ticks)
        clock->device_budget_us = app_runos_machine_delay_us(time.next_deadline_tick - time.elapsed_ticks);
    if (time.next_deadline_tick <= clock->target_ticks) {
        /* One short VP opportunity before servicing the overdue edge. */
        clock->wait_us = 100u;
        return LIB_STATUS_OK;
    }
    clock->wait_us = app_runos_machine_delay_us(time.next_deadline_tick - clock->target_ticks);
    return LIB_STATUS_OK;
}
