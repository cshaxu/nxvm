#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "fwcfg_interface.h"

enum {
    DLL_RUNOS_FIRMWARE_FW_SIGNATURE = 0,
    DLL_RUNOS_FIRMWARE_FW_ID = 1,
    DLL_RUNOS_FIRMWARE_FW_CPUS = 5,
    DLL_RUNOS_FIRMWARE_FW_MAX_CPUS = 15,
    DLL_RUNOS_FIRMWARE_FW_DIRECTORY = 0x19,
    DLL_RUNOS_FIRMWARE_FW_FIRST_FILE = 0x20,
    DLL_RUNOS_FIRMWARE_FW_FILE_CAPACITY = 7 /* Boot order, VGA, VBE, three ACPI files and one diagnostic ROM. */
};

static struct {
    struct {
        const lib_u8 *data;
        lib_u32 size;
        lib_u32 delivered;
    } files[DLL_RUNOS_FIRMWARE_FW_FILE_CAPACITY];
    lib_u8 count;
    lib_u8 vga_index;
    lib_u16 selector;
    lib_size offset;
} dll_runos_firmware_config;

/* Big-endian count and 64-byte records. Images are borrowed until teardown. */
static lib_u8 dll_runos_firmware_directory[4 + 64 * DLL_RUNOS_FIRMWARE_FW_FILE_CAPACITY];

lib_status dll_runos_firmware_fwcfg_add_file(const char *name, const lib_u8 *data, lib_u32 size)
{
    const lib_size length = lib_text_length(name);
    if (dll_runos_firmware_config.count == DLL_RUNOS_FIRMWARE_FW_FILE_CAPACITY || length >= 56u) return LIB_STATUS_LIMIT_EXCEEDED;
    const lib_u8 index = dll_runos_firmware_config.count++;
    dll_runos_firmware_config.files[index].data = data;
    dll_runos_firmware_config.files[index].size = size;
    if (lib_text_compare(name, "vgaroms/isavga.bin") == 0) dll_runos_firmware_config.vga_index = index;
    dll_runos_firmware_directory[3] = dll_runos_firmware_config.count;
    lib_u8 *entry = dll_runos_firmware_directory + 4 + 64 * index;
    entry[0] = (lib_u8)(size >> 24);
    entry[1] = (lib_u8)(size >> 16);
    entry[2] = (lib_u8)(size >> 8);
    entry[3] = (lib_u8)size;
    entry[5] = DLL_RUNOS_FIRMWARE_FW_FIRST_FILE + index;
    lib_memory_copy(entry + 8, name, length);
    return LIB_STATUS_OK;
}

void dll_runos_firmware_fwcfg_reset(void)
{
    dll_runos_firmware_config.selector = DLL_RUNOS_FIRMWARE_FW_SIGNATURE;
    dll_runos_firmware_config.offset = 0;
    for (lib_u8 i = 0; i < dll_runos_firmware_config.count; ++i) dll_runos_firmware_config.files[i].delivered = 0;
}

lib_u32 dll_runos_firmware_fwcfg_vga_bytes(void)
{
    return dll_runos_firmware_config.files[dll_runos_firmware_config.vga_index].delivered;
}

static lib_status dll_runos_firmware_select_item(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    (void)owner;
    (void)port;
    if (width == 2u) {
        dll_runos_firmware_config.selector = (lib_u16)value;
        dll_runos_firmware_config.offset = 0;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_runos_firmware_read_item(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    (void)owner;
    (void)port;
    (void)tick;
    const lib_size offset = dll_runos_firmware_config.offset++;
    *out = 0u; /* Missing entries and reads past the end return zero. */
    switch (dll_runos_firmware_config.selector) {
    case DLL_RUNOS_FIRMWARE_FW_SIGNATURE:
        if (offset < 4u) *out = (lib_u8)"QEMU"[offset];
        break;
    case DLL_RUNOS_FIRMWARE_FW_ID: /* Legacy PIO only. */
    case DLL_RUNOS_FIRMWARE_FW_CPUS:
    case DLL_RUNOS_FIRMWARE_FW_MAX_CPUS:
        *out = offset == 0u;
        break;
    case DLL_RUNOS_FIRMWARE_FW_DIRECTORY:
        if (offset < sizeof(dll_runos_firmware_directory)) *out = dll_runos_firmware_directory[offset];
        break;
    default: {
        const lib_u32 index = dll_runos_firmware_config.selector - DLL_RUNOS_FIRMWARE_FW_FIRST_FILE;
        if (index < dll_runos_firmware_config.count && offset < dll_runos_firmware_config.files[index].size) {
            *out = dll_runos_firmware_config.files[index].data[offset];
            ++dll_runos_firmware_config.files[index].delivered;
        }
        break;
    }
    }
    return LIB_STATUS_OK;
}

lib_status dll_runos_firmware_fwcfg_install(x86_core_base_machine_context *machine)
{
    const x86_core_base_machine_port_route routes[] = {
        {.address = 0x510u, .write = dll_runos_firmware_select_item, .owner = &dll_runos_firmware_config},
        {.address = 0x511u, .read = dll_runos_firmware_read_item, .owner = &dll_runos_firmware_config}
    };
    dll_runos_firmware_fwcfg_reset();
    return x86_core_base_machine_install_port_routes(machine, routes, 2u);
}
