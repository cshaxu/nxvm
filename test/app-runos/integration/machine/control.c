#include "lib/types/memory_interface.h"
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

#define APP_RUNOS_TEST_INTEGRATION_MACHINE_HEARTBEAT_TICKS 10000000u

static lib_u64 app_runos_test_integration_machine_beats;

static void app_runos_test_integration_machine_reset_clock(void *context)
{
    (void)context;
    app_runos_test_integration_machine_beats = 0u;
}

static void app_runos_test_integration_machine_deadline(void *context, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out)
{
    (void)context;
    out->source_ticks = APP_RUNOS_TEST_INTEGRATION_MACHINE_HEARTBEAT_TICKS - now % APP_RUNOS_TEST_INTEGRATION_MACHINE_HEARTBEAT_TICKS;
}

static void app_runos_test_integration_machine_advance(void *context, lib_u64 ticks, lib_u64 due)
{
    (void)context;
    (void)ticks;
    if (due % APP_RUNOS_TEST_INTEGRATION_MACHINE_HEARTBEAT_TICKS == 0u) ++app_runos_test_integration_machine_beats;
}

static void app_runos_test_integration_machine_finish(void *context)
{
    const app_runos_machine_heartbeat *clock = context;
    lib_test_assert(!clock->enabled);
}

static void app_runos_test_integration_machine_wait_for(emulator_machine *host, emulator_machine_state state)
{
    for (lib_u32 n = 0; n < 2000; ++n) {
        if (emulator_machine_state_get(host) == state) return;
        lib_test_assert(emulator_machine_state_get(host) != EMULATOR_MACHINE_ERROR);
        lib_base_sync_sleep_milliseconds(1u);
    }
    lib_test_assert(0 && "Emulator transition timeout");
}

static lib_u64 app_runos_test_integration_machine_guest_ticks(app_runos_machine_engine *engine)
{
    lib_u64 ticks;
    lib_test_assert(x86_core_base_machine_get_elapsed_ticks(engine->core, &ticks) == LIB_STATUS_OK);
    return ticks;
}

static lib_u64 app_runos_test_integration_machine_counter(void)
{
    lib_win32_counter value;
    lib_test_assert(lib_win32_query_performance_counter(&value));
    return (lib_u64)value.QuadPart;
}

static lib_u64 app_runos_test_integration_machine_transition(emulator_machine *host, lib_bool (*request)(emulator_machine *),
    emulator_machine_state expected)
{
    const lib_u64 start = app_runos_test_integration_machine_counter();
    lib_test_assert(request(host));
    app_runos_test_integration_machine_wait_for(host, expected);
    return app_runos_test_integration_machine_counter() - start;
}

static lib_u64 app_runos_test_integration_machine_check_time(app_runos_machine_engine *engine)
{
    const lib_u64 elapsed = app_runos_test_integration_machine_guest_ticks(engine);
    lib_test_assert(engine->clock.status == LIB_STATUS_OK);
    lib_test_assert(!engine->clock.enabled);
    lib_test_assert(app_runos_test_integration_machine_beats == elapsed / 10000000u);
    lib_test_assert(elapsed <= engine->clock.target_ticks);
    return elapsed;
}

