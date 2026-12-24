#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "video_fixture.h"
#include "nxvm-hardware/board-base/vadp.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

static lib_i32 nxvm_hardware_test_board_base_ega_controller_write(x86_core_base_machine_context *machine, lib_u32 physical,
    lib_u8 value)
{
    return x86_core_base_machine_memory_write(machine, physical,
        &value, sizeof(value)) == LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_board_base_ega_controller_read(x86_core_base_machine_context *machine, lib_u32 physical,
    lib_u8 *value)
{
    return x86_core_base_machine_memory_read(machine, physical,
        value, sizeof(*value)) == LIB_STATUS_OK;
}

lib_i32 main(void)
{
    const nxvm_hardware_chips_video_ega_sequencer_config sequencer = {
        NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x02u, LIB_FALSE
    };
    const nxvm_hardware_chips_video_ega_controller_config controllers = {
        { 0xf0u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0xf5u, 0x00u, 0xffu },
        { 0xffu, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x01u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    x86_core_base_machine_context *machine;
    nxvm_hardware_board_base_vadp vadp;
    lib_u8 value = 0u;
    nxvm_hardware_chips_video_bus_observation bus;
    nxvm_hardware_board_base_display_config config = {
        .text_timing = {48u, 8u, 8u}, .ega_present = LIB_TRUE
    };
    lib_i32 failed = 0;
    machine = nxvm_hardware_test_board_base_video_create(&vadp);
    config.ega_sequencer = sequencer;
    config.ega_controllers = controllers;
    failed |= nxvm_hardware_board_base_vadp_configure(&vadp, &config) != LIB_STATUS_OK;
    /* The complete generic board decodes the status port through Misc Output;
     * this fixture uses the color alias to reset the attribute flip-flop. */
    nxvm_hardware_test_board_base_video_port_write(machine, NXVM_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 1u);

    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03ceu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 0u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0xffu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 31u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0xa5u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);

    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x00u);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000a0000u,
        0x00020000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip,
        0x000c0000u, 1u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x05u);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000a0000u,
        0x00010000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip,
        0x000b0000u, 1u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x09u);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000b0000u,
        0x00008000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip,
        0x000a0000u, 1u);
    failed |= !nxvm_hardware_test_board_base_ega_controller_write(machine, 0x000b0000u, 0x5au);
    failed |= !nxvm_hardware_test_board_base_ega_controller_write(machine, 0x000a0000u, 0xa5u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x0du);
    failed |= !nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000b8000u,
        0x00008000u) || nxvm_hardware_chips_video_ega_aperture_contains(vadp.chip,
        0x000b0000u, 1u);

    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x31u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0xffu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);
    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x00u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);
    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x12u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0xf5u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);
    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x1fu);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0xffu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);
    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x12u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);

    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x10u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0xffu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);
    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x13u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0xffu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);
    (void)nxvm_hardware_test_board_base_video_port_read(machine, 0x03dau);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x14u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0xffu);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);

    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c4u, 2u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x05u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03ceu, 5u);
    nxvm_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x03u);
    failed |= !nxvm_hardware_test_board_base_ega_controller_write(machine, 0x000b8000u, 0xa6u);
    failed |= !nxvm_hardware_test_board_base_ega_controller_read(machine, 0x000b8000u, &value) ||
        value != 0xa6u;

    nxvm_hardware_chips_video_reset(vadp.chip);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c4u) ||
        !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c5u);
    failed |= !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03ceu) ||
        !nxvm_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    failed |= nxvm_hardware_board_base_vadp_observe_bus(&vadp, &bus) != LIB_STATUS_OK ||
        bus.sequencer_reset != 0x03u || bus.graphics_miscellaneous != 0x05u;

    if (failed) {
        lib_c_fprintf(lib_c_stderr, "EGA-CONTROLLER:FAIL\n");
        nxvm_hardware_board_base_vadp_finalize(&vadp);
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    nxvm_hardware_board_base_vadp_finalize(&vadp);
    x86_core_base_machine_destroy(machine);
    lib_c_printf("EGA-CONTROLLER:PORT:OK\n");
    lib_c_printf("COMMON-OWNER:OK\n");
    return 0;
}
