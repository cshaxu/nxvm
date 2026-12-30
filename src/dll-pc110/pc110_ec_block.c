#include "dll-pc110/pc110_ec_block_interface.h"

#define DLL_PC110_EC_BLOCK_INDEX_PORT 0x35eau
#define DLL_PC110_EC_BLOCK_DATA_PORT 0x35ebu
#define DLL_PC110_EC_BLOCK_REGISTER_COUNT 32u

/* L2 static capture from Open-Source-PC110 Discovery/Pluto.  The source
 * establishes index wrapping but not writes or dynamic battery behavior. */
static const lib_u8 dll_pc110_ec_block_values[DLL_PC110_EC_BLOCK_REGISTER_COUNT] = {
    0x00u, 0xffu, 0xf5u, 0xffu, 0x84u, 0xf3u, 0x6cu, 0xfdu,
    0xffu, 0xf7u, 0xffu, 0xfcu, 0xffu, 0xffu, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xe8u, 0x35u, 0x04u, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu};

static lib_status dll_pc110_ec_block_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    dll_pc110_ec_block *block = owner;

    (void)tick;
    if (block == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (port != DLL_PC110_EC_BLOCK_DATA_PORT) return LIB_STATUS_UNSUPPORTED;
    *out_value = dll_pc110_ec_block_values[
        block->index % DLL_PC110_EC_BLOCK_REGISTER_COUNT];
    return LIB_STATUS_OK;
}

static lib_status dll_pc110_ec_block_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    dll_pc110_ec_block *block = owner;

    (void)access_bytes;
    if (block == LIB_NULL || value > 0xffu) return LIB_STATUS_INVALID_ARGUMENT;
    if (port != DLL_PC110_EC_BLOCK_INDEX_PORT) return LIB_STATUS_UNSUPPORTED;
    block->index = (lib_u8)value;
    return LIB_STATUS_OK;
}

lib_status dll_pc110_ec_block_install_routes(x86_core_base_machine_context *machine,
    dll_pc110_ec_block *block)
{
    const x86_core_base_machine_port_route routes[] = {
        {DLL_PC110_EC_BLOCK_INDEX_PORT, LIB_NULL, dll_pc110_ec_block_write,
            block, LIB_FALSE, 0u},
        {DLL_PC110_EC_BLOCK_DATA_PORT, dll_pc110_ec_block_read, LIB_NULL,
            block, LIB_FALSE, 0u}};

    if (machine == LIB_NULL || block == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_base_machine_install_port_routes(machine, routes,
        sizeof(routes) / sizeof(routes[0]));
}