static void app_runos_test_integration_machine_controls(emulator_machine *host, app_runos_machine_engine *engine, lib_bool halt, lib_bool audit)
{
    lib_test_assert(emulator_machine_start(host));
    app_runos_test_integration_machine_wait_for(host, EMULATOR_MACHINE_RUNNING);
    lib_base_sync_sleep_milliseconds(80u);
    const lib_u32 generation = emulator_machine_run_generation(host);
    const lib_u64 reset = app_runos_test_integration_machine_transition(host, emulator_machine_reset, EMULATOR_MACHINE_PAUSED);
    lib_test_assert(emulator_machine_run_generation(host) == generation + 1u);
    const lib_u64 initial = app_runos_test_integration_machine_check_time(engine);
    lib_base_sync_sleep_milliseconds(20u);
    lib_test_assert(app_runos_test_integration_machine_guest_ticks(engine) == initial);
    app_runos_test_integration_machine_transition(host, emulator_machine_resume, EMULATOR_MACHINE_RUNNING);

    const lib_u64 start = app_runos_test_integration_machine_counter();
    const lib_u64 cpu_start = app_runos_machine_process_time_100ns();
    lib_test_assert(cpu_start != LIB_UINT64_MAX);
    lib_base_sync_sleep_milliseconds(audit ? 300u : 30u);
    const lib_u64 cpu_end = app_runos_machine_process_time_100ns();
    lib_test_assert(cpu_end != LIB_UINT64_MAX);
    const lib_u64 cpu = cpu_end - cpu_start;
    const lib_u64 span = app_runos_test_integration_machine_counter() - start;
    const lib_u64 pause = app_runos_test_integration_machine_transition(host, emulator_machine_pause, EMULATOR_MACHINE_PAUSED);
    const lib_u64 frozen = app_runos_test_integration_machine_check_time(engine);
    lib_test_assert(frozen > initial);
    lib_base_sync_sleep_milliseconds(30u);
    lib_test_assert(app_runos_test_integration_machine_guest_ticks(engine) == frozen);
    const lib_u64 resume = app_runos_test_integration_machine_transition(host, emulator_machine_resume, EMULATOR_MACHINE_RUNNING);
    lib_base_sync_sleep_milliseconds(40u);
    const lib_u64 stop = app_runos_test_integration_machine_transition(host, emulator_machine_stop, EMULATOR_MACHINE_STOPPED);
    const lib_u64 elapsed = app_runos_test_integration_machine_check_time(engine);
    lib_test_assert(elapsed > frozen);
    /* Observe the recreated VP after the final timed transition. */
    x86_core_base_cpu_state state;
    lib_test_assert(x86_core_base_machine_get_cpu_state(engine->core, &state) == LIB_STATUS_OK);
    lib_test_assert(state.halted == halt);
    lib_test_assert(state.eip == (halt ? 0xfff2u : 0xfff1u));
    if (audit) {
        lib_c_printf("%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
            (lib_u32)halt, engine->clock.frequency, span, cpu, reset, pause, resume, stop,
            elapsed, engine->clock.target_ticks - elapsed);
        lib_c_fflush(lib_c_stdout);
    }
}

static void app_runos_test_integration_machine_check_write_turn(app_runos_machine_engine *engine)
{
    app_runos_board_ide *ide = &engine->ide;
    lib_test_assert(app_runos_board_ide_attach(engine->core, &engine->pci, ide) == LIB_STATUS_OK);
    const app_runos_board_pci_bar *bar = &engine->pci.fixed[1].bars[4];
    for (unsigned i = 0; i < 2u; ++i) {
        lib_test_assert(bar->ports.write(bar->owner, 0, 1, 1) == LIB_STATUS_OK);
        lib_test_assert(ide->write_phase == APP_RUNOS_BOARD_WRITE_START);
        lib_test_assert(app_runos_board_ide_service(ide, engine->board));
        lib_test_assert(ide->write_phase == APP_RUNOS_BOARD_WRITE_SLICE && !ide->written_bytes);
        if (!i) {
            lib_test_assert(bar->ports.write(bar->owner, 0, 1, 0) == LIB_STATUS_OK);
            lib_test_assert(ide->cancel && ide->write_phase == APP_RUNOS_BOARD_WRITE_IDLE);
        }
        app_runos_board_ide_reset(ide);
        lib_test_assert(!ide->cancel && ide->write_phase == APP_RUNOS_BOARD_WRITE_IDLE);
    }
    lib_test_assert(bar->ports.write(bar->owner, 0, 1, 9) == LIB_STATUS_OK);
    lib_test_assert(ide->write_phase == APP_RUNOS_BOARD_WRITE_IDLE);
    app_runos_board_ide_reset(ide);
}

static void app_runos_test_integration_machine_observe_slice(void *context)
{
    (void)context;
}

