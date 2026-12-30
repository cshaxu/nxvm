#include "lib/types/memory_interface.h"

#include "ibmpc-hardware/adapter/frame_interface.h"

_Static_assert(IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT == KVM_TYPES_WINDOW_FONT_GLYPHS &&
    IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS == KVM_TYPES_WINDOW_FONT_HEIGHT,
    "Core copied glyph slots must match Window glyph slots");

lib_status ibmpc_hardware_adapter_frame_validate_source(const ibmpc_hardware_chips_video_snapshot *source)
{
    switch (source->kind) {
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT:
        if (source->text_foreground_mask != 0u && source->text_foreground_mask != 7u &&
            source->text_foreground_mask != 15u)
            return LIB_STATUS_INVALID_ARGUMENT;
        if (source->columns == 0u || source->rows == 0u)
            return LIB_STATUS_INVALID_ARGUMENT;
        if (source->columns > IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS || source->rows > IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS ||
            source->text_cell_height == 0u || source->text_cell_height > 32u ||
            source->text_glyph_height > KVM_TYPES_WINDOW_FONT_HEIGHT)
            return LIB_STATUS_UNSUPPORTED;
        return LIB_STATUS_OK;
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X200X16:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS:
    case IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16:
        if (source->pixel_width == 0u || source->pixel_height == 0u)
            return LIB_STATUS_INVALID_ARGUMENT;
        if ((lib_size)source->pixel_width * source->pixel_height > sizeof(source->pixels))
            return LIB_STATUS_UNSUPPORTED;
        return LIB_STATUS_OK;
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
}

lib_status ibmpc_hardware_adapter_frame_from_display(
    const ibmpc_hardware_chips_video_snapshot *source, lib_u64 sequence,
    kvm_types_window_frame_storage *destination)
{
    static const lib_u16 cp437_controls[33u] = {
        0x0020u, 0x263au, 0x263bu, 0x2665u, 0x2666u, 0x2663u, 0x2660u,
        0x2022u, 0x25d8u, 0x25cbu, 0x25d9u, 0x2642u, 0x2640u, 0x266au,
        0x266bu, 0x263cu, 0x25bau, 0x25c4u, 0x2195u, 0x203cu, 0x00b6u,
        0x00a7u, 0x25acu, 0x21a8u, 0x2191u, 0x2193u, 0x2192u, 0x2190u,
        0x221fu, 0x2194u, 0x25b2u, 0x25bcu, 0x2302u
    };
    static const lib_u16 cp437_extended[128u] = {
        0x00c7u, 0x00fcu, 0x00e9u, 0x00e2u, 0x00e4u, 0x00e0u, 0x00e5u,
        0x00e7u, 0x00eau, 0x00ebu, 0x00e8u, 0x00efu, 0x00eeu, 0x00ecu,
        0x00c4u, 0x00c5u, 0x00c9u, 0x00e6u, 0x00c6u, 0x00f4u, 0x00f6u,
        0x00f2u, 0x00fbu, 0x00f9u, 0x00ffu, 0x00d6u, 0x00dcu, 0x00a2u,
        0x00a3u, 0x00a5u, 0x20a7u, 0x0192u, 0x00e1u, 0x00edu, 0x00f3u,
        0x00fau, 0x00f1u, 0x00d1u, 0x00aau, 0x00bau, 0x00bfu, 0x2310u,
        0x00acu, 0x00bdu, 0x00bcu, 0x00a1u, 0x00abu, 0x00bbu, 0x2591u,
        0x2592u, 0x2593u, 0x2502u, 0x2524u, 0x2561u, 0x2562u, 0x2556u,
        0x2555u, 0x2563u, 0x2551u, 0x2557u, 0x255du, 0x255cu, 0x255bu,
        0x2510u, 0x2514u, 0x2534u, 0x252cu, 0x251cu, 0x2500u, 0x253cu,
        0x255eu, 0x255fu, 0x255au, 0x2554u, 0x2569u, 0x2566u, 0x2560u,
        0x2550u, 0x256cu, 0x2567u, 0x2568u, 0x2564u, 0x2565u, 0x2559u,
        0x2558u, 0x2552u, 0x2553u, 0x256bu, 0x256au, 0x2518u, 0x250cu,
        0x2588u, 0x2584u, 0x258cu, 0x2590u, 0x2580u, 0x03b1u, 0x00dfu,
        0x0393u, 0x03c0u, 0x03a3u, 0x03c3u, 0x00b5u, 0x03c4u, 0x03a6u,
        0x0398u, 0x03a9u, 0x03b4u, 0x221eu, 0x03c6u, 0x03b5u, 0x2229u,
        0x2261u, 0x00b1u, 0x2265u, 0x2264u, 0x2320u, 0x2321u, 0x00f7u,
        0x2248u, 0x00b0u, 0x2219u, 0x00b7u, 0x221au, 0x207fu, 0x00b2u,
        0x25a0u, 0x00a0u
    };
    lib_size cell;
    lib_status status;

    if (source == LIB_NULL || destination == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_hardware_adapter_frame_validate_source(source);
    if (status != LIB_STATUS_OK) return status;
    if (source->kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) {
        kvm_types_window_graphics_frame *image;
        status = kvm_base_window_frame_prepare_graphics(destination, source->pixel_width,
            source->pixel_height, source->pixel_width);
        if (status != LIB_STATUS_OK) return status;
        image = destination->data.graphics;
        destination->frame.sequence = (lib_u32)sequence;
        for (cell = 0u; cell < (lib_size)source->pixel_width * source->pixel_height; ++cell)
            image->pixels[cell] = source->palette_rgb[source->pixels[cell]];
        return LIB_STATUS_OK;
    }
    status = kvm_base_window_frame_prepare_text(destination, source->columns, source->rows,
        IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS, LIB_TRUE);
    if (status != LIB_STATUS_OK) return status;
    destination->frame.sequence = (lib_u32)sequence;
    kvm_types_text_frame *text = destination->data.text;
    lib_memory_set(text->cells, 0, text->capacity * sizeof(kvm_types_text_cell));
    text->cursor[0] = (kvm_types_text_cursor_span){0};
    text->cursor[1] = (kvm_types_text_cursor_span){0};
    text->cursor_mode = KVM_TYPES_CURSOR_DISABLED;
    text->cursor_phase = LIB_FALSE;
    /* CRTC cursor coordinates and the supplied bitmap height are distinct. */
    text->font_height = source->text_glyph_height != 0u ?
        source->text_glyph_height : KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT;
    text->cursor_column = source->cursor_x;
    text->cursor_row = source->cursor_y;
    if (source->cursor_top < source->text_cell_height) {
        lib_u32 top = (lib_u32)source->cursor_top *
            text->font_height / source->text_cell_height;
        lib_u32 bottom =
            (((lib_u32)source->cursor_bottom + 1u) * text->font_height +
                source->text_cell_height - 1u) / source->text_cell_height - 1u;
        if (bottom >= text->font_height)
            bottom = text->font_height - 1u;
        if (bottom >= top) text->cursor[0] =
            (kvm_types_text_cursor_span){top, bottom - top + 1u};
        text->cursor_mode = source->cursor_enabled ?
            KVM_TYPES_CURSOR_SOURCE : KVM_TYPES_CURSOR_DISABLED;
        text->cursor_phase = source->cursor_visible;
    }
    const lib_u32 mask = source->text_foreground_mask ? source->text_foreground_mask : 15u;
    for (lib_u32 row = 0u; row < source->rows; ++row) {
        for (lib_u32 column = 0u; column < source->columns; ++column) {
            cell = row * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS + column;
            const lib_u8 attribute = source->attributes[cell];
            const lib_u32 bank = source->text_font_selection && (attribute & 8u) ?
                KVM_TYPES_WINDOW_FONT_GLYPHS : 0u;
            text->cells[cell] = kvm_base_text_glyph(bank + source->characters[cell],
                attribute & (0xf0u | mask));
        }
    }
    for (cell = 0u; cell < 256u; ++cell) {
        lib_u16 character = cell < 32u ? cp437_controls[cell] :
            cell == 127u ? cp437_controls[32u] :
            cell < 128u ? (lib_u16)cell : cp437_extended[cell - 128u];
        text->font->characters.primary[cell] = character;
        text->font->characters.secondary[cell] = character;
    }
    lib_memory_copy(text->text_palette, source->palette_rgb,
        sizeof(text->text_palette));
    if (source->text_glyphs_present) {
        lib_memory_copy(text->font->primary, source->text_glyphs,
            sizeof(text->font->primary));
        lib_memory_copy(text->font->secondary,
            source->secondary_text_glyphs,
            sizeof(text->font->secondary));
    } else {
        lib_memory_set(text->font->primary, 0, sizeof(text->font->primary));
        lib_memory_set(text->font->secondary, 0, sizeof(text->font->secondary));
    }
    return LIB_STATUS_OK;
}
