#include "machine/driver_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/text_interface.h"

int app_runos_test_machine_gpu(void);

static app_runos_machine_history app_runos_test_machine_history;

static void app_runos_test_machine_match_indexed(void *context, const void *latest)
{
    const void **candidate = context;
    if (*candidate != latest) *candidate = LIB_NULL;
}

static lib_bool app_runos_test_machine_frame_current(kvm_base_frame_exchange *frames, const kvm_types_window_frame_storage *writer)
{
    const void *candidate = writer;
    return kvm_base_frame_exchange_observe_latest(frames, app_runos_test_machine_match_indexed, &candidate) && candidate;
}

static lib_u32 app_runos_test_machine_pixels[IBMPC_HARDWARE_CHIPS_SVGA_WIDTH * IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT];

static void app_runos_test_machine_capture(kvm_base_frame_exchange *frames, lib_bool expected)
{
    lib_bool produced;
    kvm_types_window_frame_storage *writer = kvm_base_frame_exchange_writer(frames);
    const ibmpc_hardware_chips_svga_raster raster = {app_runos_test_machine_pixels, LIB_NULL, IBMPC_HARDWARE_CHIPS_SVGA_WIDTH, IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT, IBMPC_HARDWARE_CHIPS_SVGA_WIDTH, 32u};
    lib_test_assert(app_runos_machine_scanout(&app_runos_test_machine_history, writer,
        &raster, LIB_NULL, LIB_NULL, &produced) == LIB_STATUS_OK);
    lib_test_assert(produced == expected);
    if (!produced) return;
    lib_test_assert(kvm_base_window_frame_validate(&writer->frame) == LIB_STATUS_OK);
    for (lib_size i = 0; i < IBMPC_HARDWARE_CHIPS_SVGA_WIDTH * IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT; ++i)
        lib_test_assert(writer->frame.graphics->pixels[i] == (app_runos_test_machine_pixels[i] & 0xffffffu));
    lib_test_assert(!app_runos_test_machine_frame_current(frames, writer));
    writer->frame.sequence = 1;
    kvm_base_frame_exchange_publish(frames);
    lib_test_assert(app_runos_test_machine_frame_current(frames, writer));
}

static void app_runos_test_machine_handoff(void)
{
    app_runos_machine_heartbeat clock = {0};
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    lib_test_assert(app_runos_machine_vga_transition(&clock, LIB_STATUS_UNSUPPORTED));
    clock.target_ticks = IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS - 1u;
    lib_test_assert(app_runos_machine_vga_transition(&clock, LIB_STATUS_UNSUPPORTED));
    ++clock.target_ticks;
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    lib_test_assert(!app_runos_machine_vga_transition(&clock, LIB_STATUS_UNSUPPORTED));
    lib_test_assert(!app_runos_machine_vga_transition(&clock, LIB_STATUS_OK));
    lib_test_assert(app_runos_machine_vga_transition(&clock, LIB_STATUS_UNSUPPORTED));
    lib_test_assert(!app_runos_machine_vga_transition(&clock, LIB_STATUS_IO_ERROR));
}

static void app_runos_test_machine_viewport(void)
{
    app_runos_machine_heartbeat clock = {0};
    lib_test_assert(app_runos_machine_viewport_ready(&clock, LIB_TRUE));
    lib_test_assert(!app_runos_machine_viewport_ready(&clock, LIB_FALSE));
    clock.wait_us = 10000u;
    clock.target_ticks = IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS - 1500100u;
    lib_test_assert(app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 1501u);
    clock.target_ticks = IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS - 1u;
    lib_test_assert(!app_runos_machine_viewport_ready(&clock, LIB_TRUE));
    ++clock.target_ticks;
    lib_test_assert(app_runos_machine_viewport_ready(&clock, LIB_TRUE));
    lib_test_assert(!app_runos_machine_viewport_ready(&clock, LIB_TRUE));
    lib_test_assert(!app_runos_machine_viewport_ready(&clock, LIB_FALSE));
    clock.target_ticks += IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS;
    lib_test_assert(app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == clock.wait_us);
    lib_test_assert(app_runos_machine_viewport_ready(&clock, LIB_TRUE));
}

