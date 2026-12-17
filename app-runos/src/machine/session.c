#include "session.h"
#include "driver.h"
#include "probe.h"
#include "../board/boot.h"
#include "../board/input.h"
#include "lib/types/file.h"

static lib_status wait_for(emulator_machine *host, runos_engine *engine, emulator_machine_state wanted)
{
    for (lib_u32 i = 0; i < 2000u; ++i) {
        const emulator_machine_state state = emulator_machine_state_get(host);
        /* The fixed bootstrap reaches HLT before accepting user input. */
        if (state == wanted && (wanted != EMULATOR_MACHINE_RUNNING ||
            lib_atomic_i32_load_explicit(&engine->boot_halted, LIB_MEMORY_ORDER_ACQUIRE)))
            return LIB_STATUS_OK;
        if (state == EMULATOR_MACHINE_ERROR) return LIB_STATUS_IO_ERROR;
        base_sync_sleep_milliseconds(1u);
    }
    return LIB_STATUS_LIMIT_EXCEEDED;
}

static lib_status report(runos_engine *engine, const char *label)
{
    x86_core_machine *core = engine->core;
    x86_core_cpu_state cpu;
    lib_u64 ticks;
    lib_u32 counters[9];
    lib_status status = x86_core_machine_get_cpu_state(core, &cpu);
    if (status == LIB_STATUS_OK) status = x86_core_machine_get_elapsed_ticks(core, &ticks);
    if (status == LIB_STATUS_OK)
        status = x86_core_machine_memory_read(core, RUNOS_BOOT_IRQ0, counters, sizeof(counters));
    if (status != LIB_STATUS_OK) return status;
    lib_c_printf("%s EIP=%08X CS=%04X halted=%u ticks=%llu\n", label,
        (unsigned)cpu.eip, (unsigned)cpu.cs, (unsigned)cpu.halted, ticks);
    lib_c_printf("IRQ0=%u IRQ8=%u CMOS=%04X\n",
        counters[0], counters[2], counters[1] & 0xffffu);
    lib_c_printf("A20=%04X IRQ1=%u IRQ12=%u keys=%08X mouse=%08X\n",
        counters[3] & 0xffffu, counters[4], counters[5], counters[6], counters[7]);
    /* The executor publishes the last unpaused QPC sample before this read. */
    const lib_u64 active = engine->clock.target_ticks;
    if (active >= 100000000u && ticks)
        lib_c_printf("Guest %.3f s | Active host %.3f s | Speed %.3fx | PIT %.1f Hz | RTC %.1f Hz\n",
            ticks / 1e9, active / 1e9, (double)ticks / active,
            counters[0] * 1e9 / ticks, counters[2] * 1e9 / ticks);
    lib_c_printf("DMA=%04X TC=%u\n", counters[8] & 0xffffu, (counters[8] >> 17) & 1u);
    if (active >= 100000000u && !engine->clock.cpu_unavailable)
        lib_c_printf("Host CPU %.1f%% of one logical processor\n",
            engine->clock.cpu_active * 10000.0 / active);
    return LIB_STATUS_OK;
}

static lib_i32 read_command(void)
{
    lib_i32 command = getchar();
    if (command == LIB_C_EOF || command == '\n') return command;
    lib_i32 c;
    while ((c = getchar()) != '\n' && c != LIB_C_EOF)
        if (c != '\r') command = 0;
    return command;
}

static void deliver(void *context, const kvm_input_event *event)
{
    runos_engine *engine = context;
    if (engine->clock.status == LIB_STATUS_OK)
        engine->clock.status = runos_input(engine->board, event);
}

static lib_status send_input(emulator_machine *host, lib_i32 command)
{
    if (command == 'm') {
        const kvm_input_event motion = {
            .type = KVM_EVENT_MOUSE, .data.mouse = {.relative = LIB_TRUE, .delta_x = 5}
        };
        return emulator_machine_enqueue_input(host, &motion);
    }
    kvm_input_event key = {
        .type = KVM_EVENT_KEY, .data.key = {.scan_code = 0x1eu, .pressed = LIB_TRUE}
    };
    lib_status status = emulator_machine_enqueue_input(host, &key);
    if (status != LIB_STATUS_OK) return status;
    key.data.key.pressed = LIB_FALSE;
    return emulator_machine_enqueue_input(host, &key);
}

static lib_status interact(emulator_machine *host, runos_engine *engine)
{
    if (!emulator_machine_start(host)) return LIB_STATUS_INVALID_STATE;
    emulator_machine_state target = EMULATOR_MACHINE_RUNNING;
    const char *label = "Running";
    for (;;) {
        lib_status status = wait_for(host, engine, target);
        if (status != LIB_STATUS_OK) return status;
        if (target == EMULATOR_MACHINE_RUNNING) lib_c_printf("%s\n", label);
        else status = report(engine, label);
        lib_c_fflush(lib_c_stdout);
        if (status != LIB_STATUS_OK || target == EMULATOR_MACHINE_STOPPED) return status;

        lib_i32 command = read_command();
        while (command == 'a' || command == 'm') {
            status = send_input(host, command);
            if (status != LIB_STATUS_OK) return status;
            lib_c_printf("Queued %s\n", command == 'a' ? "A key" : "mouse motion");
            lib_c_fflush(lib_c_stdout);
            command = read_command();
        }
        if (command == LIB_C_EOF || command == 'q') {
            if (!emulator_machine_stop(host)) return LIB_STATUS_INVALID_STATE;
            target = EMULATOR_MACHINE_STOPPED;
            label = "Stopped";
        } else if (command == 'r' && target == EMULATOR_MACHINE_PAUSED) {
            if (!emulator_machine_resume(host)) return LIB_STATUS_INVALID_STATE;
            target = EMULATOR_MACHINE_RUNNING;
            label = "Running";
        } else if ((command == 'p' || command == 'b') && target == EMULATOR_MACHINE_RUNNING) {
            const lib_bool reboot = command == 'b';
            if (!(reboot ? emulator_machine_reset(host) : emulator_machine_pause(host)))
                return LIB_STATUS_INVALID_STATE;
            target = EMULATOR_MACHINE_PAUSED;
            label = reboot ? "Reset" : "Paused";
        } else {
            lib_c_fprintf(lib_c_stderr, "p pause, r resume, b reboot from running, q quit\n");
        }
    }
}

lib_status runos_session(x86_core_machine **core, x86_nxvm_board_state *board)
{
    /* The one process-owned engine must outlive even a failed join. */
    static runos_engine engine;
    engine.core = *core;
    engine.board = board;
    lib_atomic_i32_initialize(&engine.stop, 0);
    lib_status status = runos_map_probe(*core, runos_boot);
    if (status == LIB_STATUS_OK) status = x86_core_machine_freeze_execution_providers(*core);
    if (status != LIB_STATUS_OK) return status;

    status = base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &engine.wake);
    if (status != LIB_STATUS_OK) return status;
    emulator_machine_driver driver = runos_driver(&engine);
    driver.deliver_input = deliver;
    emulator_machine *host;
    status = emulator_machine_create(&host, &driver);
    if (status == LIB_STATUS_OK) {
        lib_c_printf("Commands (press Enter): a send A, m move mouse, p pause + stats, r resume, b reboot, q quit.\n");
        status = interact(host, &engine);
        const lib_status joined = emulator_machine_destroy(host);
        if (joined != LIB_STATUS_OK) {
            *core = LIB_NULL;
            return joined;
        }
    }
    base_sync_event_destroy(engine.wake);
    return status;
}
