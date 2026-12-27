#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/publisher_interface.h"

static kvm_base_publisher kvm_base_test_publisher;
static kvm_types_window_frame_storage kvm_base_test_candidate, kvm_base_test_captured;
static lib_bool kvm_base_test_candidate_ready;
static const kvm_types_text_frame *kvm_base_test_produced_console;
static lib_u32 kvm_base_test_status_calls;
static lib_status kvm_base_test_produce_status(void *context, kvm_types_text_frame *console)
{
    lib_test_assert(context == &kvm_base_test_status_calls &&
        console == kvm_base_frame_exchange_writer(kvm_base_test_publisher.console_frames));
    lib_test_assert(kvm_base_console_frame_prepare(console, 80u,25u,80u, LIB_TRUE) == LIB_STATUS_OK);
    ++kvm_base_test_status_calls;
    console->cells[0] = kvm_base_text_glyph('S', 0u);
    kvm_base_test_produced_console = console;
    return LIB_STATUS_OK;
}
static lib_status kvm_base_test_copied_frame(void *context, kvm_types_window_frame_storage *window,
    lib_bool *out_produced)
{
    lib_test_assert(context == &kvm_base_test_candidate);
    *out_produced = kvm_base_test_candidate_ready;
    if (!*out_produced) return LIB_STATUS_OK;
    lib_status status = kvm_base_window_frame_validate(&kvm_base_test_candidate.frame);
    if (status != LIB_STATUS_OK) return status;
    lib_test_assert(kvm_base_window_frame_copy(window, &kvm_base_test_candidate.frame));
    if (window->frame.text) kvm_base_test_produced_console = window->frame.text;
    return LIB_STATUS_OK;
}

static lib_status kvm_base_test_publish(kvm_types_frame_output output, lib_u32 generation)
{
    const kvm_types_window_frame *frame;
    lib_status status = output.capture(output.context, generation, kvm_base_test_copied_frame, &kvm_base_test_candidate, &frame);
    if (status == LIB_STATUS_OK && kvm_base_test_candidate_ready) {
        lib_u32 sequence;
        lib_bool graphics;
        lib_test_assert(kvm_base_publisher_read_presentation(&kvm_base_test_publisher, generation, &sequence, &graphics));
        lib_test_assert(frame && frame->sequence == sequence && graphics == (frame->graphics != LIB_NULL));
    } else lib_test_assert(frame == LIB_NULL);
    return status;
}