static lib_u8 app_runos_test_integration_machine_read_cd(app_runos_board_atapi *cd, lib_u16 port)
{
    lib_u32 data;
    lib_test_assert(nxvm_hardware_chips_optical_atapi_read(cd->chip, port, 0, &data) == LIB_STATUS_OK);
    return (lib_u8)data;
}

static void app_runos_test_integration_machine_inquiry(app_runos_board_atapi *cd, lib_bool dma)
{
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x171, 1, dma);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x174, 1, 16);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x175, 1, 0);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x177, 1, 0xa0);
    lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x172) == 1 && app_runos_test_integration_machine_read_cd(cd, 0x177) == 0x48);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x170, 2, 0x12);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x170, 2, 0);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x170, 2, 36);
    for (int i = 0; i < 3; ++i) nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x170, 2, 0);
}

static lib_u8 app_runos_test_integration_machine_scsi_byte(app_runos_board_pci_bar *bar, lib_u16 offset)
{
    lib_u32 value;
    lib_test_assert(bar->ports.read(bar->owner, offset, 0, &value) == LIB_STATUS_OK);
    return (lib_u8)value;
}

static void app_runos_test_integration_machine_check_scsi(app_runos_machine_engine *engine)
{
    static app_runos_board_scsi s = {.units = 2};
    app_runos_board_pci_bus bus = {
        .core = engine->core, .memory_bytes = engine->pci.memory_bytes, .power = engine->power
    };
    lib_test_assert(app_runos_board_scsi_install(&s, &bus) == LIB_STATUS_OK);
    s.endpoint.pci.command = 5;
    app_runos_board_pci_bar *bar = &s.endpoint.pci.bars[0];
    const lib_u8 app_runos_test_integration_machine_inquiry[] = {0x80, 0x12, 0, 0, 0, 36, 0};
    lib_test_assert(bar->ports.write(bar->owner, 16, 1, 1) == LIB_STATUS_OK);
    for (unsigned i = 0; i < sizeof(app_runos_test_integration_machine_inquiry); ++i)
        lib_test_assert(bar->ports.write(bar->owner, 8, 1, app_runos_test_integration_machine_inquiry[i]) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 12, 1, 0x42) == LIB_STATUS_OK);
    lib_test_assert(app_runos_test_integration_machine_scsi_byte(bar, 16) == 0x81 && app_runos_test_integration_machine_scsi_byte(bar, 20) == 0x18);
    lib_test_assert(bar->ports.write(bar->owner, 0, 1, 36) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 12, 1, 0x90) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 0x44, 4, 36) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 0x48, 4, 0x3000) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 0x40, 4, 0x83) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_scsi_service(&s) && !app_runos_board_scsi_service(&s));
    lib_u8 data[36];
    lib_test_assert(x86_core_base_machine_memory_read(engine->core, 0x3000, data, sizeof(data)) == LIB_STATUS_OK);
    lib_test_assert(data[0] == 5 && data[16] == 'D');
    lib_test_assert(app_runos_test_integration_machine_scsi_byte(bar, 16) == 0x93 && app_runos_test_integration_machine_scsi_byte(bar, 20) == 0x10);
    lib_test_assert(bar->ports.write(bar->owner, 12, 1, 0x11) == LIB_STATUS_OK);
    lib_test_assert(app_runos_test_integration_machine_scsi_byte(bar, 8) == 0 && app_runos_test_integration_machine_scsi_byte(bar, 8) == 0);
    lib_test_assert(bar->ports.write(bar->owner, 12, 1, 0x12) == LIB_STATUS_OK);
    lib_test_assert(app_runos_test_integration_machine_scsi_byte(bar, 20) == 0x20);
    lib_test_assert(bar->ports.write(bar->owner, 16, 1, 7) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 12, 1, 0x41) == LIB_STATUS_OK);
    lib_test_assert(app_runos_test_integration_machine_scsi_byte(bar, 20) == 0x20);
    nxvm_hardware_chips_optical_scsi_reset(s.chip);
    nxvm_hardware_chips_optical_scsi_destroy(s.chip);
}

