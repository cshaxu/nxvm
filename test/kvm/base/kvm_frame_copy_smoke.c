#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/frame_exchange_interface.h"
#include "kvm/base/console_frame_interface.h"
#include "lib/base/sync_interface.h"

static lib_size kvm_base_test_allocations, kvm_base_test_releases, kvm_base_test_last_bytes, kvm_base_test_live;
static const void *kvm_base_test_held_payload[2];
static lib_bool kvm_base_test_fail_allocation;
static void *kvm_base_test_allocate_payload(lib_size count, lib_size bytes)
{
    kvm_base_test_last_bytes = count * bytes;
    if (kvm_base_test_fail_allocation) return LIB_NULL;
    void *result = lib_allocate_zero(count, bytes);
    lib_test_assert(result != LIB_NULL);
    ++kvm_base_test_allocations; ++kvm_base_test_live;
    return result;
}
static void kvm_base_test_release_payload(void *pointer)
{
    if (pointer != LIB_NULL) {
        lib_test_assert(pointer != kvm_base_test_held_payload[0] && pointer != kvm_base_test_held_payload[1]);
        ++kvm_base_test_releases; --kvm_base_test_live;
    }
    lib_release(pointer);
}
/* Observe real frame allocations, not a test-only production API. Exchange
 * metadata remains separately allocated by its normal implementation. */
#define lib_allocate_zero kvm_base_test_allocate_payload
#define lib_release kvm_base_test_release_payload
#include "kvm/base/window_frame_interface.h"
#undef lib_allocate_zero
#undef lib_release

