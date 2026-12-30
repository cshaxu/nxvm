#include "video_test.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"


static void ibmpc_hardware_test_chips_video_ega_write_crtc(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_register index_register,
    lib_u8 index, lib_u8 value)
{
    ibmpc_hardware_test_chips_video_test_write(video, index_register, index);
    ibmpc_hardware_test_chips_video_test_write(video, index_register == IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX ?
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA : IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA, value);
}

static lib_u8 ibmpc_hardware_test_chips_video_ega_read_crtc(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_register index_register,
    lib_u8 index)
{
    ibmpc_hardware_test_chips_video_test_write(video, index_register, index);
    return ibmpc_hardware_test_chips_video_test_read(video, index_register == IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX ?
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA : IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA);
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
    ibmpc_hardware_chips_video_snapshot_observation observation;
    const lib_u8 chain4_bytes[] = { 0x10u, 0x11u, 0x12u, 0x13u };
    lib_u8 first_status;
    lib_u8 second_status;
    lib_u64 vga_generation;
    lib_i32 failed = 0;

    if (ibmpc_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_chips_video_configure_ega_sequencer(vadp, &sequencer) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_video_configure_ega_controllers(vadp, &controllers) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_video_configure_ega_personality(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_video_configure_vga(vadp) != LIB_STATUS_OK;
    ibmpc_hardware_chips_video_reset(vadp);
    failed |= (ibmpc_hardware_test_chips_video_test_read(vadp,
        IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL) & 0x7fu) != 0u;
    first_status = ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    second_status = ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    /* The retained VGA status implementation has no complete Attribute-output
     * raster producer.  It must not fabricate diagnostic bits from read count. */
    failed |= (first_status & 0x30u) != (second_status & 0x30u);

    ibmpc_hardware_test_chips_video_ega_write_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX, 0x0eu, 0x12u);
    failed |= ibmpc_hardware_test_chips_video_ega_read_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX, 0x0eu) !=
        0x12u || ibmpc_hardware_test_chips_video_ega_read_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0eu) !=
        0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL,
        0x01u);
    ibmpc_hardware_test_chips_video_ega_write_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0eu, 0x34u);
    failed |= ibmpc_hardware_test_chips_video_ega_read_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, 0x0eu) !=
        0x34u || ibmpc_hardware_test_chips_video_ega_read_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX,
        0x0eu) != 0u;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS,
        0x03u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS,
        0x02u);
    failed |= vadp->data.ega_feature_control != 0x02u;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_WRITE_INDEX, 2u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 0x7fu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 0x15u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 0x2au);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_READ_INDEX, 2u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA) !=
        0x3fu || ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA) !=
        0x15u || ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA) !=
        0x2au;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL, 0xa5u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL) !=
        0xa5u;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX, 4u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA, 0x0eu);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 5u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x40u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX, 6u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA, 0x05u);
    (void)ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x30u);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x01u);
    failed |= ibmpc_hardware_chips_video_memory_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR,
        IBMPC_HARDWARE_CHIPS_VIDEO_EGA_APERTURE_BASE, chain4_bytes,
        sizeof(chain4_bytes)) != LIB_STATUS_OK;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_chips_video_capture_snapshot_from(vadp, LIB_NULL, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256 ||
        snapshot.pixel_width != 320u || snapshot.pixel_height != 200u ||
        snapshot.pixels[0] != 0x10u || snapshot.pixels[1] != 0x11u ||
        snapshot.pixels[2] != 0x12u || snapshot.pixels[3] != 0x13u;
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_FALSE, 0u, &observation);
    vga_generation = observation.generation;
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_TRUE, vga_generation, &observation);
    failed |= !observation.generation_reliable || observation.capture_required;
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA, 0x1fu);
    ibmpc_hardware_chips_video_observe_snapshot(vadp, LIB_TRUE, vga_generation, &observation);
    failed |= !observation.generation_reliable || !observation.capture_required ||
        observation.generation == vga_generation;

    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE, 0x00u);
    failed |= !vadp->data.attribute_data_phase;
    (void)ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    failed |= vadp->data.attribute_data_phase;
    ibmpc_hardware_chips_video_reset(vadp);
    failed |= vadp->data.ega_miscellaneous_output != 0u ||
        vadp->data.ega_feature_control != 0u ||
        ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL) != 0xffu ||
        ibmpc_hardware_test_chips_video_ega_read_crtc(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX, 0x0eu) !=
        0u;

    ibmpc_hardware_chips_video_destroy(vadp);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "EGA-EXTERNAL-PORT:FAIL\n");
        return 1;
    }
    lib_c_printf("EGA-EXTERNAL-PORT:OK\n");
    lib_c_printf("DAC:OK\n");
    lib_c_printf("CHAIN4:OK\n");
    lib_c_printf("SNAPSHOT:OK\n");
    return 0;
}
