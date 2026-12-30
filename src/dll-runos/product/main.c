#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include "nxvm_storage_interface.h"
#include "host_ports.h"
#include "lib/types/win32/memory_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "config.h"
#include "controls.h"
#include "lib/types/win32/console_interface.h"
#include "../board/media_interface.h"
#include "../board/pc_interface.h"
#include "../machine/probe_interface.h"
#include "../machine/session_interface.h"

static lib_status dll_runos_product_bind_host(void *context, emulator_machine *host)
{
    dll_runos_machine_engine *engine = context;
    engine->host = host;
    return LIB_STATUS_OK;
}

static lib_status dll_runos_product_release_host(void *context)
{
    /* The enclosing session owns the wake event, Board and disk. */
    dll_runos_machine_engine *engine = context;
    return engine->host ? LIB_STATUS_INVALID_STATE : LIB_STATUS_OK;
}

/* Let Windows scale the guest image. Measure both the work area and
 * window frame in the same logical units when recommending a mode. */
static lib_u32 dll_runos_product_workspace(void)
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

static lib_status dll_runos_product_present(void *context, dll_runos_machine_engine *engine,
    emulator_machine_driver driver)
{
    dll_runos_product_controls *controls = context;
    controls->monitor.context = engine;
    engine->display.workspace = dll_runos_product_workspace();
    const emulator_product_definition product = {
        .build_timestamp = controls->product->build_timestamp,
        .banner = controls->product->banner,
        .machine = {.machine = engine, .driver = driver, .bind = dll_runos_product_bind_host, .destroy = dll_runos_product_release_host},
        .context = controls,
        .configure = dll_runos_product_configure
    };
    return emulator_product_run(&product) ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static lib_bool dll_runos_product_native_console(void)
{
    DWORD mode;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) &&
        GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode);
}

static lib_status dll_runos_product_disk_failure(const char *path, lib_status status)
{
    lib_c_fprintf(lib_c_stderr, "runos: cannot acquire valid fixed VHD: %s\n", path);
    if (status == LIB_STATUS_IO_ERROR)
        lib_c_fprintf(lib_c_stderr, "Check the path, access mode and conflicting opens.\n");
    return status;
}

