#ifndef TEST_X86_NXVM_MACHINE_SUPPORT_NXVM_PRESENTATION_CAPTURE_H
#define TEST_X86_NXVM_MACHINE_SUPPORT_NXVM_PRESENTATION_CAPTURE_H
#include "lib/types/memory_interface.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "guest_display.h"
#include "x86-nxvm/machine/frame_interface.h"

/* The published view has RGB pixels. An unbound snapshot retains its original indices. */
static inline lib_status test_nxvm_machine_capture_graphics(
    const kvm_types_window_graphics_frame *image, const x86_video_snapshot *snapshot,
    x86_nxvm_test_guest_display_frame *out_frame)
{
    const lib_u64 count = (lib_u64)image->width * image->height;
    lib_size colours = 0u;

    if (count > sizeof(out_frame->pixels)) return LIB_STATUS_UNSUPPORTED;
    out_frame->kind = X86_NXVM_TEST_GUEST_DISPLAY_KIND_INDEXED_PIXELS;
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
            if (colours == X86_VIDEO_PALETTE_ENTRIES) return LIB_STATUS_UNSUPPORTED;
            out_frame->palette_rgb[colours++] = rgb;
        }
        out_frame->pixels[cell] = (lib_u8)index;
    }
    return LIB_STATUS_OK;
}

/* DOS observers consume the first 80 x 25 cells of a live text frame. */
typedef struct x86_nxvm_test_dos_text {
    lib_u8 characters[80u * 25u];
} x86_nxvm_test_dos_text;

lib_status test_nxvm_machine_capture_dos_text(const x86_nxvm_machine *machine,
    x86_nxvm_test_dos_text *text);

/* Unbound owner tests refresh/inspect the guest snapshot without consuming driver
 * delivery. Bound observers read only the executor's published frame. */
lib_status test_nxvm_machine_capture_presentation(const x86_nxvm_machine *machine,
    x86_nxvm_test_guest_display_frame *out_frame);

#endif
