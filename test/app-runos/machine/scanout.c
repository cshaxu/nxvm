#include "machine/driver_interface.h"
#include "lib/types/test_interface.h"

static lib_u32 pixels[RUNOS_DISPLAY_WIDTH * RUNOS_DISPLAY_HEIGHT];

static void capture(kvm_frame_exchange *frames, lib_bool expected)
{
    lib_bool produced;
    kvm_window_frame_storage *writer = kvm_frame_exchange_writer(frames);
    const runos_raster raster = {pixels, LIB_NULL, RUNOS_DISPLAY_WIDTH, RUNOS_DISPLAY_HEIGHT, RUNOS_DISPLAY_WIDTH, 6u, {0}, {0}};
    lib_test_assert(runos_scanout(frames, writer, &raster, &produced) == LIB_STATUS_OK);
    lib_test_assert(produced == expected);
    if (!produced) return;
    lib_test_assert(kvm_window_frame_validate(&writer->frame) == LIB_STATUS_OK);
    for (lib_size i = 0; i < RUNOS_DISPLAY_WIDTH * RUNOS_DISPLAY_HEIGHT; ++i)
        lib_test_assert(writer->frame.graphics->pixels[i] == (pixels[i] & 0xffffffu));
    lib_test_assert(!runos_frame_current(frames, writer));
    kvm_frame_exchange_publish(frames);
    lib_test_assert(runos_frame_current(frames, writer));
}

static void verify_row(kvm_frame_exchange *frames, const runos_raster *view,
    const lib_u32 expected[4])
{
    lib_bool produced;
    kvm_window_frame_storage *writer = kvm_frame_exchange_writer(frames);
    lib_test_assert(runos_scanout(frames, writer, view, &produced) == LIB_STATUS_OK && produced);
    for (unsigned i = 0; i < 4u; ++i)
        lib_test_assert(writer->frame.graphics->pixels[i] == expected[i]);
    kvm_frame_exchange_publish(frames);
    writer = kvm_frame_exchange_writer(frames);
    lib_test_assert(runos_scanout(frames, writer, view, &produced) == LIB_STATUS_OK && !produced);
}

static void formats(kvm_frame_exchange *frames)
{
    const lib_u32 colors[] = {0x112233u, 0xabcdefu, 0x123456u, 0xffffffu};
    const lib_u32 indexed[] = {0x03020100u};
    const lib_u8 mask[16] = {0xe4u, 0xaau};
    runos_raster view = {indexed, colors, 4u, 1u, 4u, 2u, {0}, {0}};
    verify_row(frames, &view, colors);
    view.cursor = (runos_cursor){mask, 0u, 0u, 0u, 1u, {1u, 0u}};
    verify_row(frames, &view, (lib_u32[]){0xabcdefu, 0x112233u, 0x123456u, 0u});
    view.cursor.x = 2u;
    view.cursor.skip = 1u;
    verify_row(frames, &view, (lib_u32[]){0x112233u, 0xabcdefu, 0x112233u, 0xffffffu});
    view.cursor.y = 1u;
    verify_row(frames, &view, colors);
    const lib_u32 rgb16[] = {0x07e0f800u, 0xffff001fu};
    view = (runos_raster){rgb16, LIB_NULL, 4u, 1u, 4u, 4u, {0}, {0}};
    verify_row(frames, &view, (lib_u32[]){0xff0000u, 0x00ff00u, 0xffu, 0xffffffu});
    view.format = 3u;
    verify_row(frames, &view, (lib_u32[]){0xf60000u, 0x08ff00u, 0xffu, 0xffffffu});
    const lib_u32 packed[] = {0x00ff0000u, 0x00ff00ffu, 0xffffff00u};
    view = (runos_raster){packed, LIB_NULL, 4u, 1u, 4u, 5u, {0}, {0}};
    verify_row(frames, &view, (lib_u32[]){0xff0000u, 0x00ff00u, 0xffu, 0xffffffu});
    view.cursor = (runos_cursor){mask, 0u, 0u, 0u, 1u, {0xabcdef00u, 0x12345600u}};
    verify_row(frames, &view, (lib_u32[]){0xabcdefu, 0x123456u, 0xffu, 0u});
}

static void pacing(void)
{
    runos_heartbeat clock = {.wait_ms = 10u};
    lib_test_assert(runos_frame_due(&clock));
    clock.target_ticks = 15000000u;
    lib_test_assert(!runos_frame_due(&clock) && runos_frame_wait_ms(&clock) == 10u);
    clock.motion_frames = 2u;
    lib_test_assert(runos_frame_wait_ms(&clock) == 2u);
    clock.wait_ms = 1u;
    lib_test_assert(runos_frame_wait_ms(&clock) == 1u);
    clock.target_ticks = 20000000u;
    lib_test_assert(runos_frame_due(&clock) && clock.next_video == 33333334u);
    clock.target_ticks = 99000000u;
    lib_test_assert(runos_frame_due(&clock) && clock.next_video == 100000002u);
    lib_test_assert(!runos_frame_due(&clock) && !clock.motion_frames);
}

