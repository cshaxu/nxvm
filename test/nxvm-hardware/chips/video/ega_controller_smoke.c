#include "video_test.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"


lib_i32 main(void)
{
    const nxvm_hardware_chips_video_ega_sequencer_config sequencer = {
        NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, NXVM_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x02u, LIB_FALSE
    };
    const nxvm_hardware_chips_video_ega_controller_config controllers = {
        { 0xf0u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0xf5u, 0x00u, 0xffu },
        { 0xffu, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x01u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    nxvm_hardware_chips_video_device *vadp = LIB_NULL;
    lib_u64 dirty_generation;
    lib_i32 failed = 0;

    if (nxvm_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    failed |= nxvm_hardware_chips_video_configure_ega_sequencer(vadp, &sequencer) != LIB_STATUS_OK;
    failed |= nxvm_hardware_chips_video_configure_ega_controllers(vadp, &controllers) != LIB_STATUS_OK;

    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX) ||
        vadp->data.graphics_index != 0u;
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics[0] != 0u;
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics[6] != 0x05u;
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 0u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics[0] != 0u;
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0xffu);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics[6] != 0x0fu;
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 31u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0xa5u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics[6] != 0x0fu;
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics[6] != 0x0fu;

    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x00u);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp, 0x000a0000u,
        0x00020000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp,
        0x000c0000u, 1u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x05u);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp, 0x000a0000u,
        0x00010000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp,
        0x000b0000u, 1u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x09u);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp, 0x000b0000u,
        0x00008000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp,
        0x000a0000u, 1u);
    dirty_generation = vadp->data.dirty_generation;
    nxvm_hardware_chips_video_notify_memory_write(vadp, 0x000b0000u, 1u);
    failed |= vadp->data.dirty_generation != dirty_generation + 1u;
    dirty_generation = vadp->data.dirty_generation;
    nxvm_hardware_chips_video_notify_memory_write(vadp, 0x000a0000u, 1u);
    failed |= vadp->data.dirty_generation != dirty_generation;
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x0du);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp, 0x000b8000u,
        0x00008000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp,
        0x000b0000u, 1u);

    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x31u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0xffu);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA) ||
        vadp->data.attribute[17] != 0x3fu ||
        !vadp->data.attribute_display_enabled;
    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x00u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA) ||
        vadp->data.attribute[0] != 0x3fu;
    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x12u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0xf5u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA) ||
        vadp->data.attribute[18] != 0x35u;
    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x1fu);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0xffu);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA) ||
        vadp->data.attribute[18] != 0x35u;
    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x12u);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA) ||
        vadp->data.attribute[18] != 0x35u;

    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x10u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0xffu);
    failed |= vadp->data.attribute[16] != 0x0fu;
    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x13u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0xffu);
    failed |= vadp->data.attribute[19] != 0x0fu;
    (void)nxvm_hardware_test_chips_video_test_read(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x14u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0xffu);
    failed |= vadp->data.attribute[20] != 0u;

    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 2u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, 0x05u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 5u);
    nxvm_hardware_test_chips_video_test_write(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x03u);
    /* Non-planar RAM round trip remains a board receiver assertion. */

    nxvm_hardware_chips_video_reset(vadp);
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX) ||
        !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA) ||
        vadp->data.sequencer_index != 0u || vadp->data.sequencer[0] != 0x03u;
    failed |= !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX) ||
        !nxvm_hardware_test_chips_video_test_write_only(vadp, NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA) ||
        vadp->data.graphics_index != 0u || vadp->data.graphics[0] != 0u;

    if (failed) {
        lib_c_fprintf(lib_c_stderr,
            "EGA-CONTROLLER:FAIL graphics=%02x,%02x attr=%02x phase=%d\n",
            vadp->data.graphics[0], vadp->data.graphics[6], vadp->data.attribute[0],
            vadp->data.attribute_data_phase);
        nxvm_hardware_chips_video_destroy(vadp);
        return 1;
    }
    nxvm_hardware_chips_video_destroy(vadp);
    lib_c_printf("EGA-CONTROLLER:PORT:OK\n");
    lib_c_printf("COMMON-OWNER:OK\n");
    return 0;
}