static void app_runos_test_integration_machine_check_optical(app_runos_machine_engine *engine)
{
    app_runos_board_atapi *cd = engine->ide.cd;
    lib_test_assert(x86_core_base_machine_reset(engine->core) == LIB_STATUS_OK);
    lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x174) == 0x14 && app_runos_test_integration_machine_read_cd(cd, 0x175) == 0xeb);
    app_runos_test_integration_machine_inquiry(cd, LIB_FALSE);
    lib_u8 pio[36];
    for (lib_u32 i = 0; i < sizeof(pio); i += 2) {
        if (!(i % 16)) {
            lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x376) == 0x48 && nxvm_hardware_board_base_pic_irq_source_is_asserted(cd->irq));
            lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x177) == 0x48 && !nxvm_hardware_board_base_pic_irq_source_is_asserted(cd->irq));
            lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x174) == (i == 32 ? 4 : 16));
        }
        lib_u32 word;
        lib_test_assert(nxvm_hardware_chips_optical_atapi_read(cd->chip, 0x170, 0, &word) == LIB_STATUS_OK);
        pio[i] = (lib_u8)word;
        pio[i+1] = (lib_u8)(word >> 8);
    }
    lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x172) == 3 && app_runos_test_integration_machine_read_cd(cd, 0x177) == 0x40);
    lib_test_assert(pio[0] == 5 && pio[1] == 0x80 && pio[16] == 'D');

    app_runos_board_pci_function *controller = &engine->pci.fixed[1];
    app_runos_board_pci_bar *bar = &controller->bars[4];
    controller->command = 5;
    bar->enabled = LIB_TRUE;
    lib_u32 entry[] = {0x3000, 0x80000024};
    lib_test_assert(x86_core_base_machine_memory_write(engine->core, 0x2000, entry, sizeof(entry)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_inquiry(cd, LIB_TRUE);
    lib_test_assert(bar->ports.write(bar->owner, 12, 4, 0x2000) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 8, 1, 9) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_service(&engine->ide, engine->board));
    lib_u8 dma[36];
    lib_test_assert(x86_core_base_machine_memory_read(engine->core, 0x3000, dma, sizeof(dma)) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(pio, dma, sizeof(pio)));
    lib_test_assert(engine->ide.secondary.status == 0x24 && app_runos_test_integration_machine_read_cd(cd, 0x177) == 0x40);

    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x177, 1, 0xa0);
    for (int i = 0; i < 6; ++i) nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x170, 2, 0);
    lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x177) == 0x41);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x171, 1, 0);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x174, 1, 18);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x177, 1, 0xa0);
    for (int i = 0; i < 6; ++i)
        nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x170, 2, i == 0 ? 3 : i == 2 ? 18 : 0);
    for (int i = 0; i < 6; ++i) (void)app_runos_test_integration_machine_read_cd(cd, 0x170);
    lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x170) == 0x3a);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x376, 1, 4);
    nxvm_hardware_chips_optical_atapi_write(cd->chip, 0x376, 1, 0);
    lib_test_assert(app_runos_test_integration_machine_read_cd(cd, 0x175) == 0xeb && !nxvm_hardware_chips_optical_atapi_dma(cd->chip, LIB_NULL));
}

