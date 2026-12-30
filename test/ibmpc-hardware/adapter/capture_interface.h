#ifndef IBMPC_HARDWARE_TEST_ADAPTER_CAPTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_ADAPTER_CAPTURE_INTERFACE_H
#include "lib/types/memory_interface.h"
#include "guest_display.h"
#include "ibmpc-hardware/adapter/frame_interface.h"

/* The published view has RGB pixels. An unbound snapshot retains its original indices. */
static inline lib_status ibmpc_hardware_test_adapter_capture_graphics(
    const kvm_types_window_graphics_frame *image, const ibmpc_hardware_chips_video_snapshot *snapshot,
    ibmpc_hardware_test_adapter_guest_display_frame *out_frame)
{
    const lib_u64 count = (lib_u64)image->width * image->height;
    lib_size colours = 0u;

    if (count > sizeof(out_frame->pixels)) return LIB_STATUS_UNSUPPORTED;
    out_frame->kind = IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_INDEXED_PIXELS;
    out_frame->pixel_width = (lib_u16)image->width;
    out_frame->pixel_height = (lib_u16)image->height;
    if (snapshot != LIB_NULL) {
        lib_memory_copy(out_frame->pixels, snapshot->pixels, (lib_size)count);
        lib_memory_copy(out_frame->palette_rgb, snapshot->palette_rgb,
            sizeof(out_frame->palette_rgb));
        return LIB_STATUS_OK;
    }
    for (lib_size cell = 0u; cell < count; ++cell) {
        const lib_u32 rgb = image->pixels[cell];
        lib_size index;
        for (index = 0u; index < colours && out_frame->palette_rgb[index] != rgb; ++index) {}
        if (index == colours) {
            if (colours == IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES) return LIB_STATUS_UNSUPPORTED;
            out_frame->palette_rgb[colours++] = rgb;
        }
        out_frame->pixels[cell] = (lib_u8)index;
    }
    return LIB_STATUS_OK;
}

#endif
