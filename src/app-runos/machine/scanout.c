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
    const lib_u64 period = RUNOS_FRAME_NS;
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
    const runos_raster *view;
    lib_bool same;
} comparison;

static lib_u32 pixel(const runos_raster *view, lib_size index)
{
    if (view->palette) return view->palette[((const lib_u8 *)view->pixels)[index]];
    if (view->format == 6u) return view->pixels[index] & 0xffffffu;
    if (view->format == 5u) {
        const lib_u8 *rgb = (const lib_u8 *)view->pixels + index * 3u;
        return rgb[0] | (lib_u32)rgb[1] << 8 | (lib_u32)rgb[2] << 16;
    }
    lib_u16 packed;
    lib_memory_copy(&packed, (const lib_u8 *)view->pixels + index * 2u, 2u);
    const lib_u32 green_mask = view->format == 4u ? 63u : 31u;
    const lib_u32 red = (packed >> (view->format == 4u ? 11 : 10)) & 31u;
    const lib_u32 green = (packed >> 5) & green_mask;
    return ((red * 255u / 31u) << 16) | ((green * 255u / green_mask) << 8) |
        ((packed & 31u) * 255u / 31u);
}

/* Compare and publish the same composited pixels. Never modify guest VRAM. */
static lib_u32 sample(const runos_raster *view, lib_size x, lib_size y)
{
    const lib_u32 base = pixel(view, y * view->stride + x);
    const runos_cursor *cursor = &view->cursor;
    if (!cursor->bits || y - cursor->y >= cursor->rows || x < cursor->x)
        return base;
    const lib_size column = x - cursor->x + cursor->skip;
    if (column >= 64u) return base;
    const lib_u8 data = cursor->bits[16u * (y - cursor->y) + column / 4u];
    const lib_u32 code = (data >> ((column & 3u) * 2u)) & 3u;
    if (code >= 2u) return code == 2u ? base : base ^ 0xffffffu;
    const lib_u32 color = cursor->color[code];
    return view->palette ? view->palette[color & 255u] : color >> 8;
}

/* Keep the common XRGB rows vectorizable on both comparisons and copies. */
static lib_bool direct_row(const runos_raster *view, lib_size y)
{
    return view->format == 6u && (!view->cursor.bits || y - view->cursor.y >= view->cursor.rows);
}

static void compare_latest(void *context, const void *published)
{
    comparison *check = context;
    const runos_raster *view = check->view;
    const kvm_window_frame_storage *slot = published;
    const kvm_window_graphics_frame *image = slot->frame.graphics;
    if (!image || image->width != view->width || image->height != view->height)
        return;
    for (lib_size y = 0; y < view->height; ++y) {
        const lib_u32 *row = image->pixels + y * image->stride;
        const lib_size start = y * view->stride;
        if (!direct_row(view, y)) {
            for (lib_size x = 0; x < view->width; ++x)
                if (row[x] != sample(view, x, y)) return;
        } else {
            lib_u32 difference = 0;
            for (lib_size x = 0; x < view->width; ++x)
                difference |= view->pixels[start + x] ^ row[x];
            if (difference & 0xffffffu) return;
        }
    }
    check->same = LIB_TRUE;
}

lib_status runos_scanout(kvm_frame_exchange *frames, kvm_window_frame_storage *writer,
    const runos_raster *view, lib_bool *produced)
{
    comparison check = {view, LIB_FALSE};
    kvm_frame_exchange_observe_latest(frames, compare_latest, &check);
    *produced = LIB_FALSE;
    if (check.same) return LIB_STATUS_OK;

    lib_status status = kvm_window_frame_prepare_graphics(writer,
        view->width, view->height, view->width);
    if (status != LIB_STATUS_OK) return status;
    for (lib_size y = 0; y < view->height; ++y) {
        lib_u32 *row = writer->data.graphics->pixels + y * view->width;
        if (direct_row(view, y)) {
            const lib_u32 *source = view->pixels + y * view->stride;
            for (lib_size x = 0; x < view->width; ++x) row[x] = source[x] & 0xffffffu;
        } else {
            for (lib_size x = 0; x < view->width; ++x) row[x] = sample(view, x, y);
        }
    }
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
