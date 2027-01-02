#include "lib/types/memory_interface.h"
#include "driver_interface.h"
#include <emmintrin.h>

enum { APP_RUNOS_MACHINE_KEY_SAMPLE_NS = 4000000u, APP_RUNOS_MACHINE_KEY_WINDOW_NS = 32000000u };

/* A register sequence can straddle scanout. Require a decodable raster
 * at the next vertical boundary, even when input requests extra samples. */
lib_bool app_runos_machine_vga_transition(app_runos_machine_heartbeat *clock, lib_status capture)
{
    if (capture != LIB_STATUS_UNSUPPORTED) {
        clock->vga_retry = 0;
        return LIB_FALSE;
    }
    if (!clock->vga_retry) clock->vga_retry = clock->next_video;
    return clock->target_ticks < clock->vga_retry;
}

/* The window commits a size at the end of a drag. Notify immediately,
 * then fold a burst into one trailing update per frame. */
lib_bool app_runos_machine_viewport_ready(app_runos_machine_heartbeat *clock, lib_bool changed)
{
    if (!changed || clock->target_ticks < clock->viewport_due) return LIB_FALSE;
    clock->viewport_due = clock->target_ticks + IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS;
    return LIB_TRUE;
}

/* Settlement precedes input. Revisit the new serial deadline and sample
 * the linear display for two frames without resetting the raster phase. */
void app_runos_machine_key_activity(app_runos_machine_heartbeat *clock, lib_bool vsync)
{
    if (clock->wait_us > 1000u) clock->wait_us = 1000u;
    /* A VSync client already wakes for every latch, including direct writes. */
    if (vsync) {
        clock->key_until = 0;
        return;
    }
    if (clock->target_ticks >= clock->key_until)
        clock->next_key_frame = clock->target_ticks + APP_RUNOS_MACHINE_KEY_SAMPLE_NS;
    clock->key_until = clock->target_ticks + APP_RUNOS_MACHINE_KEY_WINDOW_NS;
}

/* Follow the original phase. A late sample consumes all missed slots,
 * but publishes at most one frame. The clock is paused with the VP. */
lib_bool app_runos_machine_frame_due(app_runos_machine_heartbeat *clock, lib_u32 period)
{
    const lib_bool key = clock->target_ticks < clock->key_until &&
        clock->target_ticks >= clock->next_key_frame;
    if (key) clock->next_key_frame = clock->target_ticks + APP_RUNOS_MACHINE_KEY_SAMPLE_NS;
    if (clock->target_ticks < clock->next_video) return key;
    const lib_u64 late = clock->target_ticks - clock->next_video;
    clock->next_video = clock->target_ticks + period - late % period;
    if (clock->motion_frames) --clock->motion_frames;
    return LIB_TRUE;
}

lib_u32 app_runos_machine_frame_wait_us(const app_runos_machine_heartbeat *clock, lib_bool vsync)
{
    lib_u64 next = clock->target_ticks + clock->wait_us * 1000u;
    if (clock->viewport_due > clock->target_ticks && clock->viewport_due < next) next = clock->viewport_due;
    const lib_bool key = clock->target_ticks < clock->key_until;
    if (key && clock->next_key_frame < next) next = clock->next_key_frame;
    if ((vsync || key || clock->motion_frames) && clock->next_video < next) next = clock->next_video;
    if (next <= clock->target_ticks) return clock->wait_us;
    return (lib_u32)((next - clock->target_ticks + 999u) / 1000u);
}

static lib_u32 app_runos_machine_rgb565(const ibmpc_hardware_chips_svga_raster *view, lib_size index)
{
    lib_u16 v;
    lib_memory_copy(&v, (const lib_u8 *)view->pixels + index * 2u, 2u);
    return (((v >> 11) * 255u / 31u) << 16) |
        ((((v >> 5) & 63u) * 255u / 63u) << 8) | ((v & 31u) * 255u / 31u);
}

