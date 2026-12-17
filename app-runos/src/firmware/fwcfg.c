#include "fwcfg.h"
#include "lib/types/atomic.h"

enum {
    FW_SIGNATURE = 0,
    FW_ID = 1,
    FW_CPUS = 5,
    FW_MAX_CPUS = 15,
    FW_DIRECTORY = 0x19,
    FW_VGA = 0x20
};

static struct {
    const lib_u8 *vga;
    lib_size bytes;
    lib_u16 selector;
    lib_size offset;
    lib_atomic_u32 delivered;
} config;

/* Big-endian file count followed by one 64-byte directory record:
 * size, selector, reserved word and a zero-padded 56-byte name. */
static lib_u8 directory[68] = {
    [3] = 1, [9] = FW_VGA,
    [12] = 'v', 'g', 'a', 'r', 'o', 'm', 's', '/', 'i', 's', 'a', 'v', 'g', 'a', '.', 'b', 'i', 'n'
};

void runos_fwcfg_reset(void)
{
    config.selector = FW_SIGNATURE;
    config.offset = 0;
    lib_atomic_u32_store_explicit(&config.delivered, 0u, LIB_MEMORY_ORDER_RELAXED);
}

lib_u32 runos_fwcfg_vga_bytes(void)
{
    return lib_atomic_u32_load_explicit(&config.delivered, LIB_MEMORY_ORDER_RELAXED);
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
    case FW_VGA:
        if (offset < config.bytes) {
            *out = config.vga[offset];
            lib_atomic_u32_fetch_add_explicit(&config.delivered, 1u, LIB_MEMORY_ORDER_RELAXED);
        }
        break;
    }
    return LIB_STATUS_OK;
}

lib_status runos_fwcfg_install(x86_core_machine *machine, const lib_u8 *vga, lib_size bytes)
{
    const x86_core_machine_port_route routes[] = {
        {.address = 0x510u, .write = select_item, .owner = &config},
        {.address = 0x511u, .read = read_item, .owner = &config}
    };
    config.vga = vga;
    config.bytes = bytes;
    directory[4] = (lib_u8)(bytes >> 24);
    directory[5] = (lib_u8)(bytes >> 16);
    directory[6] = (lib_u8)(bytes >> 8);
    directory[7] = (lib_u8)bytes;
    runos_fwcfg_reset();
    return x86_core_machine_install_port_routes(machine, routes, 2u);
}
