#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/publisher_interface.h"

static kvm_publisher publisher;
static kvm_window_frame_storage candidate, captured;
static lib_bool candidate_ready;
static kvm_console_character_map candidate_map;
static kvm_console_text_frame *produced_console;
static lib_u32 status_calls;
static lib_status produce_status(void *context, kvm_console_text_frame *console)
{
    lib_test_assert(context == &status_calls &&
        console == kvm_frame_exchange_writer(publisher.console_frames));
    lib_test_assert(kvm_console_frame_prepare(console, 80u,25u,80u) == LIB_STATUS_OK);
    ++status_calls;
    console->base.cells[0].glyph_index = 'S';
    produced_console = console;
    return LIB_STATUS_OK;
}
static lib_status copied_frame(void *context, kvm_window_frame_storage *out,
    kvm_console_text_frame *console, lib_bool *produced)
{
    lib_test_assert(context == &candidate);
    lib_test_assert(console == kvm_frame_exchange_writer(publisher.console_frames));
    produced_console = console;
    *produced = candidate_ready;
    if (!*produced) return LIB_STATUS_OK;
    lib_status status = kvm_window_frame_validate(&candidate.frame);
    if (status != LIB_STATUS_OK) return status;
    lib_test_assert(kvm_window_frame_copy(out, &candidate.frame));
    if (!out->frame.graphics) {
        lib_test_assert(kvm_console_frame_prepare(console, candidate.data.text->base.text_columns,
            candidate.data.text->base.text_rows, candidate.data.text->base.stride) == LIB_STATUS_OK);
        kvm_text_cell *cells = console->base.cells;
        lib_size capacity = console->base.capacity;
        console->base = candidate.data.text->base;
        console->base.cells = cells; console->base.capacity = capacity;
        lib_memory_copy(cells, candidate.data.text->base.cells, capacity * sizeof(*cells));
        *console->characters = candidate_map;
    }
    return LIB_STATUS_OK;
}

static lib_status publish(kvm_frame_output output, lib_u32 generation)
{
    const kvm_window_frame *frame;
    lib_status status = output.capture(output.context, generation, copied_frame, &candidate, &frame);
    if (status == LIB_STATUS_OK && candidate_ready) {
        lib_u32 sequence;
        lib_bool graphics;
        lib_test_assert(kvm_publisher_read_presentation(&publisher, generation, &sequence, &graphics));
        lib_test_assert(frame && frame->sequence == sequence && graphics == (frame->graphics != LIB_NULL));
    } else lib_test_assert(frame == LIB_NULL);
    return status;
}