/* x64 SSE2. For 5-bit channels 255/31 = 8 + 7/31, for 6-bit
 * 255/63 = 4 + 1/21. Rounded-up Q16 fractions give the exact floor
 * over each finite input range. Compare or write the same eight pixels. */
static lib_bool app_runos_machine_packed_row(const ibmpc_hardware_chips_svga_raster *view, lib_size start,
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
        const lib_u32 color = app_runos_machine_rgb565(view, start + x);
        if (previous) {
            if (previous[x] != color) return LIB_FALSE;
        } else output[x] = color;
    }
    return LIB_TRUE;
}

/* Compare the displayed colors, so changing only the ramp invalidates
 * affected rows without modifying VRAM or tracking a second generation. */
static lib_u32 app_runos_machine_gamma_color(const lib_u32 *ramp,
    const ibmpc_hardware_chips_svga_raster *view, lib_size index)
{
    const lib_u32 pixel = view->format == 16u ? app_runos_machine_rgb565(view, index)
        : ((const lib_u32 *)view->pixels)[index];
    return (ramp[(pixel >> 16) & 255u] & 0xff0000u) |
        (ramp[(pixel >> 8) & 255u] & 0xff00u) | (ramp[pixel & 255u] & 0xffu);
}

/* Trim matching blocks at either edge. Alpha is not scanned out. */
static lib_bool app_runos_machine_equal_block(const lib_u32 *source, const lib_u32 *row)
{
    lib_u32 difference = 0;
    for (lib_size x = 0; x < 64u; ++x) difference |= source[x] ^ row[x];
    return !(difference & 0xffffffu);
}

static lib_bool app_runos_machine_same_row(const ibmpc_hardware_chips_svga_raster *view, lib_size y,
    const lib_u32 *ramp, const lib_u32 *row, lib_size *left, lib_size *right)
{
    const lib_size start = y * view->stride;
    if (view->palette) {
        const lib_u8 *indices = (const lib_u8 *)view->pixels + start;
        for (lib_size x = 0; x < view->width; ++x)
            if (row[x] != view->palette[indices[x]]) return LIB_FALSE;
        return LIB_TRUE;
    }
    if (ramp) {
        for (lib_size x = 0; x < view->width; ++x)
            if (row[x] != app_runos_machine_gamma_color(ramp, view, start + x)) return LIB_FALSE;
        return LIB_TRUE;
    }
    if (view->format == 16u) return app_runos_machine_packed_row(view, start, row, LIB_NULL);
    const lib_u32 *source = (const lib_u32 *)view->pixels + start;
    lib_size x = *left;
    while (x + 64u <= *right && app_runos_machine_equal_block(source + x, row + x)) x += 64u;
    if (x + 64u > *right) {
        while (x < *right && !((source[x] ^ row[x]) & 0xffffffu)) ++x;
        if (x == *right) return LIB_TRUE;
    }
    *left = x;
    while (*right > x + 64u && app_runos_machine_equal_block(source + *right - 64u,
        row + *right - 64u)) *right -= 64u;
    return LIB_FALSE;
}

/* Only the leased writer is writable. Track the rectangle changed while
 * each reusable slot was away. Misses always receive a complete image. */
static void app_runos_machine_copy_rows(app_runos_machine_history *history,
    kvm_types_window_frame_storage *writer, const app_runos_machine_span *area)
{
    const kvm_types_window_graphics_frame *image = history->previous.frame.graphics;
    const lib_uptr key = lib_pointer_to_uptr(writer);
    app_runos_machine_span *slot = LIB_NULL, *replacement = history->pending;
    for (unsigned i = 0; i < sizeof(history->pending) / sizeof(*slot); ++i) {
        app_runos_machine_span *span = &history->pending[i];
        if (!span->key) {
            replacement = span;
            continue;
        }
        if (span->first > area->first) span->first = area->first;
        if (span->end < area->end) span->end = area->end;
        if (span->left > area->left) span->left = area->left;
        if (span->right < area->right) span->right = area->right;
        if (span->key == key) slot = span;
    }
    if (!slot) slot = replacement;
    if (slot->key != key || !writer->frame.sequence)
        *slot = (app_runos_machine_span){key, 0, image->height, 0, image->width};
    const lib_size width = slot->right - slot->left;
    const lib_size rows = width == image->width ? slot->end - slot->first : 1u;
    for (lib_size y = slot->first; y < slot->end; y += rows) {
        const lib_size offset = y * image->width + slot->left;
        lib_memory_copy(writer->data.graphics->pixels + offset, image->pixels + offset,
            rows * width * sizeof(lib_u32));
    }
    *slot = (app_runos_machine_span){key, image->height, 0, image->width, 0};
}

