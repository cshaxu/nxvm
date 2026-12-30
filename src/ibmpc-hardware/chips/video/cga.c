/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/chips/video/video.h"
static lib_status ibmpc_hardware_chips_video_cga_read(ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_u8 *destination,
    lib_size bytes)
{
    if (adapter == LIB_NULL || destination == LIB_NULL ||
        !ibmpc_hardware_chips_video_memory_range_contains(IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
            IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES, physical, bytes)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(destination, adapter->data.cga_vram +
        physical - IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE, bytes);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_cga_write(ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, const lib_u8 *source,
    lib_size bytes)
{
    if (adapter == LIB_NULL || source == LIB_NULL ||
        !ibmpc_hardware_chips_video_memory_range_contains(IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
            IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES, physical, bytes)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(adapter->data.cga_vram + physical - IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
        source, bytes);
    ibmpc_hardware_chips_video_mark_dirty(adapter);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_chips_video_cga_query(ibmpc_hardware_chips_video_device *owner,
    lib_u32 physical, lib_size bytes,
    lib_bool write)
{
    (void)owner;
    return (write == LIB_FALSE || write == LIB_TRUE) &&
        ibmpc_hardware_chips_video_memory_range_contains(IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
            IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

const ibmpc_hardware_chips_video_cga_memory ibmpc_hardware_chips_video_cga_aperture = {
    ibmpc_hardware_chips_video_cga_read, ibmpc_hardware_chips_video_cga_write, ibmpc_hardware_chips_video_cga_query
};
