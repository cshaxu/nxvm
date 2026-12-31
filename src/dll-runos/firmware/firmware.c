#include "exe-nxvm/nxvm_storage_interface.h"
#include "lib/types/memory_interface.h"
#include "firmware_interface.h"
#include "fwcfg_interface.h"
#include "ibmpc-hardware/chips/optical/optical_interface.h"
#include "../board/resources_interface.h"
#include "lib/types/file_interface.h"
#include "lib/base/process_interface.h"
#include "lib/base/sha256_interface.h"
#include "lib/storage/file_interface.h"
#include "x86-core-base/machine/firmware_interface.h"
#include "ibmpc-hardware/firmware/vbe/vbe_interface.h"

/* One immutable pair per process, retained across every cold reset. */
static lib_u8 dll_runos_firmware_bios[DLL_RUNOS_BOARD_BIOS_BYTES];
static lib_u8 dll_runos_firmware_vga[38912];

/* Port 402h and VGA share stdout. Publish a diagnostic line with one
 * stdio call, keeping long guest streams bounded even without a newline. */
static lib_u8 dll_runos_firmware_trace_line[1024];
static lib_size dll_runos_firmware_trace_used;

static void dll_runos_firmware_flush_trace(void)
{
    if (!dll_runos_firmware_trace_used) return;
    lib_c_fwrite(dll_runos_firmware_trace_line, 1u, dll_runos_firmware_trace_used, lib_c_stdout);
    lib_c_fflush(lib_c_stdout);
    dll_runos_firmware_trace_used = 0;
}

/* A pause or reset can park the VP between two debug port bytes.
 * Complete that fragment before the next monitor or POST record. */
static void dll_runos_firmware_finish_trace(void)
{
    if (dll_runos_firmware_trace_used) dll_runos_firmware_trace_line[dll_runos_firmware_trace_used++] = '\n';
    dll_runos_firmware_flush_trace();
}

static const lib_u8 dll_runos_firmware_bios_hash[] = {
    0xfc, 0x6d, 0x2e, 0xa8, 0x88, 0x86, 0x2e, 0x6b,
    0x26, 0xd5, 0x3f, 0xb8, 0x77, 0xab, 0x71, 0x23,
    0x24, 0x72, 0x6e, 0xb8, 0xf4, 0x4e, 0xb6, 0xba,
    0xf0, 0x76, 0xc6, 0x4a, 0x31, 0xf1, 0xc3, 0xfb
};
static const lib_u8 dll_runos_firmware_vga_hash[] = {
    0x81, 0x2a, 0x1b, 0xa3, 0xb1, 0xf5, 0x86, 0x70,
    0x89, 0xd9, 0x0d, 0xa2, 0x2c, 0xff, 0x32, 0x53,
    0x92, 0x6c, 0xfe, 0x91, 0x5f, 0x7c, 0x7c, 0xf5,
    0x8e, 0x26, 0x79, 0x69, 0xcb, 0x51, 0x2e, 0x47
};

static lib_bool dll_runos_firmware_load(const char *name, lib_u8 *bytes, lib_u32 size, const lib_u8 *expected)
{
    char path[4096];
    void *data;
    lib_size count;
    if (lib_base_process_adjacent(path, sizeof(path), name) != LIB_STATUS_OK ||
        lib_storage_file_read_owned(path, size, &data, &count) != LIB_STATUS_OK) return LIB_FALSE;
    if (count == size) lib_memory_copy(bytes, data, size);
    exe_nxvm_storage_release(data);
    if (count != size) return LIB_FALSE;

    lib_base_sha256 *hash;
    lib_u8 digest[LIB_BASE_SHA256_BYTES];
    if (lib_base_sha256_create(&hash) != LIB_STATUS_OK) return LIB_FALSE;
    const lib_status status = lib_base_sha256_update(hash, bytes, size);
    return lib_base_sha256_finish(hash, status == LIB_STATUS_OK ? digest : LIB_NULL) == LIB_STATUS_OK &&
        status == LIB_STATUS_OK && !lib_memory_compare(digest, expected, sizeof(digest));
}

static lib_status dll_runos_firmware_configure(void *context, x86_core_base_machine_firmware_context *firmware)
{
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        DLL_RUNOS_BOARD_RESET_ALIAS, context, sizeof(dll_runos_firmware_bios));
}

static lib_status dll_runos_firmware_reset(void *context, x86_core_base_machine_firmware_context *firmware)
{
    dll_runos_firmware_finish_trace();
    dll_runos_firmware_fwcfg_reset();
    /* The full SeaBIOS image executes 32-bit POST code in the low
     * shadow before relocating and loading the VGA option ROM. */
    return x86_core_base_machine_firmware_memory_write(firmware,
        0x100000u - DLL_RUNOS_BOARD_BIOS_BYTES, context, sizeof(dll_runos_firmware_bios));
}

static lib_status dll_runos_firmware_debug_read(void *context, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    (void)context;
    (void)port;
    (void)tick;
    *out = 0xe9u;
    return LIB_STATUS_OK;
}

static lib_status dll_runos_firmware_debug_write(void *context, lib_u16 port, lib_u8 width, lib_u32 value)
{
    (void)context;
    (void)port;
    (void)width;
    const lib_u8 byte = (lib_u8)value;
    dll_runos_firmware_trace_line[dll_runos_firmware_trace_used++] = byte;
    if (byte == '\n' || dll_runos_firmware_trace_used == sizeof(dll_runos_firmware_trace_line)) dll_runos_firmware_flush_trace();
    return LIB_STATUS_OK;
}