static void app_runos_test_machine_deadline(void)
{
    app_runos_machine_heartbeat clock = {0};
    lib_test_assert(!app_runos_machine_deadline_crossed(&clock, 1000u));
    clock.device_deadline = 1000u;
    lib_test_assert(!app_runos_machine_deadline_crossed(&clock, 999u));
    lib_test_assert(app_runos_machine_deadline_crossed(&clock, 1000u));
    lib_test_assert(app_runos_machine_deadline_crossed(&clock, 1200u));
    clock.device_deadline = 2000u;
    lib_test_assert(!app_runos_machine_deadline_crossed(&clock, 1200u));
    clock.wait_us = 100u;
    clock.device_budget_us = 977u;
    lib_test_assert(app_runos_machine_budget_us(&clock, 100u, LIB_TRUE, LIB_FALSE) == 977u);
    lib_test_assert(app_runos_machine_budget_us(&clock, 80u, LIB_TRUE, LIB_FALSE) == 80u);
    lib_test_assert(app_runos_machine_budget_us(&clock, 100u, LIB_TRUE, LIB_TRUE) == 100u);
    lib_test_assert(app_runos_machine_budget_us(&clock, 100u, LIB_FALSE, LIB_FALSE) == 1000u);
    clock.device_budget_us = 5000u;
    lib_test_assert(app_runos_machine_budget_us(&clock, 100u, LIB_TRUE, LIB_FALSE) == 4000u);
    clock.device_budget_us = 0u;
    lib_test_assert(app_runos_machine_budget_us(&clock, 100u, LIB_TRUE, LIB_FALSE) == 100u);
}

static void app_runos_test_machine_retrace_wake(void)
{
    app_runos_machine_heartbeat clock = {.wait_us = 600u, .target_ticks = 1000000u,
        .device_deadline = 1600000u, .next_video = 1723001u};
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 600u, LIB_TRUE) == 124u);
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 600u, LIB_FALSE) == 600u);
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 200u, LIB_TRUE) == 200u);
    clock.next_video = clock.device_deadline + 1u;
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 600u, LIB_TRUE) == 1u);
    clock.next_video = clock.device_deadline;
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 600u, LIB_TRUE) == 600u);
    clock.next_video += 600000u;
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 600u, LIB_TRUE) == 600u);
    clock.device_deadline += 500000u;
    clock.wait_us = 1100u;
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 1100u, LIB_TRUE) == 1100u);
    clock.target_ticks = clock.device_deadline;
    clock.wait_us = 600u;
    lib_test_assert(app_runos_machine_retrace_wake_us(&clock, 600u, LIB_TRUE) == 600u);
}

static void app_runos_test_machine_pacing(void)
{
    app_runos_machine_heartbeat clock = {.wait_us = 10000u};
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    clock.target_ticks = 15000000u;
    lib_test_assert(!app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 10000u);
    lib_test_assert(app_runos_machine_frame_wait_us(&clock, LIB_TRUE) == 1667u);
    clock.motion_frames = 2u;
    lib_test_assert(app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 1667u);
    clock.wait_us = 1000u;
    lib_test_assert(app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 1000u);
    clock.target_ticks = 20000000u;
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && clock.next_video == 33333334u);
    clock.target_ticks = 99000000u;
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && clock.next_video == 100000002u);
    lib_test_assert(!app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && !clock.motion_frames);
}

static void app_runos_test_machine_keyboard_pacing(void)
{
    app_runos_machine_heartbeat clock = {.wait_us = 10000u};
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    app_runos_machine_key_activity(&clock, LIB_FALSE);
    lib_test_assert(clock.wait_us == 1000u);
    clock.wait_us = 10000u;
    clock.target_ticks = 3000000u;
    app_runos_machine_key_activity(&clock, LIB_FALSE);
    lib_test_assert(!app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 1000u);
    clock.wait_us = 10000u; /* Device deadline after the serial edge. */
    clock.target_ticks = 4000000u;
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && !app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    lib_test_assert(clock.next_video == 16666667u && app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 4000u);
    clock.target_ticks = 16666667u;
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && clock.next_video == 33333334u);
    clock.target_ticks = 35000000u;
    lib_test_assert(app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS) && app_runos_machine_frame_wait_us(&clock, LIB_FALSE) == 10000u);
    clock.target_ticks = 40000000u;
    lib_test_assert(!app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    app_runos_machine_key_activity(&clock, LIB_FALSE);
    app_runos_machine_key_activity(&clock, LIB_TRUE);
    lib_test_assert(clock.wait_us == 1000u && !clock.key_until);
    clock.wait_us = 10000u;
    clock.target_ticks += 4000000u;
    lib_test_assert(!app_runos_machine_frame_due(&clock, IBMPC_HARDWARE_CHIPS_SVGA_FRAME_NS));
    lib_test_assert(app_runos_machine_frame_wait_us(&clock, LIB_TRUE) == 6001u);
}

void app_runos_test_machine_window_roundtrip(lib_u32 *pixels);

