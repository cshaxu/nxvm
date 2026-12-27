#ifndef APP_MYNES_CORE_BYTES_INTERFACE_H
#define APP_MYNES_CORE_BYTES_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Little-endian fields in copied buffers. The format owner checks the extent. */
static inline lib_u16 app_mynes_core_bytes_read_u16(const lib_u8 *bytes)
{
    return (lib_u16)bytes[0] | ((lib_u16)bytes[1] << 8u);
}

static inline lib_u32 app_mynes_core_bytes_read_u32(const lib_u8 *bytes)
{
    return (lib_u32)bytes[0] | ((lib_u32)bytes[1] << 8u) |
        ((lib_u32)bytes[2] << 16u) | ((lib_u32)bytes[3] << 24u);
}

static inline void app_mynes_core_bytes_write_u16(lib_u8 *bytes, lib_u16 value)
{
    bytes[0] = (lib_u8)value;
    bytes[1] = (lib_u8)(value >> 8u);
}

static inline void app_mynes_core_bytes_write_u32(lib_u8 *bytes, lib_u32 value)
{
    bytes[0] = (lib_u8)value;
    bytes[1] = (lib_u8)(value >> 8u);
    bytes[2] = (lib_u8)(value >> 16u);
    bytes[3] = (lib_u8)(value >> 24u);
}

static inline void app_mynes_core_bytes_write_u64(lib_u8 *bytes, lib_u64 value)
{
    app_mynes_core_bytes_write_u32(bytes, (lib_u32)value);
    app_mynes_core_bytes_write_u32(bytes + 4u, (lib_u32)(value >> 32u));
}

static inline lib_u64 app_mynes_core_bytes_read_u64(const lib_u8 *bytes)
{
    return (lib_u64)app_mynes_core_bytes_read_u32(bytes) |
        ((lib_u64)app_mynes_core_bytes_read_u32(bytes + 4u) << 32u);
}

#endif