int main(void)
{
    lib_u32 generation = 0u, sequence = 77u;
    lib_bool graphics = LIB_TRUE;
    lib_test_assert(kvm_base_publisher_initialize(&kvm_base_test_publisher) == LIB_STATUS_OK);
    kvm_types_frame_output output = kvm_base_publisher_output(&kvm_base_test_publisher);
    kvm_base_publisher_set_console_status_source(&kvm_base_test_publisher, kvm_base_test_produce_status, &kvm_base_test_status_calls, LIB_TRUE);
    lib_test_assert(!kvm_base_publisher_read_presentation(LIB_NULL, 0u, &sequence, &graphics));
    lib_test_assert(sequence == 77u && graphics);
    lib_test_assert(!kvm_base_publisher_read_presentation(&kvm_base_test_publisher, 0u, &sequence, &graphics));
    lib_test_assert(sequence == 77u && graphics);
    lib_test_assert(kvm_base_window_frame_prepare_text(&kvm_base_test_captured, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_base_test_captured.frame.sequence = 77u;
    lib_test_assert(!kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher, 0u, &kvm_base_test_captured));
    lib_test_assert(kvm_base_test_captured.frame.text && kvm_base_test_captured.frame.sequence == 77u);
    kvm_base_window_frame_release(&kvm_base_test_captured);
    output.invalidate(output.context);
    ++generation;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK); /* Not ready. */
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 0);
    kvm_base_test_candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&kvm_base_test_candidate, 4u, 4u, 4u) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK); /* First complete frame. */
    kvm_base_test_candidate.data.graphics->pixels[0] = 1;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK); /* A, not consumed. */
    kvm_base_test_candidate.data.graphics->pixels[15] = 2;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK); /* B retains A. */
    lib_test_assert(kvm_base_test_status_calls == 1u);
    lib_test_assert(kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher,
        generation, &kvm_base_test_captured));
    lib_test_assert(kvm_base_test_captured.frame.sequence == 3 && kvm_base_test_captured.data.graphics->pixels[0] == 1 &&
        kvm_base_test_captured.data.graphics->pixels[15] == 2);
    kvm_base_test_candidate_ready = LIB_FALSE; /* Driver reports no subsequent display change. */
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 3);
    kvm_base_window_frame_release(&kvm_base_test_candidate);
    kvm_base_test_candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_base_window_frame_prepare_text(&kvm_base_test_candidate, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_base_test_candidate.data.text->text_columns = kvm_base_test_candidate.data.text->text_rows = 1;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK); /* Produced, even if identical. */
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 5);
    kvm_base_test_candidate.data.text->cursor_column = 1;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 6);
    for (lib_u32 field = 0; field < 5; ++field) {
        if (field == 0) kvm_base_test_candidate.data.text->cells[0] = kvm_base_text_glyph(0u, 1u);
        if (field == 1) kvm_base_test_candidate.data.text->cells[0] = kvm_base_text_glyph(0u, 0x21u);
        if (field == 2) kvm_base_test_candidate.data.text->cells[0] = kvm_base_text_glyph(256u, 0x21u);
        if (field == 3) kvm_base_test_candidate.data.text->text_palette[1] = 0x123456;
        if (field == 4) kvm_base_test_candidate.data.text->cells[0] = kvm_base_text_glyph(256u + 'X', 0x21u);
        lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 7 + 2 * field);
        lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
        lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 8 + 2 * field);
    }
    kvm_base_test_candidate.data.text->text_columns = 80;
    kvm_base_test_candidate.data.text->text_rows = 50;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    kvm_base_test_candidate.data.text->cells[3999] = kvm_base_text_glyph('Z', 0u);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher,
        generation, &kvm_base_test_captured));
    lib_test_assert(kvm_base_test_captured.frame.sequence == 18 &&
        kvm_base_test_captured.data.text->cells[3999] == kvm_base_text_glyph('Z', 0u));
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 19);
    lib_test_assert(!kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher,
        generation + 1u, &kvm_base_test_captured));
    lib_test_assert(kvm_base_test_captured.frame.text && kvm_base_test_captured.frame.sequence == 18u);
    kvm_base_test_publisher.published_frame_sequence = LIB_UINT32_MAX - 1u;
    kvm_base_test_candidate.data.text->cells[0] = kvm_base_text_glyph(256u + 'Y', 0x21u);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == LIB_UINT32_MAX);
    /* Restart invalidates publication, never the immutable input held by a
     * consumer. The old generation must not become visible to new observers. */
    const kvm_types_window_frame *held = kvm_base_frame_exchange_take(kvm_base_test_publisher.frames, LIB_NULL);
    lib_test_assert(held != LIB_NULL && held->sequence == LIB_UINT32_MAX);
    output.invalidate(output.context);
    lib_test_assert(!kvm_base_publisher_read_presentation(&kvm_base_test_publisher, generation, &sequence, &graphics));
    lib_test_assert(!kvm_base_publisher_read_presentation(&kvm_base_test_publisher, 0u, &sequence, &graphics));
    lib_test_assert(sequence == 77u && graphics);
    ++generation;
    lib_test_assert(held->text != LIB_NULL && held->sequence == LIB_UINT32_MAX);
    kvm_base_frame_exchange_finish(kvm_base_test_publisher.frames, LIB_FALSE);
    lib_test_assert(kvm_base_frame_exchange_take(kvm_base_test_publisher.frames, LIB_NULL) == LIB_NULL);
    lib_test_assert(!kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher, 0u, &kvm_base_test_captured));
    lib_test_assert(!kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher,
        generation, &kvm_base_test_captured));
    lib_test_assert(kvm_base_test_captured.frame.sequence == 18u &&
        kvm_base_test_captured.data.text->cells[3999] == kvm_base_text_glyph('Z', 0u));
    kvm_base_test_candidate_ready = LIB_FALSE;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == LIB_UINT32_MAX);
    kvm_base_test_candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_base_window_frame_prepare_text(&kvm_base_test_candidate, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher,
        generation, &kvm_base_test_captured));
    lib_test_assert(kvm_base_test_captured.frame.sequence == 1u); /* Restart retains the counter; wrap skips zero. */
    const kvm_types_text_frame *console = kvm_base_frame_exchange_take(kvm_base_test_publisher.console_frames, LIB_NULL);
    lib_test_assert(console == kvm_base_test_produced_console);
    const kvm_types_window_frame *shared = kvm_base_frame_exchange_take(kvm_base_test_publisher.frames, LIB_NULL);
    lib_test_assert(shared && shared->text == console);
    kvm_base_frame_exchange_finish(kvm_base_test_publisher.frames, LIB_TRUE);
    lib_test_assert(kvm_base_publisher_read_presentation(&kvm_base_test_publisher,
        generation, &sequence, &graphics));
    lib_test_assert(sequence == 1u && !graphics &&
        console->cells[3999] == kvm_base_text_glyph('Z', 0u));
    lib_test_assert(!kvm_base_publisher_read_presentation(&kvm_base_test_publisher, 0u,
        &sequence, &graphics));
    lib_test_assert(sequence == 1u && console->cells[3999] == kvm_base_text_glyph('Z', 0u));
    /* Invalid construction cannot retire a valid publication or advance serial. */
    kvm_base_test_candidate.data.text->text_columns = 81u;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_publisher_read_presentation(&kvm_base_test_publisher,
        generation, &sequence, &graphics));
    lib_test_assert(sequence == 1u && console->text_columns == 80u);
    kvm_base_test_candidate.data.text->text_columns = 80u;
    /* A valid Window frame cannot advance alone when its Console map is invalid. */
    kvm_base_test_candidate.data.text->font->characters.secondary[255] = 0xd800u;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_INVALID_ARGUMENT);
    kvm_base_test_candidate.data.text->font->characters.secondary[255] = 0u;
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 1u);
    lib_test_assert(kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher,
        generation, &kvm_base_test_captured) && kvm_base_test_captured.frame.sequence == 1u);
    /* Character-map-only changes reach the shared text slot. A stalled
     * consumer retains its input while the producer keeps publishing. */
    kvm_base_test_candidate.data.text->font->characters.primary[65] = 0x263au;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 2u);
    kvm_base_test_candidate.data.text->font->characters.secondary[65] = 0x2665u;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 3u);
    lib_test_assert(console->font->characters.primary[65] == 0u);
    kvm_base_frame_exchange_finish(kvm_base_test_publisher.console_frames, LIB_TRUE);
    console = kvm_base_frame_exchange_take(kvm_base_test_publisher.console_frames, LIB_NULL);
    lib_test_assert(console == kvm_base_test_produced_console && console->font->characters.primary[65] == 0x263au &&
        console->font->characters.secondary[65] == 0x2665u);
    kvm_base_frame_exchange_finish(kvm_base_test_publisher.console_frames, LIB_TRUE);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK); /* Produced unchanged text still advances. */
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 4u);
    kvm_base_test_candidate.data.text->font->characters.primary[65] = 0xd800u;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(kvm_base_test_publisher.published_frame_sequence == 4u);
    kvm_base_test_candidate.data.text->font->characters.primary[65] = 0x263au;
    kvm_base_window_frame_release(&kvm_base_test_candidate);
    kvm_base_test_candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_base_window_frame_prepare_graphics(&kvm_base_test_candidate, 1u, 1u, 1u) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    console = kvm_base_frame_exchange_take(kvm_base_test_publisher.console_frames, LIB_NULL);
    lib_test_assert(console == kvm_base_test_produced_console && console->cells[0] == kvm_base_text_glyph('S', 0u));
    kvm_base_frame_exchange_finish(kvm_base_test_publisher.console_frames, LIB_TRUE);
    lib_test_assert(kvm_base_test_status_calls == 2u);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_frame_exchange_take(kvm_base_test_publisher.console_frames, LIB_NULL) == LIB_NULL);
    kvm_base_frame_exchange_detach(kvm_base_test_publisher.console_frames);
    lib_test_assert(kvm_base_frame_exchange_take(kvm_base_test_publisher.console_frames, LIB_NULL) == console);
    kvm_base_frame_exchange_finish(kvm_base_test_publisher.console_frames, LIB_TRUE);
    output.invalidate(output.context);
    ++generation;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK && kvm_base_test_status_calls == 3u);
    kvm_base_publisher_set_console_status_source(&kvm_base_test_publisher, kvm_base_test_produce_status, &kvm_base_test_status_calls, LIB_FALSE);
    output.invalidate(output.context);
    ++generation;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK && kvm_base_test_status_calls == 5u);
    kvm_base_test_candidate_ready = LIB_FALSE;
    lib_test_assert(kvm_base_test_publish(output, generation) == LIB_STATUS_OK && kvm_base_test_status_calls == 5u);
    /* A wrapped generation can publish even though zero is never a frame sequence. */
    kvm_base_test_candidate_ready = LIB_TRUE;
    lib_test_assert(kvm_base_test_publish(output, 0u) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher, 0u, &kvm_base_test_captured));
    output.invalidate(output.context);
    lib_test_assert(!kvm_base_publisher_read_presentation(&kvm_base_test_publisher, 0u, &sequence, &graphics));
    lib_test_assert(!kvm_base_publisher_copy_published_frame(&kvm_base_test_publisher, 0u, &kvm_base_test_captured));
    kvm_base_publisher_dispose(&kvm_base_test_publisher);
    kvm_base_window_frame_release(&kvm_base_test_candidate);
    kvm_base_window_frame_release(&kvm_base_test_captured);
    return 0;
}
