#include "lib/types/memory_interface.h"
static lib_bool fail_frame_allocation;
#define lib_allocate_zero(count, bytes) \
    (fail_frame_allocation ? LIB_NULL : lib_allocate_zero(count, bytes))
#include "../fixtures/window_frame_interface.h"
#undef lib_allocate_zero
static kvm_frame_exchange *frames;
#include "lib/types/test_interface.h"
#include "kvm/window/window.h"
#include "kvm/window/worker.h"
#include "kvm/window/geometry.h"
#include "kvm/window/render.h"

static kvm_window window;
static kvm_window_frame_storage frame;
static const kvm_window_frame *received;

static void observe_expected_frame(void *opaque, const void *value)
{ *(lib_bool *)opaque = value == received; }

static void damage(void)
{
    const kvm_window_frame *old;
    lib_u32 surface[16] = {0};
    lib_window_rect changed;
    lib_bool valid = LIB_FALSE;
    lib_test_assert(kvm_component_mailboxes_create(&window.base.mailboxes) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes, LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 4u, 4u, 4u) == LIB_STATUS_OK);
    frame.data.graphics->width = frame.data.graphics->stride = 4u;
    frame.data.graphics->height = 4u;
    fail_frame_allocation = LIB_TRUE;
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_NO_MEMORY);
    fail_frame_allocation = LIB_FALSE;
    lib_test_assert(kvm_frame_exchange_take(frames, LIB_NULL) == LIB_NULL);
    lib_test_assert(base_sync_event_wait(window.base.mailboxes.wake, 0u) == BASE_SYNC_WAIT_TIMED_OUT);
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_OK);
    received = kvm_component_mailboxes_take_frame(&window.base.mailboxes, LIB_NULL);
    lib_test_assert(received != LIB_NULL);
    /* First all-black frame still invalidates the entire surface. */
    lib_test_assert(kvm_window_render_frame(received, surface, 4, 4, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.left == 0 && changed.top == 0 && changed.right == 4 && changed.bottom == 4);
    {
        const kvm_window_frame *pending = received;
        lib_test_assert(base_sync_event_wait(window.base.mailboxes.wake, 0u) == BASE_SYNC_WAIT_SIGNALED);
        frame.data.graphics->height = 5u;
        lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_ARGUMENT);
        frame.data.graphics->height = 4u; frame.data.graphics->stride = 3u;
        lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_ARGUMENT);
        kvm_window_frame_release(&frame);
        lib_test_assert(kvm_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
        frame.data.text->text_columns = 80u; frame.data.text->text_rows = 25u;
        frame.data.text->font_height = KVM_WINDOW_FONT_HEIGHT + 1u;
        lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_UNSUPPORTED);
        lib_test_assert(base_sync_event_wait(window.base.mailboxes.wake, 0u) == BASE_SYNC_WAIT_TIMED_OUT);
        lib_test_assert(received == pending && received->graphics && received->graphics->height == 4u);
        lib_test_assert(kvm_window_frame_copy(&frame, received));
    }
    kvm_component_mailboxes_finish_frame(&window.base.mailboxes, LIB_TRUE);
    /* A is overwritten by B before consumption; B contains both changes. */
    frame.data.graphics->pixels[5] = 0x112233u;
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_OK);
    frame.data.graphics->pixels[10] = 0x445566u;
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_OK);
    received = kvm_component_mailboxes_take_frame(&window.base.mailboxes, LIB_NULL);
    lib_test_assert(received != LIB_NULL);
    lib_test_assert(kvm_window_render_frame(received, surface, 4, 4, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.left == 1 && changed.top == 1 && changed.right == 3 && changed.bottom == 3);
    lib_test_assert(surface[5] == 0x112233u && surface[10] == 0x445566u);
    lib_test_assert(!kvm_window_render_frame(received, surface, 4, 4, &valid, &changed, LIB_NULL));
    /* Failed output keeps its capture; old acknowledgement cannot erase new data. */
    old = received;
    frame.data.graphics->pixels[0] = 0x445566u;
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_OK);
    kvm_component_mailboxes_finish_frame(&window.base.mailboxes, LIB_TRUE);
    received = kvm_component_mailboxes_take_frame(&window.base.mailboxes, LIB_NULL);
    lib_test_assert(received != LIB_NULL);
    lib_test_assert(received != old);
    lib_test_assert(kvm_window_render_frame(received, surface, 4, 4, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.left == 0 && changed.top == 0 && changed.right == 1 && changed.bottom == 1);
    kvm_component_mailboxes_finish_frame(&window.base.mailboxes, LIB_TRUE);
    lib_test_assert(kvm_component_mailboxes_take_frame(&window.base.mailboxes, LIB_NULL) == LIB_NULL);
    /* Only the changed RGB pixel damages the surface. */
    frame.data.graphics->pixels[5] = 0xffu;
    lib_test_assert(kvm_window_render_frame(&frame.frame, surface, 4, 4, &valid, &changed, LIB_NULL));
    lib_test_assert(surface[5] == 0xffu && changed.left == 1 && changed.top == 1 &&
        changed.right == 2 && changed.bottom == 2);
    /* Republishing the same colour does not damage the surface. */
    frame.data.graphics->pixels[0] = 0x445566u;
    lib_test_assert(!kvm_window_render_frame(&frame.frame, surface, 4, 4, &valid, &changed, LIB_NULL));
    /* Row padding is not part of the displayed pixels. */
    frame.data.graphics->width = 3;
    valid = LIB_FALSE;
    lib_test_assert(kvm_window_render_frame(&frame.frame, surface, 3, 4, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.right == 3 && changed.bottom == 4);
    frame.data.graphics->pixels[3] = 255;
    lib_test_assert(!kvm_window_render_frame(&frame.frame, surface, 3, 4, &valid, &changed, LIB_NULL));
    /* Recreated surfaces require full invalidation even for unchanged pixels. */
    valid = LIB_FALSE;
    lib_test_assert(kvm_window_render_frame(&frame.frame, surface, 3, 4, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.left == 0 && changed.top == 0 && changed.right == 3 && changed.bottom == 4);
    kvm_component_mailboxes_destroy(&window.base.mailboxes);
}

static void rgb_coverage(void)
{
    lib_u32 surface[2048];
    lib_bool valid = LIB_FALSE;
    lib_window_rect changed;
    kvm_window_frame_release(&frame);
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 64u, 32u, 65u) == LIB_STATUS_OK);
    frame.data.graphics->width = 64u; frame.data.graphics->height = 32u; frame.data.graphics->stride = 65u;
    for (lib_u32 row = 0u; row < 32u; ++row) {
        for (lib_u32 col = 0u; col < 64u; ++col)
            frame.data.graphics->pixels[row * 65u + col] = 0x123400u + row * 64u + col;
        frame.data.graphics->pixels[row * 65u + 64u] = 0xffffffffu; /* Padding is not a colour. */
    }
    lib_test_assert(kvm_component_mailboxes_create(&window.base.mailboxes) == LIB_STATUS_OK);
    lib_test_assert(kvm_component_mailboxes_select_notify(&window.base.mailboxes, LIB_NULL, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(window.base.mailboxes.wake, 0u) == BASE_SYNC_WAIT_SIGNALED);
    received = kvm_component_mailboxes_take_frame(&window.base.mailboxes, LIB_NULL);
    lib_test_assert(received != LIB_NULL);
    lib_test_assert(kvm_window_render_frame(received, surface, 64, 32, &valid, &changed, LIB_NULL));
    for (lib_u32 i = 0u; i < 2048u; ++i) lib_test_assert(surface[i] == 0x123400u + i);
    lib_test_assert(!kvm_window_render_frame(received, surface, 64, 32, &valid, &changed, LIB_NULL));
    frame.data.graphics->pixels[31u * 65u + 63u] = 0xff123456u;
    lib_test_assert(test_window_frame(&window, frames, &frame.frame) == LIB_STATUS_INVALID_ARGUMENT);
    {
        lib_bool matched = LIB_FALSE;
        lib_test_assert(kvm_frame_exchange_observe_latest(frames,
            observe_expected_frame, &matched) && matched);
    }
    lib_test_assert(base_sync_event_wait(window.base.mailboxes.wake, 0u) == BASE_SYNC_WAIT_TIMED_OUT);
    static kvm_window_frame_storage rejected_copy;
    lib_test_assert(!kvm_window_frame_copy(&rejected_copy, &frame.frame));
    lib_test_assert(received->graphics->pixels[31u * 65u + 63u] == 0x123bffu);
    frame.data.graphics->pixels[31u * 65u + 63u] = 0xabcdefu;
    frame.data.graphics->pixels[31u * 65u] = 0xfedcbau;
    lib_test_assert(kvm_window_render_frame(&frame.frame, surface, 64, 32, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.left == 0 && changed.right == 64 && changed.top == 31 && changed.bottom == 32);
    lib_test_assert(surface[1984] == 0xfedcbau && surface[2047] == 0xabcdefu);
    kvm_component_mailboxes_destroy(&window.base.mailboxes);
}

/* Exercise every group alignment and the short tail, including padding.
 * Each presented row has just one changed pixel. */
static void sparse_damage(void)
{
    lib_u32 pixels[14] = {0};
    lib_bool valid = LIB_FALSE;
    lib_window_rect changed;
    lib_test_assert(kvm_window_frame_prepare_graphics(&frame, 7u, 2u, 8u) == LIB_STATUS_OK);
    lib_test_assert(kvm_window_render_frame(&frame.frame, pixels, 7, 2, &valid, &changed, LIB_NULL));
    for (lib_u32 x = 0u; x < 7u; ++x) {
        frame.data.graphics->pixels[8u + x] = x + 1u;
        lib_test_assert(kvm_window_render_frame(&frame.frame, pixels, 7, 2, &valid, &changed, LIB_NULL));
        lib_test_assert(changed.left == (lib_i32)x && changed.right == (lib_i32)x + 1 &&
            changed.top == 1 && changed.bottom == 2 && pixels[7u + x] == x + 1u);
    }
}

static void motion(void)
{
    kvm_window_state state = {0};
    lib_i32 dx, dy, total_x = 0, total_y = 0;
    lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, 0, 0, 200, 200, 100, 100, &dx, &dy));
    for (lib_i32 i = 1; i <= 10; ++i) {
        lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, i, i, 200, 200, 100, 100, &dx, &dy));
        total_x += dx; total_y += dy;
    }
    lib_test_assert(total_x == 5 && total_y == 5);
    for (lib_i32 i = 9; i >= 0; --i) {
        lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, i, i, 200, 200, 100, 100, &dx, &dy));
        total_x += dx; total_y += dy;
    }
    lib_test_assert(total_x == 0 && total_y == 0);
    lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, 1, 1, 200, 200, 100, 100, &dx, &dy));
    lib_test_assert(dx == 0 && dy == 0);
    lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, 0, 0, 200, 200, 100, 100, &dx, &dy));
    lib_test_assert(dx == 0 && dy == 0 && state.motion.remainder_x == 0 && state.motion.remainder_y == 0);
    lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, 1, 1, 200, 200, 100, 100, &dx, &dy));
    lib_test_assert(kvm_window_motion_move(&state, LIB_TRUE, 2, 2, 100, 100, 100, 100, &dx, &dy));
    lib_test_assert(dx == 1 && dy == 1 && state.motion.remainder_x == 0 && state.motion.remainder_y == 0);
}

