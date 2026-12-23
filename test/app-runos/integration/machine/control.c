#include "kvm/base/publisher_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/win32/clock_interface.h"
#include "machine/driver_interface.h"
#include "board/profile_interface.h"
#include "board/power_interface.h"
#include "machine/probe_interface.h"

#define HEARTBEAT_TICKS 10000000u

static lib_u64 beats;

static void reset_clock(void *context)
{
    (void)context;
    beats = 0u;
}

static void runos_deadline(void *context, lib_u64 now,
    x86_core_machine_attachment_deadline_observation *out)
{
    (void)context;
    out->source_ticks = HEARTBEAT_TICKS - now % HEARTBEAT_TICKS;
}

static void runos_advance(void *context, lib_u64 ticks, lib_u64 due)
{
    (void)context;
    (void)ticks;
    if (due % HEARTBEAT_TICKS == 0u) ++beats;
}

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

static lib_u64 counter(void)
{
    lib_win32_counter value;
    lib_test_assert(lib_win32_query_performance_counter(&value));
    return (lib_u64)value.QuadPart;
}

static lib_u64 transition(emulator_machine *host, lib_bool (*request)(emulator_machine *),
    emulator_machine_state expected)
{
    const lib_u64 start = counter();
    lib_test_assert(request(host));
    wait_for(host, expected);
    return counter() - start;
}

static lib_u64 check_time(runos_engine *engine)
{
    const lib_u64 elapsed = guest_ticks(engine);
    lib_test_assert(engine->clock.status == LIB_STATUS_OK);
    lib_test_assert(!engine->clock.enabled);
    lib_test_assert(beats == elapsed / 10000000u);
    lib_test_assert(elapsed <= engine->clock.target_ticks);
    return elapsed;
}

static void controls(emulator_machine *host, runos_engine *engine, lib_bool halt, lib_bool audit)
{
    lib_test_assert(emulator_machine_start(host));
    wait_for(host, EMULATOR_MACHINE_RUNNING);
    base_sync_sleep_milliseconds(80u);
    const lib_u32 generation = emulator_machine_run_generation(host);
    const lib_u64 reset = transition(host, emulator_machine_reset, EMULATOR_MACHINE_PAUSED);
    lib_test_assert(emulator_machine_run_generation(host) == generation + 1u);
    const lib_u64 initial = check_time(engine);
    base_sync_sleep_milliseconds(20u);
    lib_test_assert(guest_ticks(engine) == initial);
    transition(host, emulator_machine_resume, EMULATOR_MACHINE_RUNNING);

    const lib_u64 start = counter();
    const lib_u64 cpu_start = runos_process_time_100ns();
    lib_test_assert(cpu_start != LIB_UINT64_MAX);
    base_sync_sleep_milliseconds(audit ? 300u : 30u);
    const lib_u64 cpu_end = runos_process_time_100ns();
    lib_test_assert(cpu_end != LIB_UINT64_MAX);
    const lib_u64 cpu = cpu_end - cpu_start;
    const lib_u64 span = counter() - start;
    const lib_u64 pause = transition(host, emulator_machine_pause, EMULATOR_MACHINE_PAUSED);
    const lib_u64 frozen = check_time(engine);
    lib_test_assert(frozen > initial);
    base_sync_sleep_milliseconds(30u);
    lib_test_assert(guest_ticks(engine) == frozen);
    const lib_u64 resume = transition(host, emulator_machine_resume, EMULATOR_MACHINE_RUNNING);
    base_sync_sleep_milliseconds(40u);
    const lib_u64 stop = transition(host, emulator_machine_stop, EMULATOR_MACHINE_STOPPED);
    const lib_u64 elapsed = check_time(engine);
    lib_test_assert(elapsed > frozen);
    /* Observe the recreated VP after the final timed transition. */
    x86_core_cpu_state state;
    lib_test_assert(x86_core_machine_get_cpu_state(engine->core, &state) == LIB_STATUS_OK);
    lib_test_assert(state.halted == halt);
    lib_test_assert(state.eip == (halt ? 0xfff2u : 0xfff1u));
    if (audit) {
        lib_c_printf("%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
            (lib_u32)halt, engine->clock.frequency, span, cpu, reset, pause, resume, stop,
            elapsed, engine->clock.target_ticks - elapsed);
        lib_c_fflush(lib_c_stdout);
    }
}