static void kvm_base_test_reject_text(void)
{
    kvm_base_frame_exchange *frames;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_text_frame),
        kvm_base_console_frame_retire, &frames) == LIB_STATUS_OK);
    kvm_types_text_frame *rejected = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_console_frame_prepare(rejected, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    rejected->text_columns=81; rejected->text_rows=25;
    lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    rejected->text_columns=80; rejected->text_rows=51;
    lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    rejected->text_rows=25; rejected->font->characters.secondary[255]=0xd800;
    lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    rejected->font->characters.secondary[255]=0;
    rejected->font->characters.primary[255]=0xdfff;
    lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    rejected->font->characters.primary[255]=0;
    const kvm_types_text_cell invalid[] = {
        0xd800u, KVM_TYPES_TEXT_GLYPH_BASE + 512u, LIB_UINT32_MAX,
        kvm_base_text_character('A', 0u, KVM_TYPES_TEXT_WIDE),
        kvm_base_text_character(0u, 0u, KVM_TYPES_TEXT_TAIL)
    };
    for (lib_size index = 0; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
        rejected->cells[1999] = invalid[index];
        lib_test_assert(kvm_base_console_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    }
    lib_test_assert(kvm_base_frame_exchange_take(frames, LIB_NULL) == LIB_NULL);
    kvm_base_frame_exchange_destroy(frames);
}

static void kvm_base_test_check_copy(void)
{
    kvm_types_window_frame_storage source = {0}, copy = {0};
    lib_test_assert(kvm_base_window_frame_validate(LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
    const lib_u32 sizes[][2] = {{80,25}, {80,50}, {132,43}, {100,60}, {193,77}, {80,97}};
    for (lib_size i = 0u; i < sizeof(sizes)/sizeof(sizes[0]); ++i) {
        lib_u32 columns = sizes[i][0], rows = sizes[i][1], stride = columns + 3u;
        lib_test_assert(kvm_base_window_frame_prepare_text(&source, columns, rows, stride, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_test_last_bytes == sizeof(kvm_types_text_frame) + sizeof(kvm_types_text_font) + (lib_size)stride * rows * sizeof(kvm_types_text_cell));
        source.frame.sequence = (lib_u32)i + 1u;
        source.data.text->cells[(rows - 1u) * stride + columns - 1u] =
            kvm_base_text_glyph(321u, 0x143u);
        source.data.text->font->secondary[65 * KVM_TYPES_WINDOW_FONT_HEIGHT] = 0xa5;
        source.data.text->cursor[1] = (kvm_types_text_cursor_span){12, 2};
        lib_test_assert(kvm_base_window_frame_copy(&copy, &source.frame));
        lib_test_assert(copy.frame.sequence == source.frame.sequence &&
            copy.data.text != source.data.text && copy.data.text->cells != source.data.text->cells &&
            copy.data.text->font != source.data.text->font);
        lib_test_assert(lib_memory_compare(copy.data.text->cells, source.data.text->cells,
            (lib_size)stride * rows * sizeof(kvm_types_text_cell)) == 0);
        lib_test_assert(copy.data.text->font->secondary[65 * KVM_TYPES_WINDOW_FONT_HEIGHT] == 0xa5 &&
            copy.data.text->cursor[1].height == 2);
        lib_size before = kvm_base_test_allocations;
        lib_test_assert(kvm_base_window_frame_prepare_text(&source, columns, rows, stride, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_window_frame_copy(&copy, &source.frame) && kvm_base_test_allocations == before);
        source.data.text->capacity--;
        lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
        source.data.text->capacity++;
        source.data.text->font_height = KVM_TYPES_WINDOW_FONT_HEIGHT + 1u;
        lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_UNSUPPORTED);
        source.data.text->font_height = 0;
    }
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&source, 3, 5, 7) == LIB_STATUS_OK);
    source.data.graphics->height++;
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
    source.data.graphics->height--;
    source.data.graphics->stride = 2;
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
    source.data.graphics->stride = 7;
    source.frame.text = (const kvm_types_text_frame *)source.data.graphics;
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
    source.frame.text = LIB_NULL;
    --source.data.graphics->capacity;
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
    ++source.data.graphics->capacity;
    lib_test_assert(kvm_base_test_last_bytes == sizeof(kvm_types_window_graphics_frame) + 35 * sizeof(lib_u32));
    for (lib_size i = 0; i < 35; ++i) source.data.graphics->pixels[i] = (lib_u32)i;
    lib_test_assert(kvm_base_window_frame_copy(&copy, &source.frame));
    lib_test_assert(copy.data.graphics->pixels != source.data.graphics->pixels &&
        lib_memory_compare(copy.data.graphics->pixels, source.data.graphics->pixels, 35*sizeof(lib_u32)) == 0);
    lib_test_assert(kvm_base_window_frame_copy(&source, &source.frame));
    /* Only columns 0..2 of the seven-pixel stride are visible. */
    source.data.graphics->pixels[3] = 0xff000000u;
    for (lib_size i = 0; i <= 30; i += 15) {
        source.data.graphics->pixels[i] |= 0x01000000u;
        lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_INVALID_ARGUMENT);
        source.data.graphics->pixels[i] = (lib_u32)i;
    }
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_OK);
    source.data.graphics->pixels[0] = 0xff000000u;
    lib_test_assert(!kvm_base_window_frame_copy(&copy, &source.frame));
    lib_test_assert(copy.data.graphics->pixels[0] == 0);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&source, 0, 1, 1) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&source, 5, 1, 4) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&source, LIB_UINT32_MAX,
        LIB_UINT32_MAX, LIB_UINT32_MAX) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_window_frame_prepare_text(&source, LIB_UINT32_MAX,
        LIB_UINT32_MAX, LIB_UINT32_MAX, LIB_TRUE) == LIB_STATUS_INVALID_ARGUMENT);
    /* Last visible pixel of a padded frame, with an empty destination. */
    kvm_types_window_frame_storage rejected = {0};
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&source, 64, 32, 65) == LIB_STATUS_OK);
    source.data.graphics->pixels[31u * 65u + 63u] = 0xff123456u;
    lib_test_assert(!kvm_base_window_frame_copy(&rejected, &source.frame));
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&source, 1600, 350, 1600) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_window_frame_validate(&source.frame) == LIB_STATUS_OK);
    kvm_base_window_frame_release(&source);
    kvm_base_window_frame_release(&copy);
}

static void kvm_base_test_replace_frames(void *opaque, const lib_base_sync_task *task)
{
    kvm_base_frame_exchange *frames = opaque;
    (void)task;
    for (lib_u32 i = 0; i < 20; ++i) {
        kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
        if (i % 2u == 0u) {
            lib_test_assert(kvm_base_window_frame_prepare_text(writer, 80+i,25,100, LIB_TRUE) == LIB_STATUS_OK);
        } else {
            lib_test_assert(kvm_base_window_frame_prepare_graphics(writer, 31+i,17,64) == LIB_STATUS_OK);
            writer->data.graphics->pixels[0] = i;
        }
        lib_test_assert(kvm_base_window_frame_commit(frames) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_test_live <= 4u);
    }
}

