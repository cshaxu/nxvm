#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "lib/types/file_interface.h"
#include "config.h"
#include "controls.h"
#include "lib/types/win32/console_interface.h"
#include "../board/media_interface.h"
#include "../board/pc_interface.h"
#include "../machine/probe_interface.h"
#include "../machine/session_interface.h"

const struct runos_product_identity runos_identity = {
    .banner = "RunOS 0.1.0018",
    .build_timestamp = __DATE__ " " __TIME__
};

static emulator_session_machine_state runos_map_state(void *context,
    emulator_machine_state state)
{
    static const emulator_session_machine_state states[] = {
        [EMULATOR_MACHINE_STOPPED] = EMULATOR_SESSION_MACHINE_STOPPED,
        [EMULATOR_MACHINE_STARTING] = EMULATOR_SESSION_MACHINE_INIT,
        [EMULATOR_MACHINE_RUNNING] = EMULATOR_SESSION_MACHINE_RUNNING,
        [EMULATOR_MACHINE_PAUSED] = EMULATOR_SESSION_MACHINE_PAUSED,
        [EMULATOR_MACHINE_ERROR] = EMULATOR_SESSION_MACHINE_ERROR,
        [EMULATOR_MACHINE_RESET_COMPLETED] = EMULATOR_SESSION_MACHINE_RESET_COMPLETED
    };
    (void)context;
    return states[state];
}

static lib_status bind_host(void *context, emulator_machine *host)
{
    runos_engine *engine = context;
    engine->host = host;
    return LIB_STATUS_OK;
}

static lib_status release_host(void *context)
{
    /* The enclosing session owns the wake event, Board and disk. */
    runos_engine *engine = context;
    return engine->host ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK;
}

/* Let Windows scale the guest image. Measure both the work area and
 * window frame in the same logical units when recommending a mode. */
static lib_u32 workspace(void)
{
    RECT area;
    RECT frame = {0};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0) ||
        !AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0))
        return 0;
    const LONG width = area.right - area.left - (frame.right - frame.left);
    const LONG height = area.bottom - area.top - (frame.bottom - frame.top);
    if (width <= 0 || height <= 0) return 0;
    return (lib_u32)width | ((lib_u32)height << 16);
}

static lib_status interactive(runos_engine *engine, emulator_machine_driver driver)
{
    engine->display.workspace = workspace();
    const emulator_product_definition product = {
        .build_timestamp = runos_identity.build_timestamp,
        .banner = runos_identity.banner,
        .machine = {.machine = engine, .driver = driver, .bind = bind_host, .destroy = release_host,
            .map_state = runos_map_state},
        .context = engine,
        .configure = runos_configure
    };
    return emulator_product_run(&product) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_status fullscreen(runos_engine *engine, emulator_machine_driver driver)
{
    lib_atomic_i32_store_explicit(&engine->window, LIB_TRUE, LIB_MEMORY_ORDER_RELEASE);
    return interactive(engine, driver);
}

static lib_bool native_console(void)
{
    DWORD mode;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) &&
        GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode);
}

static lib_status disk_failure(const char *path, lib_status status)
{
    lib_c_fprintf(lib_c_stderr, "runos: cannot acquire valid fixed VHD: %s\n", path);
    if (status == LIB_STATUS_IO_ERROR)
        lib_c_fprintf(lib_c_stderr, "Check the path, access mode and conflicting opens.\n");
    return status;
}