static void app_runos_test_integration_machine_check_button(app_runos_machine_engine *engine, const emulator_machine_driver *driver)
{
    lib_test_assert(driver->reset(engine));
    driver->set_executor_callback(engine, app_runos_test_integration_machine_observe_slice, LIB_NULL);
    lib_test_assert(!app_runos_machine_request_power_button(engine));
    lib_test_assert(x86_core_base_machine_bus_write(engine->core, APP_RUNOS_BOARD_PM_BASE + 3u, 1u) == LIB_STATUS_OK);
    lib_test_assert(driver->run(engine));
    lib_test_assert(app_runos_machine_request_power_button(engine));
    lib_test_assert(app_runos_machine_request_power_button(engine));
    lib_test_assert(!app_runos_board_power_button_pending(engine->power));
    lib_test_assert(driver->run(engine) && app_runos_board_power_button_pending(engine->power));
    lib_test_assert(app_runos_machine_request_power_button(engine));

    /* The guest clears PWRBTN_STS but cancels shutdown. No queued second press. */
    lib_test_assert(x86_core_base_machine_bus_write(engine->core, APP_RUNOS_BOARD_PM_BASE + 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(driver->run(engine) && !app_runos_board_power_button_pending(engine->power));
    lib_test_assert(!engine->power->shutdown && app_runos_machine_request_power_button(engine));
    lib_test_assert(driver->run(engine) && app_runos_board_power_button_pending(engine->power));
    lib_test_assert(driver->reset(engine) && !app_runos_machine_request_power_button(engine));
}

/* The control fixture binds only CPU clocks, without a VGA board. */
static lib_status app_runos_test_integration_machine_no_video(void *context,
    kvm_types_window_frame_storage *frame, lib_bool *produced)
{
    (void)context;
    (void)frame;
    *produced = LIB_FALSE;
    return LIB_STATUS_OK;
}

static void app_runos_test_integration_machine_exercise(lib_bool halt, lib_bool audit)
{
    app_runos_machine_engine engine = {0};
    lib_atomic_i32_initialize(&engine.stop, 0);
    lib_test_assert(app_runos_machine_wake_create(&engine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_neutral_create(&app_runos_board_profile, &engine.core) == LIB_STATUS_OK);
    engine.pci.core = engine.core;
    engine.pci.memory_bytes = app_runos_board_profile.memory_bytes;
    const x86_core_base_machine_attachment attachment = {
        .context = &engine.clock, .reset_clocks = app_runos_test_integration_machine_reset_clock, .finalize_devices = app_runos_test_integration_machine_finish,
        .deadline = app_runos_test_integration_machine_deadline, .after_internal_advance = app_runos_test_integration_machine_advance
    };
    lib_test_assert(x86_core_base_machine_bind_attachment(engine.core, &attachment) == LIB_STATUS_OK);
    if (halt && !audit) app_runos_test_integration_machine_check_write_turn(&engine);
    nxvm_hardware_board_base_profile_services services = {.core = engine.core};
    app_runos_board_power power = {.decode = LIB_TRUE};
    nxvm_hardware_board_base_profile_binding device = {0};
    if (!halt && !audit) {
        lib_test_assert(nxvm_hardware_board_base_pic_initialize(&services.pic_master,
            &services.pic_slave, engine.core, NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) == LIB_STATUS_OK);
        lib_test_assert(app_runos_board_power_bind(&services, &power, &device) == LIB_STATUS_OK);
        engine.power = &power;
        static app_runos_board_atapi cd = {.units = 1};
        engine.ide.cd = &cd;
        lib_test_assert(nxvm_hardware_board_base_pic_irq_source_bind(&cd.irq, services.pic_master,
            services.pic_slave, 15u) == LIB_STATUS_OK);
        lib_test_assert(app_runos_board_ide_attach(engine.core, &engine.pci, &engine.ide) == LIB_STATUS_OK);
    }
    /* CLI then HLT, or CLI then JMP to itself. */
    const lib_u8 boot[4096] = {[0xff0] = 0xfa, halt ? 0xf4 : 0xeb, 0xfe};
    lib_test_assert(app_runos_machine_map_probe(engine.core, boot) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(engine.core) == LIB_STATUS_OK);
    if (halt && !audit) {
        /* Several elapsed periods must leave an IRQ service opportunity
         * between edges and a short wake for the outstanding one. */
        lib_test_assert(x86_core_base_machine_reset(engine.core) == LIB_STATUS_OK);
        const lib_u64 partial = APP_RUNOS_TEST_INTEGRATION_MACHINE_HEARTBEAT_TICKS / 2u;
        lib_u8 reached;
        lib_test_assert(x86_core_base_machine_settle_host_time(engine.core, partial, &reached) == LIB_STATUS_OK);
        lib_test_assert(!reached && app_runos_test_integration_machine_guest_ticks(&engine) == partial);
        lib_test_assert(x86_core_base_machine_settle_host_time(engine.core, partial, &reached) == LIB_STATUS_OK);
        lib_test_assert(!reached && app_runos_test_integration_machine_guest_ticks(&engine) == partial);
        app_runos_machine_heartbeat_set(&engine.clock, LIB_TRUE);
        engine.clock.active_counts = engine.clock.frequency / 20u;
        lib_test_assert(!app_runos_test_integration_machine_beats);
        engine.halted = LIB_TRUE;
        lib_test_assert(app_runos_machine_settle(&engine) == LIB_STATUS_OK);
        lib_test_assert(app_runos_test_integration_machine_beats == 1u && !engine.halted && engine.clock.wait_us == 100u);
        lib_test_assert(engine.clock.device_budget_us == APP_RUNOS_TEST_INTEGRATION_MACHINE_HEARTBEAT_TICKS / 1000u);
        app_runos_machine_heartbeat_set(&engine.clock, LIB_FALSE);
    }
    emulator_machine_driver driver = app_runos_machine_driver(&engine);
    lib_test_assert(driver.copy_frame == app_runos_machine_capture);
    driver.copy_frame = app_runos_test_integration_machine_no_video;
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
        app_runos_test_integration_machine_check_optical(&engine);
        app_runos_test_integration_machine_check_scsi(&engine);
        app_runos_test_integration_machine_check_button(&engine, &driver);
        engine.power = LIB_NULL;
        nxvm_hardware_chips_optical_atapi_destroy(engine.ide.cd->chip);
        engine.ide.cd = LIB_NULL;
        device.finalize(&power);
        nxvm_hardware_board_base_pic_finalize(services.pic_master, services.pic_slave);
    }
    emulator_machine *host;
    kvm_base_publisher publisher;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &host) == LIB_STATUS_OK);
    app_runos_test_integration_machine_controls(host, &engine, halt, audit);
    if (halt && !audit) {
        const lib_u32 normal = 0x80000000u | (600u << 16) | 800u;
        const lib_u32 full = 0x80000000u | (768u << 16) | 1024u;
        lib_test_assert(lib_win32_reset_event(engine.wake));
        app_runos_machine_request_viewport(&engine, full);
        lib_test_assert(lib_win32_wait_for_single_object(engine.wake, 0) == LIB_WIN32_WAIT_OBJECT_0);
        /* A recreated fullscreen Window reports its settled size once. */
        app_runos_machine_request_viewport(&engine, full);
        lib_test_assert(lib_win32_wait_for_single_object(engine.wake, 0) == LIB_WIN32_WAIT_TIMEOUT);
        app_runos_machine_request_viewport(&engine, normal);
        lib_test_assert(lib_win32_wait_for_single_object(engine.wake, 0) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(lib_atomic_u32_load_explicit(&engine.viewport, LIB_MEMORY_ORDER_ACQUIRE) == normal);
    }
    lib_test_assert(emulator_machine_destroy(host) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    lib_test_assert(x86_core_base_machine_destroy(engine.core) == LIB_STATUS_OK);
    app_runos_machine_wake_destroy(&engine);
}

void app_runos_test_board_check_usb_serial(void);
void app_runos_test_storage_check_optical_window(void);

int main(int argc, char **argv)
{
    app_runos_test_board_check_usb_serial();
    app_runos_test_storage_check_optical_window();
    const lib_bool audit = argc == 2 && lib_text_compare(argv[1], "--qualify") == 0;
    lib_test_assert(argc == 1 || audit);
    if (audit) lib_c_printf("halt,hz,span_qpc,cpu_100ns,reset_qpc,pause_qpc,resume_qpc,stop_qpc,elapsed_ns,lag_ns\n");
    /* One functional pair by default. Qualification adds twenty alternating pairs. */
    for (lib_u32 i = 0; i < (audit ? 21u : 1u); ++i) {
        app_runos_test_integration_machine_exercise(i % 2u == 0u, audit);
        app_runos_test_integration_machine_exercise(i % 2u != 0u, audit);
    }
    return 0;
}
