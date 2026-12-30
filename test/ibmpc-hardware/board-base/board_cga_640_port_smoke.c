#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "video_fixture.h"
#include "ibmpc-hardware/board-base/vadp.h"

lib_i32 main(void)
{
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_vadp vadp;
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u8 pixel = 0xa0u;
    lib_u32 status;
    lib_i32 failed = 0;
    machine = ibmpc_hardware_test_board_base_video_create(&vadp);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03d8u, 0x1au);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03d9u, 0x0cu);
    failed |= x86_core_base_machine_memory_write(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_VIDEO_BASE, &pixel,
        sizeof(pixel)) != LIB_STATUS_OK;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    pixel = 0x40u;
    failed |= x86_core_base_machine_memory_write(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_VIDEO_BASE + 0x2000u, &pixel,
        sizeof(pixel)) != LIB_STATUS_OK;
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_640X200X2 ||
        snapshot.pixel_width != 640u || snapshot.pixel_height != 200u ||
        snapshot.pixels[0] != 1u || snapshot.pixels[1] != 0u ||
        snapshot.pixels[2] != 1u || snapshot.pixels[3] != 0u ||
        snapshot.pixels[640u] != 0u || snapshot.pixels[641u] != 1u ||
        snapshot.palette_rgb[0] != 0u || snapshot.palette_rgb[1] != 0xff5555u;
    status = ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau) != status;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03d8u, 0x12u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03d8u, 0x05u);
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT;
    ibmpc_hardware_board_base_vadp_finalize(&vadp);
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("CGA-640:PORT:OK\n");
    return 0;
}
