#include "lib/types/memory_interface.h"
#include "firmware_interface.h"
#include "fwcfg_interface.h"
#include "nxvm-hardware/chips/optical/optical_interface.h"
#include "../board/resources_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/win32/process_interface.h"
#include "x86-core-base/machine/firmware_interface.h"
#include <bcrypt.h>
#include "nxvm-hardware/firmware/vbe/vbe_interface.h"

/* One immutable pair per process, retained across every cold reset. */
static lib_u8 app_runos_firmware_bios[APP_RUNOS_BOARD_BIOS_BYTES];
static lib_u8 app_runos_firmware_vga[38912];

/* Port 402h and VGA share stdout. Publish a diagnostic line with one
 * stdio call, keeping long guest streams bounded even without a newline. */
static lib_u8 app_runos_firmware_trace_line[1024];
static lib_size app_runos_firmware_trace_used;

static void app_runos_firmware_flush_trace(void)
{
    if (!app_runos_firmware_trace_used) return;
    lib_c_fwrite(app_runos_firmware_trace_line, 1u, app_runos_firmware_trace_used, lib_c_stdout);
    lib_c_fflush(lib_c_stdout);
    app_runos_firmware_trace_used = 0;
}

/* A pause or reset can park the VP between two debug port bytes.
 * Complete that fragment before the next monitor or POST record. */
static void app_runos_firmware_finish_trace(void)
{
    if (app_runos_firmware_trace_used) app_runos_firmware_trace_line[app_runos_firmware_trace_used++] = '\n';
    app_runos_firmware_flush_trace();
}

static const lib_u8 app_runos_firmware_bios_hash[] = {
    0xfc, 0x6d, 0x2e, 0xa8, 0x88, 0x86, 0x2e, 0x6b,
    0x26, 0xd5, 0x3f, 0xb8, 0x77, 0xab, 0x71, 0x23,
    0x24, 0x72, 0x6e, 0xb8, 0xf4, 0x4e, 0xb6, 0xba,
    0xf0, 0x76, 0xc6, 0x4a, 0x31, 0xf1, 0xc3, 0xfb
};
static const lib_u8 app_runos_firmware_vga_hash[] = {
    0x81, 0x2a, 0x1b, 0xa3, 0xb1, 0xf5, 0x86, 0x70,
    0x89, 0xd9, 0x0d, 0xa2, 0x2c, 0xff, 0x32, 0x53,
    0x92, 0x6c, 0xfe, 0x91, 0x5f, 0x7c, 0x7c, 0xf5,
    0x8e, 0x26, 0x79, 0x69, 0xcb, 0x51, 0x2e, 0x47
};

static lib_bool app_runos_firmware_load(const WCHAR *name, lib_u8 *bytes, lib_u32 size, const lib_u8 *expected)
{
    WCHAR path[1024];
    const DWORD n = lib_win32_get_module_file_name_w(NULL, path, 1024);
    if (!n || n >= 1024) return LIB_FALSE;
    WCHAR *leaf = wcsrchr(path, L'\\');
    if (!leaf || leaf - path + wcslen(name) + 2u > 1024u) return LIB_FALSE;
    wcscpy(leaf + 1, name);
    lib_c_file *file = _wfopen(path, L"rb");
    if (!file) return LIB_FALSE;
    lib_u8 extra;
    const lib_bool exact = lib_c_fread(bytes, 1, size, file) == size &&
        !lib_c_fread(&extra, 1, 1, file) && !lib_c_ferror(file);
    if (lib_c_fclose(file) || !exact) return LIB_FALSE;

    BCRYPT_ALG_HANDLE sha;
    if (BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, NULL, 0)) return LIB_FALSE;
    lib_u8 hash[32];
    BCRYPT_HASH_HANDLE handle;
    NTSTATUS status = BCryptCreateHash(sha, &handle, NULL, 0, NULL, 0, 0);
    if (!status) {
        status = BCryptHashData(handle, bytes, size, 0);
        if (!status) status = BCryptFinishHash(handle, hash, sizeof(hash), 0);
        BCryptDestroyHash(handle);
    }
    BCryptCloseAlgorithmProvider(sha, 0);
    return !status && lib_memory_compare(hash, expected, sizeof(hash)) == 0;
}

static lib_status app_runos_firmware_configure(void *context, x86_core_base_machine_firmware_context *firmware)
{
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        APP_RUNOS_BOARD_RESET_ALIAS, context, sizeof(app_runos_firmware_bios));
}

static lib_status app_runos_firmware_reset(void *context, x86_core_base_machine_firmware_context *firmware)
{
    app_runos_firmware_finish_trace();
    app_runos_firmware_fwcfg_reset();
    /* The full SeaBIOS image executes 32-bit POST code in the low
     * shadow before relocating and loading the VGA option ROM. */
    return x86_core_base_machine_firmware_memory_write(firmware,
        0x100000u - APP_RUNOS_BOARD_BIOS_BYTES, context, sizeof(app_runos_firmware_bios));
}

static lib_status app_runos_firmware_debug_read(void *context, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    (void)context;
    (void)port;
    (void)tick;
    *out = 0xe9u;
    return LIB_STATUS_OK;
}

static lib_status app_runos_firmware_debug_write(void *context, lib_u16 port, lib_u8 width, lib_u32 value)
{
    (void)context;
    (void)port;
    (void)width;
    const lib_u8 byte = (lib_u8)value;
    app_runos_firmware_trace_line[app_runos_firmware_trace_used++] = byte;
    if (byte == '\n' || app_runos_firmware_trace_used == sizeof(app_runos_firmware_trace_line)) app_runos_firmware_flush_trace();
    return LIB_STATUS_OK;
}

