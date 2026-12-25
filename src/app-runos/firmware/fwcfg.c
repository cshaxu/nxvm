#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "fwcfg_interface.h"

enum {
    FW_SIGNATURE = 0,
    FW_ID = 1,
    FW_CPUS = 5,
    FW_MAX_CPUS = 15,
    FW_DIRECTORY = 0x19,
    FW_FIRST_FILE = 0x20,
    FW_FILE_CAPACITY = 7 /* Boot order, VGA, VBE, three ACPI files and one diagnostic ROM. */
};

static struct {
    struct {
        const lib_u8 *data;
        lib_u32 size;
        lib_u32 delivered;
    } files[FW_FILE_CAPACITY];
    lib_u8 count;
    lib_u8 vga_index;
    lib_u16 selector;
    lib_size offset;
} config;

/* Big-endian count and 64-byte records. Images are borrowed until teardown. */
static lib_u8 directory[4 + 64 * FW_FILE_CAPACITY];

lib_status runos_fwcfg_add_file(const char *name, const lib_u8 *data, lib_u32 size)
{
    const lib_size length = lib_text_length(name);
    if (config.count == FW_FILE_CAPACITY || length >= 56u) return LIB_STATUS_LIMIT_EXCEEDED;
    const lib_u8 index = config.count++;
    config.files[index].data = data;
    config.files[index].size = size;
    if (lib_text_compare(name, "vgaroms/isavga.bin") == 0) config.vga_index = index;
    directory[3] = config.count;
    lib_u8 *entry = directory + 4 + 64 * index;
    entry[0] = (lib_u8)(size >> 24);
    entry[1] = (lib_u8)(size >> 16);
    entry[2] = (lib_u8)(size >> 8);
    entry[3] = (lib_u8)size;
    entry[5] = FW_FIRST_FILE + index;
    lib_memory_copy(entry + 8, name, length);
    return LIB_STATUS_OK;
}

void runos_fwcfg_reset(void)
{
    config.selector = FW_SIGNATURE;
    config.offset = 0;
    for (lib_u8 i = 0; i < config.count; ++i) config.files[i].delivered = 0;
}

lib_u32 runos_fwcfg_vga_bytes(void)
{
    return config.files[config.vga_index].delivered;
}

static lib_status select_item(void *owner, lib_u16 port, lib_u8 width, lib_u32 value)
{
    (void)owner;
    (void)port;
    if (width == 2u) {
        config.selector = (lib_u16)value;
        config.offset = 0;
    }
    return LIB_STATUS_OK;
}

static lib_status read_item(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out)
{
    (void)owner;
    (void)port;
    (void)tick;
    const lib_size offset = config.offset++;
    *out = 0u; /* Missing entries and reads past the end return zero. */
    switch (config.selector) {
    case FW_SIGNATURE:
        if (offset < 4u) *out = (lib_u8)"QEMU"[offset];
        break;
    case FW_ID: /* Legacy PIO only. */
    case FW_CPUS:
    case FW_MAX_CPUS:
        *out = offset == 0u;
        break;
    case FW_DIRECTORY:
        if (offset < sizeof(directory)) *out = directory[offset];
        break;
    default: {
        const lib_u32 index = config.selector - FW_FIRST_FILE;
        if (index < config.count && offset < config.files[index].size) {
            *out = config.files[index].data[offset];
            ++config.files[index].delivered;
        }
        break;
    }
    }
    return LIB_STATUS_OK;
}

lib_status runos_fwcfg_install(x86_core_base_machine_context *machine)
{
    const x86_core_base_machine_port_route routes[] = {
        {.address = 0x510u, .write = select_item, .owner = &config},
        {.address = 0x511u, .read = read_item, .owner = &config}
    };
    runos_fwcfg_reset();
    return x86_core_base_machine_install_port_routes(machine, routes, 2u);
}
