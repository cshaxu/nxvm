#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
static lib_size kvm_console_test_allocations, kvm_console_test_releases, kvm_console_test_bytes_requested;
static lib_bool kvm_console_test_fail_allocation;
static void *kvm_console_test_allocate_payload(lib_size count, lib_size size)
{
    kvm_console_test_bytes_requested = count * size;
    if (kvm_console_test_fail_allocation) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    lib_test_assert(memory != LIB_NULL);
    ++kvm_console_test_allocations;
    return memory;
}
static void kvm_console_test_release_payload(void *memory)
{
    if (memory) ++kvm_console_test_releases;
    lib_release(memory);
}
#define lib_allocate_zero kvm_console_test_allocate_payload
#define lib_release kvm_console_test_release_payload
#include "kvm/base/console_frame_interface.h"
#undef lib_allocate_zero
#undef lib_release

static void kvm_console_test_check_storage(void)
{
    kvm_base_frame_exchange *exchange;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_text_frame),
        kvm_base_console_frame_retire, &exchange) == LIB_STATUS_OK);
    lib_size start = kvm_console_test_allocations;
    const lib_u32 sizes[][2] = {{80,25}, {80,50}, {132,43}, {100,60}, {1,1}};
    const kvm_types_text_frame *displayed = LIB_NULL;
    for (lib_size size = 0; size < sizeof(sizes)/sizeof(sizes[0]); ++size) {
        kvm_types_text_frame *writer = kvm_base_frame_exchange_writer(exchange);
        lib_test_assert(writer->font == LIB_NULL);
        lib_test_assert(kvm_base_console_frame_prepare(writer, sizes[size][0], sizes[size][1],
            sizes[size][0]+2u, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_console_test_bytes_requested == sizeof(kvm_types_text_font) +
            (lib_size)(sizes[size][0]+2u)*sizes[size][1]*sizeof(kvm_types_text_cell));
        lib_size count = kvm_console_test_allocations;
        lib_test_assert(kvm_base_console_frame_prepare(writer, sizes[size][0], sizes[size][1],
            sizes[size][0]+2u, LIB_TRUE) == LIB_STATUS_OK && kvm_console_test_allocations == count);
        writer->cells[0] = kvm_base_text_glyph(size, 0u);
        lib_test_assert(kvm_base_console_frame_commit(exchange) == LIB_STATUS_OK);
        if (displayed) lib_test_assert(displayed->cells[0] == kvm_base_text_glyph(size - 1u, 0u));
        displayed = kvm_base_frame_exchange_take(exchange, LIB_NULL);
        lib_test_assert(displayed != LIB_NULL);
        kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
        lib_test_assert(kvm_console_test_allocations-kvm_console_test_releases == 1u);
    }
    lib_test_assert(kvm_console_test_allocations == start+5u);
    kvm_types_text_frame *writer = kvm_base_frame_exchange_writer(exchange);
    kvm_console_test_fail_allocation = LIB_TRUE;
    lib_test_assert(kvm_base_console_frame_prepare(writer, 2, 2, 2, LIB_TRUE) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(kvm_base_console_frame_commit(exchange) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(displayed->cells[0] == kvm_base_text_glyph(4u, 0u));
    kvm_console_test_fail_allocation = LIB_FALSE;
    lib_test_assert(kvm_base_console_frame_prepare(writer, 2, 2, 2, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(!writer->font && kvm_console_test_bytes_requested == 4 * sizeof(kvm_types_text_cell));
    lib_test_assert(kvm_base_console_frame_commit(exchange) == LIB_STATUS_OK);
    kvm_base_frame_exchange_destroy(exchange);
    lib_test_assert(kvm_console_test_allocations == kvm_console_test_releases);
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
    kvm_console_test_check_storage();
    return 0;
}