static void app_runos_test_machine_partial_rows(void)
{
    const unsigned offsets[] = {0, 64, 2 * 199 + 194, 199 + 63, 127, 128, 129};
    lib_u32 pixels[3 * 199] = {0};
    kvm_types_window_frame_storage slots[2] = {0};
    app_runos_machine_history history = {0};
    ibmpc_hardware_chips_svga_raster raster = {pixels, LIB_NULL, 195, 3, 199, 32u};
    lib_bool produced;
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(*offsets); ++i) {
        kvm_types_window_frame_storage *writer = slots + i % 2;
        if (i == 5) kvm_base_window_frame_release(writer);
        pixels[offsets[i]] = i + 1;
        lib_test_assert(app_runos_machine_scanout(&history, writer, &raster, LIB_NULL, LIB_NULL,
            &produced) == LIB_STATUS_OK && produced);
        writer->frame.sequence = i + 1;
        for (unsigned y = 0; y < raster.height; ++y)
            for (unsigned x = 0; x < raster.width; ++x)
                lib_test_assert(writer->frame.graphics->pixels[y * raster.width + x] ==
                    pixels[y * raster.stride + x]);
    }
    pixels[195] = 1;
    pixels[2 * 199 + 194] |= 0xff000000u;
    lib_test_assert(app_runos_machine_scanout(&history, slots, &raster, LIB_NULL, LIB_NULL,
        &produced) == LIB_STATUS_OK && !produced);
    raster.width = 63;
    lib_test_assert(app_runos_machine_scanout(&history, slots, &raster, LIB_NULL, LIB_NULL,
        &produced) == LIB_STATUS_OK && produced);
    kvm_base_window_frame_release(slots);
    kvm_base_window_frame_release(slots + 1);
    kvm_base_window_frame_release(&history.previous);
}

static void app_runos_test_machine_columns(void)
{
    enum { width = 195, rows = 3, pitch = width * 4, bytes = pitch * rows };
    lib_u32 pixels[width * rows] = {0};
    ibmpc_hardware_chips_svga_raster view = {pixels, LIB_NULL, width, rows, width, 32u};
    app_runos_board_damage damage = {.bytes = bytes, .pitch = pitch};
    app_runos_machine_history history = {0};
    kvm_types_window_frame_storage writers[2] = {0};
    const unsigned spans[] = {64, 65, 129, 64, 65, 129};
    lib_bool produced;
    for (unsigned i = 0; i < sizeof(spans) / sizeof(spans[0]); ++i) {
        kvm_types_window_frame_storage *writer = &writers[i % 2];
        pixels[width + 3] = i + 1;
        pixels[width + 2 + spans[i]] = i + 1;
        app_runos_board_written(&damage, pitch + 12, pitch, spans[i] * 4, 1);
        lib_test_assert(app_runos_machine_scanout(&history, writer, &view, LIB_NULL,
            &damage, &produced) == LIB_STATUS_OK && produced);
        writer->frame.sequence = i + 1;
        for (unsigned x = 0; x < width * rows; ++x) {
            lib_test_assert(history.previous.frame.graphics->pixels[x] == pixels[x]);
            lib_test_assert(writer->frame.graphics->pixels[x] == pixels[x]);
        }
    }
    pixels[width + 67] ^= 0xff000000u;
    app_runos_board_written(&damage, pitch + 12, pitch, 65 * 4, 1);
    lib_test_assert(app_runos_machine_scanout(&history, &writers[0], &view, LIB_NULL,
        &damage, &produced) == LIB_STATUS_OK && !produced);
    kvm_base_window_frame_release(&writers[0]);
    kvm_base_window_frame_release(&writers[1]);
    kvm_base_window_frame_release(&history.previous);
}