static void rendering(void)
{
    static kvm_window_frame_storage text;
    lib_u32 pixels[8 * 16];
    lib_bool valid = LIB_FALSE;
    lib_window_rect changed;
    lib_test_assert(kvm_window_frame_prepare_text(&text, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    kvm_text_frame *base = text.data.text;
    base->text_columns = base->text_rows = 1u;
    base->cursor_mode = KVM_CURSOR_HOST;
    base->cursor[0] = (kvm_text_cursor_span){0u, LIB_UINT32_MAX};
    text.data.text->font->primary[0] = 0x80;
    base->cells[0] = kvm_text_glyph(0u, 0x21u);
    base->text_palette[1] = 0x112233; base->text_palette[2] = 0x445566;
    kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL);
    lib_test_assert(pixels[0] == 0x112233 && pixels[1] == 0x445566 && pixels[127] == 0x445566);
    text.data.text->font->primary[0] = 0x40;
    kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL);
    lib_test_assert(pixels[0] == 0x445566 && pixels[1] == 0x112233);
    base->cells[0] = kvm_text_glyph(256u, 0x29u);
    base->text_palette[9] = 0x112233;
    text.data.text->font->secondary[0] = 0x20;
    kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL);
    lib_test_assert(pixels[0] == 0x445566 && pixels[2] == 0x112233);
    /* Compare all original byte attributes, including intensity and bank coupling. */
    for (lib_u32 colour = 0; colour < 16; ++colour)
        base->text_palette[colour] = colour * 0x010101u;
    for (lib_u32 enabled = 0; enabled < 2; ++enabled) {
        for (lib_u32 attribute = 0; attribute < 256; ++attribute) {
            lib_u32 bits = enabled && (attribute & 8u) ? 0x20u : 0x40u;
            base->cells[0] = kvm_text_glyph(enabled && (attribute & 8u) ? 256u : 0u, attribute);
            kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL);
            for (lib_u32 x = 0; x < 8; ++x)
                lib_test_assert(pixels[x] == ((bits & (0x80u >> x)) ?
                    (attribute & 15u) : (attribute >> 4)) * 0x010101u);
        }
    }
    /* Neutral producers may select bank 1 without colour bit 3. */
    base->cells[0] = kvm_text_glyph(256u, 0xf1u);
    kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL);
    lib_test_assert(pixels[2] == 0x010101u);
    /* Decoration changes alone damage old and new scanlines; glyph data stays intact. */
    base->cells[0] = kvm_text_glyph(256u, 0x1f1u);
    base->underline_row = 12u;
    lib_test_assert(kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL));
    for (lib_u32 x = 0; x < 8u; ++x) lib_test_assert(pixels[12u * 8u + x] == 0x010101u);
    base->underline_row = 13u;
    lib_test_assert(kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.top == 12 && changed.bottom == 14);
    base->underline_row = 16u;
    lib_test_assert(kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.top == 13 && changed.bottom == 14);
    base->cells[0] = kvm_text_glyph(256u, 0xf1u);
    lib_test_assert(!kvm_window_render_frame(&text.frame, pixels, 8, 16, &valid, &changed, LIB_NULL));
    /* A short visible row still has an 80-cell storage stride. */
    lib_u32 grid[16u * 32u];
    base->text_columns = base->text_rows = 2;
    base->cursor[0] = (kvm_text_cursor_span){12u, 4u};
    base->cursor[1] = (kvm_text_cursor_span){0u, 2u};
    text.data.text->font->primary[3u * KVM_WINDOW_FONT_HEIGHT] = 0x80;
    text.data.text->font->secondary[5u * KVM_WINDOW_FONT_HEIGHT] = 0x40;
    base->cells[0] = kvm_text_glyph(3u, 0x21u);
    base->cells[1] = kvm_text_glyph(261u, 0x43u);
    base->cells[80] = kvm_text_glyph(3u, 0x65u);
    base->cells[81] = kvm_text_glyph(261u, 0x87u);
    valid = LIB_FALSE;
    kvm_window_render_frame(&text.frame, grid, 16, 32, &valid, &changed, LIB_NULL);
    const lib_u8 expected[][16] = {
        {1,2,2,2,2,2,2,2, 4,3,4,4,4,4,4,4},
        {5,6,6,6,6,6,6,6, 8,7,8,8,8,8,8,8}
    };
    for (lib_u32 row = 0; row < 2; ++row)
        for (lib_u32 x = 0; x < 16; ++x)
            lib_test_assert(grid[row * 16u * 16u + x] == expected[row][x] * 0x010101u);
    kvm_window_frame_release(&text);
}
static void text_coverage(void)
{
    static lib_u32 guarded[132u * 8u * 60u * KVM_WINDOW_FONT_HEIGHT + 2u];
    static const struct { lib_u32 columns, rows; } grids[] = {
        {1,1}, {3,2}, {80,22}, {80,25}, {80,43}, {80,50}, {132,43}, {100,60}
    };
    const lib_u32 sentinel = 0xdeadbeefu;
    lib_bool valid = LIB_FALSE;
    lib_window_rect changed;
    kvm_window_frame_release(&frame);
    for (lib_size grid = 0; grid < sizeof(grids)/sizeof(grids[0]); ++grid) {
        lib_test_assert(kvm_window_frame_prepare_text(&frame, grids[grid].columns, grids[grid].rows,
            grids[grid].columns + 1u, LIB_TRUE) == LIB_STATUS_OK);
        frame.data.text->text_palette[1] = 0x123456u;
        frame.data.text->text_palette[2] = 0xabcdefu;
        for (lib_u32 scan = 0; scan < KVM_WINDOW_FONT_HEIGHT; ++scan) {
            frame.data.text->font->primary[KVM_WINDOW_FONT_HEIGHT + scan] = 0x55u;
            frame.data.text->font->secondary[KVM_WINDOW_FONT_HEIGHT + scan] = 0xaau;
        }
        for (lib_size i = 0; i < frame.data.text->capacity; ++i)
            frame.data.text->cells[i] = kvm_text_glyph(i % 2u + ((i / 2u) % 2u) * 256u,
                i % 3u == 0u ? 0x121u : 0x21u);
        for (lib_u32 font_height = 0; font_height <= KVM_WINDOW_FONT_HEIGHT; ++font_height) {
            lib_u32 width = grids[grid].columns * 8u;
            lib_u32 cell_height = font_height ? font_height : KVM_TEXT_FONT_DEFAULT_HEIGHT;
            lib_u32 height = grids[grid].rows * cell_height;
            lib_size count = (lib_size)width * height;
            frame.data.text->font_height = font_height;
            frame.data.text->underline_row = cell_height - 1u;
            for (lib_size i = 0; i < count + 2u; ++i) guarded[i] = sentinel;
            valid = LIB_FALSE;
            lib_test_assert(kvm_window_render_frame(&frame.frame, guarded + 1, width, height, &valid, &changed, LIB_NULL));
            lib_test_assert(changed.left == 0 && changed.top == 0 &&
                changed.right == (lib_i32)width && changed.bottom == (lib_i32)height);
            lib_test_assert(!kvm_window_render_frame(&frame.frame, guarded + 1, width, height, &valid, &changed, LIB_NULL));
            lib_test_assert(guarded[0] == sentinel && guarded[count + 1u] == sentinel);
            for (lib_size i = 0; i < count; ++i) {
                lib_size cell_index = (i / width / cell_height) * frame.data.text->stride + (i % width) / 8u;
                lib_i32 foreground = cell_index % 2u && ((i % 2u) != (cell_index / 2u) % 2u);
                foreground |= cell_index % 3u == 0u && (i / width) % cell_height == cell_height - 1u;
                lib_test_assert(guarded[i + 1u] == (foreground ? 0x123456u : 0xabcdefu));
            }
        }
    }
    /* Last slot/last scanline and a 24-row bitmap retain the fixed stride. */
    {
        const lib_size last = (KVM_WINDOW_FONT_GLYPHS - 1u) * KVM_WINDOW_FONT_HEIGHT;
        static kvm_window_frame_storage tall;
        lib_test_assert(kvm_window_frame_prepare_text(&tall, 1u, 1u, 1u, LIB_TRUE) == LIB_STATUS_OK);
        tall.data.text->text_columns = tall.data.text->text_rows = 1u;
        tall.data.text->font_height = KVM_WINDOW_FONT_HEIGHT;
        tall.data.text->cells[0] = kvm_text_glyph(255u, 0x21u);
        tall.data.text->text_palette[1] = 0x123456u;
        tall.data.text->text_palette[2] = 0xabcdefu;
        tall.data.text->font->primary[last + 31u] = 0x80u;
        tall.data.text->font->secondary[last + 31u] = 0x40u;
        valid = LIB_FALSE;
        lib_test_assert(kvm_window_render_frame(&tall.frame, guarded + 1u, 8u, 32u, &valid, &changed, LIB_NULL));
        lib_test_assert(guarded[1u + 31u * 8u] == 0x123456u &&
            guarded[2u + 31u * 8u] == 0xabcdefu);
        lib_test_assert(!kvm_window_render_frame(&tall.frame, guarded + 1u, 8u, 32u, &valid, &changed, LIB_NULL));
        tall.data.text->cells[0] = kvm_text_glyph(511u, 0x21u);
        lib_test_assert(kvm_window_render_frame(&tall.frame, guarded + 1u, 8u, 32u, &valid, &changed, LIB_NULL));
        lib_test_assert(changed.top == 31 && changed.bottom == 32 &&
            changed.left == 0 && changed.right == 2 &&
            guarded[1u + 31u * 8u] == 0xabcdefu &&
            guarded[2u + 31u * 8u] == 0x123456u);
        tall.data.text->font_height = 24u;
        tall.data.text->cells[0] = kvm_text_glyph(255u, 0x21u);
        tall.data.text->font->primary[last + 20u] = 0x80u;
        valid = LIB_FALSE;
        lib_test_assert(kvm_window_render_frame(&tall.frame, guarded + 1u, 8u, 24u, &valid, &changed, LIB_NULL));
        lib_test_assert(guarded[1u + 20u * 8u] == 0x123456u &&
            guarded[1u + 19u * 8u] == 0xabcdefu);
        kvm_window_frame_release(&tall);
    }
    /* Equal pixel extents still compare all rows when the cell grid changes. */
    lib_test_assert(kvm_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.data.text->text_palette[1] = 0x123456u;
    frame.data.text->text_rows = 25;
    frame.data.text->font_height = 16;
    valid = LIB_FALSE;
    lib_test_assert(kvm_window_render_frame(&frame.frame, guarded + 1, 640, 400, &valid, &changed, LIB_NULL));
    frame.data.text->text_rows = 50;
    frame.data.text->font_height = 8;
    frame.data.text->cells[3999] = kvm_text_glyph(0u, 0x11u);
    lib_test_assert(kvm_window_render_frame(&frame.frame, guarded + 1, 640, 400, &valid, &changed, LIB_NULL));
    lib_test_assert(changed.bottom == 400 && guarded[640u * 400u] == 0x123456u);
    frame.data.text->cursor_mode = KVM_CURSOR_HOST;
    frame.data.text->cursor_column = 79;
    frame.data.text->cursor_row = 49;
    frame.data.text->cursor[0] = (kvm_text_cursor_span){ 6, 2u };
    {
        lib_window_rect display = {0, 0, 640, 400}, cursor;
        lib_test_assert(kvm_window_cursor_rect(&frame.frame, &display, &cursor));
        lib_test_assert(cursor.left == 632 && cursor.top == 398 && cursor.bottom == 400);
    }
    lib_u32 width, height;
    lib_test_assert(kvm_window_frame_size(&frame.frame, &width, &height));
    lib_test_assert(width == 640 && height == 400);
    frame.frame.text = LIB_NULL;
    frame.frame.graphics = LIB_NULL;
    lib_test_assert(!kvm_window_frame_size(&frame.frame, &width, &height));
}
static void cursor_only(void)
{
    kvm_window_frame_storage a = {0}, b = {0};
    lib_test_assert(kvm_window_frame_prepare_text(&a, 3, 2, 4, LIB_TRUE) == LIB_STATUS_OK);
    a.data.text->cells[6] = kvm_text_glyph(511u, 7u);
    lib_test_assert(kvm_window_frame_copy(&b, &a.frame));
    kvm_text_frame *next = b.data.text;
    next->cursor_phase = LIB_TRUE;
    next->cursor_column = 2;
    lib_test_assert(kvm_window_same_text_image(a.frame.text, next));
    lib_test_assert(!kvm_window_same_text_image(next, LIB_NULL));
    ++next->font->secondary[8191];
    lib_test_assert(!kvm_window_same_text_image(a.frame.text, next));
    --next->font->secondary[8191];
    ++next->text_palette[7];
    lib_test_assert(!kvm_window_same_text_image(a.frame.text, next));
    --next->text_palette[7];
    ++next->underline_row;
    lib_test_assert(!kvm_window_same_text_image(a.frame.text, next));
    --next->underline_row;
    next->cells[6] = kvm_text_glyph(510u, 7u);
    lib_test_assert(!kvm_window_same_text_image(a.frame.text, next));
    kvm_window_frame_release(&b);
    kvm_window_frame_release(&a);
}

int main(void)
{
    cursor_only();
    lib_test_assert(kvm_frame_exchange_create(sizeof(kvm_window_frame_storage),
        kvm_window_frame_retire, &frames) == LIB_STATUS_OK);
    damage(); rgb_coverage(); sparse_damage(); motion(); rendering(); text_coverage();
    kvm_frame_exchange_destroy(frames);
    kvm_window_frame_release(&frame);
    return 0;
}