static void kvm_base_test_check_exchange(void)
{
    kvm_base_frame_exchange *frames = LIB_NULL;
    lib_size before = kvm_base_test_allocations;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &frames) == LIB_STATUS_OK && kvm_base_test_allocations == before);
    kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(writer->frame.text == LIB_NULL && writer->frame.graphics == LIB_NULL);
    lib_test_assert(kvm_base_window_frame_prepare_text(writer, 80,25,80, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_allocations == before + 1);
    writer->data.text->cells[0] = kvm_base_text_glyph('A', 0u);
    lib_test_assert(kvm_base_window_frame_commit(frames) == LIB_STATUS_OK);
    const kvm_types_window_frame *old = kvm_base_frame_exchange_take(frames, LIB_NULL);
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(kvm_base_window_frame_prepare_text(writer, 80,25,80, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_window_frame_commit(frames) == LIB_STATUS_OK);
    const void *previous;
    const kvm_types_window_frame *processing = kvm_base_frame_exchange_take(frames, &previous);
    lib_test_assert(previous == old && processing != old);
    lib_base_sync_task *producer;
    kvm_base_test_held_payload[0] = old->text; kvm_base_test_held_payload[1] = processing->text;
    lib_test_assert(lib_base_sync_task_create(kvm_base_test_replace_frames, frames, &producer) == LIB_STATUS_OK);
    /* The consumer owns both old payloads throughout concurrent replacement.
     * Only the producer mutates allocation counters until join establishes
     * quiescence; no sleep or unsynchronized counter observation is needed. */
    lib_test_assert(old->text->cells[0] == kvm_base_text_glyph('A', 0u) && processing->text);
    lib_test_assert(lib_base_sync_task_destroy(producer) == LIB_STATUS_OK);
    lib_test_assert(old->text->cells[0] == kvm_base_text_glyph('A', 0u) && processing->text);
    kvm_base_test_held_payload[0] = kvm_base_test_held_payload[1] = LIB_NULL;
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    lib_test_assert(kvm_base_test_live == 2); /* Old text freed; mismatched writer is empty. */
    const kvm_types_window_frame *latest = kvm_base_frame_exchange_take(frames, &previous);
    lib_test_assert(latest->graphics->pixels[0] == 19 && previous == processing);
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    lib_test_assert(kvm_base_test_live == 1); /* Only the newest graphics payload remains. */
    kvm_base_frame_exchange_redraw(frames);
    lib_test_assert(kvm_base_frame_exchange_take(frames, LIB_NULL) == latest);
    kvm_base_test_held_payload[0] = latest->graphics;
    lib_test_assert(lib_base_sync_task_create(kvm_base_test_replace_frames, frames, &producer) == LIB_STATUS_OK);
    lib_test_assert(latest->graphics->pixels[0] == 19);
    lib_test_assert(lib_base_sync_task_destroy(producer) == LIB_STATUS_OK);
    lib_test_assert(latest->graphics->pixels[0] == 19);
    kvm_base_test_held_payload[0] = LIB_NULL;
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    latest = kvm_base_frame_exchange_take(frames, LIB_NULL);
    lib_test_assert(latest != LIB_NULL && latest->graphics->pixels[0] == 19);
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    writer = kvm_base_frame_exchange_writer(frames);
    lib_test_assert(kvm_base_window_frame_prepare_graphics(writer, 3, 5, 7) == LIB_STATUS_OK);
    kvm_base_test_fail_allocation = LIB_TRUE;
    lib_test_assert(kvm_base_window_frame_prepare_text(writer,132,43,132, LIB_TRUE) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(writer->frame.text == LIB_NULL && writer->frame.graphics == LIB_NULL);
    lib_test_assert(kvm_base_window_frame_commit(frames) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(latest->graphics->pixels[0] == 19);
    kvm_base_test_fail_allocation = LIB_FALSE;
    lib_test_assert(kvm_base_window_frame_prepare_text(writer,132,43,132, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_window_frame_commit(frames) == LIB_STATUS_OK);
    for (lib_u32 i = 0; i < 100; ++i) {
        writer = kvm_base_frame_exchange_writer(frames);
        lib_test_assert(kvm_base_window_frame_prepare_text(writer,100+i%2,60,101, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_window_frame_commit(frames) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_frame_exchange_take(frames, LIB_NULL) != LIB_NULL);
        kvm_base_frame_exchange_finish(frames, LIB_TRUE);
        lib_test_assert(kvm_base_test_live <= 2);
    }
    kvm_base_frame_exchange_destroy(frames);
}

int main(void)
{
    kvm_base_test_reject_text();
    kvm_base_test_check_copy();
    lib_test_assert(kvm_base_test_live == 0 && kvm_base_test_allocations == kvm_base_test_releases);
    kvm_base_test_check_exchange();
    lib_test_assert(kvm_base_test_live == 0 && kvm_base_test_allocations == kvm_base_test_releases);
    return 0;
}
