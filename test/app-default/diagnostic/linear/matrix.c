#include "kvm/base/window_frame_interface.h"
#include "lib/types/memory_interface.h"
#include "probe.h"
#include "lib/types/win32/clock_interface.h"

enum app_default_test_diagnostic_linear_pattern { APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_IDLE, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_CURSOR, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_SCROLL, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DRAG, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_PARTIAL, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_REDRAW };

static lib_u64 app_default_test_diagnostic_linear_ticks(void)
{
    LARGE_INTEGER t;
    lib_test_assert(QueryPerformanceCounter(&t));
    return (lib_u64)t.QuadPart;
}

static lib_u64 app_default_test_diagnostic_linear_cycles(void)
{
    ULONG64 value;
    lib_test_assert(QueryThreadCycleTime(GetCurrentThread(), &value));
    return value;
}

static void app_default_test_diagnostic_linear_verify(const app_default_test_diagnostic_linear_linear_surface *s, const kvm_types_window_frame *frame, lib_u32 sequence)
{
    lib_test_assert(frame && frame->sequence == sequence && frame->graphics);
    const kvm_types_window_graphics_frame *g = frame->graphics;
    lib_test_assert(g->width == s->width && g->height == s->height && g->stride == s->width);
    /* Compare every pixel. Constant loads keep the independent arithmetic
     * oracle free of a variable-size copy for each sample. */
    const lib_u32 count = s->width * s->height;
    lib_u32 mismatch = 0u;
    if (s->depth == 8u) {
        for (lib_u32 i = 0; i < count; ++i)
            mismatch |= g->pixels[i] ^ (s->pixels[i] * 65793u);
    } else if (s->depth == 16u) {
        for (lib_u32 i = 0; i < count; ++i) {
            lib_u16 value;
            lib_memory_copy(&value, s->pixels + i * 2u, sizeof(value));
            const lib_u32 red = value / 2048u;
            const lib_u32 green = value / 32u % 64u;
            mismatch |= g->pixels[i] ^ (red * 524288u + green * 1024u + value % 32u * 8u);
        }
    } else {
        lib_test_assert(s->depth == 32u);
        for (lib_u32 i = 0; i < count; ++i) {
            lib_u32 value;
            lib_memory_copy(&value, s->pixels + i * 4u, sizeof(value));
            mismatch |= g->pixels[i] ^ (value & 0xffffffu);
        }
    }
    lib_test_assert(mismatch == 0u);
}

static void app_default_test_diagnostic_linear_draw(app_default_test_diagnostic_linear_linear_surface *s, enum app_default_test_diagnostic_linear_pattern app_default_test_diagnostic_linear_pattern, lib_u32 step)
{
    const lib_u32 bytes = s->depth / 8u;
    const lib_u32 row = s->width * bytes;
    const lib_u32 count = s->height * row;
    const lib_u8 color = (lib_u8)(step * 37u + 9u);
    if (app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_IDLE) return;
    if (app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_SCROLL) {
        lib_memory_move(s->pixels, s->pixels + row, count - row);
        lib_memory_set(s->pixels + count - row, color, row);
        app_default_test_diagnostic_linear_linear_damage(s, 0u, count);
    } else if (app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DRAG) {
        for (lib_u32 i = 80u; i < 112u; ++i) {
            lib_u32 start = i * row + step * bytes;
            lib_memory_set(s->pixels + start, 0, bytes);
            lib_memory_set(s->pixels + start + bytes, color, 64u * bytes);
            app_default_test_diagnostic_linear_linear_damage(s, start, 65u * bytes);
        }
    } else {
        const lib_u32 offset = app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_CURSOR ? row * 7u + 3u * bytes :
            app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_PARTIAL ? 4096u - bytes : 0u;
        const lib_u32 size = app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_CURSOR ? bytes : app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_PARTIAL ? row * 4u : count;
        lib_memory_set(s->pixels + offset, color, size);
        app_default_test_diagnostic_linear_linear_damage(s, offset, size);
    }
}

