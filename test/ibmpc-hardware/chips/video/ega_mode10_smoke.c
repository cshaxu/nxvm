#include "video_test.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"


#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_WIDTH 640u
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT 350u
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_ROW_BYTES 80u
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_START_WORD 1u
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_START_BYTE (IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_START_WORD * 2u)
#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_LAST_ROW_OFFSET \
    (IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_START_BYTE + (IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT - 1u) * \
        IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_ROW_BYTES)

lib_i32 main(void)
{
    const ibmpc_hardware_chips_video_ega_sequencer_config sequencer = {
        IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x06u, LIB_TRUE
    };
    const ibmpc_hardware_chips_video_ega_controller_config controllers = {
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x05u, 0x00u, 0xffu },
        { 0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x01u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    ibmpc_hardware_chips_video_device *vadp = LIB_NULL;
    ibmpc_hardware_test_chips_video_test_backing backing = {0};
    const ibmpc_hardware_chips_video_memory_reader reader = {ibmpc_hardware_test_chips_video_test_backing_read, &backing};
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u8 plane;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_chips_video_configure_ega_sequencer(vadp, &sequencer) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_video_configure_ega_controllers(vadp, &controllers) != LIB_STATUS_OK;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL, 3u);

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x13u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x28u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x13u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA) != 0u ||
        vadp->data.crtc[0x13u] != 0x28u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x01u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x4fu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x07u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x12u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x17u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0xe3u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x18u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0xffu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x12u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x5du);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0cu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x00u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0du);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_START_BYTE);

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 2u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, 0x0fu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x05u);
    (void)ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x30u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x01u);
    for (plane = 0u; plane < IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PLANES; ++plane) {
        ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 2u);
        ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, (lib_u8)(1u << plane));
        failed |= !ibmpc_hardware_test_chips_video_test_planar_write(vadp,
            IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE + IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_START_BYTE,
            0x80u);
        failed |= !ibmpc_hardware_test_chips_video_test_planar_write(vadp,
            IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE + IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_LAST_ROW_OFFSET,
            0x80u);
    }
    (void)ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x2fu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x0cu);

    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK;
    failed |= snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16 ||
        snapshot.pixel_width != IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_WIDTH ||
        snapshot.pixel_height != IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT ||
        IBMPC_HARDWARE_CHIPS_VIDEO_PIXEL_CAPACITY <
            IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_WIDTH * IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT ||
        snapshot.pixels[0] != 15u ||
        snapshot.pixels[(IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT - 1u) * IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_WIDTH] != 15u ||
        snapshot.palette_rgb[15] != 0xaa0055u;

    (void)ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x0fu);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16 ||
        snapshot.pixel_width != IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_WIDTH ||
        snapshot.pixel_height != IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT || !snapshot.buffer_changed ||
        snapshot.pixels[0] != 0u ||
        snapshot.pixels[(IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_HEIGHT - 1u) * IBMPC_HARDWARE_TEST_CHIPS_VIDEO__EGA_MODE10_WIDTH] != 0u;

    {
        ibmpc_hardware_chips_video_snapshot *saved = lib_allocate_zero(1u, sizeof(*saved));
        const lib_u64 generation = vadp->data.captured_generation;

        if (saved == LIB_NULL) return 1;
        lib_memory_copy(saved, &snapshot, sizeof(snapshot));
        ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x01u);
        ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, 0x00u);
        failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_UNSUPPORTED ||
            lib_memory_compare(saved, &snapshot, sizeof(snapshot)) != 0 ||
            vadp->data.captured_generation != generation;
        lib_release(saved);
    }

    ibmpc_hardware_chips_video_destroy(vadp);

    if (!failed) {
        lib_c_printf("EGA-MODE10:CONTRACT:OK\n");
        return 0;
    }
    lib_c_fprintf(lib_c_stderr, "EGA-MODE10:CONTRACT:FAIL\n");
    return 1;
}