static void keyboard_pacing(void)
{
    runos_heartbeat clock = {.wait_ms = 10u};
    lib_test_assert(runos_frame_due(&clock));
    runos_key_activity(&clock);
    lib_test_assert(clock.wait_ms == 1u);
    clock.wait_ms = 10u;
    clock.target_ticks = 3000000u;
    runos_key_activity(&clock);
    lib_test_assert(!runos_frame_due(&clock) && runos_frame_wait_ms(&clock) == 1u);
    clock.wait_ms = 10u; /* Device deadline after the serial edge. */
    clock.target_ticks = 4000000u;
    lib_test_assert(runos_frame_due(&clock) && !runos_frame_due(&clock));
    lib_test_assert(clock.next_video == 16666667u && runos_frame_wait_ms(&clock) == 4u);
    clock.target_ticks = 16666667u;
    lib_test_assert(runos_frame_due(&clock) && clock.next_video == 33333334u);
    clock.target_ticks = 35000000u;
    lib_test_assert(runos_frame_due(&clock) && runos_frame_wait_ms(&clock) == 10u);
    clock.target_ticks = 40000000u;
    lib_test_assert(!runos_frame_due(&clock));
}

static void video_plane(kvm_frame_exchange *frames)
{
    const lib_u32 desktop[] = {0x100010u, 0x123456u, 0x100010u, 0x100010u};
    lib_u8 y[] = {16, 16, 235, 235};
    const lib_u8 neutral[] = {128, 128};
    runos_raster view = {
        .pixels = desktop, .width = 4u, .height = 1u, .stride = 4u, .format = 6u,
        .video = {y, neutral, neutral, 0, 0, 2, 0, 4, 1, 4, 4096, 4096, 0x100010u, 0xffffffu}
    };
    verify_row(frames, &view, (lib_u32[]){0, 0x123456u, 0xffffffu, 0x100010u});
    y[0] = 235;
    view.video.dx = 2048;
    verify_row(frames, &view, (lib_u32[]){0xffffffu, 0x123456u, 0, 0x100010u});
    view.video.y = LIB_NULL;
    verify_row(frames, &view, desktop);
}

static void packed_colors(kvm_frame_exchange *frames)
{
    const runos_raster view = {pixels, LIB_NULL, 257u, 256u, 258u, 4u, {0}, {0}};
    for (unsigned i = 0; i < 258u * 256u; ++i) {
        const lib_u16 color = (lib_u16)(i / 258u * 256u + i % 258u);
        lib_memory_copy((lib_u8 *)pixels + 2u * i, &color, 2u);
    }
    kvm_window_frame_storage *writer = kvm_frame_exchange_writer(frames);
    lib_bool produced;
    lib_test_assert(runos_scanout(frames, writer, &view, &produced) == LIB_STATUS_OK && produced);
    for (unsigned i = 0; i < 257u * 256u; ++i) {
        const lib_u16 v = (lib_u16)(i / 257u * 256u + i % 257u);
        const lib_u32 expected = ((v >> 11) * 255u / 31u << 16) |
            (((v >> 5) & 63u) * 255u / 63u << 8) | ((v & 31u) * 255u / 31u);
        lib_test_assert(writer->frame.graphics->pixels[i] == expected);
    }
    kvm_frame_exchange_publish(frames);
    writer = kvm_frame_exchange_writer(frames);
    lib_test_assert(runos_scanout(frames, writer, &view, &produced) == LIB_STATUS_OK && !produced);
    pixels[127] ^= 0x80000000u;
    lib_test_assert(runos_scanout(frames, writer, &view, &produced) == LIB_STATUS_OK && produced);
}

int main(void)
{
    pacing();
    keyboard_pacing();
    kvm_frame_exchange *frames;
    lib_test_assert(kvm_frame_exchange_create(&frames, sizeof(kvm_window_frame_storage),
        kvm_window_frame_retire) == LIB_STATUS_OK);
    capture(frames, LIB_TRUE);
    capture(frames, LIB_FALSE);
    pixels[0] = 0xff000000u;
    capture(frames, LIB_FALSE);
    const kvm_window_frame_storage *held = kvm_frame_exchange_take(frames, LIB_NULL);
    lib_test_assert(held);
    pixels[0] = 0xff123456u;
    capture(frames, LIB_TRUE);
    pixels[RUNOS_DISPLAY_WIDTH * RUNOS_DISPLAY_HEIGHT - 1] = 1u;
    capture(frames, LIB_TRUE);
    pixels[RUNOS_DISPLAY_WIDTH] = 0x80ff00u;
    capture(frames, LIB_TRUE);
    lib_test_assert(held->frame.graphics->pixels[0] == 0u);
    kvm_frame_exchange_finish(frames, LIB_TRUE);
    capture(frames, LIB_FALSE);
    const kvm_window_frame_storage *latest = kvm_frame_exchange_take(frames, LIB_NULL);
    lib_test_assert(latest && runos_frame_current(frames, latest));
    kvm_frame_exchange_finish(frames, LIB_TRUE);
    kvm_frame_exchange_invalidate(frames);
    lib_test_assert(!runos_frame_current(frames, latest));
    capture(frames, LIB_TRUE);
    for (lib_size i = 0; i < RUNOS_DISPLAY_WIDTH * RUNOS_DISPLAY_HEIGHT; ++i)
        pixels[i] = 0xffffffu;
    capture(frames, LIB_TRUE);
    formats(frames);
    video_plane(frames);
    packed_colors(frames);
    kvm_frame_exchange_destroy(frames);
    return 0;
}
