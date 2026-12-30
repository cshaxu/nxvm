#include "video_test.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"


static lib_i32 ibmpc_hardware_test_chips_video_cga_write_byte(ibmpc_hardware_chips_video_device *video,
    lib_u32 offset, lib_u8 value)
{
    return ibmpc_hardware_chips_video_memory_write(video, IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_CGA,
        IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE + offset, &value,
        sizeof(value)) == LIB_STATUS_OK;
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_video_device *vadp = LIB_NULL;
    ibmpc_hardware_chips_video_memory_reader reader = {ibmpc_hardware_test_chips_video_test_cga_read, LIB_NULL};
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_hardware_chips_video_snapshot_observation observation;
    lib_u64 generation;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    reader.context = vadp;
    failed |= ibmpc_hardware_chips_video_configure_cga_memory(vadp, &ibmpc_hardware_chips_video_cga_aperture) != LIB_STATUS_OK;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x00u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x38u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) != 0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0eu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0xffu);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) != 0x3fu;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0xeeu);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) != 0x3fu;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x10u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0xffu);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) != 0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_RESET, 0u);
    failed |= (ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) & 0x02u) != 0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET, 0u);
    failed |= (ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) & 0x02u) == 0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_RESET, 0u);
    failed |= (ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) & 0x02u) != 0u;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0au);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR, 0x00u);
    failed |= !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0u, 0x1bu);
    failed |= !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0x2000u, 0xe4u);
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK;
    failed |= snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4 ||
        snapshot.pixel_width != 320u || snapshot.pixel_height != 200u;
    failed |= snapshot.pixels[0] != 0u || snapshot.pixels[1] != 1u ||
        snapshot.pixels[2] != 2u || snapshot.pixels[3] != 3u;
    failed |= snapshot.pixels[320u] != 3u || snapshot.pixels[321u] != 2u ||
        snapshot.pixels[322u] != 1u || snapshot.pixels[323u] != 0u;
    failed |= snapshot.palette_rgb[0] != 0x000000u ||
        snapshot.palette_rgb[1] != 0x00aa00u ||
        snapshot.palette_rgb[2] != 0xaa0000u ||
        snapshot.palette_rgb[3] != 0xaa5500u || !snapshot.buffer_changed;
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_FALSE, 0u, &observation);
    generation = observation.generation;
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_TRUE, generation, &observation);
    failed |= !observation.generation_reliable || observation.capture_required;
    failed |= !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0u, 0xe4u);
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_TRUE, generation, &observation);
    failed |= !observation.generation_reliable || !observation.capture_required ||
        observation.generation == generation;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR, 0x20u);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK;
    failed |= snapshot.palette_rgb[1] != 0x00aaaau ||
        snapshot.palette_rgb[2] != 0xaa00aau ||
        snapshot.palette_rgb[3] != 0xaaaaaau || !snapshot.buffer_changed;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR, 0x10u);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[1] != 0x55ff55u ||
        snapshot.palette_rgb[2] != 0xff5555u ||
        snapshot.palette_rgb[3] != 0xffff55u || !snapshot.buffer_changed;

    {
        static const lib_u8 modes[] = {0x0au, 0x1au};

        failed |= !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0u, 0x1bu) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 2u, 0x55u) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0x1ffeu, 0x90u) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0x2000u, 0xe4u) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0x2002u, 0xaau) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0x3ffeu, 0x60u) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 78u, 0xc0u) ||
            !ibmpc_hardware_test_chips_video_cga_write_byte(vadp, 0x204eu, 0x40u);
        for (lib_size mode = 0u; mode < sizeof(modes); ++mode) {
            const lib_u32 width = mode == 0u ? 320u : 640u;

            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, modes[mode]);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0du);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 1u);
            failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
                !snapshot.buffer_changed || snapshot.pixels[0] != (mode == 0u ? 1u : 0u) ||
                snapshot.pixels[1] != 1u ||
                snapshot.pixels[width] != (mode == 0u ? 2u : 1u);
            failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
                snapshot.buffer_changed;

            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0cu);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x0fu);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0du);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0xffu);
            failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
                !snapshot.buffer_changed || snapshot.pixels[0] != (mode == 0u ? 2u : 1u) ||
                snapshot.pixels[width] != (mode == 0u ? 1u : 0u) ||
                snapshot.pixels[width * 2u] != (mode == 0u ? 3u : 1u) ||
                snapshot.pixels[width * 3u] != (mode == 0u ? 1u : 0u) ||
                snapshot.pixels[mode == 0u ? 9u : 19u] != 1u;

            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0cu);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x10u);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0du);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0u);
            failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
                !snapshot.buffer_changed || snapshot.pixels[0] != 0u ||
                snapshot.pixels[width] != (mode == 0u ? 3u : 1u);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0cu);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0u);
            failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
                !snapshot.buffer_changed;
            failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
                snapshot.buffer_changed;
        }
    }
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x1au);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2 ||
        snapshot.palette_rgb[0] != 0x000000u ||
        snapshot.palette_rgb[1] != 0x000000u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR, 0x1fu);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.palette_rgb[0] != 0x000000u ||
        snapshot.palette_rgb[1] != 0xffffffu || !snapshot.buffer_changed;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET, 0u);
    failed |= (ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) & 0x02u) == 0u;
    ibmpc_hardware_chips_video_reset(vadp);
    failed |= (ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) & 0x02u) != 0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0du);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK;
    failed |= snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_FALSE, 0u, &observation);
    generation = observation.generation;
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_TRUE, generation, &observation);
    failed |= !observation.generation_reliable || observation.capture_required;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x05u);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.characters[0] != 0x20u || snapshot.attributes[0] != 0u;

    ibmpc_hardware_chips_video_destroy(vadp);
    if (failed) return 1;
    lib_c_printf("CGA:PORT:OK\n");
    return 0;
}