static void check_write_turn(runos_engine *engine)
{
    runos_ide *ide = &engine->ide;
    engine->pci.core = engine->core;
    lib_test_assert(runos_ide_attach(engine->core, &engine->pci, ide) == LIB_STATUS_OK);
    const runos_pci_bar *bar = &engine->pci.fixed[1].bars[4];
    for (unsigned i = 0; i < 2u; ++i) {
        lib_test_assert(bar->ports.write(bar->owner, 0, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(ide->write_phase == RUNOS_WRITE_START);
        lib_test_assert(runos_ide_service(ide, engine->board));
        lib_test_assert(ide->write_phase == RUNOS_WRITE_SLICE && !ide->written_bytes);
        if (!i) {
            lib_test_assert(bar->ports.write(bar->owner, 0, 1, 0) == LIB_STATUS_OK);
            lib_test_assert(ide->cancel && ide->write_phase == RUNOS_WRITE_IDLE);
        }
        runos_ide_reset(ide);
        lib_test_assert(!ide->cancel && ide->write_phase == RUNOS_WRITE_IDLE);
    }
    lib_test_assert(bar->ports.write(bar->owner, 0, 1, 9) == LIB_STATUS_OK);
    lib_test_assert(ide->write_phase == RUNOS_WRITE_IDLE);
    runos_ide_reset(ide);
}

static void observe_slice(void *context)
{
    (void)context;
}

static void check_button(runos_engine *engine, const emulator_machine_driver *driver)
{
    lib_test_assert(driver->reset(engine));
    driver->set_executor_callback(engine, observe_slice, LIB_NULL);
    lib_test_assert(!runos_request_power_button(engine));
    lib_test_assert(x86_core_machine_bus_write(engine->core, RUNOS_PM_BASE + 3u, 1u) == LIB_STATUS_OK);
    lib_test_assert(driver->run(engine));
    lib_test_assert(runos_request_power_button(engine));
    lib_test_assert(runos_request_power_button(engine));
    lib_test_assert(!runos_power_button_pending(engine->power));
    lib_test_assert(driver->run(engine) && runos_power_button_pending(engine->power));
    lib_test_assert(runos_request_power_button(engine));

    /* The guest clears PWRBTN_STS but cancels shutdown. No queued second press. */
    lib_test_assert(x86_core_machine_bus_write(engine->core, RUNOS_PM_BASE + 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(driver->run(engine) && !runos_power_button_pending(engine->power));
    lib_test_assert(!engine->power->shutdown && runos_request_power_button(engine));
    lib_test_assert(driver->run(engine) && runos_power_button_pending(engine->power));
    lib_test_assert(driver->reset(engine) && !runos_request_power_button(engine));
}

static void exercise(lib_bool halt, lib_bool audit)
{
    runos_engine engine = {0};
    lib_atomic_i32_initialize(&engine.stop, 0);
    lib_test_assert(runos_wake_create(&engine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_neutral_create(&runos_profile, &engine.core) == LIB_STATUS_OK);
    const x86_core_machine_attachment attachment = {
        .context = &engine.clock, .reset_clocks = reset_clock, .finalize_devices = finish,
        .deadline = runos_deadline, .after_internal_advance = runos_advance
    };
    lib_test_assert(x86_core_machine_bind_attachment(engine.core, &attachment) == LIB_STATUS_OK);
    if (halt && !audit) check_write_turn(&engine);
    x86_nxvm_board_profile_services services = {.core = engine.core};
    runos_power power = {.decode = LIB_TRUE};
    x86_nxvm_board_profile_binding device = {0};
    if (!halt && !audit) {
        lib_test_assert(x86_nxvm_board_pic_initialize(&services.pic_master,
            &services.pic_slave, engine.core, X86_NXVM_BOARD_PIC_TOPOLOGY_CASCADED) == LIB_STATUS_OK);
        lib_test_assert(runos_power_bind(&services, &power, &device) == LIB_STATUS_OK);
        engine.power = &power;
    }
    /* CLI then HLT, or CLI then JMP to itself. */
    const lib_u8 boot[4096] = {[0xff0] = 0xfa, halt ? 0xf4 : 0xeb, 0xfe};
    lib_test_assert(runos_map_probe(engine.core, boot) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(engine.core) == LIB_STATUS_OK);
    if (halt && !audit) {
        /* Several elapsed periods must leave an IRQ service opportunity
         * between edges and a short wake for the outstanding one. */
        lib_test_assert(x86_core_machine_reset(engine.core) == LIB_STATUS_OK);
        runos_heartbeat_set(&engine.clock, LIB_TRUE);
        engine.clock.active_counts = engine.clock.frequency / 20u;
        lib_test_assert(!beats);
        engine.halted = LIB_TRUE;
        lib_test_assert(runos_settle(&engine) == LIB_STATUS_OK);
        lib_test_assert(beats == 1u && !engine.halted && engine.clock.wait_us == 100u);
        runos_heartbeat_set(&engine.clock, LIB_FALSE);
    }
    const emulator_machine_driver driver = runos_driver(&engine);
    if (halt && !audit) {
        /* A terminal settlement error must survive delivery to the monitor,
         * but the following boot owns a fresh diagnostic. */
        engine.clock.status = LIB_STATUS_LIMIT_EXCEEDED;
        lib_test_assert(!driver.run(&engine));
        lib_test_assert(lib_text_find_substring(engine.failure, "settle status") &&
            lib_text_find_substring(engine.failure, "BAR0"));
        lib_test_assert(driver.reset(&engine) && !engine.failure[0]);
    }
    if (engine.power) {
        check_button(&engine, &driver);
        engine.power = LIB_NULL;
        device.finalize(&power);
        x86_nxvm_board_pic_finalize(services.pic_master, services.pic_slave);
    }
    emulator_machine *host;
    kvm_publisher publisher;
    lib_test_assert(kvm_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_publisher_output(&publisher), &host) == LIB_STATUS_OK);
    controls(host, &engine, halt, audit);
    lib_test_assert(emulator_machine_destroy(host) == LIB_STATUS_OK);
    kvm_publisher_dispose(&publisher);
    lib_test_assert(x86_core_machine_destroy(engine.core) == LIB_STATUS_OK);
    runos_wake_destroy(&engine);
}

int main(int argc, char **argv)
{
    const lib_bool audit = argc == 2 && lib_text_compare(argv[1], "--qualify") == 0;
    lib_test_assert(argc == 1 || audit);
    if (audit) lib_c_printf("halt,hz,span_qpc,cpu_100ns,reset_qpc,pause_qpc,resume_qpc,stop_qpc,elapsed_ns,lag_ns\n");
    /* One functional pair by default. Qualification adds twenty alternating pairs. */
    for (lib_u32 i = 0; i < (audit ? 21u : 1u); ++i) {
        exercise(i % 2u == 0u, audit);
        exercise(i % 2u != 0u, audit);
    }
    return 0;
}
