#include "lib/types/memory_interface.h"
#include "driver_interface.h"
#include <emmintrin.h>

enum { KEY_SAMPLE_NS = 4000000u, KEY_WINDOW_NS = 32000000u };

/* A register sequence can straddle scanout. Require a decodable raster
 * at the next vertical boundary, even when input requests extra samples. */
lib_bool runos_vga_transition(runos_heartbeat *clock, lib_status capture)
{
    if (capture != LIB_STATUS_UNSUPPORTED) {
        clock->vga_retry = 0;
        return LIB_FALSE;
    }
    if (!clock->vga_retry) clock->vga_retry = clock->next_video;
    return clock->target_ticks < clock->vga_retry;
}

/* NT5 enumerates a volatile mode before applying it. Fold requests
 * arriving within one frame into the latest size without postponing
 * the deadline on every change. No additional timer or guest polling. */
lib_bool runos_viewport_ready(runos_heartbeat *clock, lib_bool changed)
{
    if (!changed) {
        clock->viewport_due = 0;
        return LIB_FALSE;
    }
    if (!clock->viewport_due) clock->viewport_due = clock->target_ticks + RUNOS_FRAME_NS;
    if (clock->target_ticks < clock->viewport_due) return LIB_FALSE;
    clock->viewport_due = 0;
    return LIB_TRUE;
}

/* Settlement precedes input. Revisit the new serial deadline and sample
 * the linear display for two frames without resetting the raster phase. */
void runos_key_activity(runos_heartbeat *clock)
{
    if (clock->wait_us > 1000u) clock->wait_us = 1000u;
    if (clock->target_ticks >= clock->key_until)
        clock->next_key_frame = clock->target_ticks + KEY_SAMPLE_NS;
    clock->key_until = clock->target_ticks + KEY_WINDOW_NS;
}

/* Follow the original phase. A late sample consumes all missed slots,
 * but publishes at most one frame. The clock is paused with the VP. */
lib_bool runos_frame_due(runos_heartbeat *clock, lib_u32 period)
{
    const lib_bool key = clock->target_ticks < clock->key_until &&
        clock->target_ticks >= clock->next_key_frame;
    if (key) clock->next_key_frame = clock->target_ticks + KEY_SAMPLE_NS;
    if (clock->target_ticks < clock->next_video) return key;
    const lib_u64 late = clock->target_ticks - clock->next_video;
    clock->next_video = clock->target_ticks + period - late % period;
    if (clock->motion_frames) --clock->motion_frames;
    return LIB_TRUE;
}

lib_u32 runos_frame_wait_us(const runos_heartbeat *clock)
{
    lib_u64 next = clock->target_ticks + clock->wait_us * 1000u;
    if (clock->viewport_due && clock->viewport_due < next) next = clock->viewport_due;
    const lib_bool key = clock->target_ticks < clock->key_until;
    if (key && clock->next_key_frame < next) next = clock->next_key_frame;
    if ((key || clock->motion_frames) && clock->next_video < next) next = clock->next_video;
    if (next <= clock->target_ticks) return clock->wait_us;
    return (lib_u32)((next - clock->target_ticks + 999u) / 1000u);
}

typedef struct comparison {
    const runos_raster *view;
    lib_bool same;
} comparison;

static lib_u32 rgb565(const runos_raster *view, lib_size index)
{
    lib_u16 v;
    lib_memory_copy(&v, (const lib_u8 *)view->pixels + index * 2u, 2u);
    return (((v >> 11) * 255u / 31u) << 16) |
        ((((v >> 5) & 63u) * 255u / 63u) << 8) | ((v & 31u) * 255u / 31u);
}

/* x64 SSE2. For 5-bit channels 255/31 = 8 + 7/31, for 6-bit
 * 255/63 = 4 + 1/21. Rounded-up Q16 fractions give the exact floor
 * over each finite input range. Compare or write the same eight pixels. */
static lib_bool packed_row(const runos_raster *view, lib_size start,
    const lib_u32 *previous, lib_u32 *output)
{
    const lib_u8 *data = (const lib_u8 *)view->pixels + start * 2u;
    const __m128i five = _mm_set1_epi16(14799);
    lib_size x = 0;
    for (; x + 8u <= view->width; x += 8u) {
        const __m128i v = _mm_loadu_si128((const __m128i *)(data + 2u * x));
        const __m128i r = _mm_srli_epi16(v, 11);
        const __m128i g = _mm_and_si128(_mm_srli_epi16(v, 5), _mm_set1_epi16(63));
        const __m128i b = _mm_and_si128(v, _mm_set1_epi16(31));
        const __m128i red = _mm_add_epi16(_mm_slli_epi16(r, 3), _mm_mulhi_epu16(r, five));
        const __m128i green = _mm_add_epi16(_mm_slli_epi16(g, 2),
            _mm_mulhi_epu16(g, _mm_set1_epi16(3121)));
        const __m128i blue = _mm_add_epi16(_mm_slli_epi16(b, 3), _mm_mulhi_epu16(b, five));
        const __m128i bg = _mm_or_si128(blue, _mm_slli_epi16(green, 8));
        const __m128i lo = _mm_unpacklo_epi16(bg, red);
        const __m128i hi = _mm_unpackhi_epi16(bg, red);
        if (previous) {
            const __m128i a = _mm_loadu_si128((const __m128i *)(previous + x));
            const __m128i b4 = _mm_loadu_si128((const __m128i *)(previous + x + 4u));
            if (_mm_movemask_epi8(_mm_and_si128(_mm_cmpeq_epi32(lo, a),
                    _mm_cmpeq_epi32(hi, b4))) != 65535) return LIB_FALSE;
        } else {
            _mm_storeu_si128((__m128i *)(output + x), lo);
            _mm_storeu_si128((__m128i *)(output + x + 4u), hi);
        }
    }
    for (; x < view->width; ++x) {
        const lib_u32 color = rgb565(view, start + x);
        if (previous) {
            if (previous[x] != color) return LIB_FALSE;
        } else output[x] = color;
    }
    return LIB_TRUE;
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
        if (view->palette) {
            for (lib_size x = 0; x < view->width; ++x)
                if (row[x] != view->palette[((const lib_u8 *)view->pixels)[y * view->stride + x]]) return;
        } else if (view->format == 16u) {
            if (!packed_row(view, start, row, LIB_NULL)) return;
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
        if (view->palette) {
            const lib_u8 *indices = (const lib_u8 *)view->pixels + y * view->stride;
            for (lib_size x = 0; x < view->width; ++x) row[x] = view->palette[indices[x]];
        } else if (view->format == 16u) {
            const lib_size start = y * view->stride;
            (void)packed_row(view, start, LIB_NULL, row);
        } else {
            const lib_u32 *source = view->pixels + y * view->stride;
            for (lib_size x = 0; x < view->width; ++x) row[x] = source[x] & 0xffffffu;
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
