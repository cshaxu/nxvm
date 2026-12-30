#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/atomic_interface.h"
#include "session_interface.h"
#include "driver_interface.h"
#include "../board/resources_interface.h"
#include "../firmware/firmware_interface.h"
#include "lib/types/file_interface.h"

static void dll_runos_machine_notify_transition(void *context, emulator_machine_state state, lib_u32 generation)
{
    dll_runos_machine_engine *engine = context;
    if (state == EMULATOR_MACHINE_STOPPED && engine->power && engine->power->shutdown) {
        lib_c_printf("%s power off\n", dll_runos_board_power_reason(engine->power));
        lib_c_fflush(lib_c_stdout);
    }
    (void)generation;
    /* State is authoritative. A lost notification costs one timed wait. */
    (void)lib_base_sync_event_signal(engine->transition);
}

static lib_status dll_runos_machine_wait_for(emulator_machine *host, dll_runos_machine_engine *engine, emulator_machine_state wanted)
{
    for (lib_u32 i = 0; i < 2000u; ++i) {
        const emulator_machine_state state = emulator_machine_state_get(host);
        /* Wait for actual VP service before accepting commands. */
        if (state == wanted && (wanted != EMULATOR_MACHINE_RUNNING ||
            lib_atomic_i32_load_explicit(&engine->started, LIB_MEMORY_ORDER_ACQUIRE)))
            return LIB_STATUS_OK;
        if (state == EMULATOR_MACHINE_ERROR) return LIB_STATUS_IO_ERROR;
        /* RUNNING can precede the first service. Recheck even without a new edge. */
        if (lib_base_sync_event_wait(engine->transition, 1u) == LIB_BASE_SYNC_WAIT_FAULT)
            return LIB_STATUS_IO_ERROR;
    }
    return LIB_STATUS_LIMIT_EXCEEDED;
}

static lib_status dll_runos_machine_report(dll_runos_machine_engine *engine, const char *label)
{
    x86_core_base_machine_context *core = engine->core;
    x86_core_base_cpu_state cpu;
    lib_u64 ticks;
    lib_status status = x86_core_base_machine_get_cpu_state(core, &cpu);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_get_elapsed_ticks(core, &ticks);
    if (status != LIB_STATUS_OK) return status;
    lib_c_printf("%s EIP=%08X CS=%04X halted=%u ticks=%llu\n", label,
        (unsigned)cpu.eip, (unsigned)cpu.cs, (unsigned)cpu.halted, ticks);
    status = dll_runos_firmware_report(core, ticks);
    if (status != LIB_STATUS_OK) return status;
    char text[256];
    status = dll_runos_machine_speed(engine, text, sizeof(text));
    if (status == LIB_STATUS_OK) lib_c_printf("%s", text);
    return status;
}

lib_status dll_runos_machine_speed(const dll_runos_machine_engine *engine, char *text, lib_size capacity)
{
    const lib_u64 active = engine->clock.target_ticks;
    text[0] = 0;
    if (active < 100000000u) return LIB_STATUS_OK;
    lib_u64 ticks;
    lib_status status = x86_core_base_machine_get_elapsed_ticks(engine->core, &ticks);
    if (status != LIB_STATUS_OK) return status;
    const int used = lib_c_snprintf(text, capacity,
        "Guest %.3f s | Active host %.3f s | Speed %.3fx\n",
        ticks / 1e9, active / 1e9, (double)ticks / active);
    if (used < 0 || (lib_size)used >= capacity) return LIB_STATUS_LIMIT_EXCEEDED;
    if (engine->clock.cpu_unavailable) return LIB_STATUS_OK;
    const int n = lib_c_snprintf(text + used, capacity - used,
        "Host CPU %.1f%% of one logical processor\nIDE DMA read %llu written %llu bytes, faults %u\n",
        engine->clock.cpu_active * 10000.0 / active, engine->ide.read_bytes,
        engine->ide.written_bytes, engine->ide.faults);
    if (n < 0 || (lib_size)n >= capacity - used) return LIB_STATUS_LIMIT_EXCEEDED;
    return LIB_STATUS_OK;
}

