#include "driver_interface.h"
#include <emmintrin.h>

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

static lib_u32 rgb565(const runos_raster *view, lib_size index)
{
    lib_u16 v;
    lib_memory_copy(&v, (const lib_u8 *)view->pixels + index * 2u, 2u);
    return (((v >> 11) * 255u / 31u) << 16) |
        ((((v >> 5) & 63u) * 255u / 63u) << 8) | ((v & 31u) * 255u / 31u);
}

static lib_u32 pixel(const runos_raster *view, lib_size index)
{
    if (view->palette) return view->palette[((const lib_u8 *)view->pixels)[index]];
    if (view->format == 6u) return view->pixels[index] & 0xffffffu;
    if (view->format == 5u) {
        const lib_u8 *rgb = (const lib_u8 *)view->pixels + index * 3u;
        return rgb[0] | (lib_u32)rgb[1] << 8 | (lib_u32)rgb[2] << 16;
    }
    if (view->format == 4u) return rgb565(view, index);
    lib_u16 packed;
    lib_memory_copy(&packed, (const lib_u8 *)view->pixels + index * 2u, 2u);
    const lib_u32 red = (packed >> 10) & 31u;
    const lib_u32 green = (packed >> 5) & 31u;
    return ((red * 255u / 31u) << 16) | ((green * 255u / 31u) << 8) |
        ((packed & 31u) * 255u / 31u);
}

static lib_u32 channel(lib_i32 value)
{
    if (value <= 0) return 0;
    return value >= 255 * 256 ? 255u : (lib_u32)value >> 8;
}

static lib_u32 composite(const runos_video_plane *p, lib_size x, lib_size y, lib_u32 base)
{
    if (!p->y || x < p->left || x > p->right || y < p->top || y > p->bottom ||
        ((base ^ p->key) & p->mask)) return base;
    const lib_size sx = (x - p->left) * p->dx >> 12;
    const lib_size sy = (y - p->top) * p->dy >> 12;
    if (sx >= p->width || sy >= p->height) return base;
    const lib_size uv = (sy / 2u) * (p->pitch / 2u) + sx / 2u;
    const lib_i32 luma = 298 * ((lib_i32)p->y[sy * p->pitch + sx] - 16) + 128;
    const lib_i32 u = (lib_i32)p->u[uv] - 128, v = (lib_i32)p->v[uv] - 128;
    return (channel(luma + 409 * v) << 16) |
        (channel(luma - 100 * u - 208 * v) << 8) | channel(luma + 516 * u);
}

/* Compare and publish the same composited pixels. Never modify guest VRAM. */
static lib_u32 sample(const runos_raster *view, lib_size x, lib_size y)
{
    const lib_u32 base = composite(&view->video, x, y, pixel(view, y * view->stride + x));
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

/* Skip compositing only outside both planes. */
static lib_bool direct_row(const runos_raster *view, lib_size y)
{
    return (view->format == 6u || view->format == 4u) &&
        (!view->video.y || y < view->video.top || y > view->video.bottom) &&
        (!view->cursor.bits || y - view->cursor.y >= view->cursor.rows);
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
        } else if (view->format == 4u) {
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
        if (!direct_row(view, y)) {
            for (lib_size x = 0; x < view->width; ++x) row[x] = sample(view, x, y);
        } else if (view->format == 4u) {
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
