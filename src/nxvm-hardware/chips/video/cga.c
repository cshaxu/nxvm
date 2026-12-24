/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/video/video.h"
static lib_status nxvm_hardware_chips_video_cga_read(nxvm_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_u8 *destination,
    lib_size bytes)
{
    if (adapter == LIB_NULL || destination == LIB_NULL ||
        !nxvm_hardware_chips_video_memory_range_contains(NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
            NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES, physical, bytes)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(destination, adapter->data.cga_vram +
        physical - NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE, bytes);
    return LIB_STATUS_OK;
}

static lib_status nxvm_hardware_chips_video_cga_write(nxvm_hardware_chips_video_device *adapter,
    lib_u32 physical, const lib_u8 *source,
    lib_size bytes)
{
    if (adapter == LIB_NULL || source == LIB_NULL ||
        !nxvm_hardware_chips_video_memory_range_contains(NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
            NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES, physical, bytes)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(adapter->data.cga_vram + physical - NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
        source, bytes);
    nxvm_hardware_chips_video_mark_dirty(adapter);
    return LIB_STATUS_OK;
}

static lib_status nxvm_hardware_chips_video_cga_query(nxvm_hardware_chips_video_device *owner,
    lib_u32 physical, lib_size bytes,
    lib_bool write)
{
    (void)owner;
    return (write == LIB_FALSE || write == LIB_TRUE) &&
        nxvm_hardware_chips_video_memory_range_contains(NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BASE,
            NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

const nxvm_hardware_chips_video_cga_memory nxvm_hardware_chips_video_cga_aperture = {
    nxvm_hardware_chips_video_cga_read, nxvm_hardware_chips_video_cga_write, nxvm_hardware_chips_video_cga_query
};