/* Paths describe stable controller positions. SeaBIOS matches the live
 * devices at each POST, including USB insertions since the last reset.
 * No non-optical USB or floppy media are currently attached. */
static lib_status app_runos_firmware_install_boot_order(const app_runos_board_boot_targets *targets)
{
    static char paths[48 * (3 + NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS + NXVM_HARDWARE_CHIPS_OPTICAL_USB_PORTS)];
    lib_size used = 0;
    for (unsigned i = 0; i < APP_RUNOS_BOARD_BOOT_CLASSES; ++i) {
        const app_runos_board_boot_class kind = targets->order.sequence[i];
        if (kind == APP_RUNOS_BOARD_BOOT_HDD && targets->disk)
            used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                "/pci@i0cf8/ide@1/drive@0/disk@0\n");
        if (kind != APP_RUNOS_BOARD_BOOT_CDROM) continue;
        for (unsigned n = 0; n < targets->atapi; ++n)
            used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                "/pci@i0cf8/ide@1/drive@1/disk@%x\n", n);
        for (unsigned n = 0; n < targets->scsi; ++n)
            used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                "/pci@i0cf8/scsi@6/channel@0/disk@%x,0\n", n);
        if (targets->ohci)
            for (unsigned n = 1; n <= NXVM_HARDWARE_CHIPS_OPTICAL_USB_PORTS; ++n)
                used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                    "/pci@i0cf8/usb@5/storage@%x/channel@0/disk@0,0\n", n);
    }
    return used ? app_runos_firmware_fwcfg_add_file("bootorder", (const lib_u8 *)paths, (lib_u32)used)
                : LIB_STATUS_OK;
}

lib_status app_runos_firmware_prepare(const lib_u8 **font)
{
    if (!app_runos_firmware_load(L"bios.bin", app_runos_firmware_bios, sizeof(app_runos_firmware_bios), app_runos_firmware_bios_hash) ||
        !app_runos_firmware_load(L"vgabios-isavga.bin", app_runos_firmware_vga, sizeof(app_runos_firmware_vga), app_runos_firmware_vga_hash)) {
        lib_c_fprintf(lib_c_stderr, "RunOS: expected verified SeaBIOS 1.16.3-2 files beside runos.exe.\n");
        return LIB_STATUS_IO_ERROR;
    }
    /* The verified ISA VGA ROM supplies 256 packed 8 by 16 glyphs. */
    *font = app_runos_firmware_vga + 0x7080u;
    return LIB_STATUS_OK;
}

lib_status app_runos_firmware_install(x86_core_base_machine_context *core, lib_bool trace, lib_bool acpi, lib_bool kit,
    const app_runos_board_boot_targets *targets)
{
    static const x86_core_base_machine_firmware_provider provider = {app_runos_firmware_configure, app_runos_firmware_reset, LIB_NULL};
    static const x86_core_base_machine_port_provider debug = {app_runos_firmware_debug_read, app_runos_firmware_debug_write};
    lib_status status = x86_core_base_machine_bind_firmware_provider(core, &provider, app_runos_firmware_bios);
    /* Publish the same high ROM to the raw pre-A20 reset fetch route. */
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_register_immutable_rom_mapping_reset_alias(core,
            APP_RUNOS_BOARD_RESET_ALIAS, APP_RUNOS_BOARD_RESET_ALIAS, sizeof(app_runos_firmware_bios));
    if (status == LIB_STATUS_OK && trace)
        status = x86_core_base_machine_install_port_provider(core, 0x402u, 0x402u, &debug, app_runos_firmware_bios);
    if (status == LIB_STATUS_OK)
        status = app_runos_firmware_fwcfg_add_file("vgaroms/isavga.bin", app_runos_firmware_vga, sizeof(app_runos_firmware_vga));
    if (status == LIB_STATUS_OK)
        status = app_runos_firmware_fwcfg_add_file("genroms/vbe.rom", nxvm_hardware_firmware_vbe_rom, sizeof(nxvm_hardware_firmware_vbe_rom));
    if (status == LIB_STATUS_OK && acpi) status = app_runos_firmware_acpi_install(kit);
    if (status == LIB_STATUS_OK && targets) status = app_runos_firmware_install_boot_order(targets);
    if (status == LIB_STATUS_OK) status = app_runos_firmware_fwcfg_install(core);
    return status;
}

lib_status app_runos_firmware_report(x86_core_base_machine_context *core, lib_u64 ticks)
{
    (void)ticks;
    app_runos_firmware_finish_trace();
    /* Observe the BIOS Data Area after the worker has parked. */
    lib_u16 keyboard[18];
    lib_status status = x86_core_base_machine_memory_read(core, 0x41au, keyboard, sizeof(keyboard));
    if (status != LIB_STATUS_OK) return status;
    const lib_u16 head = keyboard[0], tail = keyboard[1];
    lib_c_printf("BIOS keyboard head=%04X tail=%04X", head, tail);
    if (head != tail && head >= 0x1eu && head < 0x3eu)
        lib_c_printf(" key=%04X", keyboard[(head - 0x1au) / 2u]);
    lib_c_printf("\n");
    lib_c_printf("VGA ROM bytes delivered: %u\n", app_runos_firmware_fwcfg_vga_bytes());
    return LIB_STATUS_OK;
}