static void app_runos_test_machine_primary_pair(lib_u16 padding)
{
    lib_u32 pixels[34] = {0};
    const unsigned second = 16u + padding / 4u;
    ibmpc_hardware_chips_svga_raster view = {pixels, LIB_NULL, 4, 4, 4, 32u};
    kvm_types_window_frame_storage writer = {0};
    app_runos_machine_history history = {0};
    app_runos_board_damage damage = {.bytes = 64, .pitch = 16, .padding = padding,
        .end = {64, 64}, .right = {16, 16}};
    lib_bool produced;
    for (unsigned i = 0; i < 7; ++i) {
        if (i == 2) {
            pixels[15] = 1;
            pixels[second] = 2;
            app_runos_board_written(&damage, 60, 0, 8u + padding, 1);
            lib_test_assert(damage.left[0] == 0 && damage.right[0] == 16);
            lib_test_assert(damage.first[0] == 60 && damage.end[0] == 64);
            lib_test_assert(damage.first[1] == 0 && damage.end[1] == 4);
        }
        if (i == 5) {
            pixels[15] = pixels[second] = 0;
            app_runos_board_written(&damage, 0, 0, sizeof(pixels), 1);
        }
        damage.current = i % 2;
        view.pixels = pixels + damage.current * second;
        lib_test_assert(app_runos_machine_scanout(&history, &writer, &view, LIB_NULL,
            &damage, &produced) == LIB_STATUS_OK);
        lib_test_assert(produced == (i != 1 && i != 6));
        for (unsigned x = 0; x < 16; ++x)
            lib_test_assert(history.previous.frame.graphics->pixels[x] == pixels[x + damage.current * second]);
    }
    /* An unaligned two-row write straddles two pixels per row.
     * Switching back must erase both columns from the peer too. */
    pixels[1] = 0x030000u;
    pixels[6] = 4;
    app_runos_board_written(&damage, 6, 16, 3, 2);
    lib_test_assert(damage.left[0] == 6 && damage.right[0] == 9);
    for (unsigned i = 0; i < 2; ++i) {
        damage.current = i;
        view.pixels = pixels + i * second;
        lib_test_assert(app_runos_machine_scanout(&history, &writer, &view, LIB_NULL,
            &damage, &produced) == LIB_STATUS_OK && produced);
        for (unsigned x = 0; x < 16; ++x)
            lib_test_assert(history.previous.frame.graphics->pixels[x] == pixels[x + i * second]);
    }
    if (padding) {
        app_runos_board_written(&damage, 64, 0, padding, 1);
        lib_test_assert(!damage.end[1]);
    }
    app_runos_board_written(&damage, 68u + padding, 16, 4, 2);
    lib_test_assert(damage.left[1] == 4 && damage.right[1] == 8);
    app_runos_board_written(&damage, 68u + padding, 8, 4, 2);
    lib_test_assert(damage.left[1] == 0 && damage.right[1] == 16);
    kvm_base_window_frame_release(&writer);
    kvm_base_window_frame_release(&history.previous);
}

int main(int argc, char **argv)
{
    if (argc == 2 && !lib_text_compare(argv[1], "gpu")) return app_runos_test_machine_gpu();
    app_runos_test_machine_partial_rows();
    app_runos_test_machine_primary_pair(0);
    app_runos_test_machine_primary_pair(8);
    app_runos_test_machine_columns();
    app_runos_test_machine_window_roundtrip(app_runos_test_machine_pixels);
    app_runos_test_machine_handoff();
    app_runos_test_machine_viewport();
    app_runos_test_machine_deadline();
    app_runos_test_machine_retrace_wake();
    app_runos_test_machine_pacing();
    app_runos_test_machine_keyboard_pacing();
    kvm_base_frame_exchange *frames;
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_window_frame_storage),
        kvm_base_window_frame_retire, &frames) == LIB_STATUS_OK);
    app_runos_test_machine_capture(frames, LIB_TRUE);
    app_runos_test_machine_capture(frames, LIB_FALSE);
    app_runos_test_machine_pixels[0] = 0xff000000u;
    app_runos_test_machine_capture(frames, LIB_FALSE);
    const kvm_types_window_frame_storage *held = kvm_base_frame_exchange_take(frames, LIB_NULL);
    lib_test_assert(held);
    app_runos_test_machine_pixels[0] = 0xff123456u;
    app_runos_test_machine_capture(frames, LIB_TRUE);
    app_runos_test_machine_pixels[IBMPC_HARDWARE_CHIPS_SVGA_WIDTH * IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT - 1] = 1u;
    app_runos_test_machine_capture(frames, LIB_TRUE);
    app_runos_test_machine_pixels[IBMPC_HARDWARE_CHIPS_SVGA_WIDTH] = 0x80ff00u;
    app_runos_test_machine_capture(frames, LIB_TRUE);
    lib_test_assert(held->frame.graphics->pixels[0] == 0u);
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    app_runos_test_machine_capture(frames, LIB_FALSE);
    const kvm_types_window_frame_storage *latest = kvm_base_frame_exchange_take(frames, LIB_NULL);
    lib_test_assert(latest && app_runos_test_machine_frame_current(frames, latest));
    kvm_base_frame_exchange_finish(frames, LIB_TRUE);
    kvm_base_frame_exchange_invalidate(frames);
    kvm_base_window_frame_release(&app_runos_test_machine_history.previous);
    lib_test_assert(!app_runos_test_machine_frame_current(frames, latest));
    app_runos_test_machine_capture(frames, LIB_TRUE);
    for (lib_size i = 0; i < IBMPC_HARDWARE_CHIPS_SVGA_WIDTH * IBMPC_HARDWARE_CHIPS_SVGA_HEIGHT; ++i)
        app_runos_test_machine_pixels[i] = 0xffffffu;
    app_runos_test_machine_capture(frames, LIB_TRUE);
    kvm_base_window_frame_release(&app_runos_test_machine_history.previous);
    kvm_base_frame_exchange_destroy(frames);
    return 0;
}
