#ifndef KVM_FRAME_INTERFACE_H
#define KVM_FRAME_INTERFACE_H

#include "lib/kvm-types/frame_interface.h"

/* Complete row storage, including padding. Shared by leaf allocation and
 * validation, so multiplication is checked before allocation or traversal. */
static inline lib_status kvm_frame_extent(lib_u32 width, lib_u32 height,
    lib_u32 stride, lib_size element_size, lib_size *out_bytes)
{
    if (out_bytes == LIB_NULL || width == 0u || height == 0u || stride < width || element_size == 0u ||
        (lib_size)stride > LIB_SIZE_MAX / height / element_size)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_bytes = (lib_size)stride * height * element_size;
    return LIB_STATUS_OK;
}

/* Sorted, clipped disjoint spans; adjacent/overlapping spans merge. Leaves own
 * pixel/percentage conversion and phase. Return 0, 1 or 2 resolved spans. */
static inline lib_u32 kvm_text_cursor_shape(const kvm_text_frame *frame,
    lib_u32 *out_height, kvm_text_cursor_span out_spans[2])
{
    lib_u32 count = 0u;
    if (frame == LIB_NULL || out_height == LIB_NULL || out_spans == LIB_NULL) return 0u;
    *out_height = frame->font_height ? frame->font_height : KVM_TEXT_FONT_DEFAULT_HEIGHT;
    if (frame->cursor_mode == KVM_CURSOR_DISABLED || frame->cursor_column < 0 ||
        frame->cursor_row < 0 || (lib_u32)frame->cursor_column >= frame->text_columns ||
        (lib_u32)frame->cursor_row >= frame->text_rows) return 0u;
    for (lib_u32 i = 0u; i < 2u; ++i) {
        kvm_text_cursor_span span = frame->cursor[i];
        if (span.height == 0u || span.start >= *out_height) continue;
        if (span.height > *out_height - span.start) span.height = *out_height - span.start;
        out_spans[count++] = span;
    }
    if (count == 2u) {
        if (out_spans[0].start > out_spans[1].start) {
            kvm_text_cursor_span swap = out_spans[0];
            out_spans[0] = out_spans[1]; out_spans[1] = swap;
        }
        if (out_spans[1].start <= out_spans[0].start + out_spans[0].height) {
            lib_u32 end = out_spans[1].start + out_spans[1].height;
            if (end > out_spans[0].start + out_spans[0].height)
                out_spans[0].height = end - out_spans[0].start;
            count = 1u;
        }
    }
    return count;
}

static inline lib_status kvm_text_frame_validate(const kvm_text_frame *frame)
{
    lib_size bytes;
    if (frame == LIB_NULL || frame->cells == LIB_NULL ||
        kvm_frame_extent(frame->text_columns, frame->text_rows, frame->stride,
            sizeof(*frame->cells), &bytes) != LIB_STATUS_OK ||
        frame->capacity < bytes / sizeof(*frame->cells))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (frame->cursor_mode != KVM_CURSOR_DISABLED &&
        frame->cursor_mode != KVM_CURSOR_HOST && frame->cursor_mode != KVM_CURSOR_SOURCE)
        return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_size row = 0u; row < frame->text_rows; ++row) {
        for (lib_size column = 0u; column < frame->text_columns; ++column) {
            const kvm_text_cell *cell = &frame->cells[row * frame->stride + column];
            if ((cell->foreground | cell->background) > 15u ||
                (cell->glyph_bank | cell->underline) > 1u) return LIB_STATUS_INVALID_ARGUMENT;
        }
    }
    return LIB_STATUS_OK;
}

#endif
