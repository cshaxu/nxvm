#include "lib/types/test_interface.h"
#include "lib/types/memory_interface.h"
static lib_size allocations, releases, bytes_requested;
static lib_bool fail_allocation;
static void *allocate_payload(lib_size count, lib_size size)
{
    bytes_requested = count * size;
    if (fail_allocation) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    lib_test_assert(memory != LIB_NULL);
    ++allocations;
    return memory;
}
static void release_payload(void *memory)
{
    if (memory) ++releases;
    lib_release(memory);
}
#define lib_allocate_zero allocate_payload
#define lib_release release_payload
#include "kvm/base/console_frame_interface.h"
#undef lib_allocate_zero
#undef lib_release

static void check_storage(void)
{
    kvm_frame_exchange *exchange;
    lib_test_assert(kvm_frame_exchange_create(sizeof(kvm_text_frame),
        kvm_console_frame_retire, &exchange) == LIB_STATUS_OK);
    lib_size start = allocations;
    const lib_u32 sizes[][2] = {{80,25}, {80,50}, {132,43}, {100,60}, {1,1}};
    const kvm_text_frame *displayed = LIB_NULL;
    for (lib_size size = 0; size < sizeof(sizes)/sizeof(sizes[0]); ++size) {
        kvm_text_frame *writer = kvm_frame_exchange_writer(exchange);
        lib_test_assert(writer->font == LIB_NULL);
        lib_test_assert(kvm_console_frame_prepare(writer, sizes[size][0], sizes[size][1],
            sizes[size][0]+2u, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(bytes_requested == sizeof(kvm_text_font) +
            (lib_size)(sizes[size][0]+2u)*sizes[size][1]*sizeof(kvm_text_cell));
        lib_size count = allocations;
        lib_test_assert(kvm_console_frame_prepare(writer, sizes[size][0], sizes[size][1],
            sizes[size][0]+2u, LIB_TRUE) == LIB_STATUS_OK && allocations == count);
        writer->cells[0] = kvm_text_glyph(size, 0u);
        lib_test_assert(kvm_console_frame_commit(exchange) == LIB_STATUS_OK);
        if (displayed) lib_test_assert(displayed->cells[0] == kvm_text_glyph(size - 1u, 0u));
        displayed = kvm_frame_exchange_take(exchange, LIB_NULL);
        lib_test_assert(displayed != LIB_NULL);
        kvm_frame_exchange_finish(exchange, LIB_TRUE);
        lib_test_assert(allocations-releases == 1u);
    }
    lib_test_assert(allocations == start+5u);
    kvm_text_frame *writer = kvm_frame_exchange_writer(exchange);
    fail_allocation = LIB_TRUE;
    lib_test_assert(kvm_console_frame_prepare(writer, 2, 2, 2, LIB_TRUE) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(kvm_console_frame_commit(exchange) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(displayed->cells[0] == kvm_text_glyph(4u, 0u));
    fail_allocation = LIB_FALSE;
    lib_test_assert(kvm_console_frame_prepare(writer, 2, 2, 2, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(!writer->font && bytes_requested == 4 * sizeof(kvm_text_cell));
    lib_test_assert(kvm_console_frame_commit(exchange) == LIB_STATUS_OK);
    kvm_frame_exchange_destroy(exchange);
    lib_test_assert(allocations == releases);
}
int main(void)
{
    kvm_text_frame text = {0};
    lib_test_assert(sizeof(kvm_text_cell) == 4u);
    lib_test_assert(kvm_console_frame_prepare(&text, 132, 60, 140, LIB_TRUE) == LIB_STATUS_OK);
    /* Console is independent of the bitmap renderer height bound. */
    text.font_height = 33; text.cursor_mode = KVM_CURSOR_HOST;
    text.cursor_column = -1; text.cursor_row = 500;
    lib_test_assert(kvm_text_frame_validate(&text) == LIB_STATUS_OK);
    text.text_columns = 141;
    lib_test_assert(kvm_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 0u;
    lib_test_assert(kvm_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.text_columns = 1u;
    text.font->characters.primary[255] = 0xd800u;
    lib_test_assert(kvm_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.font->characters.primary[255] = 0xd7ffu;
    text.font->characters.secondary[0] = 0xdfffu;
    lib_test_assert(kvm_text_frame_validate(&text) == LIB_STATUS_INVALID_ARGUMENT);
    text.font->characters.secondary[0] = 0xe000u;
    lib_test_assert(kvm_text_frame_validate(&text) == LIB_STATUS_OK);
    kvm_console_frame_release(&text);
    check_storage();
    return 0;
}