static void app_default_test_diagnostic_linear_sample(app_default_test_diagnostic_linear_linear_surface *s, kvm_base_frame_exchange *exchange, lib_u32 sequence,
    lib_bool full, enum app_default_test_diagnostic_linear_pattern app_default_test_diagnostic_linear_pattern, lib_u32 step)
{
    app_default_test_diagnostic_linear_draw(s, app_default_test_diagnostic_linear_pattern, step);
    lib_u32 changed;
    const lib_u64 cpu = app_default_test_diagnostic_linear_cycles();
    const lib_u64 start = app_default_test_diagnostic_linear_ticks();
    kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(exchange);
    lib_test_assert(app_default_test_diagnostic_linear_linear_copy(s, writer, full, &changed) == LIB_STATUS_OK);
    const lib_u64 copied = app_default_test_diagnostic_linear_ticks();
    writer->frame.sequence = sequence;
    lib_test_assert(kvm_base_window_frame_commit(exchange) == LIB_STATUS_OK);
    const lib_u64 published = app_default_test_diagnostic_linear_ticks();
    const kvm_types_window_frame *frame = kvm_base_frame_exchange_take(exchange, LIB_NULL);
    const lib_u64 acquired = app_default_test_diagnostic_linear_ticks();
    const lib_u64 used = app_default_test_diagnostic_linear_cycles() - cpu;
    app_default_test_diagnostic_linear_verify(s, frame, sequence);
    const lib_u64 before = app_default_test_diagnostic_linear_ticks();
    kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
    const lib_u64 released = app_default_test_diagnostic_linear_ticks();
    if (!full && app_default_test_diagnostic_linear_pattern == APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_CURSOR && step >= 4u) lib_test_assert(changed < s->width * s->height);
    lib_c_printf("sample,%u,%u,%u,%u,%u,%u,%u,%llu,%llu,%llu,%llu\n",
        s->width, s->height, s->depth, full, app_default_test_diagnostic_linear_pattern, step, changed,
        copied - start, published - copied, acquired - published + released - before, used);
}

static void app_default_test_diagnostic_linear_delayed(app_default_test_diagnostic_linear_linear_surface *s, kvm_base_frame_exchange *exchange)
{
    lib_test_assert(app_default_test_diagnostic_linear_linear_mode(s, 640u, 480u, 32u) == LIB_STATUS_OK);
    const kvm_types_window_frame *held = LIB_NULL;
    for (lib_u32 i = 1u; i <= 9u; ++i) {
        if (i == 5u) lib_test_assert(app_default_test_diagnostic_linear_linear_mode(s, 800u, 600u, 16u) == LIB_STATUS_OK);
        lib_memory_set(s->pixels, (lib_u8)i, 4u);
        app_default_test_diagnostic_linear_linear_damage(s, 0u, 4u);
        lib_u32 count;
        kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(exchange);
        lib_test_assert(app_default_test_diagnostic_linear_linear_copy(s, writer, LIB_FALSE, &count) == LIB_STATUS_OK);
        writer->frame.sequence = i;
        lib_test_assert(kvm_base_window_frame_commit(exchange) == LIB_STATUS_OK);
        if (i == 1u) held = kvm_base_frame_exchange_take(exchange, LIB_NULL);
        lib_test_assert(held && held->sequence == 1u && held->graphics->width == 640u &&
            held->graphics->pixels[0] == 0x010101u);
    }
    kvm_base_frame_exchange_finish(exchange, LIB_FALSE);
    app_default_test_diagnostic_linear_verify(s, kvm_base_frame_exchange_take(exchange, LIB_NULL), 9u);
    kvm_base_frame_exchange_finish(exchange, LIB_TRUE);
    kvm_base_frame_exchange_invalidate(exchange);
    lib_test_assert(!kvm_base_frame_exchange_take(exchange, LIB_NULL));
}

void app_default_test_diagnostic_linear_probe_matrix(app_default_test_diagnostic_linear_linear_surface *s)
{
    static const lib_u32 modes[][3] = {
        {640,480,8}, {640,480,16}, {640,480,32}, {800,600,16}, {800,600,32},
        {1024,768,16}, {1024,768,32}, {1280,1024,32}, {1920,1080,32}
    };
    LARGE_INTEGER frequency;
    lib_test_assert(QueryPerformanceFrequency(&frequency));
    lib_c_printf("frequency,%lld\n", frequency.QuadPart);
    kvm_base_frame_exchange *exchange;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &exchange) == LIB_STATUS_OK);
    lib_test_assert(app_default_test_diagnostic_linear_linear_mode(s, 1920u, 1080u, 32u) == LIB_STATUS_OK);
    lib_test_assert(app_default_test_diagnostic_linear_linear_mode(s, LIB_UINT32_MAX, 2u, 32u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(s->width == 1920u);
    app_default_test_diagnostic_linear_delayed(s, exchange);
    lib_u32 sequence = 9u;
    for (lib_u32 i = 0u; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        for (lib_u32 side = 0u; side < 2u; ++side) {
            lib_test_assert(app_default_test_diagnostic_linear_linear_mode(s, modes[i][0], modes[i][1], modes[i][2]) == LIB_STATUS_OK);
            lib_memory_set(s->pixels, 0, APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_DISPLAY_BYTES);
            for (enum app_default_test_diagnostic_linear_pattern p = APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_IDLE; p <= APP_DEFAULT_TEST_DIAGNOSTIC_LINEAR_REDRAW; ++p)
                for (lib_u32 step = 0u; step < 10u; ++step)
                    app_default_test_diagnostic_linear_sample(s, exchange, ++sequence, (side + i) % 2u, p, step);
        }
    }
    kvm_base_frame_exchange_destroy(exchange);
}
