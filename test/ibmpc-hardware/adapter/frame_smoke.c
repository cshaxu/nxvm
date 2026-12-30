#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/adapter/frame_interface.h"
#include "capture_interface.h"

lib_i32 main(void)
{
    ibmpc_hardware_chips_video_snapshot source = {0};
    static kvm_types_window_frame_storage destination;
    static ibmpc_hardware_test_adapter_guest_display_frame captured;
    static lib_u8 before[sizeof(kvm_types_window_frame_storage)];
    const lib_size normalized_last = 255u * IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_ROWS + 15u;

    source.kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    source.cursor_enabled = LIB_TRUE;
    source.columns = 80u;
    source.rows = 25u;
    source.text_cell_height = 8u;
    source.cursor_top = 6u;
    source.cursor_bottom = 7u;
    source.characters[0u] = 'A';
    source.attributes[0u] = 0x1eu;
    source.characters[1999u] = 'Z';
    source.attributes[1999u] = 0x4fu;
    source.palette_rgb[14u] = 0x00ffff00u;
    source.text_glyphs_present = LIB_TRUE;
    source.text_glyphs[normalized_last] = 0x5au;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 7u, &destination) != LIB_STATUS_OK ||
        destination.frame.sequence != 7u ||
        destination.frame.graphics ||
        destination.data.text->cells[0u] != kvm_base_text_glyph('A', 0x1eu) ||
        destination.data.text->cells[1999u] != kvm_base_text_glyph('Z', 0x4fu) ||
        destination.data.text->text_palette[14u] != 0x00ffff00u ||
        destination.data.text->font_height != 16u ||
        destination.data.text->cursor[0].start != 12u ||
        destination.data.text->cursor[0].height != 4u ||
        destination.data.text->font->characters.primary[0u] != 0x0020u ||
        destination.data.text->font->characters.primary[219u] != 0x2588u ||
        destination.data.text->font->primary[normalized_last] != 0x5au) return 1;

    source.rows = 43u;
    source.characters[3439u] = 'G';
    source.attributes[3439u] = 0x18u;
    source.text_font_selection = LIB_TRUE;
    source.text_foreground_mask = 7u;
    source.secondary_text_glyphs[normalized_last] = 0xa6u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_OK ||
        destination.data.text->text_rows != 43u ||
        destination.data.text->cells[3439u] != kvm_base_text_glyph(KVM_TYPES_WINDOW_FONT_GLYPHS + 'G', 0x10u) ||
        destination.data.text->font->primary[normalized_last] != 0x5au ||
        destination.data.text->font->secondary[normalized_last] != 0xa6u) return 1;
    source.text_font_selection = LIB_FALSE;
    source.text_foreground_mask = 15u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_OK ||
        destination.data.text->cells[3439u] != kvm_base_text_glyph('G', 0x18u)) return 1;
    source.attributes[3439u] = 0x98u;
    source.text_foreground_mask = 7u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_OK ||
        destination.data.text->cells[3439u] != kvm_base_text_glyph('G', 0x90u)) return 1;
    source.text_foreground_mask = 0u;
    lib_memory_copy(before, &destination, sizeof(destination));
    source.text_foreground_mask = 8u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_INVALID_ARGUMENT ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;
    source.text_foreground_mask = 0u;

    {
        static const lib_u8 heights[] = {8u, 14u, 16u, 24u, 32u};
        const lib_size last = IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_BYTES - 1u;
        source.text_cell_height = 32u;
        source.cursor_top = 30u;
        source.cursor_bottom = 31u;
        source.text_glyphs[last] = 0x80u;
        source.secondary_text_glyphs[last] = 0x40u;
        for (lib_size index = 0u; index < sizeof(heights); ++index) {
            source.text_glyph_height = heights[index];
            if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_OK ||
                destination.data.text->font_height != heights[index] ||
                destination.data.text->font->primary[last] != 0x80u ||
                destination.data.text->font->secondary[last] != 0x40u ||
                destination.data.text->cursor[0].start + destination.data.text->cursor[0].height != heights[index])
                return 1;
        }
        lib_memory_copy(before, &destination, sizeof(destination));
        source.text_glyph_height = 33u;
        if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_UNSUPPORTED ||
            lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;
        source.text_glyph_height = 0u;
        source.text_cell_height = 8u;
        source.cursor_top = 6u;
        source.cursor_bottom = 7u;
    }

    source.columns = 40u;
    source.rows = 2u;
    source.characters[40u] = 'X';
    source.attributes[40u] = 0xffu;
    source.characters[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] = 'B';
    source.attributes[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] = 0x1eu;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_OK ||
        destination.data.text->cells[40u] != 0u ||
        destination.data.text->cells[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != kvm_base_text_glyph('B', 0x1eu)) return 1;

    source.kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4;
    source.pixel_width = 320u;
    source.pixel_height = 200u;
    source.pixels[63999u] = 3u;
    source.palette_rgb[3u] = 0x00ff0000u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 8u, &destination) != LIB_STATUS_OK ||
        !destination.frame.graphics || destination.data.graphics->width != 320u ||
        destination.data.graphics->height != 200u ||
        destination.data.graphics->pixels[63999u] != 0x00ff0000u) return 1;
    lib_memory_copy(before, &destination, sizeof(destination));
    source.pixel_width = LIB_UINT16_MAX;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_UNSUPPORTED ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;
    source.pixel_width = 0u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_INVALID_ARGUMENT ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;

    source.kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16;
    source.pixel_width = 640u;
    source.pixel_height = 480u;
    source.pixels[0] = 15u;
    source.pixels[640u * 480u - 1u] = 3u;
    source.palette_rgb[15u] = 0x00ffffffu;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_OK ||
        !destination.frame.graphics || destination.data.graphics->width != 640u ||
        destination.data.graphics->height != 480u ||
        destination.data.graphics->pixels[0] != 0x00ffffffu) return 1;

    if (ibmpc_hardware_test_adapter_capture_graphics(destination.data.graphics, LIB_NULL, &captured) !=
            LIB_STATUS_OK ||
        captured.palette_rgb[captured.pixels[640u * 480u - 1u]] != 0x00ff0000u) return 1;

    source.kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS;
    source.columns = 0u;
    source.rows = 0u;
    source.text_cell_height = 0u;
    source.pixel_width = 720u;
    source.pixel_height = 512u;
    source.pixels[0] = 16u;
    source.palette_rgb[0] = 0xffffffu;
    source.palette_rgb[16] = 0u;
    source.pixels[720u * 512u - 1u] = 3u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_OK ||
        kvm_base_window_frame_validate(&destination.frame) != LIB_STATUS_OK ||
        !destination.frame.graphics || destination.data.graphics->width != 720u ||
        destination.data.graphics->height != 512u || destination.data.graphics->stride != 720u ||
        destination.data.graphics->pixels[0] != 0u ||
        destination.data.graphics->pixels[1] != 0xffffffu ||
        destination.data.graphics->pixels[720u * 512u - 1u] != 0x00ff0000u) return 1;
    if (ibmpc_hardware_test_adapter_capture_graphics(destination.data.graphics, LIB_NULL, &captured) !=
            LIB_STATUS_OK ||
        captured.palette_rgb[captured.pixels[IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY - 1u]] != 0x00ff0000u ||
        captured.pixel_height != 512u) return 1;
    captured.pixels[IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY - 1u] = 0u;
    if (ibmpc_hardware_test_adapter_capture_graphics(destination.data.graphics, &source, &captured) !=
            LIB_STATUS_OK ||
        captured.pixels[IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY - 1u] != 3u) return 1;
    lib_memory_copy(before, &destination, sizeof(destination));
    source.pixel_height = 513u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 10u, &destination) != LIB_STATUS_UNSUPPORTED ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;

    source = (ibmpc_hardware_chips_video_snapshot){0};
    source.kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    source.rows = 25u;
    source.text_cell_height = 8u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_INVALID_ARGUMENT ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;
    source.columns = 80u;
    source.rows = (lib_u16)(IBMPC_HARDWARE_CHIPS_VIDEO_MAX_ROWS + 1u);
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_UNSUPPORTED ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;
    source.rows = 25u;
    source.kind = (ibmpc_hardware_chips_video_kind)99;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 9u, &destination) != LIB_STATUS_UNSUPPORTED ||
        lib_memory_compare(before, &destination, sizeof(destination)) != 0) return 1;

    source.kind = IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    source.cursor_visible = LIB_TRUE;
    source.cursor_enabled = LIB_TRUE;
    source.cursor_top = 8u;
    source.cursor_bottom = 8u;
    if (ibmpc_hardware_adapter_frame_from_display(&source, 10u, &destination) != LIB_STATUS_OK ||
        destination.data.text->cursor_mode || destination.data.text->cursor_phase)
        return 1;
    source.cursor_top = 6u;
    source.cursor_bottom = 7u;
    source.cursor_x = 3u;
    source.cursor_y = 4u;
    for (lib_u32 phase = 0u; phase < 2u; ++phase) {
        source.cursor_visible = (lib_bool)phase;
        if (ibmpc_hardware_adapter_frame_from_display(&source, 11u + phase, &destination) != LIB_STATUS_OK ||
            destination.data.text->cursor_mode != KVM_TYPES_CURSOR_SOURCE ||
            destination.data.text->cursor_phase != phase ||
            destination.data.text->cursor_column != 3 ||
            destination.data.text->cursor_row != 4) return 1;
    }
    return 0;
}
