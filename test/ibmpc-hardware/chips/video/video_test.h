/* Same-owner register fixture; no PC port decode or board implementation. */
#ifndef IBMPC_HARDWARE_TEST_CHIPS_VIDEO_VIDEO_TEST_H
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO_VIDEO_TEST_H
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "ibmpc-hardware/chips/video/video.h"

/* Caller-owned text/CGA backing bytes, never a copy of device-owned VRAM. */
typedef struct ibmpc_hardware_test_chips_video_test_backing {
    lib_u8 bytes[IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BYTES];
    lib_u32 calls;
    lib_u32 fail_on;
} ibmpc_hardware_test_chips_video_test_backing;

static inline lib_bool ibmpc_hardware_test_chips_video_test_backing_range(const ibmpc_hardware_test_chips_video_test_backing *fixture,
    lib_u32 address, lib_size bytes)
{
    return address >= IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE &&
        address - IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE <= sizeof(fixture->bytes) &&
        bytes <= sizeof(fixture->bytes) - (address - IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE);
}

static inline lib_status ibmpc_hardware_test_chips_video_test_backing_read(void *context, lib_u32 address,
    lib_u8 *destination, lib_size bytes)
{
    ibmpc_hardware_test_chips_video_test_backing *fixture = context;

    if (!ibmpc_hardware_test_chips_video_test_backing_range(fixture, address, bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (++fixture->calls == fixture->fail_on) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(destination, fixture->bytes + (address - IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE), bytes);
    return LIB_STATUS_OK;
}

static inline lib_status ibmpc_hardware_test_chips_video_test_backing_write(ibmpc_hardware_test_chips_video_test_backing *fixture,
    lib_u32 address, const lib_u8 *source, lib_size bytes)
{
    if (!ibmpc_hardware_test_chips_video_test_backing_range(fixture, address, bytes))
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_copy(fixture->bytes + (address - IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE), source, bytes);
    return LIB_STATUS_OK;
}

static inline lib_u8 ibmpc_hardware_test_chips_video_test_read(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_register reg)
{
    lib_u8 value = 0u;
    const lib_status status = ibmpc_hardware_chips_video_register_read(video, reg, &value);

    lib_test_assert(status == LIB_STATUS_OK);
    (void)status;
    return value;
}

static inline lib_bool ibmpc_hardware_test_chips_video_test_write_only(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_register reg)
{
    lib_u8 value = 0xa5u;

    return ibmpc_hardware_chips_video_register_read(video, reg, &value) == LIB_STATUS_UNSUPPORTED &&
        value == 0xa5u;
}

static inline lib_status ibmpc_hardware_test_chips_video_test_cga_read(void *context, lib_u32 address,
    lib_u8 *destination, lib_size bytes)
{
    return ibmpc_hardware_chips_video_memory_read(context, IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_CGA, address,
        destination, bytes);
}

static inline void ibmpc_hardware_test_chips_video_test_write(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_register reg,
    lib_u8 value)
{
    const lib_status status = ibmpc_hardware_chips_video_register_write(video, reg, value);

    lib_test_assert(status == LIB_STATUS_OK);
    (void)status;
}

static inline lib_bool ibmpc_hardware_test_chips_video_test_planar_write(ibmpc_hardware_chips_video_device *video, lib_u32 physical,
    lib_u8 value)
{
    return ibmpc_hardware_chips_video_memory_write(video, IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR, physical,
        &value, sizeof(value)) == LIB_STATUS_OK;
}

static inline lib_bool ibmpc_hardware_test_chips_video_test_planar_read(ibmpc_hardware_chips_video_device *video, lib_u32 physical,
    lib_u8 *value)
{
    return ibmpc_hardware_chips_video_memory_read(video, IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR, physical,
        value, sizeof(*value)) == LIB_STATUS_OK;
}

static inline void ibmpc_hardware_test_chips_video_test_crtc_write(ibmpc_hardware_chips_video_device *port, lib_u8 index,
    lib_u8 value)
{
    ibmpc_hardware_test_chips_video_test_write(port, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, index);
    ibmpc_hardware_test_chips_video_test_write(port, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, value);
}

/* Establish real enhanced text registers; construction defaults are not CRTC state. */
static inline void ibmpc_hardware_test_chips_video_test_text_geometry(ibmpc_hardware_chips_video_device *video, lib_u8 columns,
    lib_u8 rows, lib_u8 height)
{
    const lib_u16 scanlines = (lib_u16)rows * height - 1u;
    const lib_u8 registers[][2] = {
        {1u, (lib_u8)(columns - 1u)},
        {7u, (lib_u8)(0x10u | (scanlines / 256u) * 2u)},
        {9u, (lib_u8)(height - 1u)},
        {0x12u, (lib_u8)scanlines},
        {0x13u, (lib_u8)(columns / 2u)},
        {0x17u, 0xe3u}, {0x18u, 0xffu}
    };

    for (lib_size index = 0u; index < sizeof(registers) / sizeof(registers[0]); ++index) {
        ibmpc_hardware_test_chips_video_test_crtc_write(video, registers[index][0], registers[index][1]);
    }
}
#endif
