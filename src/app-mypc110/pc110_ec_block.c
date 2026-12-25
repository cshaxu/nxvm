#include "app-mypc110/pc110_ec_block_interface.h"

#define APP_MYPC110_EC_BLOCK_INDEX_PORT 0x35eau
#define APP_MYPC110_EC_BLOCK_DATA_PORT 0x35ebu
#define APP_MYPC110_EC_BLOCK_REGISTER_COUNT 32u

/* L2 static capture from Open-Source-PC110 Discovery/Pluto.  The source
 * establishes index wrapping but not writes or dynamic battery behavior. */
static const lib_u8 app_mypc110_ec_block_values[APP_MYPC110_EC_BLOCK_REGISTER_COUNT] = {
    0x00u, 0xffu, 0xf5u, 0xffu, 0x84u, 0xf3u, 0x6cu, 0xfdu,
    0xffu, 0xf7u, 0xffu, 0xfcu, 0xffu, 0xffu, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xe8u, 0x35u, 0x04u, 0xffu, 0xffu,
    0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu, 0xffu};

static lib_status app_mypc110_ec_block_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    app_mypc110_ec_block *block = owner;

    (void)tick;
    if (block == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (port != APP_MYPC110_EC_BLOCK_DATA_PORT) return LIB_STATUS_UNSUPPORTED;
    *out_value = app_mypc110_ec_block_values[
        block->index % APP_MYPC110_EC_BLOCK_REGISTER_COUNT];
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_ec_block_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    app_mypc110_ec_block *block = owner;

    (void)access_bytes;
    if (block == LIB_NULL || value > 0xffu) return LIB_STATUS_INVALID_ARGUMENT;
    if (port != APP_MYPC110_EC_BLOCK_INDEX_PORT) return LIB_STATUS_UNSUPPORTED;
    block->index = (lib_u8)value;
    return LIB_STATUS_OK;
}

lib_status app_mypc110_ec_block_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_ec_block *block)
{
    const x86_core_base_machine_port_route routes[] = {
        {APP_MYPC110_EC_BLOCK_INDEX_PORT, LIB_NULL, app_mypc110_ec_block_write,
            block, LIB_FALSE, 0u},
        {APP_MYPC110_EC_BLOCK_DATA_PORT, app_mypc110_ec_block_read, LIB_NULL,
            block, LIB_FALSE, 0u}};

    if (machine == LIB_NULL || block == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_base_machine_install_port_routes(machine, routes,
        sizeof(routes) / sizeof(routes[0]));
}
