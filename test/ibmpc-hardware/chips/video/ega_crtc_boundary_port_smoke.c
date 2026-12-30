#include "video_test.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"


#define IBMPC_HARDWARE_TEST_CHIPS_VIDEO__CRTC_ADJACENT_INDEX 0x12u

_Static_assert(IBMPC_HARDWARE_TEST_CHIPS_VIDEO__CRTC_ADJACENT_INDEX < IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT,
    "adjacent CRTC test index must fit the VADP CRTC register bank");

static lib_u8 ibmpc_hardware_test_chips_video_test_ega_crtc_read(ibmpc_hardware_chips_video_device *port, lib_u8 index)
{
    lib_u8 value = 0xa5u;

    ibmpc_hardware_test_chips_video_test_write(port, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, index);
    return ibmpc_hardware_chips_video_register_read(port, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA,
        &value) == LIB_STATUS_OK ? value : 0xffu;
}

lib_i32 main(void)
{
    const ibmpc_hardware_chips_video_ega_sequencer_config sequencer = {
        IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x02u, LIB_TRUE
    };
    const ibmpc_hardware_chips_video_ega_controller_config controllers = {
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x05u, 0x00u, 0xffu },
        { 0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x01u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    ibmpc_hardware_chips_video_device *vadp = LIB_NULL;
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u8 mode;
    lib_u8 color;
    lib_u8 index;
    static const lib_u8 masks[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_REGISTER_COUNT] = {
        0xffu, 0xffu, 0xffu, 0x7fu, 0xffu, 0xffu, 0xffu, 0x3fu,
        0x1fu, 0x1fu, 0x1fu, 0x7fu, 0xffu, 0xffu, 0xffu, 0xffu,
        0xffu, 0x3fu, 0xffu, 0xffu, 0x1fu, 0xffu, 0x1fu, 0xffu,
        0xffu
    };
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_chips_video_configure_ega_sequencer(vadp,
        &sequencer) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_video_configure_ega_controllers(vadp,
        &controllers) != LIB_STATUS_OK;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 2u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, 0x0fu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x05u);
    (void)ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x30u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x01u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x1au);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR, 0x35u);
    mode = ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE);
    color = ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR);
    vadp->data.crtc[IBMPC_HARDWARE_TEST_CHIPS_VIDEO__CRTC_ADJACENT_INDEX] = 0x5du;
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x01u, 0x4fu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x07u, 0x02u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x13u, 0x28u);

    failed |= ibmpc_hardware_test_chips_video_test_ega_crtc_read(vadp, 0x13u) != 0xa5u ||
        vadp->data.crtc[0x13u] != 0x28u ||
        vadp->data.crtc[IBMPC_HARDWARE_TEST_CHIPS_VIDEO__CRTC_ADJACENT_INDEX] != 0x5du ||
        ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE) != mode ||
        ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR) != color;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, LIB_NULL, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X350X16;

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x07u, 0x00u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x12u, 0xc7u);
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, LIB_NULL, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_640X200X16 ||
        snapshot.pixel_width != 640u || snapshot.pixel_height != 200u;

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x01u, 0x27u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x13u, 0x14u);
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, LIB_NULL, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16;

    for (index = 0u; index <= IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST; ++index) {
        ibmpc_hardware_test_chips_video_test_crtc_write(vadp, index, 0xffu);
        failed |= vadp->data.crtc[index] != masks[index] ||
            ibmpc_hardware_test_chips_video_test_ega_crtc_read(vadp, index) !=
            (index >= 0x0cu && index <= 0x0fu ? masks[index] : 0xa5u);
    }
    ibmpc_hardware_chips_video_reset(vadp);
    failed |= vadp->data.crtc[IBMPC_HARDWARE_CHIPS_VIDEO_CRTC_EGA_LAST] != 0u ||
        vadp->data.crtc[0x17u] != 0u || vadp->data.crtc[0x0au] != 6u ||
        vadp->data.crtc[0x0bu] != 7u;

    ibmpc_hardware_chips_video_destroy(vadp);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "EGA-CRTC-BOUNDARY:FAIL\n");
        return 1;
    }
    lib_c_printf("EGA-CRTC-BOUNDARY:OK\n");
    return 0;
}