static lib_status start(const char *path, const runos_config *config, runos_presenter present)
{
    const lib_bool acpi = config->acpi;
    const lib_storage_medium_mode mode = config->mode;
    /* Keep all borrowed state alive through process exit on a failed join. */
    static runos_vhd disk;
    static runos_ports ports;
    static runos_power fixed = {.ports = &ports};
    runos_power *power = acpi ? &fixed : LIB_NULL;
    x86_nxvm_board_media_registry *media = LIB_NULL;
    lib_u8 *kit = LIB_NULL;
    lib_status status;
    if (*path) {
        status = runos_vhd_probe(path, &disk.sectors);
        if (status != LIB_STATUS_OK) return disk_failure(path, status);
        status = runos_config_kit(&kit);
        if (status != LIB_STATUS_OK) return status;
        status = runos_media_create(&disk, kit, &media);
        if (status != LIB_STATUS_OK) {
            lib_release(kit);
            return status;
        }
    }
    x86_core_machine *machine;
    x86_nxvm_board_state *board;
    const lib_u32 planned = disk.sectors;
    SYSTEMTIME now;
    GetLocalTime(&now);
    const runos_calendar local = {
        now.wYear, now.wMonth, now.wDay, (lib_u16)(now.wDayOfWeek + 1u),
        now.wHour, now.wMinute, now.wSecond
    };
    static runos_atapi optical;
    static runos_scsi scsi;
    scsi.lsi = config->controller == RUNOS_SCSI_LSI;
    runos_optical devices[2 + X86_SCSI_TARGETS];
    lib_size count = runos_optical_discover(devices, 2 + X86_SCSI_TARGETS, acpi);
    for (lib_size i = 0; i < count; ++i) {
        runos_optical item = devices[i];
        if (acpi && item.bus == RUNOS_OPTICAL_SCSI && scsi.units < X86_SCSI_TARGETS)
            scsi.drives[scsi.units++] = item;
        else if (optical.units < 2) optical.drives[optical.units++] = item;
        else runos_optical_close(&item);
    }
    if (scsi.units && !config->controller) {
        lib_c_fprintf(lib_c_stderr, "runos: specify [machine] scsi_controller=pcscsi or lsi in runos.ini\n");
        for (lib_size i = 0; i < optical.units; ++i) runos_optical_close(&optical.drives[i]);
        for (lib_size i = 0; i < scsi.units; ++i) runos_optical_close(&scsi.drives[i]);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    status = runos_pc_create(&machine, &board, media, planned, &local, power,
        optical.units ? &optical.irq : LIB_NULL);
    if (machine) {
        if (status == LIB_STATUS_OK && media) {
            /* Revalidate the actual lease before any guest instruction. */
            status = runos_vhd_open(path, mode, &disk);
            if (status == LIB_STATUS_OK && disk.sectors != planned) status = LIB_STATUS_INVALID_STATE;
            if (status != LIB_STATUS_OK) disk_failure(path, status);
        }
        if (status == LIB_STATUS_OK) {
            if (!present) lib_c_printf("%s | WHP x64 preview | 1024 MiB | Console\n", runos_identity.banner);
            if (!present && media)
                lib_c_printf("%s VHD: %u sectors x 512 bytes | Primary IDE PIO + bus master\n",
                    mode == LIB_STORAGE_MEDIUM_DIRECT ? "Direct - Exclusive" : "Overlay (discard on exit)",
                    disk.sectors);
            status = runos_session(&machine, board, media != LIB_NULL,
                optical.units ? &optical : LIB_NULL, scsi.units ? &scsi : LIB_NULL,
                kit != LIB_NULL, power, &config->order, present);
        }
        if (!machine) return status;
        const lib_status cleanup = runos_finish_machine(&machine);
        if (machine) return cleanup;
        if (cleanup != LIB_STATUS_OK) status = cleanup;
    }
    x86_mpt_destroy(scsi.mpt);
    x86_scsi_destroy(scsi.chip);
    x86_atapi_destroy(optical.chip);
    for (lib_size i = 0; i < optical.units; ++i) runos_optical_close(&optical.drives[i]);
    for (lib_size i = 0; i < scsi.units; ++i) runos_optical_close(&scsi.drives[i]);
    if (media) x86_nxvm_board_media_registry_destroy(media);
    lib_release(kit);
    if (disk.medium) {
        const lib_status closed = runos_vhd_close(&disk);
        if (closed != LIB_STATUS_OK) return closed;
    }
    return status;
}

static lib_i32 launch(lib_bool native)
{
    if (!(x86_core_machine_execution_capabilities() & X86_CORE_MACHINE_CAP_HOST_SERVICE)) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    char path[4096];
    runos_config config;
    lib_status status = runos_config_disk(path, sizeof(path), &config);
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "runos: invalid or unreadable runos.ini\n");
    else {
        runos_presenter present = config.initial_full_screen ? fullscreen : interactive;
        status = start(path, &config, native ? present : LIB_NULL);
    }
    if (status == LIB_STATUS_OK) return 0;
    lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
    return 1;
}

lib_i32 main(void)
{
    /* Keep the VP responsive even when the guest window is not foreground.
     * A scheduling preference only. The host still selects all processors. */
    PROCESS_POWER_THROTTLING_STATE qos = {
        .Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION,
        .ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED
    };
    (void)SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &qos, sizeof(qos));
    const lib_bool native = native_console();
    const lib_i32 code = launch(native);
    DWORD processes[2];
    if (code && native && GetConsoleProcessList(processes, 2) == 1) {
        lib_c_fprintf(lib_c_stderr, "Press Enter to close.\n");
        (void)getchar();
    }
    return code;
}