lib_status app_runos_machine_scanout(app_runos_machine_history *history, kvm_types_window_frame_storage *writer,
    const ibmpc_hardware_chips_svga_raster *view, const lib_u32 *ramp, app_runos_board_damage *damage, lib_bool *produced)
{
    kvm_types_window_frame_storage *previous = &history->previous;
    app_runos_machine_span area = {0, view->height, 0, view->width, 0};
    *produced = LIB_FALSE;
    const kvm_types_window_graphics_frame *image = previous->frame.graphics;
    const lib_bool resize = !image || image->width != view->width || image->height != view->height;
    const lib_size pitch = view->stride * 4u;
    const unsigned page = damage ? damage->current : 0;
    const lib_size first = damage && !resize ? damage->first[page] / pitch : 0;
    const lib_size end = damage && !resize ? (damage->end[page] + pitch - 1u) / pitch : view->height;
    for (lib_size y = first; y < end; ++y) {
        lib_size left = damage && !resize ? damage->left[page] / 4u : 0;
        lib_size right = damage && !resize ? (damage->right[page] + 3u) / 4u : view->width;
        if (!resize && app_runos_machine_same_row(view, y, ramp, image->pixels + y * image->stride,
            &left, &right)) continue;
        if (!*produced) {
            lib_status status = kvm_base_window_frame_prepare_graphics(writer,
                view->width, view->height, view->width);
            if (status != LIB_STATUS_OK) return status;
            if (resize) {
                lib_memory_set(history->pending, 0, sizeof(history->pending));
                status = kvm_base_window_frame_prepare_graphics(previous,
                    view->width, view->height, view->width);
                if (status != LIB_STATUS_OK) return status;
            }
            area.first = y;
            *produced = LIB_TRUE;
        }
        area.end = y + 1;
        if (area.left > left) area.left = left;
        if (area.right < right) area.right = right;
        lib_u32 *row = previous->data.graphics->pixels + y * view->width;
        if (view->palette) {
            const lib_u8 *indices = (const lib_u8 *)view->pixels + y * view->stride;
            for (lib_size x = 0; x < view->width; ++x) row[x] = view->palette[indices[x]];
        } else if (ramp) {
            for (lib_size x = 0; x < view->width; ++x)
                row[x] = app_runos_machine_gamma_color(ramp, view, y * view->stride + x);
        } else if (view->format == 16u) {
            const lib_size start = y * view->stride;
            (void)app_runos_machine_packed_row(view, start, LIB_NULL, row);
        } else {
            const lib_u32 *source = (const lib_u32 *)view->pixels + y * view->stride;
            for (lib_size x = left; x < right; ++x) row[x] = source[x] & 0xffffffu;
        }
    }
    if (damage) {
        /* This surface now matches history. Every changed row also
         * invalidates the other surface relative to the new history. */
        damage->first[page] = damage->bytes;
        damage->end[page] = 0;
        damage->left[page] = damage->pitch;
        damage->right[page] = 0;
        if (*produced) app_runos_board_written(damage,
            (lib_u32)((1u - page) * (damage->bytes + damage->padding) + area.first * pitch + area.left * 4u),
            damage->pitch, (lib_u32)((area.right - area.left) * 4u), (lib_u32)(area.end - area.first));
    }
    if (*produced) app_runos_machine_copy_rows(history, writer, &area);
    return LIB_STATUS_OK;
}
