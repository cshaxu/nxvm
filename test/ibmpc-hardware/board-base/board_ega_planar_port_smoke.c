#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "video_fixture.h"
#include "ibmpc-hardware/board-base/vadp.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"

static lib_i32 ibmpc_hardware_test_board_base_ega_planar_write(x86_core_base_machine_context *machine, lib_u32 physical,
    lib_u8 value)
{
    return x86_core_base_machine_memory_write(machine, physical,
        &value, sizeof(value)) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_ega_planar_read(x86_core_base_machine_context *machine, lib_u32 physical,
    lib_u8 *value)
{
    return x86_core_base_machine_memory_read(machine, physical,
        value, sizeof(*value)) == LIB_STATUS_OK;
}

static void ibmpc_hardware_test_board_base_ega_graphics_write(x86_core_base_machine_context *machine, lib_u8 index,
    lib_u8 value)
{
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, index);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, value);
}

static void ibmpc_hardware_test_board_base_ega_planar_select_mode_d(x86_core_base_machine_context *machine)
{
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x30u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 1u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x01u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0x27u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x07u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0x10u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x12u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0xc7u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x13u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0x14u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x09u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x17u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0xe3u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x18u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0xffu);
}

lib_i32 main(void)
{
    const ibmpc_hardware_chips_video_ega_sequencer_config sequencer = {
        IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BYTES,
        0x03u, 0x00u, 0x0fu, 0x06u, LIB_TRUE
    };
    const ibmpc_hardware_chips_video_ega_controller_config controllers = {
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x05u, 0x00u, 0xffu },
        { 0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
            0x08u, 0x09u, 0x0au, 0x0bu, 0x0cu, 0x0du, 0x0eu, 0x0fu,
            0x00u, 0x00u, 0x0fu, 0x00u, 0x00u }
    };
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_vadp vadp;
    lib_u8 value = 0u;
    lib_u8 status_first = 0u;
    lib_u8 status_second = 0u;
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_hardware_chips_video_kind copied_kind;
    lib_u8 copied_pixel_zero;
    lib_u8 copied_pixel_two;
    lib_u32 copied_palette_fifteen;
    x86_core_base_machine_memory_route route;
    ibmpc_hardware_chips_video_bus_observation bus;
    lib_i32 failed = 0;
    ibmpc_hardware_board_base_display_config config = {
        .text_timing = {48u, 8u, 8u}, .ega_present = LIB_TRUE
    };
    machine = ibmpc_hardware_test_board_base_video_create(&vadp);
    config.ega_sequencer = sequencer;
    config.ega_controllers = controllers;
    failed |= ibmpc_hardware_board_base_vadp_configure(&vadp, &config) != LIB_STATUS_OK;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 3u);
    /* Disabling EGA RAM declines its decode; it must not modify that VRAM. */
    value = 0x5au;
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0000u, value);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 1u);
    failed |= ibmpc_hardware_board_base_vadp_observe_bus(&vadp, &bus) != LIB_STATUS_OK ||
        !bus.cpu_memory_disabled;
    value = 0x96u;
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0000u, value);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 3u);
    value = 0u;
    failed |= ibmpc_hardware_board_base_vadp_observe_bus(&vadp, &bus) != LIB_STATUS_OK ||
        bus.cpu_memory_disabled ||
        !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0xa0000u, &value) || value != 0x5au;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 1u);
    value = 0u;
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0xa0000u, &value) || value != 0x96u;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 3u);
    value = 0u;
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0000u, value);

    /* EGA text and planar graphics share the Attribute Controller's
       display-enable state; it is not a renderer-local visibility flag. */
    {
        const lib_u8 registers[][2] = {
            {1u, 39u}, {7u, 0x12u}, {9u, 7u}, {0x12u, 0x8fu},
            {0x13u, 20u}, {0x17u, 0xa3u}, {0x18u, 0xffu},
            {0x0eu, 7u}, {0x0fu, 0xaau}
        };

        for (lib_size index = 0u; index < sizeof(registers) / sizeof(registers[0]); ++index) {
            ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, registers[index][0]);
            ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, registers[index][1]);
        }
    }
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX, 6u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA, 0x0eu);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA, 3u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA, 3u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0x10u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_MODE, 0x09u);
    value = 'T';
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_TEXT_BASE,
        value);
    value = 0x1fu;
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_TEXT_BASE + 1u, value);
    value = 'Z';
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_TEXT_BASE + 3920u, value);
    value = 0x2eu;
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine,
        IBMPC_HARDWARE_BOARD_BASE_VADP_TEXT_BASE + 3921u, value);
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT || snapshot.characters[0] != 'T' ||
        snapshot.columns != 40u || snapshot.rows != 50u ||
        snapshot.characters[49u * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != 'Z' ||
        snapshot.attributes[49u * IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS] != 0x2eu ||
        !snapshot.cursor_visible || snapshot.cursor_x != 2u || snapshot.cursor_y != 49u;
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x00u);
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT || snapshot.characters[0] != 0x20u ||
        snapshot.attributes[0] != 0u;
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x20u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA, 6u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX, 6u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA, 0x05u);
    ibmpc_hardware_test_board_base_ega_planar_select_mode_d(machine);

    status_first = ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau);
    status_second = ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau);
    failed |= (status_first & 0x30u) != 0u || (status_second & 0x30u) != 0u;

    failed |= !ibmpc_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000a0000u,
        0x00010000u);
    failed |= ibmpc_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000b0000u, 1u);
    failed |= ibmpc_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000a0000u,
        0x00010001u);

    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x0fu);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c5u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 5u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x00u);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03cfu);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x05u);
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x30u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c0u, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c1u);

    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0000u, 0xa5u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0000u, &value) ||
        value != 0xa5u;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        snapshot.pixel_width != 320u || snapshot.pixel_height != 200u ||
        snapshot.pixels[0] != 15u || snapshot.pixels[1] != 0u ||
        snapshot.pixels[2] != 15u || snapshot.palette_rgb[15] != 0xaaaaffu;
    copied_kind = snapshot.kind;
    copied_pixel_zero = snapshot.pixels[0];
    copied_pixel_two = snapshot.pixels[2];
    copied_palette_fifteen = snapshot.palette_rgb[15];

    /* Read mode 1 compares the four latches; mode 1 copies them and mode 2
     * expands the four low processor-data bits into the selected planes. */
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 1u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 3u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 8u, 0xffu);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0003u, 0xaau);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x02u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0003u, 0x55u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x04u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0003u, 0xf0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x08u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0003u, 0x0fu);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x0fu);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0003u, &value) ||
        value != 0xaau;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 2u, 0x01u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 7u, 0x0eu);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0x08u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0003u, &value) ||
        value != 0xaau;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x02u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0003u, &value) ||
        value != 0xf0u;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x04u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0003u, &value) ||
        value != 0u;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0004u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x03u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0004u, &value) ||
        value != 0x0fu;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0x02u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0005u, 0x05u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x00u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0005u, &value) ||
        value != 0xffu;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0005u, &value) ||
        value != 0u;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x02u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0005u, &value) ||
        value != 0xffu;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 4u, 0x03u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0005u, &value) ||
        value != 0u;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0x04u);
    failed |= x86_core_base_machine_memory_query(machine, 0x000a0005u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM ||
        ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        snapshot.pixels[0] != 0u;
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 5u, 0u);

    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x02u);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c5u) ||
        ibmpc_hardware_board_base_vadp_observe_bus(&vadp, &bus) != LIB_STATUS_OK ||
        bus.sequencer_reset != 0x02u ||
        !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0000u, 0x00u) ||
        x86_core_base_machine_memory_query(machine, 0x000a0000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM ||
        ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        snapshot.pixels[0] != 0u;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c5u) ||
        ibmpc_hardware_board_base_vadp_observe_bus(&vadp, &bus) != LIB_STATUS_OK ||
        bus.sequencer_reset != 0x01u ||
        !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0000u, &value) ||
        x86_core_base_machine_memory_query(machine, 0x000a0000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM ||
        ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        snapshot.pixels[0] != 0u;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x03u);
    failed |= !ibmpc_hardware_test_board_base_video_port_read_is_unsupported(machine, 0x03c5u) ||
        ibmpc_hardware_board_base_vadp_observe_bus(&vadp, &bus) != LIB_STATUS_OK ||
        bus.sequencer_reset != 0x03u ||
        !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0000u, &value) ||
        value != 0xa5u || x86_core_base_machine_memory_query(machine,
        0x000a0000u, 1u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route) !=
        LIB_STATUS_OK || route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;

    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x02u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0001u, 0x80u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0001u, &value) ||
        value != 0x80u;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x01u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 1u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x01u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 3u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x00u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 8u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0xffu);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 0x01u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0x000a0002u, 0x00u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x00u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0002u, &value) ||
        value != 0xffu;

    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x09u);
    failed |= !ibmpc_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000b0000u,
        0x00008000u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0000u, &value) ||
        value != 0u;

    /* Reset clears the transient planar store; a guest mode write re-arms it. */
    ibmpc_hardware_chips_video_reset(vadp.chip);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, 3u);
    ibmpc_hardware_test_board_base_ega_planar_select_mode_d(machine);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 6u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x05u);
    status_first = ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau);
    status_second = ibmpc_hardware_test_board_base_video_port_read(machine, 0x03dau);
    failed |= (status_first & 0x30u) != 0u || (status_second & 0x30u) != 0u;

    failed |= !ibmpc_hardware_chips_video_ega_aperture_contains(vadp.chip, 0x000a0000u,
        0x00010000u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0x000a0000u, &value) ||
        value != 0u;
    lib_memory_set(&snapshot, 0, sizeof(snapshot));
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        snapshot.pixels[0] != 0u || !snapshot.buffer_changed;
    failed |= copied_kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        copied_pixel_zero != 15u || copied_pixel_two != 15u ||
        copied_palette_fifteen != 0xaaaaffu;

    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 5u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0x10u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0002u, 0x43u) ||
        !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0003u, 0x1fu) ||
        !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0xa0002u, &value) || value != 0x43u ||
        !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0xa0003u, &value) || value != 0x1fu;
    /* Changing only write addressing cannot change the read-plane selector. */
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 4u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 6u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0xa0003u, &value) || value != 0x1fu;
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03ceu, 5u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03cfu, 0u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_read(machine, 0xa0003u, &value) || value != 0u;

    /* The selected Board ports must feed the same display-address owner as
     * direct chip capture; processor aperture addressing remains separate. */
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 2u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 15u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 1u, 0u);
    ibmpc_hardware_test_board_base_ega_graphics_write(machine, 8u, 0xffu);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0000u, 0x80u) ||
        !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0002u, 0x40u) ||
        !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0028u, 0x20u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x13u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 1u);
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.pixels[321u] != 15u || snapshot.pixels[322u] != 0u;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 20u);
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.pixels[321u] != 0u || snapshot.pixels[322u] != 15u;
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x33u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 3u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0000u, 0x10u) ||
        ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK || snapshot.pixels[0] != 15u;
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x07u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x18u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0u);
    failed |= ibmpc_hardware_board_base_vadp_capture_snapshot(&vadp, &snapshot) != LIB_STATUS_OK ||
        snapshot.pixels[320u] != 15u;

    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c4u, 1u);
    ibmpc_hardware_test_board_base_video_port_write(machine, 0x03c5u, 1u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 40u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 6u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 208u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 7u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0x10u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x15u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 200u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, 0x18u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, 0xffu);
    (void)ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0x33u);
    ibmpc_hardware_test_board_base_video_port_write(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, 0u);
    failed |= !ibmpc_hardware_test_board_base_ega_planar_write(machine, 0xa0008u, 0x80u) ||
        (ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS) & 0x30u) != 0x30u ||
        (ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS) & 0x30u) != 0x30u;
    ibmpc_hardware_board_base_vadp_advance(&vadp, 1u);
    failed |= (ibmpc_hardware_test_board_base_video_port_read(machine, IBMPC_HARDWARE_BOARD_BASE_VADP_PORT_STATUS) & 0x30u) != 0u;

    ibmpc_hardware_board_base_vadp_finalize(&vadp);
    x86_core_base_machine_destroy(machine);
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "EGA-PLANAR:PORT:FAIL\n");
        return 1;
    }
    lib_c_printf("EGA-PLANAR:PORT:OK\n");
    return 0;
}
