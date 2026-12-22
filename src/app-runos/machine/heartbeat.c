#include "driver_interface.h"
#include "lib/types/win32/clock_interface.h"

#define TICKS_PER_SECOND 1000000000u
#define TICKS_PER_MS 1000000u

/* Measure total unpaused time from one epoch, including fractions across
 * pauses. Service already published by the Machine consumes this same time. */
static lib_status sample_host(runos_heartbeat *clock)
{
    lib_win32_counter value;
    if (!lib_win32_query_performance_counter(&value)) return LIB_STATUS_IO_ERROR;
    const lib_u64 now = (lib_u64)value.QuadPart;
    if (clock->enabled) {
        clock->active_counts += now - clock->anchor;
        const lib_u64 seconds = clock->active_counts / clock->frequency;
        const lib_u64 fraction = clock->active_counts % clock->frequency;
        clock->target_ticks = seconds * TICKS_PER_SECOND +
            fraction * TICKS_PER_SECOND / clock->frequency;
    }
    clock->anchor = now;
    return LIB_STATUS_OK;
}

/* A blanking interval can fit entirely inside one VP budget. Observe
 * the same active epoch without consuming a device deadline or advancing
 * the heartbeat's published time. */
lib_u64 runos_raster_time(void *context)
{
    runos_heartbeat *clock = context;
    if (!clock->enabled || clock->status != LIB_STATUS_OK) return clock->target_ticks;
    runos_heartbeat sample = *clock;
    clock->status = sample_host(&sample);
    return sample.target_ticks;
}

lib_u64 runos_process_time_100ns(void)
{
    FILETIME created, exited, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
        return LIB_UINT64_MAX;
    return (((lib_u64)kernel.dwHighDateTime << 32) | kernel.dwLowDateTime) +
        (((lib_u64)user.dwHighDateTime << 32) | user.dwLowDateTime);
}

void runos_heartbeat_set(runos_heartbeat *clock, lib_bool enabled)
{
    if (clock->status != LIB_STATUS_OK || enabled == clock->enabled) return;
    if (!clock->frequency) {
        lib_win32_counter frequency;
        if (!lib_win32_query_performance_frequency(&frequency)) {
            clock->status = LIB_STATUS_IO_ERROR;
            return;
        }
        clock->frequency = (lib_u64)frequency.QuadPart;
        if (clock->frequency > LIB_UINT64_MAX / TICKS_PER_SECOND) {
            clock->status = LIB_STATUS_LIMIT_EXCEEDED;
            return;
        }
    }
    clock->status = sample_host(clock);
    /* Sample accounting only on transitions, never on a VM exit. */
    const lib_u64 cpu = runos_process_time_100ns();
    if (cpu == LIB_UINT64_MAX) clock->cpu_unavailable = LIB_TRUE;
    else if (enabled) clock->cpu_anchor = cpu;
    else if (!clock->cpu_unavailable) clock->cpu_active += cpu - clock->cpu_anchor;
    clock->enabled = enabled;
}

/* Re-enter the VP between due edges so the guest can acknowledge an IRQ
 * before a second edge arrives. Never advance beyond unpaused host time. */
lib_status runos_settle(runos_engine *engine)
{
    runos_heartbeat *clock = &engine->clock;
    if (clock->status != LIB_STATUS_OK || !clock->enabled) return clock->status;
    clock->status = sample_host(clock);
    if (clock->status != LIB_STATUS_OK) return clock->status;

    x86_core_machine_time_observation time;
    lib_status status = x86_core_machine_capture_time_observation(engine->core, &time);
    if (status != LIB_STATUS_OK) return status;
    if (time.next_deadline_valid && time.next_deadline_tick <= clock->target_ticks) {
        lib_u8 advanced;
        status = x86_core_machine_advance_to_next_deadline(engine->core, &advanced);
        if (status != LIB_STATUS_OK) return status;
        if (advanced) engine->halted = LIB_FALSE;

        /* The serviced edge may have armed a much closer successor. */
        status = x86_core_machine_capture_time_observation(engine->core, &time);
        if (status != LIB_STATUS_OK) return status;
    }

    clock->wait_ms = RUNOS_MAX_WAIT_MS;
    if (!time.next_deadline_valid) return LIB_STATUS_OK;
    if (time.next_deadline_tick <= clock->target_ticks) {
        clock->wait_ms = 1u;
        return LIB_STATUS_OK;
    }
    const lib_u64 delay = time.next_deadline_tick - clock->target_ticks;
    if (delay < RUNOS_MAX_WAIT_MS * TICKS_PER_MS)
        clock->wait_ms = (lib_u32)((delay + TICKS_PER_MS - 1u) / TICKS_PER_MS);
    return LIB_STATUS_OK;
}
