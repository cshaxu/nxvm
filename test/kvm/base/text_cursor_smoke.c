#include "lib/types/test_interface.h"
#include "kvm/base/frame_interface.h"
#include "kvm/types/event_interface.h"

_Static_assert(_Generic(((kvm_types_text_frame *)0)->cursor_phase, lib_bool: 1, default: 0), "cursor phase boolean");
_Static_assert(_Generic(((kvm_types_input_event *)0)->data.key.pressed, lib_bool: 1, default: 0), "key pressed boolean");
_Static_assert(_Generic(((kvm_types_input_event *)0)->data.mouse.relative, lib_bool: 1, default: 0), "mouse relative boolean");
_Static_assert(sizeof(kvm_types_text_cell) == 4u, "cell size");

static void kvm_base_test_check_symbols(void)
{
    static kvm_types_text_font font;
    kvm_types_text_cell cells[4] = {0};
    kvm_types_text_frame text = { .text_columns = 1u, .text_rows = 1u, .stride = 2u,
        .capacity = 4u, .cells = cells };
    for (lib_u32 symbol = 0; symbol <= 0x10ffffu; ++symbol) {
        cells[0] = kvm_base_text_character(symbol, 0x1ffu, KVM_TYPES_TEXT_NARROW);
        lib_test_assert(kvm_base_text_symbol(cells[0]) == symbol && kvm_base_text_attribute(cells[0]) == 0x1ffu);
        lib_test_assert(kvm_base_text_frame_validate(&text) ==
            (symbol >= 0xd800u && symbol <= 0xdfffu ? LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_OK));
    }
    cells[0] = kvm_base_text_glyph(0u, 0u);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.font = &font;
    for (lib_u32 glyph = 0; glyph < 512u; ++glyph) {
        for (lib_u32 attr = 0; attr < 512u; ++attr) {
            cells[0] = kvm_base_text_glyph(glyph, attr);
            lib_test_assert(cells[0] == ((attr << 21) | (0x110000u + glyph)));
            lib_test_assert(kvm_base_text_symbol(cells[0]) == 0x110000u + glyph);
            lib_test_assert(kvm_base_text_attribute(cells[0]) == attr && kvm_base_text_width(cells[0]) == KVM_TYPES_TEXT_NARROW);
        }
        lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    }
    cells[0] = kvm_base_text_glyph(512u, 0);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 2;
    cells[0] = kvm_base_text_character(KVM_TYPES_TEXT_GLYPH_BASE, 0, KVM_TYPES_TEXT_WIDE);
    cells[1] = kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 1;
    cells[0] = kvm_base_text_character(0x20000u, 0x142u, KVM_TYPES_TEXT_WIDE);
    cells[1] = kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = text.text_rows = 2;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    cells[1] |= 1u;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    cells[1] = 0;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    cells[0] = 0;
    cells[1] = kvm_base_text_character(0x4e00u, 0, KVM_TYPES_TEXT_WIDE);
    cells[2] = kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
}

static void kvm_base_test_check_validation(void)
{
    kvm_types_text_frame text = {0};
    kvm_types_text_cell cells[80u * 50u] = {0};
    lib_test_assert(kvm_base_text_frame_validate(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 1u;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_rows = 1u;
    text.cells = cells;
    text.stride = 80u;
    text.capacity = 80u * 50u;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    for (lib_i32 mode = -1; mode <= 3; ++mode) {
        text.cursor_mode = (kvm_types_cursor_mode)mode;
        lib_test_assert(kvm_base_text_frame_validate(&text) ==
            (mode >= KVM_TYPES_CURSOR_DISABLED && mode <= KVM_TYPES_CURSOR_SOURCE ?
                LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT));
    }
    text.cursor_mode = KVM_TYPES_CURSOR_HOST;
    text.cursor_column = -1;
    text.cursor_row = 500;
    text.text_columns = 80u;
    text.text_rows = 50u;
    kvm_types_text_cell invalid[] = {
        0xd800u, 0x110200u, 0x1fffffu, kvm_base_text_character(0, 0, 3u),
        kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL), kvm_base_text_character(0x4e00u, 0, KVM_TYPES_TEXT_WIDE)
    };
    text.cells[3999] = kvm_base_text_character(0x10ffffu, 0x1ffu, KVM_TYPES_TEXT_NARROW);
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        text.cells[3999] = invalid[i];
        lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
        text.text_rows = 1u;
        lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
        text.text_rows = 50u;
    }
    text.cells[3999] = 0;
    ++text.text_rows;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_rows = 1u;
    ++text.text_columns;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 1u;
    text.text_rows = 2u;
    text.cells[1] = kvm_base_text_glyph(512u, 0u); /* Inactive column, not the next row. */
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    cells[80] = text.cells[1];
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
}

int main(void)
{
    kvm_types_text_frame text = {0};
    kvm_base_test_check_validation();
    kvm_base_test_check_symbols();
    lib_u32 height;
    kvm_types_text_cursor_span spans[2];
    text = (kvm_types_text_frame){.text_columns = 80u, .text_rows = 25u,
        .cursor_mode = KVM_TYPES_CURSOR_SOURCE, .cursor = {{14u, 18u}, {0u, 0u}}};
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    lib_test_assert(height == 16u && spans[0].start == 14u && spans[0].height == 2u);
    text.cursor_phase = LIB_FALSE;
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    text.font_height = 32u;
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    lib_test_assert(height == 32u && spans[0].start == 14u && spans[0].height == 18u);
    text.font_height = 14u;
    lib_test_assert(!kvm_base_text_cursor_shape(&text, &height, spans));
    text.cursor[0] = (kvm_types_text_cursor_span){0u, LIB_UINT32_MAX};
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    lib_test_assert(spans[0].start == 0u && spans[0].height == 14u);
    text.font_height = 512u;
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    lib_test_assert(spans[0].start == 0u && spans[0].height == 512u);
    text.font_height = 16u;
    text.cursor[0] = (kvm_types_text_cursor_span){12u, 4u};
    text.cursor[1] = (kvm_types_text_cursor_span){0u, 2u};
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 2u);
    lib_test_assert(spans[0].start == 0u && spans[0].height == 2u && spans[1].start == 12u && spans[1].height == 4u);
    text.cursor[1] = (kvm_types_text_cursor_span){10u, 4u};
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    lib_test_assert(spans[0].start == 10u && spans[0].height == 6u);
    text.cursor[1] = (kvm_types_text_cursor_span){10u, 2u};
    lib_test_assert(kvm_base_text_cursor_shape(&text, &height, spans) == 1u);
    text.cursor[0].height = text.cursor[1].height = 0u;
    lib_test_assert(!kvm_base_text_cursor_shape(&text, &height, spans));
    text.cursor[0].height = 1u;
    text.cursor_row = 25;
    lib_test_assert(!kvm_base_text_cursor_shape(&text, &height, spans));
    text.cursor_row = 0;
    text.cursor_mode = KVM_TYPES_CURSOR_DISABLED;
    lib_test_assert(!kvm_base_text_cursor_shape(&text, &height, spans));
    lib_test_assert(KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT == 16u);
    return 0;
}