/* Paths describe stable controller positions. SeaBIOS matches the live
 * devices at each POST, including USB insertions since the last reset.
 * USB serial functions never contribute a storage path. */
static lib_status dll_runos_firmware_install_boot_order(const dll_runos_board_boot_targets *targets)
{
    static char paths[48 * (3 + IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS + IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS)];
    lib_size used = 0;
    for (unsigned i = 0; i < DLL_RUNOS_BOARD_BOOT_CLASSES; ++i) {
        const dll_runos_board_boot_class kind = targets->order.sequence[i];
        if (kind == DLL_RUNOS_BOARD_BOOT_HDD && targets->disk)
            used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                "/pci@i0cf8/ide@1/drive@0/disk@0\n");
        if (kind != DLL_RUNOS_BOARD_BOOT_CDROM) continue;
        for (unsigned n = 0; n < targets->atapi; ++n)
            used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                "/pci@i0cf8/ide@1/drive@1/disk@%x\n", n);
        for (unsigned n = 0; n < targets->scsi; ++n)
            used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                "/pci@i0cf8/scsi@6/channel@0/disk@%x,0\n", n);
        if (targets->ohci)
            for (unsigned n = 1; n <= IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS; ++n)
                used += lib_c_snprintf(paths + used, sizeof(paths) - used,
                    "/pci@i0cf8/usb@5/storage@%x/channel@0/disk@0,0\n", n);
    }
    return used ? dll_runos_firmware_fwcfg_add_file("bootorder", (const lib_u8 *)paths, (lib_u32)used)
                : LIB_STATUS_OK;
}

lib_status dll_runos_firmware_prepare(const lib_u8 **font)
{
    if (!dll_runos_firmware_load("runos/bios.bin", dll_runos_firmware_bios, sizeof(dll_runos_firmware_bios), dll_runos_firmware_bios_hash) ||
        !dll_runos_firmware_load("runos/vgabios-isavga.bin", dll_runos_firmware_vga, sizeof(dll_runos_firmware_vga), dll_runos_firmware_vga_hash)) {
        lib_c_fprintf(lib_c_stderr, "RunOS: expected verified SeaBIOS 1.16.3-2 files in the runos directory.\n");
        return LIB_STATUS_IO_ERROR;
    }
    /* The verified ISA VGA ROM supplies 256 packed 8 by 16 glyphs. */
    *font = dll_runos_firmware_vga + 0x7080u;
    return LIB_STATUS_OK;
}

lib_status dll_runos_firmware_install(x86_core_base_machine_context *core, lib_bool trace,
    const dll_runos_firmware_acpi_config *acpi,
    const dll_runos_board_boot_targets *targets)
{
    static const x86_core_base_machine_firmware_provider provider = {dll_runos_firmware_configure, dll_runos_firmware_reset, LIB_NULL};
    static const x86_core_base_machine_port_provider debug = {dll_runos_firmware_debug_read, dll_runos_firmware_debug_write};
    lib_status status = x86_core_base_machine_bind_firmware_provider(core, &provider, dll_runos_firmware_bios);
    /* Publish the same high ROM to the raw pre-A20 reset fetch route. */
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_register_immutable_rom_mapping_reset_alias(core,
            DLL_RUNOS_BOARD_RESET_ALIAS, DLL_RUNOS_BOARD_RESET_ALIAS, sizeof(dll_runos_firmware_bios));
    if (status == LIB_STATUS_OK && trace)
        status = x86_core_base_machine_install_port_provider(core, 0x402u, 0x402u, &debug, dll_runos_firmware_bios);
    if (status == LIB_STATUS_OK)
        status = dll_runos_firmware_fwcfg_add_file("vgaroms/isavga.bin", dll_runos_firmware_vga, sizeof(dll_runos_firmware_vga));
    if (status == LIB_STATUS_OK)
        status = dll_runos_firmware_fwcfg_add_file("genroms/vbe.rom", ibmpc_hardware_firmware_vbe_rom, sizeof(ibmpc_hardware_firmware_vbe_rom));
    if (status == LIB_STATUS_OK && acpi) status = dll_runos_firmware_acpi_install(acpi);
    if (status == LIB_STATUS_OK && targets) status = dll_runos_firmware_install_boot_order(targets);
    if (status == LIB_STATUS_OK) status = dll_runos_firmware_fwcfg_install(core);
    return status;
}

lib_status dll_runos_firmware_report(x86_core_base_machine_context *core, lib_u64 ticks)
{
    (void)ticks;
    dll_runos_firmware_finish_trace();
    /* Observe the BIOS Data Area after the worker has parked. */
    lib_u16 keyboard[18];
    lib_status status = x86_core_base_machine_memory_read(core, 0x41au, keyboard, sizeof(keyboard));
    if (status != LIB_STATUS_OK) return status;
    const lib_u16 head = keyboard[0], tail = keyboard[1];
    lib_c_printf("BIOS keyboard head=%04X tail=%04X", head, tail);
    if (head != tail && head >= 0x1eu && head < 0x3eu)
        lib_c_printf(" key=%04X", keyboard[(head - 0x1au) / 2u]);
    lib_c_printf("\n");
    lib_c_printf("VGA ROM bytes delivered: %u\n", dll_runos_firmware_fwcfg_vga_bytes());
    return LIB_STATUS_OK;
}