static lib_status dll_runos_product_start(const char *path, const dll_runos_product_config *config,
    dll_runos_product_controls *controls, lib_bool native)
{
    const lib_bool acpi = config->acpi;
    const lib_storage_medium_mode mode = config->mode;
    /* Keep all borrowed state alive through process exit on a failed join. */
    static dll_runos_storage_vhd disk;
    static dll_runos_board_ports ports;
    static dll_runos_board_power fixed = {.ports = &ports};
    dll_runos_board_power *power = acpi ? &fixed : LIB_NULL;
    ibmpc_hardware_board_base_media_registry *media = LIB_NULL;
    lib_u8 *kit = LIB_NULL;
    lib_status status;
    if (power) {
        status = dll_runos_product_host_ports(&ports.config);
        if (status != LIB_STATUS_OK) return status;
    }
    if (*path) {
        status = dll_runos_storage_vhd_probe(path, &disk.sectors);
        if (status != LIB_STATUS_OK) return dll_runos_product_disk_failure(path, status);
        status = dll_runos_product_config_kit(&kit);
        if (status != LIB_STATUS_OK) {
            lib_c_fprintf(lib_c_stderr, "runos: invalid or unreadable runvbe.img\n");
            return status;
        }
        status = dll_runos_board_media_create(&disk, kit, &media);
        if (status != LIB_STATUS_OK) {
            exe_nxvm_storage_release(kit);
            return status;
        }
    }
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_state *board;
    const lib_u32 planned = disk.sectors;
    SYSTEMTIME now;
    GetLocalTime(&now);
    const dll_runos_board_calendar local = {
        now.wYear, now.wMonth, now.wDay, (lib_u16)(now.wDayOfWeek + 1u),
        now.wHour, now.wMinute, now.wSecond
    };
    static dll_runos_board_atapi optical;
    static dll_runos_board_scsi scsi;
    scsi.lsi = config->controller == DLL_RUNOS_PRODUCT_SCSI_LSI;
    dll_runos_storage_optical devices[2 + IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size count = dll_runos_storage_optical_discover(devices, 2 + IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS, acpi);
    for (lib_size i = 0; i < count; ++i) {
        dll_runos_storage_optical item = devices[i];
        if (acpi && item.bus == DLL_RUNOS_STORAGE_OPTICAL_SCSI && scsi.units < IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS)
            scsi.drives[scsi.units++] = item;
        else if (optical.units < 2) optical.drives[optical.units++] = item;
        else dll_runos_storage_optical_close(&item);
    }
    status = dll_runos_machine_create(&machine, &board, media, planned, config->memory_mib,
        &local, power,
        optical.units ? &optical.irq : LIB_NULL);
    if (machine) {
        lib_u32 *pixels = LIB_NULL;
        const lib_u32 bytes = config->vram_mib * 1024u * 1024u;
        if (status == LIB_STATUS_OK && media) {
            /* Revalidate the actual lease before any guest instruction. */
            status = dll_runos_storage_vhd_open(path, mode, &disk);
            if (status == LIB_STATUS_OK && disk.sectors != planned) status = LIB_STATUS_INVALID_STATE;
            if (status != LIB_STATUS_OK) dll_runos_product_disk_failure(path, status);
        }
        if (status == LIB_STATUS_OK) {
            pixels = lib_win32_virtual_alloc(LIB_NULL, bytes,
                LIB_WIN32_MEM_RESERVE | LIB_WIN32_MEM_COMMIT, LIB_WIN32_PAGE_READWRITE);
            if (!pixels) status = LIB_STATUS_NO_MEMORY;
        }
        if (status == LIB_STATUS_OK) {
            if (!native) {
                controls->product->show_banner(controls->product, LIB_TRUE);
                lib_c_printf("WHP x64 preview | %u MiB | Console\n", (unsigned)config->memory_mib);
            }
            if (!native && media)
                lib_c_printf("%s VHD: %u sectors x 512 bytes | Primary IDE PIO + bus master\n",
                    mode == LIB_STORAGE_MEDIUM_DIRECT ? "Direct - Exclusive" : "Overlay (discard on exit)",
                    disk.sectors);
            status = dll_runos_machine_session(&machine, board, media != LIB_NULL,
                optical.units ? &optical : LIB_NULL, scsi.units ? &scsi : LIB_NULL,
                kit != LIB_NULL, power, &config->order, &config->network, pixels, bytes,
                native ? dll_runos_product_present : LIB_NULL, native ? controls : LIB_NULL);
        }
        /* A failed join leaves live callbacks. Keep their borrowed configuration
         * alive and bypass the interactive error prompt. */
        if (!machine) {
            lib_c_fprintf(lib_c_stderr, "runos: machine join failed (%d), exiting immediately.\n", (int)status);
            ExitProcess(1);
        }
        const lib_status cleanup = dll_runos_machine_finish_machine(&machine);
        if (machine) ExitProcess(1);
        if (pixels) lib_win32_virtual_free(pixels, 0, LIB_WIN32_MEM_RELEASE);
        if (cleanup != LIB_STATUS_OK) status = cleanup;
    }
    ibmpc_hardware_chips_optical_mpt_destroy(scsi.mpt);
    ibmpc_hardware_chips_optical_scsi_destroy(scsi.chip);
    ibmpc_hardware_chips_optical_atapi_destroy(optical.chip);
    for (lib_size i = 0; i < optical.units; ++i) dll_runos_storage_optical_close(&optical.drives[i]);
    for (lib_size i = 0; i < scsi.units; ++i) dll_runos_storage_optical_close(&scsi.drives[i]);
    if (media) ibmpc_hardware_board_base_media_registry_destroy(media);
    exe_nxvm_storage_release(kit);
    if (disk.medium) {
        const lib_status closed = dll_runos_storage_vhd_close(&disk);
        if (closed != LIB_STATUS_OK) return closed;
    }
    return status;
}

static lib_i32 dll_runos_product_launch(const nxvm_backend_request *request, lib_bool native)
{
    if (!(x86_core_base_machine_execution_capabilities() & X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE)) {
        lib_c_fprintf(lib_c_stderr, "runos: host service unsupported\n");
        return 2;
    }
    char path[4096];
    dll_runos_product_config config;
    lib_status status = dll_runos_product_config_disk(request, path, sizeof(path), &config);
    if (status != LIB_STATUS_OK) {
        lib_c_fprintf(lib_c_stderr, "runos: invalid [machine] settings in nxvm.ini\n");
        return 2;
    }
    dll_runos_product_controls controls = {
        .product = request->product,
        .initial_full_screen = request->initial_full_screen == 1,
        .console_control = request->console_control == 1,
        .display = request->display == 1 || (request->display < 0 && request->initial_full_screen == 1)
            ? KVM_TYPES_SESSION_WINDOW : KVM_TYPES_SESSION_CONSOLE
    };
    status = dll_runos_product_start(path, &config, &controls, native);
    if (status == LIB_STATUS_OK) return 0;
    lib_c_fprintf(lib_c_stderr, "runos: machine failed (%d)\n", (lib_i32)status);
    return 1;
}

static lib_i32 dll_runos_product_run(const nxvm_backend_request *request)
{
    /* Keep the VP responsive even when the guest window is not foreground.
     * A scheduling preference only. The host still selects all processors. */
    PROCESS_POWER_THROTTLING_STATE qos = {
        .Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION,
        .ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED
    };
    /* Match the guest scanout to physical pixels before the first window. */
    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    (void)SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &qos, sizeof(qos));
    return dll_runos_product_launch(request, dll_runos_product_native_console());
}

NXVM_BACKEND_DEFINE("RunOS", dll_runos_product_run)
