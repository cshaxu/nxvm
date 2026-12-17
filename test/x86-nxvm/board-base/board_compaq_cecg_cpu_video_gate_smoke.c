#include "lib/types/file_interface.h"
#include "lib/types/types_interface.h"
#include "video_fixture.h"
#include "x86-nxvm/board-base/vadp.h"
#include "x86-nxvm/board-base/machine_board_interface.h"

static lib_i32 query_route(x86_core_machine *machine, x86_core_machine_memory_route expected)
{
    x86_core_machine_memory_route route;

    return x86_core_machine_memory_query(machine,
        X86_NXVM_BOARD_VADP_EGA_APERTURE_BASE, 1u,
        X86_CORE_MACHINE_MEMORY_ACCESS_READ, &route) == LIB_STATUS_OK && route == expected;
}

lib_i32 main(void)
{
    const x86_video_cecg_config config = {
        0x41u, 0x00u, 0x30u, 0x01u, LIB_TRUE, LIB_FALSE, LIB_TRUE,
        0x06u, 0x01u, LIB_FALSE, LIB_FALSE, LIB_FALSE
    };
    x86_core_machine *machine;
    x86_core_machine *generic_machine;
    t_vadp vadp;
    t_vadp generic_vadp;
    x86_video_ega_sequencer_config sequencer = {
        X86_NXVM_BOARD_VADP_EGA_APERTURE_BASE, X86_NXVM_BOARD_VADP_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x02u, LIB_TRUE
    };
    x86_video_ega_controller_config controllers = {
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x05u, 0x00u, 0xffu },
        { 0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
          0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
          0x01u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    lib_i32 failed = 0;
    x86_nxvm_board_display_config display = {
        .text_timing = {48u, 8u, 8u},
        .ega_present = LIB_TRUE,
        .ega_personality = X86_VIDEO_EGA_PERSONALITY_COMPAQ_ENHANCED_COLOR
    };
    machine = test_video_create(&vadp);
    generic_machine = test_video_create(&generic_vadp);
    display.cecg = config;
    display.ega_sequencer = sequencer;
    display.ega_controllers = controllers;
    failed |= x86_nxvm_board_vadp_configure(&vadp, &display) != LIB_STATUS_OK;
    display.ega_personality = X86_VIDEO_EGA_PERSONALITY_GENERIC;
    failed |= x86_nxvm_board_vadp_configure(&generic_vadp, &display) != LIB_STATUS_OK;
    failed |= !test_video_port_is_owned(machine, X86_NXVM_BOARD_VADP_PORT_COMPAQ_MISCELLANEOUS_OUTPUT, LIB_TRUE) ||
        !test_video_port_is_owned(generic_machine, X86_NXVM_BOARD_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, LIB_TRUE) ||
        test_video_port_is_owned(generic_machine, X86_NXVM_BOARD_VADP_PORT_COMPAQ_CONTROL_MODE, LIB_FALSE);
    test_video_port_write(machine, X86_NXVM_BOARD_VADP_PORT_GRAPHICS_INDEX, 6u);
    test_video_port_write(machine, X86_NXVM_BOARD_VADP_PORT_GRAPHICS_DATA, 0x05u);
    test_video_port_write(generic_machine, X86_NXVM_BOARD_VADP_PORT_GRAPHICS_INDEX, 6u);
    test_video_port_write(generic_machine, X86_NXVM_BOARD_VADP_PORT_GRAPHICS_DATA, 0x05u);
    failed |= !query_route(machine, X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER) ||
        !query_route(generic_machine, X86_CORE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM);
    test_video_port_write(generic_machine,
        X86_NXVM_BOARD_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 0x02u);
    test_video_port_write(machine,
        X86_NXVM_BOARD_VADP_PORT_COMPAQ_MISCELLANEOUS_OUTPUT, 0x00u);
    failed |= !query_route(machine, X86_CORE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM) ||
        !query_route(generic_machine, X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER);
    test_video_port_write(machine,
        X86_NXVM_BOARD_VADP_PORT_COMPAQ_MISCELLANEOUS_OUTPUT, 0x02u);
    failed |= !query_route(machine, X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER);
    x86_video_reset(vadp.chip);
    test_video_port_write(machine, X86_NXVM_BOARD_VADP_PORT_GRAPHICS_INDEX, 6u);
    test_video_port_write(machine, X86_NXVM_BOARD_VADP_PORT_GRAPHICS_DATA, 0x05u);
    failed |= !query_route(machine, X86_CORE_MACHINE_MEMORY_ROUTE_PROVIDER);

    x86_nxvm_board_vadp_finalize(&generic_vadp);
    x86_nxvm_board_vadp_finalize(&vadp);
    x86_core_machine_destroy(generic_machine);
    x86_core_machine_destroy(machine);
    if (!failed) {
        lib_c_printf("CECG-CPU-VIDEO-GATE:OK\n");
        return 0;
    }
    lib_c_fprintf(lib_c_stderr, "CECG-CPU-VIDEO-GATE:FAIL\n");
    return 1;
}
