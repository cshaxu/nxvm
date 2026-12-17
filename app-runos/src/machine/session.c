#include "session.h"
#include "driver.h"
#include "probe.h"
#include "lib/types/file.h"

static void release_engine(void *context)
{
    runos_engine *engine = context;
    base_sync_event_destroy(engine->wake);
    lib_release(engine);
}

static void advance(void *context, lib_u64 ticks, lib_u64 due)
{
    runos_engine *engine = context;
    runos_advance(&engine->clock, ticks, due);
}

static lib_status attach(x86_core_machine *core, runos_engine **out)
{
    runos_engine *engine = lib_allocate_zero(1u, sizeof(*engine));
    if (!engine) return LIB_STATUS_NO_MEMORY;
    engine->core = core;
    lib_atomic_i32_initialize(&engine->stop, 0);
    const x86_core_machine_attachment attachment = {
        .context = engine, .finalize_devices = release_engine,
        .deadline = runos_deadline, .after_internal_advance = advance
    };
    lib_status status = base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &engine->wake);
    if (status == LIB_STATUS_OK) status = x86_core_machine_bind_attachment(core, &attachment);
    if (status != LIB_STATUS_OK) release_engine(engine);
    else *out = engine;
    return status;
}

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

static lib_status report(x86_core_machine *core, const char *label)
{
    x86_core_cpu_state cpu;
    lib_u64 ticks;
    lib_status status = x86_core_machine_get_cpu_state(core, &cpu);
    if (status == LIB_STATUS_OK) status = x86_core_machine_get_elapsed_ticks(core, &ticks);
    if (status != LIB_STATUS_OK) return status;
    lib_c_printf("%s EIP=%08X CS=%04X halted=%u ticks=%llu\n", label,
        (unsigned)cpu.eip, (unsigned)cpu.cs, (unsigned)cpu.halted, ticks);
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

static lib_status interact(emulator_machine *host, runos_engine *engine)
{
    if (!emulator_machine_start(host)) return LIB_STATUS_INVALID_STATE;
    emulator_machine_state target = EMULATOR_MACHINE_RUNNING;
    const char *label = "Running";
    for (;;) {
        lib_status status = wait_for(host, engine, target);
        if (status != LIB_STATUS_OK) return status;
        if (target == EMULATOR_MACHINE_RUNNING) lib_c_printf("%s\n", label);
        else status = report(engine->core, label);
        lib_c_fflush(lib_c_stdout);
        if (status != LIB_STATUS_OK || target == EMULATOR_MACHINE_STOPPED) return status;

        const lib_i32 command = read_command();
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

lib_status runos_session(x86_core_machine **core)
{
    runos_engine *engine;
    lib_status status = attach(*core, &engine);
    if (status != LIB_STATUS_OK) return status;
    status = runos_map_boot(*core);
    if (status == LIB_STATUS_OK) status = x86_core_machine_freeze_execution_providers(*core);
    if (status != LIB_STATUS_OK) return status;

    const emulator_machine_driver driver = runos_driver(engine);
    emulator_machine *host;
    status = emulator_machine_create(&host, &driver);
    if (status != LIB_STATUS_OK) return status;
    lib_c_printf("Commands (press Enter): p pause, r resume, b reboot to pause, q quit.\n");
    status = interact(host, engine);
    const lib_status joined = emulator_machine_destroy(host);
    if (joined != LIB_STATUS_OK) {
        *core = LIB_NULL;
        return joined;
    }
    return status;
}
