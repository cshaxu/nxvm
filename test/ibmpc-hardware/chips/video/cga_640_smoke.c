#include "video_test.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"


lib_i32 main(void)
{
    ibmpc_hardware_chips_video_device *vadp = LIB_NULL;
    ibmpc_hardware_test_chips_video_test_backing backing = {0};
    const ibmpc_hardware_chips_video_memory_reader reader = {ibmpc_hardware_test_chips_video_test_backing_read, &backing};
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u8 pixel = 0xa0u;
    lib_u32 status;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x1au);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR, 0x0cu);
    failed |= ibmpc_hardware_test_chips_video_test_backing_write(&backing,
        IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE, &pixel,
        sizeof(pixel)) != LIB_STATUS_OK;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    pixel = 0x40u;
    failed |= ibmpc_hardware_test_chips_video_test_backing_write(&backing,
        IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_BASE + 0x2000u, &pixel,
        sizeof(pixel)) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2 ||
        snapshot.pixel_width != 640u || snapshot.pixel_height != 200u ||
        snapshot.pixels[0] != 1u || snapshot.pixels[1] != 0u ||
        snapshot.pixels[2] != 1u || snapshot.pixels[3] != 0u ||
        snapshot.pixels[640u] != 0u || snapshot.pixels[641u] != 1u ||
        snapshot.palette_rgb[0] != 0u || snapshot.palette_rgb[1] != 0xff5555u;
    status = ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != status;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x12u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x05u);
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    ibmpc_hardware_chips_video_destroy(vadp);
    if (failed) return 1;
    lib_c_printf("CGA-640:PORT:OK\n");
    return 0;
}
