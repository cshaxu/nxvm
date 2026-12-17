#include "lib/types/file.h"
#include "measure.h"
#include "machine/driver.h"
#include "machine/profile.h"
#include "machine/probe.h"

static void finish(void *context)
{
    const runos_heartbeat *clock = context;
    lib_test_assert(!clock->enabled);
}

static void wait_for(emulator_machine *host, emulator_machine_state state)
{
    for (lib_u32 n = 0; n < 2000; ++n) {
        if (emulator_machine_state_get(host) == state) return;
        lib_test_assert(emulator_machine_state_get(host) != EMULATOR_MACHINE_ERROR);
        base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(0 && "Emulator transition timeout");
}

static lib_u64 guest_ticks(runos_engine *engine)
{
    lib_u64 ticks;
    lib_test_assert(x86_core_machine_get_elapsed_ticks(engine->core, &ticks) == LIB_STATUS_OK);
    return ticks;
}

static void controls(emulator_machine *host, runos_engine *engine, lib_bool halt)
{
    lib_test_assert(emulator_machine_start(host));
    wait_for(host, EMULATOR_MACHINE_RUNNING);
    base_sync_sleep_milliseconds(200u);
    const lib_u64 cpu_start = process_time_100ns();
    base_sync_sleep_milliseconds(500u);
    const lib_u64 cpu = process_time_100ns() - cpu_start;
    lib_test_assert(emulator_machine_pause(host));
    wait_for(host, EMULATOR_MACHINE_PAUSED);
    const lib_u64 frozen = guest_ticks(engine);
    lib_test_assert(frozen > 0u && !engine->clock.enabled);
    base_sync_sleep_milliseconds(100u);
    lib_test_assert(guest_ticks(engine) == frozen);
    lib_test_assert(emulator_machine_resume(host));
    wait_for(host, EMULATOR_MACHINE_RUNNING);
    base_sync_sleep_milliseconds(200u);
    lib_test_assert(emulator_machine_stop(host));
    wait_for(host, EMULATOR_MACHINE_STOPPED);
    const lib_u64 elapsed = guest_ticks(engine);
    lib_test_assert(elapsed > frozen && engine->clock.beats > 0u);
    lib_test_assert(engine->clock.status == LIB_STATUS_OK);
    lib_test_assert(engine->clock.beats == elapsed / 10000000u);
    lib_test_assert(elapsed <= engine->clock.target_ticks);
    lib_c_printf("cpu_100ns=%llu lag_ns=%llu ", cpu, engine->clock.target_ticks - elapsed);
    lib_c_printf("halt=%d frozen=%llu elapsed=%llu beats=%llu active=%llu hz=%llu\n",
        halt, frozen, elapsed, engine->clock.beats,
        engine->clock.active_counts, engine->clock.frequency);
}

static void exercise(lib_bool halt)
{
    runos_engine engine = {0};
    lib_atomic_i32_initialize(&engine.stop, 0);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &engine.wake) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_neutral_create(&runos_profile, &engine.core) == LIB_STATUS_OK);
    const x86_core_machine_attachment attachment = {
        .context = &engine.clock, .finalize_devices = finish,
        .deadline = runos_deadline, .after_internal_advance = runos_advance
    };
    lib_test_assert(x86_core_machine_bind_attachment(engine.core, &attachment) == LIB_STATUS_OK);
    /* CLI then HLT, or CLI then JMP to itself. */
    const lib_u8 boot[4096] = {[0xff0] = 0xfa, halt ? 0xf4 : 0xeb, 0xfe};
    lib_test_assert(runos_map_probe(engine.core, boot) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(engine.core) == LIB_STATUS_OK);
    const emulator_machine_driver driver = runos_driver(&engine);
    emulator_machine *host;
    lib_test_assert(emulator_machine_create(&host, &driver) == LIB_STATUS_OK);
    controls(host, &engine, halt);
    lib_test_assert(emulator_machine_destroy(host) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_destroy(engine.core) == LIB_STATUS_OK);
    base_sync_event_destroy(engine.wake);
}

int main(void)
{
    exercise(LIB_TRUE);
    exercise(LIB_FALSE);
    return 0;
}
