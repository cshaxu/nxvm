#include "driver.h"
#include "lib/types/win32/clock.h"

#define TICKS_PER_SECOND 1000000000u
#define TICKS_PER_MS 1000000u
#define HEARTBEAT_MS 10u
#define HEARTBEAT_TICKS (HEARTBEAT_MS * TICKS_PER_MS)
#define HEARTBEATS_PER_SETTLEMENT 8u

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
    clock->enabled = enabled;
}

void runos_deadline(void *context, lib_u64 now,
    x86_core_machine_attachment_deadline_observation *out)
{
    (void)context;
    out->source_ticks = HEARTBEAT_TICKS - now % HEARTBEAT_TICKS;
}

void runos_advance(void *context, lib_u64 ticks, lib_u64 due)
{
    runos_heartbeat *clock = context;
    (void)ticks;
    if (due % HEARTBEAT_TICKS == 0u) ++clock->beats;
}

static lib_u64 next_beat(const runos_heartbeat *clock)
{
    return (clock->beats + 1u) * HEARTBEAT_TICKS;
}

lib_status runos_settle(runos_heartbeat *clock, x86_core_machine *core)
{
    if (clock->status != LIB_STATUS_OK || !clock->enabled) return clock->status;
    clock->status = sample_host(clock);
    if (clock->status != LIB_STATUS_OK) return clock->status;

    /* Bound catch-up after a host stall without losing overdue beats. */
    for (lib_u32 i = 0; i < HEARTBEATS_PER_SETTLEMENT && next_beat(clock) <= clock->target_ticks; ++i) {
        lib_u8 advanced;
        lib_status status = x86_core_machine_advance_to_next_deadline(core, &advanced);
        if (status != LIB_STATUS_OK) return status;
        if (!advanced) return LIB_STATUS_INVALID_STATE;
    }
    return LIB_STATUS_OK;
}

lib_u32 runos_wait_ms(const runos_heartbeat *clock)
{
    const lib_u64 due = next_beat(clock);
    if (due <= clock->target_ticks) return 1u;
    const lib_u64 delay = (due - clock->target_ticks + TICKS_PER_MS - 1u) / TICKS_PER_MS;
    return delay < HEARTBEAT_MS ? (lib_u32)delay : HEARTBEAT_MS;
}
