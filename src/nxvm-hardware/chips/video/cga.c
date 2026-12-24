/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/chips/video/video.h"
static lib_status x86_video_cga_read(x86_video *adapter,
    lib_u32 physical, lib_u8 *destination,
    lib_size bytes)
{
    if (adapter == LIB_NULL || destination == LIB_NULL ||
        !x86_video_memory_range_contains(X86_VIDEO_VIDEO_BASE,
            X86_VIDEO_VIDEO_BYTES, physical, bytes)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(destination, adapter->data.cga_vram +
        physical - X86_VIDEO_VIDEO_BASE, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_video_cga_write(x86_video *adapter,
    lib_u32 physical, const lib_u8 *source,
    lib_size bytes)
{
    if (adapter == LIB_NULL || source == LIB_NULL ||
        !x86_video_memory_range_contains(X86_VIDEO_VIDEO_BASE,
            X86_VIDEO_VIDEO_BYTES, physical, bytes)) return LIB_STATUS_UNSUPPORTED;
    lib_memory_copy(adapter->data.cga_vram + physical - X86_VIDEO_VIDEO_BASE,
        source, bytes);
    x86_video_mark_dirty(adapter);
    return LIB_STATUS_OK;
}

static lib_status x86_video_cga_query(x86_video *owner,
    lib_u32 physical, lib_size bytes,
    lib_bool write)
{
    (void)owner;
    return (write == LIB_FALSE || write == LIB_TRUE) &&
        x86_video_memory_range_contains(X86_VIDEO_VIDEO_BASE,
            X86_VIDEO_VIDEO_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

const x86_video_cga_memory x86_video_cga_aperture = {
    x86_video_cga_read, x86_video_cga_write, x86_video_cga_query
};