int main(void)
{
    lib_u32 generation = 0u, sequence = 77u;
    lib_bool graphics = LIB_TRUE;
    lib_test_assert(kvm_publisher_initialize(&publisher) == LIB_STATUS_OK);
    kvm_frame_output output = kvm_publisher_output(&publisher);
    kvm_publisher_set_console_status_source(&publisher, produce_status, &status_calls, LIB_TRUE);
    lib_test_assert(!kvm_publisher_read_presentation(&publisher, 0u, &sequence, &graphics));
    lib_test_assert(sequence == 77u && graphics);
    output.invalidate(output.context);
    ++generation;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK); /* Not ready. */
    lib_test_assert(publisher.published_frame_sequence == 0);
    candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_window_frame_prepare_graphics(&candidate, 4u, 4u, 4u) == LIB_STATUS_OK);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK); /* First complete frame. */
    candidate.data.graphics->pixels[0] = 1;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK); /* A, not consumed. */
    candidate.data.graphics->pixels[15] = 2;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK); /* B retains A. */
    lib_test_assert(status_calls == 1u);
    lib_test_assert(kvm_publisher_copy_published_frame(&publisher,
        generation, &captured));
    lib_test_assert(captured.frame.sequence == 3 && captured.data.graphics->pixels[0] == 1 &&
        captured.data.graphics->pixels[15] == 2);
    candidate_ready = LIB_FALSE; /* Driver reports no subsequent display change. */
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == 3);
    kvm_window_frame_release(&candidate);
    candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_window_frame_prepare_text(&candidate, 80u, 50u, 80u) == LIB_STATUS_OK);
    candidate.data.text->base.text_columns = candidate.data.text->base.text_rows = 1;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK); /* Produced, even if identical. */
    lib_test_assert(publisher.published_frame_sequence == 5);
    candidate.data.text->base.cursor_column = 1;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == 6);
    for (lib_u32 field = 0; field < 5; ++field) {
        if (field == 0) candidate.data.text->base.cells[0].foreground = 1;
        if (field == 1) candidate.data.text->base.cells[0].background = 2;
        if (field == 2) candidate.data.text->base.cells[0].glyph_bank = 1;
        if (field == 3) candidate.data.text->base.text_palette[1] = 0x123456;
        if (field == 4) candidate.data.text->base.cells[0].glyph_index = 'X';
        lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
        lib_test_assert(publisher.published_frame_sequence == 7 + 2 * field);
        lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
        lib_test_assert(publisher.published_frame_sequence == 8 + 2 * field);
    }
    candidate.data.text->base.text_columns = 80;
    candidate.data.text->base.text_rows = 50;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    candidate.data.text->base.cells[3999].glyph_index = 'Z';
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_publisher_copy_published_frame(&publisher,
        generation, &captured));
    lib_test_assert(captured.frame.sequence == 18 &&
        captured.data.text->base.cells[3999].glyph_index == 'Z');
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == 19);
    publisher.published_frame_sequence = LIB_UINT32_MAX - 1u;
    candidate.data.text->base.cells[0].glyph_index = 'Y';
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == LIB_UINT32_MAX);
    /* Restart invalidates publication, never the immutable input held by a
     * consumer. The old generation must not become visible to new observers. */
    const kvm_window_frame *held = kvm_frame_exchange_take(publisher.frames, LIB_NULL);
    lib_test_assert(held != LIB_NULL && held->sequence == LIB_UINT32_MAX);
    output.invalidate(output.context);
    lib_test_assert(!kvm_publisher_read_presentation(&publisher, generation, &sequence, &graphics));
    lib_test_assert(!kvm_publisher_read_presentation(&publisher, 0u, &sequence, &graphics));
    lib_test_assert(sequence == 77u && graphics);
    ++generation;
    lib_test_assert(held->text != LIB_NULL && held->sequence == LIB_UINT32_MAX);
    kvm_frame_exchange_finish(publisher.frames, LIB_FALSE);
    lib_test_assert(kvm_frame_exchange_take(publisher.frames, LIB_NULL) == LIB_NULL);
    lib_test_assert(!kvm_publisher_copy_published_frame(&publisher, 0u, &captured));
    lib_test_assert(!kvm_publisher_copy_published_frame(&publisher,
        generation, &captured));
    lib_test_assert(captured.frame.sequence == 18u &&
        captured.data.text->base.cells[3999].glyph_index == 'Z');
    candidate_ready = LIB_FALSE;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == LIB_UINT32_MAX);
    candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_window_frame_prepare_text(&candidate, 80u, 50u, 80u) == LIB_STATUS_OK);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_publisher_copy_published_frame(&publisher,
        generation, &captured));
    lib_test_assert(captured.frame.sequence == 1u); /* Restart retains the counter; wrap skips zero. */
    const kvm_console_text_frame *console = kvm_frame_exchange_take(publisher.console_frames, LIB_NULL);
    lib_test_assert(console == produced_console);
    lib_test_assert(kvm_publisher_read_presentation(&publisher,
        generation, &sequence, &graphics));
    lib_test_assert(sequence == 1u && !graphics &&
        console->base.cells[3999].glyph_index == 'Z');
    lib_test_assert(!kvm_publisher_read_presentation(&publisher, 0u,
        &sequence, &graphics));
    lib_test_assert(sequence == 1u && console->base.cells[3999].glyph_index == 'Z');
    /* Invalid construction cannot retire a valid publication or advance serial. */
    candidate.data.text->base.text_columns = 81u;
    lib_test_assert(publish(output, generation) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_publisher_read_presentation(&publisher,
        generation, &sequence, &graphics));
    lib_test_assert(sequence == 1u && console->base.text_columns == 80u);
    candidate.data.text->base.text_columns = 80u;
    /* A valid Window frame cannot advance alone when its Console map is invalid. */
    candidate_map.secondary[255] = 0xd800u;
    lib_test_assert(publish(output, generation) == LIB_STATUS_INVALID_ARGUMENT);
    candidate_map.secondary[255] = 0u;
    lib_test_assert(publisher.published_frame_sequence == 1u);
    lib_test_assert(kvm_publisher_copy_published_frame(&publisher,
        generation, &captured) && captured.frame.sequence == 1u);
    /* Character-map-only changes reach the direct Console slot. A stalled
     * consumer retains its input while the producer keeps publishing. */
    candidate_map.primary[65] = 0x263au;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == 2u);
    candidate_map.secondary[65] = 0x2665u;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publisher.published_frame_sequence == 3u);
    lib_test_assert(console->characters->primary[65] == 0u);
    kvm_frame_exchange_finish(publisher.console_frames, LIB_TRUE);
    console = kvm_frame_exchange_take(publisher.console_frames, LIB_NULL);
    lib_test_assert(console == produced_console && console->characters->primary[65] == 0x263au &&
        console->characters->secondary[65] == 0x2665u);
    kvm_frame_exchange_finish(publisher.console_frames, LIB_TRUE);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK); /* Produced unchanged text still advances. */
    lib_test_assert(publisher.published_frame_sequence == 4u);
    candidate_map.primary[65] = 0xd800u;
    lib_test_assert(publish(output, generation) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(publisher.published_frame_sequence == 4u);
    candidate_map.primary[65] = 0x263au;
    kvm_window_frame_release(&candidate);
    candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_window_frame_prepare_graphics(&candidate, 1u, 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    console = kvm_frame_exchange_take(publisher.console_frames, LIB_NULL);
    lib_test_assert(console == produced_console && console->base.cells[0].glyph_index == 'S');
    kvm_frame_exchange_finish(publisher.console_frames, LIB_TRUE);
    lib_test_assert(status_calls == 2u);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_frame_exchange_take(publisher.console_frames, LIB_NULL) == LIB_NULL);
    kvm_frame_exchange_detach(publisher.console_frames);
    lib_test_assert(kvm_frame_exchange_take(publisher.console_frames, LIB_NULL) == console);
    kvm_frame_exchange_finish(publisher.console_frames, LIB_TRUE);
    output.invalidate(output.context);
    ++generation;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK && status_calls == 3u);
    kvm_publisher_set_console_status_source(&publisher, produce_status, &status_calls, LIB_FALSE);
    output.invalidate(output.context);
    ++generation;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK && status_calls == 5u);
    candidate_ready = LIB_FALSE;
    lib_test_assert(publish(output, generation) == LIB_STATUS_OK && status_calls == 5u);
    /* A wrapped generation can publish even though zero is never a frame sequence. */
    candidate_ready = LIB_TRUE;
    lib_test_assert(publish(output, 0u) == LIB_STATUS_OK);
    lib_test_assert(kvm_publisher_copy_published_frame(&publisher, 0u, &captured));
    output.invalidate(output.context);
    lib_test_assert(!kvm_publisher_read_presentation(&publisher, 0u, &sequence, &graphics));
    lib_test_assert(!kvm_publisher_copy_published_frame(&publisher, 0u, &captured));
    kvm_publisher_dispose(&publisher);
    kvm_window_frame_release(&candidate);
    kvm_window_frame_release(&captured);
    return 0;
}