#define DLL_RUNOS_MACHINE_LINE_LIMIT 24u

static lib_i32 dll_runos_machine_read_command(char line[DLL_RUNOS_MACHINE_LINE_LIMIT + 1u])
{
    lib_i32 command = getchar();
    if (command == LIB_C_EOF || command == '\n') return command;
    lib_size length = 0;
    lib_i32 c;
    while ((c = getchar()) != '\n' && c != LIB_C_EOF)
        if (command == ':' && length < DLL_RUNOS_MACHINE_LINE_LIMIT && c != 0 &&
            lib_text_find_character("abcdefghijklmnopqrstuvwxyz0123456789 ./->", c))
            line[length++] = (char)c;
        else command = 0;
    line[length] = 0;
    return command;
}

static lib_status dll_runos_machine_key_event(emulator_machine *host, lib_key key, lib_bool down)
{
    const kvm_types_input_event event = {
        .type = KVM_TYPES_EVENT_KEY, .data.key = {.key = key, .pressed = down}
    };
    return emulator_machine_enqueue_input(host, &event);
}

static lib_status dll_runos_machine_tap(emulator_machine *host, lib_key key)
{
    lib_status status = dll_runos_machine_key_event(host, key, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    return dll_runos_machine_key_event(host, key, LIB_FALSE);
}

static lib_status dll_runos_machine_send_line(emulator_machine *host, const char *text)
{
    for (; *text; ++text) {
        lib_status status;
        if (*text == '>') {
            status = dll_runos_machine_key_event(host, LIB_KEY_SHIFT, LIB_TRUE);
            if (status == LIB_STATUS_OK) status = dll_runos_machine_tap(host, '.');
            if (status == LIB_STATUS_OK) status = dll_runos_machine_key_event(host, LIB_KEY_SHIFT, LIB_FALSE);
        } else status = dll_runos_machine_tap(host, (lib_key)*text);
        if (status != LIB_STATUS_OK) return status;
        /* Space synthetic keystrokes for the finite keyboard serial FIFO. */
        lib_base_sync_sleep_milliseconds(25u);
    }
    return dll_runos_machine_tap(host, LIB_KEY_ENTER);
}

static lib_status dll_runos_machine_send_input(emulator_machine *host, lib_i32 command, const char *line)
{
    if (command == 'm') {
        const kvm_types_input_event motion = {
            .type = KVM_TYPES_EVENT_MOUSE, .data.mouse = {.relative = LIB_TRUE, .delta_x = 5}
        };
        return emulator_machine_enqueue_input(host, &motion);
    }
    if (command == ':') return dll_runos_machine_send_line(host, line);
    return dll_runos_machine_tap(host, command == 'a' ? 'a' : LIB_KEY_ENTER);
}

static lib_status dll_runos_machine_interact(emulator_machine *host, dll_runos_machine_engine *engine)
{
    if (!emulator_machine_start(host)) return LIB_STATUS_INVALID_STATE;
    emulator_machine_state target = EMULATOR_MACHINE_RUNNING;
    const char *label = "Running";
    for (;;) {
        lib_status status = dll_runos_machine_wait_for(host, engine, target);
        if (status != LIB_STATUS_OK) return status;
        if (target == EMULATOR_MACHINE_RUNNING) lib_c_printf("%s\n", label);
        else status = dll_runos_machine_report(engine, label);
        lib_c_fflush(lib_c_stdout);
        if (status != LIB_STATUS_OK || target == EMULATOR_MACHINE_STOPPED) return status;

        char line[DLL_RUNOS_MACHINE_LINE_LIMIT + 1u];
        lib_i32 command = dll_runos_machine_read_command(line);
        while ((command == ':' && target == EMULATOR_MACHINE_RUNNING) ||
            command == '\n' || command == 'a' || command == 'm') {
            status = dll_runos_machine_send_input(host, command, line);
            if (status != LIB_STATUS_OK) return status;
            lib_c_printf("Queued %s\n", command == 'm' ? "mouse motion" : "key");
            lib_c_fflush(lib_c_stdout);
            command = dll_runos_machine_read_command(line);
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

lib_status dll_runos_machine_create(x86_core_base_machine_context **core, ibmpc_hardware_board_base_state **board,
    ibmpc_hardware_board_base_media_registry *media, lib_u32 sectors, lib_u32 memory_mib,
    const dll_runos_board_calendar *local,
    dll_runos_board_power *power, ibmpc_hardware_board_base_pic_irq_source **optical_irq)
{
    const lib_u8 *font;
    *core = LIB_NULL;
    lib_status status = dll_runos_firmware_prepare(&font);
    if (status != LIB_STATUS_OK) return status;
    const lib_u32 memory_bytes = memory_mib == 4096u ? DLL_RUNOS_BOARD_HIGH_PCI_FIRST : memory_mib * 1024u * 1024u;
    return dll_runos_board_pc_create(core, board, media, sectors, memory_bytes, local, font, power, optical_irq);
}

static void dll_runos_machine_disconnect(dll_runos_machine_engine *engine, HMODULE module, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        engine->net[i].link.close(engine->net[i].link.context);
    FreeLibrary(module);
}

static HMODULE dll_runos_machine_transport(dll_runos_machine_engine *engine,
    const dll_runos_network_options *options)
{
    WCHAR path[MAX_PATH];
    static const WCHAR suffix[] = L"runos\\network\\runos-nat.dll";
    const DWORD size = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!size || size >= MAX_PATH) return NULL;
    WCHAR *name = wcsrchr(path, L'\\') + 1;
    if (name - path + sizeof(suffix) / sizeof(WCHAR) > MAX_PATH) return NULL;
    lib_memory_copy(name, suffix, sizeof(suffix));
    HMODULE module = LoadLibraryExW(path, NULL,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) return NULL;
    FARPROC entry = GetProcAddress(module, "dll_runos_network_open_v1");
    dll_runos_network_open open_link;
    lib_memory_copy(&open_link, &entry, sizeof(open_link));
    for (unsigned i = 0; i < engine->adapters; ++i) {
        if (!open_link || !open_link(&engine->net[i].link, i, options->source[i], engine->wake,
                dll_runos_board_receive_frame, &engine->net[i])) {
            dll_runos_machine_disconnect(engine, module, i);
            return NULL;
        }
    }
    return module;
}

lib_status dll_runos_machine_session(x86_core_base_machine_context **core, ibmpc_hardware_board_base_state *board,
    lib_bool has_disk, dll_runos_board_atapi *cd, dll_runos_board_scsi *scsi,
    lib_bool kit, dll_runos_board_power *power, const dll_runos_board_boot_order *order,
    const dll_runos_network_options *network, lib_u32 *pixels, lib_u32 vram_bytes,
    dll_runos_machine_presenter present, void *context)
{
    /* The one process-owned engine must outlive even a failed join. */
    static dll_runos_machine_engine engine;
    static dll_runos_board_ohci usb;
    engine.core = *core;
    engine.board = board;
    engine.ide.cd = cd;
    engine.display.board = board;
    engine.power = power;
    engine.pci.power = power;
    engine.pci.core = *core;
    if (power) {
        lib_status attached;
        engine.adapters = network->count;
        for (lib_u8 i = 0; i < engine.adapters; ++i) {
            attached = dll_runos_board_net_install(&engine.net[i], &engine.pci, i);
            if (attached != LIB_STATUS_OK) return attached;
        }
        engine.usb = &usb;
        if (cd)
            for (lib_size i = 0; i < cd->units; ++i)
                usb.fixed[usb.fixed_count++] = &cd->drives[i];
        if (scsi) {
            engine.scsi = scsi;
            attached = dll_runos_board_scsi_install(scsi, &engine.pci);
            if (attached != LIB_STATUS_OK) return attached;
            for (lib_size i = 0; i < scsi->units; ++i)
                usb.fixed[usb.fixed_count++] = &scsi->drives[i];
        }
    }
    lib_atomic_i32_initialize(&engine.stop, 0);
    lib_status status = dll_runos_board_pc_install_reset_control(*core);
    if (status == LIB_STATUS_OK)
        status = dll_runos_board_display_install(*core, &engine.pci, &engine.display, pixels, vram_bytes);
    if (status == LIB_STATUS_OK && (has_disk || cd))
        status = dll_runos_board_ide_attach(*core, &engine.pci, &engine.ide);
    if (status == LIB_STATUS_OK && engine.usb)
        status = dll_runos_board_ohci_install(&engine.pci, engine.usb);
    if (status == LIB_STATUS_OK)
        status = dll_runos_board_pci_install(*core, &engine.pci);
    const dll_runos_board_boot_targets targets = {
        *order, cd ? cd->units : 0, scsi ? scsi->units : 0, engine.usb != LIB_NULL, has_disk
    };
    const dll_runos_firmware_acpi_config acpi = {
        .pci_first = engine.pci.memory_bytes > DLL_RUNOS_BOARD_PCI_FIRST
            ? DLL_RUNOS_BOARD_HIGH_PCI_FIRST : DLL_RUNOS_BOARD_PCI_FIRST,
        .kit = kit,
        .com1 = power && power->ports && power->ports->config.com1,
        .lpt1 = power && power->ports && power->ports->config.lpt1
    };
    if (status == LIB_STATUS_OK)
        status = dll_runos_firmware_install(*core, !present, power ? &acpi : LIB_NULL, &targets);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_freeze_execution_providers(*core);
    if (status == LIB_STATUS_OK) status = dll_runos_machine_wake_create(&engine);
    if (status != LIB_STATUS_OK) {
        dll_runos_board_ohci_close(&usb);
        return status;
    }
    emulator_machine_driver driver = dll_runos_machine_driver(&engine);
    HMODULE module = network->routed ? dll_runos_machine_transport(&engine, network) : NULL;
    if (present || (network->routed && !module)) {
        if (network->routed && !module) {
            lib_c_fprintf(lib_c_stderr, "RunOS: unable to open runos/network/runos-nat.dll or selected source address\n");
            status = LIB_STATUS_IO_ERROR;
        } else status = present(context, &engine, driver);
        if (module && !engine.host) dll_runos_machine_disconnect(&engine, module, engine.adapters);
        if (engine.host) *core = LIB_NULL;
        else {
            dll_runos_board_ohci_close(&usb);
            dll_runos_machine_wake_destroy(&engine);
        }
        return status;
    }
    driver.frame_published = dll_runos_machine_print_frame;
    emulator_machine *host;
    status = lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &engine.transition);
    static kvm_base_publisher publisher;
    if (status == LIB_STATUS_OK) status = kvm_base_publisher_initialize(&publisher);
    if (status == LIB_STATUS_OK) {
        status = emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &host);
        if (status != LIB_STATUS_OK) kvm_base_publisher_dispose(&publisher);
    }
    if (status == LIB_STATUS_OK) {
        emulator_machine_set_state_sink(host, dll_runos_machine_notify_transition, &engine);
        lib_c_printf("Commands (press Enter): prefix : for guest line (24 chars), blank sends Enter, a send A, m move mouse, p pause + stats, r resume, b reboot, q quit.\n");
        engine.host = host;
        status = dll_runos_machine_interact(host, &engine);
        const lib_status joined = emulator_machine_destroy(host);
        if (joined != LIB_STATUS_OK) {
            *core = LIB_NULL;
            return joined;
        }
        if (engine.failure[0]) lib_c_fprintf(lib_c_stderr, "RunOS: %s\n", engine.failure);
        kvm_base_publisher_dispose(&publisher);
    }
    if (module) dll_runos_machine_disconnect(&engine, module, engine.adapters);
    lib_base_sync_event_destroy(engine.transition);
    dll_runos_board_ohci_close(&usb);
    dll_runos_machine_wake_destroy(&engine);
    return status;
}
