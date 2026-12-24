#ifndef KVM_BASE_FRAME_INTERFACE_H
#define KVM_BASE_FRAME_INTERFACE_H

#include "kvm/types/frame_interface.h"

static inline kvm_types_text_cell kvm_base_text_character(lib_u32 scalar, lib_u32 attribute, lib_u32 width)
{
    return scalar | (attribute << 21) | (width << 30);
}

static inline kvm_types_text_cell kvm_base_text_glyph(lib_u32 glyph, lib_u32 attribute)
{
    return kvm_base_text_character(KVM_TYPES_TEXT_GLYPH_BASE + glyph, attribute, KVM_TYPES_TEXT_NARROW);
}

static inline lib_u32 kvm_base_text_symbol(kvm_types_text_cell cell)
{
    return cell & 0x1fffffu;
}

static inline lib_u32 kvm_base_text_attribute(kvm_types_text_cell cell)
{
    return (cell >> 21) & 0x1ffu;
}

static inline lib_u32 kvm_base_text_width(kvm_types_text_cell cell)
{
    return cell >> 30;
}

/* Complete row storage, including padding. Shared by leaf allocation and
 * validation, so multiplication is checked before allocation or traversal. */
static inline lib_status kvm_base_frame_extent(lib_u32 width, lib_u32 height,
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
static inline lib_u32 kvm_base_text_cursor_shape(const kvm_types_text_frame *frame,
    lib_u32 *out_height, kvm_types_text_cursor_span out_spans[2])
{
    lib_u32 count = 0u;
    if (frame == LIB_NULL || out_height == LIB_NULL || out_spans == LIB_NULL) return 0u;
    *out_height = frame->font_height ? frame->font_height : KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT;
    if (frame->cursor_mode == KVM_TYPES_CURSOR_DISABLED || frame->cursor_column < 0 ||
        frame->cursor_row < 0 || (lib_u32)frame->cursor_column >= frame->text_columns ||
        (lib_u32)frame->cursor_row >= frame->text_rows) return 0u;
    for (lib_u32 i = 0u; i < 2u; ++i) {
        kvm_types_text_cursor_span span = frame->cursor[i];
        if (span.height == 0u || span.start >= *out_height) continue;
        if (span.height > *out_height - span.start) span.height = *out_height - span.start;
        out_spans[count++] = span;
    }
    if (count == 2u) {
        if (out_spans[0].start > out_spans[1].start) {
            kvm_types_text_cursor_span swap = out_spans[0];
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

/* Row-local pairing prevents a lead from borrowing padding or the next row. */
static inline lib_bool kvm_base_text_row_valid(const kvm_types_text_cell *cells, lib_size columns,
    lib_u32 symbol_limit)
{
    for (lib_size column = 0; column < columns; ++column) {
        kvm_types_text_cell cell = cells[column];
        lib_u32 symbol = kvm_base_text_symbol(cell);
        if (symbol >= symbol_limit || symbol - 0xd800u < 0x800u) return LIB_FALSE;
        if (kvm_base_text_width(cell) == KVM_TYPES_TEXT_NARROW) continue;
        if (kvm_base_text_width(cell) != KVM_TYPES_TEXT_WIDE || symbol >= KVM_TYPES_TEXT_GLYPH_BASE ||
            ++column == columns || cells[column] != kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

static inline lib_status kvm_base_text_frame_validate(const kvm_types_text_frame *frame)
{
    lib_size bytes;
    lib_u32 symbol_limit = KVM_TYPES_TEXT_GLYPH_BASE;
    if (frame == LIB_NULL || frame->cells == LIB_NULL ||
        kvm_base_frame_extent(frame->text_columns, frame->text_rows, frame->stride,
            sizeof(*frame->cells), &bytes) != LIB_STATUS_OK ||
        frame->capacity < bytes / sizeof(*frame->cells))
        return LIB_STATUS_INVALID_ARGUMENT;
    if ((lib_u32)frame->cursor_mode > KVM_TYPES_CURSOR_SOURCE)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (frame->font) {
        const kvm_types_console_character_map *map = &frame->font->characters;
        symbol_limit += 2u * KVM_TYPES_WINDOW_FONT_GLYPHS;
        for (lib_size i = 0; i < KVM_TYPES_WINDOW_FONT_GLYPHS; ++i)
            if (map->primary[i] - 0xd800u < 0x800u || map->secondary[i] - 0xd800u < 0x800u)
                return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (lib_size row = 0; row < frame->text_rows; ++row)
        if (!kvm_base_text_row_valid(frame->cells + row * frame->stride, frame->text_columns, symbol_limit))
            return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

#endif
