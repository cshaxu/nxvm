#include "../../lib/types/allocation_interface.h"
#include "kvm/base/console_frame_interface.h"

static void kvm_base_test_check_storage(void)
{
    kvm_base_frame_exchange *exchange;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_text_frame),
        kvm_base_console_frame_retire, &exchange) == LIB_STATUS_OK);
    lib_size start = lib_types_test_memory.allocations;
    const lib_u32 sizes[][2] = {{80,25}, {80,50}, {132,43}, {100,60}, {1,1}};
    const kvm_types_text_frame *displayed = LIB_NULL;
    for (lib_size size = 0; size < sizeof(sizes)/sizeof(sizes[0]); ++size) {
        kvm_types_text_frame *writer = kvm_base_frame_exchange_writer(exchange);
        lib_test_assert(writer->font == LIB_NULL);
        lib_test_assert(kvm_base_console_frame_prepare(writer, sizes[size][0], sizes[size][1],
            sizes[size][0]+2u, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(lib_types_test_memory.bytes == sizeof(kvm_types_text_font) +
            (lib_size)(sizes[size][0]+2u)*sizes[size][1]*sizeof(kvm_types_text_cell));
        lib_size count = lib_types_test_memory.allocations;
        lib_test_assert(kvm_base_console_frame_prepare(writer, sizes[size][0], sizes[size][1],
            sizes[size][0]+2u, LIB_TRUE) == LIB_STATUS_OK && lib_types_test_memory.allocations == count);
        writer->cells[0] = kvm_base_text_glyph(size, 0u);
        lib_test_assert(kvm_base_console_frame_commit(exchange) == LIB_STATUS_OK);
        if (displayed) lib_test_assert(displayed->cells[0] == kvm_base_text_glyph(size - 1u, 0u));
        displayed = kvm_base_frame_exchange_take(exchange, LIB_NULL);
        lib_test_assert(displayed != LIB_NULL);
        kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
        lib_test_assert(lib_types_test_memory.allocations-lib_types_test_memory.releases == 1u);
    }
    lib_test_assert(lib_types_test_memory.allocations == start+5u);
    kvm_types_text_frame *writer = kvm_base_frame_exchange_writer(exchange);
    lib_types_test_memory.fail = LIB_TRUE;
    lib_test_assert(kvm_base_console_frame_prepare(writer, 2, 2, 2, LIB_TRUE) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(kvm_base_console_frame_commit(exchange) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(displayed->cells[0] == kvm_base_text_glyph(4u, 0u));
    lib_types_test_memory.fail = LIB_FALSE;
    lib_test_assert(kvm_base_console_frame_prepare(writer, 2, 2, 2, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(!writer->font && lib_types_test_memory.bytes == 4 * sizeof(kvm_types_text_cell));
    lib_test_assert(kvm_base_console_frame_commit(exchange) == LIB_STATUS_OK);
    kvm_base_frame_exchange_destroy(exchange);
    lib_test_assert(lib_types_test_memory.allocations == lib_types_test_memory.releases);
}
int main(void)
{
    kvm_types_text_frame text = {0};
    lib_test_assert(sizeof(kvm_types_text_cell) == 4u);
    lib_test_assert(kvm_base_console_frame_prepare(&text, 132, 60, 140, LIB_TRUE) == LIB_STATUS_OK);
    /* Console is independent of the bitmap renderer height bound. */
    text.font_height = 33; text.cursor_mode = KVM_TYPES_CURSOR_HOST;
    text.cursor_column = -1; text.cursor_row = 500;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    text.text_columns = 141;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 0u;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 1u;
    text.font->characters.primary[255] = 0xd800u;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.font->characters.primary[255] = 0xd7ffu;
    text.font->characters.secondary[0] = 0xdfffu;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.font->characters.secondary[0] = 0xe000u;
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    kvm_base_console_frame_release(&text);
    kvm_base_test_check_storage();
    return 0;
}
