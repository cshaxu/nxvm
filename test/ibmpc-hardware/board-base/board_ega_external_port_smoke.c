#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "video_fixture.h"
#include "ibmpc-hardware/board-base/vadp.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

static void ibmpc_hardware_test_board_base_ega_write_crtc(x86_core_base_machine_context *machine, lib_u16 index_port,
    lib_u8 index, lib_u8 value)
{
    ibmpc_hardware_test_board_base_video_port_write(machine, index_port, index);
    ibmpc_hardware_test_board_base_video_port_write(machine, index_port + 1u, value);
}

static lib_u8 ibmpc_hardware_test_board_base_ega_read_crtc(x86_core_base_machine_context *machine, lib_u16 index_port,
    lib_u8 index)
{
    ibmpc_hardware_test_board_base_video_port_write(machine, index_port, index);
    return ibmpc_hardware_test_board_base_video_port_read(machine, index_port + 1u);
}

lib_i32 main(void)
{
    const ibmpc_hardware_chips_video_ega_sequencer_config sequencer = {
        IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x02u, LIB_TRUE
    };
    const ibmpc_hardware_chips_video_ega_controller_config controllers = {
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x05u, 0x00u, 0xffu },
        { 0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x01u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_vadp vadp;
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_hardware_chips_video_snapshot_observation observation;
    const lib_u8 chain4_bytes[] = { 0x10u, 0x11u, 0x12u, 0x13u };
    lib_u64 vga_generation;
    lib_i32 failed = 0;
    ibmpc_hardware_board_base_display_config config = {
        .text_timing = {48u, 8u, 8u}, .ega_present = LIB_TRUE,
        .vga_present = LIB_TRUE
    };
    machine = ibmpc_hardware_test_board_base_video_create(&vadp);
    config.ega_sequencer = sequencer;
    config.ega_controllers = controllers;
    failed |= ibmpc_hardware_board_base_vadp_configure(&vadp, &config) != LIB_STATUS_OK;
    ibmpc_hardware_chips_video_reset(vadp.chip);
    failed |= !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_INPUT_STATUS_0, LIB_FALSE) ||
        !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_MASK, LIB_FALSE) ||
        !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_MONO_STATUS, LIB_FALSE) ||
        !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_FEATURE_CONTROL_MONO, LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_video_port_is_owned(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_FEATURE_CONTROL_COLOR, LIB_TRUE) ||
        (ibmpc_hardware_test_board_base_video_port_read(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_INPUT_STATUS_0) & 0x7fu) != 0u;

    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, 0x03ccu) != 0u;
    /* Save, blank for a palette update, then restore as a VGA BIOS does. */
    const lib_u8 saved = ibmpc_hardware_test_board_base_video_port_read(machine, 0x03c0u);
    failed |= saved != 0x20u;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x03u);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, 0x03c0u) != 0x03u;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x15u);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, 0x03c1u) != 0x15u;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c0u, saved);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, 0x03c0u) != saved;

    ibmpc_hardware_test_board_base_ega_write_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_INDEX, 0x0eu, 0x12u);
    failed |= ibmpc_hardware_test_board_base_ega_read_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_INDEX, 0x0eu) !=
        0x12u || ibmpc_hardware_test_board_base_ega_read_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x0eu) !=
        0x0eu;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT,
        0x01u);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, 0x03ccu) != 0x01u;
    ibmpc_hardware_test_board_base_ega_write_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x0eu, 0x34u);
    failed |= ibmpc_hardware_test_board_base_ega_read_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x0eu) !=
        0x34u || ibmpc_hardware_test_board_base_ega_read_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_INDEX,
        0x0eu) != 0x0eu;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_FEATURE_CONTROL_MONO,
        0x03u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_FEATURE_CONTROL_COLOR,
        0x02u);
    /* Feature-control storage is verified by the independent chip case. */

    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_WRITE_INDEX, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, 0x7fu);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, 0x15u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, 0x2au);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_READ_INDEX, 2u);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA) !=
        0x3fu || ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA) !=
        0x15u || ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA) !=
        0x2au;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_MASK, 0xa5u);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_MASK) !=
        0xa5u;

    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA, 0x0eu);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX, 5u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA, 0x40u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX, 6u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA, 0x05u);
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x30u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x01u);
    failed |= x86_core_base_machine_memory_write(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, chain4_bytes,
        sizeof(chain4_bytes)) != LIB_STATUS_OK;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256 ||
        snapshot.pixel_width != 320u || snapshot.pixel_height != 200u ||
        snapshot.pixels[0] != 0x10u || snapshot.pixels[1] != 0x11u ||
        snapshot.pixels[2] != 0x12u || snapshot.pixels[3] != 0x13u;
    ibmpc_hardware_chips_video_observe_snapshot(vadp.chip, LIB_FALSE, 0u, &observation);
    vga_generation = observation.generation;
    ibmpc_hardware_chips_video_observe_snapshot(vadp.chip, LIB_TRUE, vga_generation, &observation);
    failed |= !observation.generation_reliable || observation.capture_required;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, 0x1fu);
    ibmpc_hardware_chips_video_observe_snapshot(vadp.chip, LIB_TRUE, vga_generation, &observation);
    failed |= !observation.generation_reliable || !observation.capture_required ||
        observation.generation == vga_generation;

    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x00u);
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_chips_video_reset(vadp.chip);
    failed |= ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_MASK) != 0xffu ||
        ibmpc_hardware_test_board_base_ega_read_crtc(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_INDEX, 0x0eu) !=
        0u;

    ibmpc_hardware_board_base_vadp_finalize(&vadp);
    x86_core_base_machine_destroy(machine);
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
