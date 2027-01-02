#include "machine/driver_interface.h"
#include "lib/types/test_interface.h"

/* RunVBE acknowledges a resize. WDDM hides the primary while it owns
 * the output. Neither transition should expose the firmware frame. */
static void app_runos_test_machine_resize(app_runos_machine_engine *engine,
    kvm_types_window_frame_storage *writer, lib_u32 width, lib_u32 height)
{
    lib_bool produced;
    if (engine->linear_presented) {
        const kvm_types_window_graphics_frame *last = engine->history.previous.frame.graphics;
        const lib_u32 old_width = last->width, old_height = last->height;
        engine->display.resizing = !engine->display.control.active;
        ibmpc_hardware_chips_svga_write(&engine->display.chip, 0, 4, 0);
        for (unsigned i = 0; i < 2; ++i) {
            engine->clock.target_ticks = engine->clock.next_video;
            lib_test_assert(app_runos_machine_capture(engine, writer, &produced) == LIB_STATUS_OK);
            lib_test_assert(!produced && engine->linear_presented && engine->history.previous.frame.graphics == last);
            lib_test_assert(last->width == old_width && last->height == old_height);
        }
        engine->display.resizing = LIB_FALSE;
    }
    ibmpc_hardware_chips_svga_write(&engine->display.chip, 0, 4, (32u << 24) | (height << 12) | width);
    engine->clock.target_ticks = engine->clock.next_video;
    lib_test_assert(app_runos_machine_capture(engine, writer, &produced) == LIB_STATUS_OK);
    lib_test_assert(produced && engine->linear_presented && writer->frame.graphics && !writer->frame.text);
    lib_test_assert(writer->frame.graphics->width == width && writer->frame.graphics->height == height);
}

void app_runos_test_machine_window_roundtrip(lib_u32 *pixels)
{
    static app_runos_machine_engine engine;
    kvm_types_window_frame_storage writer = {0};
    engine.host = (emulator_machine *)&engine;
    engine.display.pci.bars[0].enabled = LIB_TRUE;
    engine.display.chip.pixels = pixels;
    engine.display.chip.bytes = IBMPC_HARDWARE_CHIPS_SVGA_MIN_BYTES;
    app_runos_test_machine_resize(&engine, &writer, 664, 521);
    app_runos_test_machine_resize(&engine, &writer, 1280, 649);
    app_runos_test_machine_resize(&engine, &writer, 664, 521);
    lib_test_assert(engine.display.control.sampled && !engine.display.control.damage.bytes);
    engine.display.chip.bank = 1;
    lib_bool bank_frame;
    engine.clock.target_ticks = engine.clock.next_video;
    lib_test_assert(app_runos_machine_capture(&engine, &writer, &bank_frame) == LIB_STATUS_OK);
    lib_test_assert(!bank_frame && !engine.display.control.sampled);
    engine.display.chip.bank = 0;
    engine.display.control.active = LIB_TRUE;
    app_runos_test_machine_resize(&engine, &writer, 1280, 649);
    app_runos_test_machine_resize(&engine, &writer, 664, 521);
    /* With no VP proof the last partial page must still be compared. */
    lib_bool produced;
    const lib_u32 last = 664u * 521u - 1u;
    lib_test_assert(engine.display.control.sampled);
    engine.gpu.last_flush_ms = GetTickCount64() - 1000u;
    pixels[last] ^= 1u;
    engine.clock.target_ticks = engine.clock.next_video;
    lib_test_assert(app_runos_machine_capture(&engine, &writer, &produced) == LIB_STATUS_OK);
    lib_test_assert(produced && writer.frame.graphics->pixels[last] == (pixels[last] & 0xffffffu));
    lib_test_assert(!engine.display.control.damage.bytes);
    engine.gpu.submitted = LIB_TRUE;
    engine.clock.target_ticks = engine.clock.next_video;
    lib_test_assert(app_runos_machine_capture(&engine, &writer, &produced) == LIB_STATUS_OK);
    lib_test_assert(engine.display.control.damage.bytes == sizeof(*pixels) * (last + 1u));
    const lib_u32 second = (last + 1u + 1023u) & ~1023u;
    pixels[second + last] = 2;
    for (unsigned i = 0; i < 2; ++i) {
        engine.display.control.surface = i ? 0 : second;
        engine.clock.target_ticks = engine.clock.next_video;
        lib_test_assert(app_runos_machine_capture(&engine, &writer, &produced) == LIB_STATUS_OK);
        lib_test_assert(produced && engine.display.control.damage.current == 1u - i);
        lib_test_assert(engine.display.control.damage.padding == (second - last - 1u) * sizeof(*pixels));
        lib_test_assert(writer.frame.graphics->pixels[last] == pixels[engine.display.control.surface + last]);
    }
    pixels[second + last] = 0;
    engine.gpu.submitted = LIB_FALSE;
    engine.display.control.gamma_enabled = LIB_TRUE;
    engine.clock.target_ticks = engine.clock.next_video;
    lib_test_assert(app_runos_machine_capture(&engine, &writer, &produced) == LIB_STATUS_OK);
    lib_test_assert(!engine.display.control.sampled && !writer.frame.graphics->pixels[last]);
    engine.display.control.gamma_enabled = LIB_FALSE;
    pixels[last] ^= 1u;
    engine.display.control.active = LIB_FALSE;
    app_runos_test_machine_resize(&engine, &writer, 994, 633);
    app_runos_test_machine_resize(&engine, &writer, 1280, 720);
    app_runos_test_machine_resize(&engine, &writer, 994, 633);
    kvm_base_window_frame_release(&engine.history.previous);
    kvm_base_window_frame_release(&writer);
}
