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

static lib_u8 read_cd(runos_atapi *cd, lib_u16 port)
{
    lib_u32 data;
    lib_test_assert(runos_atapi_read(cd, port, 0, &data) == LIB_STATUS_OK);
    return (lib_u8)data;
}

static void inquiry(runos_atapi *cd, lib_bool dma)
{
    runos_atapi_write(cd, 0x171, 1, dma);
    runos_atapi_write(cd, 0x174, 1, 16);
    runos_atapi_write(cd, 0x175, 1, 0);
    runos_atapi_write(cd, 0x177, 1, 0xa0);
    lib_test_assert(read_cd(cd, 0x172) == 1 && read_cd(cd, 0x177) == 0x48);
    runos_atapi_write(cd, 0x170, 2, 0x12);
    runos_atapi_write(cd, 0x170, 2, 0);
    runos_atapi_write(cd, 0x170, 2, 36);
    for (int i = 0; i < 3; ++i) runos_atapi_write(cd, 0x170, 2, 0);
}

static void check_usb_disc(void)
{
    static runos_usb_disc device;
    lib_u8 bytes[64] = {0x80,6,0,1,0,0,18,0};
    runos_usb_disc_reset(&device);
    lib_test_assert(runos_usb_packet(&device, 0, 0, bytes, 8) == 8);
    lib_test_assert(runos_usb_packet(&device, 0, 2, bytes, 64) == 18);
    lib_test_assert(bytes[1] == 1 && bytes[7] == 64);
    lib_u8 config[8] = {0,9,1};
    lib_test_assert(runos_usb_packet(&device, 0, 0, config, 8) == 8);

    /* Bulk INQUIRY, short data and status with the original tag. */
    lib_u8 cbw[31] = {'U','S','B','C',9,0,0,0,64,0,0,0,0x80,0,6,0x12,0,0,0,36};
    lib_test_assert(runos_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(runos_usb_packet(&device, 1, 2, bytes, 64) == 36);
    lib_test_assert(bytes[0] == 5 && bytes[1] == 0x80);
    lib_test_assert(runos_usb_packet(&device, 1, 2, bytes, 13) == 13);
    lib_test_assert(!lib_memory_compare(bytes, "USBS", 4) &&
        bytes[4] == 9 && bytes[8] == 28 && !bytes[12]);

    /* Empty drive, then REQUEST SENSE. */
    cbw[8] = cbw[15] = 0;
    lib_test_assert(runos_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(runos_usb_packet(&device, 1, 2, bytes, 13) == 13 && bytes[12] == 1);
    cbw[8] = cbw[19] = 18;
    cbw[15] = 3;
    lib_test_assert(runos_usb_packet(&device, 2, 1, cbw, 31) == 31);
    lib_test_assert(runos_usb_packet(&device, 1, 2, bytes, 18) == 18);
    lib_test_assert(bytes[2] == 2 && bytes[12] == 0x3a);
    runos_usb_disc_reset(&device);
    lib_test_assert(!device.sending && !device.configuration);
}

static lib_u8 scsi_byte(runos_pci_bar *bar, lib_u16 offset)
{
    lib_u32 value;
    lib_test_assert(bar->ports.read(bar->owner, offset, 0, &value) == LIB_STATUS_OK);
    return (lib_u8)value;
}

static void check_scsi(runos_engine *engine)
{
    static runos_scsi s = {.units = 2};
    runos_pci_bus bus = {.core = engine->core, .power = engine->power};
    runos_scsi_install(&s, &bus);
    s.pci.command = 5;
    runos_pci_bar *bar = &s.pci.bars[0];
    const lib_u8 inquiry[] = {0x80, 0x12, 0, 0, 0, 36, 0};
    lib_test_assert(bar->ports.write(&s, 16, 1, 1) == LIB_STATUS_OK);
    for (unsigned i = 0; i < sizeof(inquiry); ++i)
        lib_test_assert(bar->ports.write(&s, 8, 1, inquiry[i]) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(&s, 12, 1, 0x42) == LIB_STATUS_OK);
    lib_test_assert(scsi_byte(bar, 16) == 0x81 && scsi_byte(bar, 20) == 0x18);
    lib_test_assert(bar->ports.write(&s, 0, 1, 36) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(&s, 12, 1, 0x90) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(&s, 0x44, 4, 36) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(&s, 0x48, 4, 0x3000) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(&s, 0x40, 4, 0x83) == LIB_STATUS_OK);
    lib_test_assert(runos_scsi_service(&s) && !runos_scsi_service(&s));
    lib_u8 data[36];
    lib_test_assert(x86_core_machine_memory_read(engine->core, 0x3000, data, sizeof(data)) == LIB_STATUS_OK);
    lib_test_assert(data[0] == 5 && data[16] == 'D');
    lib_test_assert(scsi_byte(bar, 16) == 0x93 && scsi_byte(bar, 20) == 0x10);
    lib_test_assert(bar->ports.write(&s, 12, 1, 0x11) == LIB_STATUS_OK);
    lib_test_assert(scsi_byte(bar, 8) == 0 && scsi_byte(bar, 8) == 0);
    lib_test_assert(bar->ports.write(&s, 12, 1, 0x12) == LIB_STATUS_OK);
    lib_test_assert(scsi_byte(bar, 20) == 0x20);
    lib_test_assert(bar->ports.write(&s, 16, 1, 7) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(&s, 12, 1, 0x41) == LIB_STATUS_OK);
    lib_test_assert(scsi_byte(bar, 20) == 0x20);
    runos_scsi_reset(&s);
}

static void check_optical(runos_engine *engine)
{
    runos_atapi *cd = engine->ide.cd;
    lib_test_assert(x86_core_machine_reset(engine->core) == LIB_STATUS_OK);
    lib_test_assert(read_cd(cd, 0x174) == 0x14 && read_cd(cd, 0x175) == 0xeb);
    inquiry(cd, LIB_FALSE);
    lib_u8 pio[36];
    for (lib_u32 i = 0; i < sizeof(pio); i += 2) {
        if (!(i % 16)) {
            lib_test_assert(read_cd(cd, 0x376) == 0x48 && x86_nxvm_board_pic_irq_source_is_asserted(cd->irq));
            lib_test_assert(read_cd(cd, 0x177) == 0x48 && !x86_nxvm_board_pic_irq_source_is_asserted(cd->irq));
            lib_test_assert(read_cd(cd, 0x174) == (i == 32 ? 4 : 16));
        }
        lib_u32 word;
        lib_test_assert(runos_atapi_read(cd, 0x170, 0, &word) == LIB_STATUS_OK);
        pio[i] = (lib_u8)word;
        pio[i+1] = (lib_u8)(word >> 8);
    }
    lib_test_assert(read_cd(cd, 0x172) == 3 && read_cd(cd, 0x177) == 0x40);
    lib_test_assert(pio[0] == 5 && pio[1] == 0x80 && pio[16] == 'D');

    runos_pci_function *controller = &engine->pci.fixed[1];
    runos_pci_bar *bar = &controller->bars[4];
    controller->command = 5;
    bar->enabled = LIB_TRUE;
    lib_u32 entry[] = {0x3000, 0x80000024};
    lib_test_assert(x86_core_machine_memory_write(engine->core, 0x2000, entry, sizeof(entry)) == LIB_STATUS_OK);
    inquiry(cd, LIB_TRUE);
    lib_test_assert(bar->ports.write(bar->owner, 12, 4, 0x2000) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(bar->owner, 8, 1, 9) == LIB_STATUS_OK);
    lib_test_assert(runos_ide_service(&engine->ide, engine->board));
    lib_u8 dma[36];
    lib_test_assert(x86_core_machine_memory_read(engine->core, 0x3000, dma, sizeof(dma)) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(pio, dma, sizeof(pio)));
    lib_test_assert(engine->ide.secondary.status == 0x24 && read_cd(cd, 0x177) == 0x40);

    runos_atapi_write(cd, 0x177, 1, 0xa0);
    for (int i = 0; i < 6; ++i) runos_atapi_write(cd, 0x170, 2, 0);
    lib_test_assert(read_cd(cd, 0x177) == 0x41 && cd->unit[0].disc.asc == 0x3a);
    runos_atapi_write(cd, 0x376, 1, 4);
    runos_atapi_write(cd, 0x376, 1, 0);
    lib_test_assert(read_cd(cd, 0x175) == 0xeb && !cd->dma);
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
        static runos_atapi cd = {.units = 1};
        engine.ide.cd = &cd;
        engine.pci.core = engine.core;
        lib_test_assert(x86_nxvm_board_pic_irq_source_bind(&cd.irq, services.pic_master,
            services.pic_slave, 15u) == LIB_STATUS_OK);
        lib_test_assert(runos_ide_attach(engine.core, &engine.pci, &engine.ide) == LIB_STATUS_OK);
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
        check_optical(&engine);
        check_scsi(&engine);
        check_usb_disc();
        check_button(&engine, &driver);
        engine.power = LIB_NULL;
        engine.ide.cd = LIB_NULL;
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
