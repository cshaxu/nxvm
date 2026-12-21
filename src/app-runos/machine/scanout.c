#include "driver_interface.h"

enum { KEY_SAMPLE_NS = 4000000u, KEY_WINDOW_NS = 32000000u };

/* Settlement precedes input. Revisit the new serial deadline and sample
 * the linear display for two frames without resetting the raster phase. */
void runos_key_activity(runos_heartbeat *clock)
{
    if (clock->wait_ms > 1u) clock->wait_ms = 1u;
    if (clock->target_ticks >= clock->key_until)
        clock->next_key_frame = clock->target_ticks + KEY_SAMPLE_NS;
    clock->key_until = clock->target_ticks + KEY_WINDOW_NS;
}

/* Follow the original phase. A late sample consumes all missed slots,
 * but publishes at most one frame. The clock is paused with the VP. */
lib_bool runos_frame_due(runos_heartbeat *clock)
{
    const lib_u64 period = 16666667u;
    const lib_bool key = clock->target_ticks < clock->key_until &&
        clock->target_ticks >= clock->next_key_frame;
    if (key) clock->next_key_frame = clock->target_ticks + KEY_SAMPLE_NS;
    if (clock->target_ticks < clock->next_video) return key;
    const lib_u64 late = clock->target_ticks - clock->next_video;
    clock->next_video = clock->target_ticks + period - late % period;
    if (clock->motion_frames) --clock->motion_frames;
    return LIB_TRUE;
}

lib_u32 runos_frame_wait_ms(const runos_heartbeat *clock)
{
    lib_u64 next = clock->next_video;
    if (clock->target_ticks < clock->key_until) {
        if (clock->next_key_frame < next) next = clock->next_key_frame;
    } else if (!clock->motion_frames) return clock->wait_ms;
    if (next <= clock->target_ticks) return clock->wait_ms;
    const lib_u64 ms = (next - clock->target_ticks + 999999u) / 1000000u;
    return ms < clock->wait_ms ? (lib_u32)ms : clock->wait_ms;
}

typedef struct comparison {
    const lib_u32 *pixels;
    lib_bool same;
} comparison;

/* The guest owns X in X8R8G8B8. Window frames always have zero high bytes. */
static lib_bool same_row(const lib_u32 *source, const lib_u32 *row)
{
    if ((source[0] ^ row[0]) & 0xffffffu) return LIB_FALSE;
    lib_u32 difference = 0;
    for (lib_size i = 0; i < RUNOS_DISPLAY_WIDTH; ++i)
        difference |= source[i] ^ row[i];
    return !(difference & 0xffffffu);
}

static void compare_latest(void *context, const void *published)
{
    comparison *check = context;
    const kvm_window_frame_storage *slot = published;
    const kvm_window_graphics_frame *image = slot->frame.graphics;
    if (!image || image->width != RUNOS_DISPLAY_WIDTH || image->height != RUNOS_DISPLAY_HEIGHT)
        return;
    for (lib_size y = 0; y < RUNOS_DISPLAY_HEIGHT; ++y)
        if (!same_row(check->pixels + y * RUNOS_DISPLAY_WIDTH, image->pixels + y * image->stride))
            return;
    check->same = LIB_TRUE;
}

lib_status runos_scanout(kvm_frame_exchange *frames, kvm_window_frame_storage *writer,
    const lib_u32 *pixels, lib_bool *produced)
{
    comparison check = {pixels, LIB_FALSE};
    kvm_frame_exchange_observe_latest(frames, compare_latest, &check);
    *produced = LIB_FALSE;
    if (check.same) return LIB_STATUS_OK;

    lib_status status = kvm_window_frame_prepare_graphics(writer,
        RUNOS_DISPLAY_WIDTH, RUNOS_DISPLAY_HEIGHT, RUNOS_DISPLAY_WIDTH);
    if (status != LIB_STATUS_OK) return status;

    /* A recycled writer can trail by several publications. Window derives
     * damage from complete frames and its own displayed predecessor. */
    for (lib_size i = 0; i < RUNOS_DISPLAY_WIDTH * RUNOS_DISPLAY_HEIGHT; ++i)
        writer->data.graphics->pixels[i] = pixels[i] & 0xffffffu;
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

/* A writer only becomes authoritative after Emulator publishes that slot.
 * Invalidation removes it from the exchange even if the VGA is unchanged. */
static void match_indexed(void *context, const void *latest)
{
    const void **candidate = context;
    if (*candidate != latest) *candidate = LIB_NULL;
}

lib_bool runos_frame_current(kvm_frame_exchange *frames, const kvm_window_frame_storage *writer)
{
    const void *candidate = writer;
    return kvm_frame_exchange_observe_latest(frames, match_indexed, &candidate) && candidate;
}
