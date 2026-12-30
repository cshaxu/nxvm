#include "emulator_machine_fixture_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "lib/types/file_interface.h"

#include "ibmpc-hardware/board-base/vadp_interface.h"
#include "../../../ibmpc-hardware/board-base/composition/bus_fixture_interface.h"
#include "ibmpc-machine/runtime/display.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "nxvm_presentation_capture_interface.h"
#include "session_cases_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"

static void ibmpc_machine_test_runtime_support_display_composition_port_write(ibmpc_machine_runtime_instance *session, lib_u16 port,
    lib_u8 value)
{
    ibmpc_hardware_test_board_base_composition_machine_fixture_write_port(session->x86_core_base_machine_context, port, value);
}

static lib_i32 ibmpc_machine_test_runtime_support_display_composition_capture(ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_test_adapter_guest_display_frame *frame, ibmpc_hardware_chips_video_kind expected_kind)
{
    return ibmpc_machine_runtime_publish_display(session, LIB_TRUE) == LIB_STATUS_OK &&
        session->latest_snapshot.kind == expected_kind &&
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, frame) == LIB_STATUS_OK;
}

static void ibmpc_machine_test_runtime_support_display_composition_enable_text(ibmpc_machine_runtime_instance *session, lib_u8 rows)
{
    const lib_u16 scans = (lib_u16)rows * 8u - 1u;
    const lib_u8 registers[][2] = {
        {1u, 79u}, {7u, (lib_u8)(0x10u | (scans / 256u) * 2u)},
        {9u, 7u}, {0x12u, (lib_u8)scans}, {0x13u, 40u},
        {0x17u, 0xe3u}, {0x18u, 0xffu}
    };

    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c2u, 3u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d8u, 0x0du);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c4u, 4u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c5u, 7u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03ceu, 5u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03cfu, 0u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03ceu, 6u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03cfu, 4u);
    for (lib_size index = 0u; index < sizeof(registers) / sizeof(registers[0]); ++index) {
        ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, registers[index][0]);
        ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, registers[index][1]);
    }
}

static lib_i32 ibmpc_machine_test_runtime_support_display_composition_enable_planar(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c4u, 4u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c5u, 6u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c4u, 2u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c5u, 0x0fu);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03ceu, 5u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03cfu, 0x00u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03ceu, 6u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03cfu, 0x05u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c2u, 0x03u);
    (void)ibmpc_hardware_test_board_base_composition_machine_fixture_read_bus(session->x86_core_base_machine_context, 0x03dau);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c0u, 0x30u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c0u, 0x01u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x01u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0x27u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x07u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0x10u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x12u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0xc7u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x13u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0x14u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x09u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x17u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0xe3u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x18u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0xffu);
    return 1;
}

static lib_i32 ibmpc_machine_test_runtime_support_display_composition_delivery(ibmpc_machine_runtime_instance *session)
{
    emulator_machine_driver driver;
    static kvm_types_window_frame_storage delivered;
    lib_bool produced;
    lib_u32 sequence;
    lib_u32 width;
    lib_i32 failed = 0;

    if (ibmpc_machine_runtime_describe_emulator_driver(session, &driver) != LIB_STATUS_OK)
        return 0;
    produced = LIB_FALSE;
    failed |= driver.copy_frame(driver.context, &delivered, &produced) != LIB_STATUS_OK ||
        !produced || !delivered.frame.graphics;
    sequence = delivered.frame.sequence;
    produced = LIB_FALSE;
    failed |= driver.copy_frame(driver.context, &delivered, &produced) != LIB_STATUS_OK ||
        produced || delivered.frame.sequence != sequence;
    if (ibmpc_machine_runtime_publish_display(session, LIB_TRUE) != LIB_STATUS_OK) return 0;
    width = session->latest_snapshot.pixel_width;
    session->latest_snapshot.pixel_width = 0u;
    failed |= driver.copy_frame(driver.context, &delivered, &produced) != LIB_STATUS_INVALID_ARGUMENT ||
        produced || delivered.frame.sequence != sequence;
    session->latest_snapshot.pixel_width = width;
    failed |= driver.copy_frame(driver.context, &delivered, &produced) != LIB_STATUS_OK ||
        !produced || delivered.frame.sequence <= sequence;
    produced = LIB_FALSE;
    failed |= driver.copy_frame(driver.context, &delivered, &produced) != LIB_STATUS_OK ||
        produced;
    return !failed;
}

lib_i32 ibmpc_machine_test_runtime_support_check_display_composition(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    static ibmpc_hardware_test_adapter_guest_display_frame frame;
    static ibmpc_hardware_chips_video_snapshot snapshot;
    static ibmpc_hardware_chips_video_snapshot_observation observation;
    lib_u64 timeline;
    lib_u8 cga_even = 0x1bu;
    lib_u8 cga_odd = 0xe4u;
    lib_u8 ega_pixel = 0xa5u;
    lib_u64 text_generation;
    lib_u64 cga_generation;
    lib_u64 ega_snapshot_generation;
    lib_i32 failed = 0;

    if (create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) {
        return 1;
    }
    ibmpc_machine_test_runtime_support_display_composition_enable_text(session, 25u);
    lib_memory_set(&frame, 0, sizeof(frame));
    failed |= !ibmpc_machine_test_runtime_support_display_composition_capture(session, &frame, IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) ||
        frame.kind != IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_TEXT || frame.columns != 80u ||
        frame.rows != 25u || frame.palette_rgb[0u] != 0x000000u ||
        frame.palette_rgb[15u] != 0xaaaaffu;
    text_generation = frame.generation;

    {
        static const lib_u8 colors[] = {1u, 4u, 0x3fu};
        static const lib_u32 rgb[] = {0x0000aau, 0xaa0000u, 0xffffffu};

        ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c2u, 0x01u);
        for (lib_size color = 0u; color < sizeof(colors); ++color) {
            (void)ibmpc_hardware_test_board_base_composition_machine_fixture_read_bus(session->x86_core_base_machine_context, 0x03dau);
            ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c0u, 1u);
            ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c0u, colors[color]);
            (void)ibmpc_hardware_test_board_base_composition_machine_fixture_read_bus(session->x86_core_base_machine_context, 0x03dau);
            ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03c0u, 0x20u);
            (void)ibmpc_hardware_test_board_base_composition_machine_fixture_read_bus(session->x86_core_base_machine_context, 0x03dau);
            failed |= !ibmpc_machine_test_runtime_support_display_composition_capture(session, &frame, IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) ||
                frame.palette_rgb[1] != rgb[color] || frame.generation <= text_generation ||
                session->latest_snapshot.palette_rgb[1] != rgb[color];
            text_generation = frame.generation;
            session->last_display_publish_milliseconds = 0u;
            failed |= ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK ||
                session->display_generation != text_generation;
        }
    }

    {
        emulator_machine_driver driver;
        emulator_machine *executor = LIB_NULL;
        const lib_u64 publish_time = session->last_display_publish_milliseconds;

        if (ibmpc_machine_runtime_describe_emulator_driver(session, &driver) != LIB_STATUS_OK ||
            ibmpc_machine_test_runtime_support_emulator_machine_create(&driver, &ibmpc_machine_test_runtime_support_publisher, &executor) != LIB_STATUS_OK) failed = 1;
        else {
            failed |= ibmpc_machine_runtime_bind_emulator_machine(session, executor) != LIB_STATUS_OK;
            /* A ready local frame is not a frame published by this executor.
             * The test reader must neither enter the driver nor force a publish. */
            failed |= ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) !=
                LIB_STATUS_INVALID_STATE || frame.generation != text_generation ||
                session->display_generation != text_generation ||
                session->last_display_publish_milliseconds != publish_time;
            failed |= ibmpc_machine_runtime_bind_emulator_machine(session, LIB_NULL) != LIB_STATUS_OK;
            failed |= emulator_machine_destroy(executor) != LIB_STATUS_OK;
            kvm_base_publisher_dispose(&ibmpc_machine_test_runtime_support_publisher);
        }
    }

    /* Planar text owns its frame bytes independently of processor RAM gating. */
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 1u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 79u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 7u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x12u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 199u);
    failed |= ibmpc_hardware_board_base_observe_display_snapshot(session->board, LIB_TRUE,
        0u, &observation) != LIB_STATUS_OK ||
        !observation.generation_reliable || !observation.capture_required;

    /* Retained logical CGA compatibility uses borrowed memory, not EGA VRAM. */
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d8u, 0x0au);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d9u, 0x00u);
    failed |= x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
        0x000b8000u, &cga_even, sizeof(cga_even)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
            0x000b8000u + 0x2000u, &cga_odd,
            sizeof(cga_odd)) != LIB_STATUS_OK;
    failed |= !ibmpc_machine_test_runtime_support_display_composition_capture(session, &frame,
        IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4) ||
        frame.kind != IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_INDEXED_PIXELS ||
        frame.pixel_width != 320u || frame.pixel_height != 200u ||
        frame.pixels[0] != 0u || frame.pixels[1] != 1u ||
        frame.pixels[2] != 2u || frame.pixels[3] != 3u ||
        frame.pixels[320u] != 3u || frame.generation <= text_generation;
    cga_generation = frame.generation;
    cga_even = 0xffu;
    failed |= x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
        0x000b8000u, &cga_even, sizeof(cga_even)) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK ||
        frame.generation != cga_generation ||
        frame.pixels[0] != 0u || frame.pixels[1] != 1u || frame.pixels[2] != 2u;

    failed |= !ibmpc_machine_test_runtime_support_display_composition_enable_planar(session) ||
        x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
            IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, &ega_pixel,
            sizeof(ega_pixel)) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_display_composition_capture(session, &frame,
            IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16) ||
        frame.kind != IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_INDEXED_PIXELS ||
        frame.pixel_width != 320u || frame.pixel_height != 200u ||
        frame.pixels[0] != 15u || frame.pixels[1] != 0u ||
        frame.pixels[2] != 15u || frame.palette_rgb[15] != 0xaaaaffu ||
        frame.generation <= cga_generation;
    {
        static ibmpc_hardware_chips_video_snapshot saved;
        const lib_u64 generation = session->display_generation;
        const lib_u64 acknowledged = session->display_snapshot_generation;
        const lib_bool pending = session->display_frame_pending;
        const lib_bool valid = session->display_snapshot_generation_valid;

        lib_memory_copy(&saved, &session->latest_snapshot, sizeof(saved));
        ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 1u);
        ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0u);
        failed |= ibmpc_machine_runtime_publish_display(session, LIB_TRUE) != LIB_STATUS_OK ||
            session->display_generation != generation ||
            session->display_snapshot_generation != acknowledged ||
            session->display_snapshot_generation_valid != valid ||
            session->display_frame_pending != pending ||
            lib_memory_compare(&saved, &session->latest_snapshot, sizeof(saved)) != 0;
        ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 0x27u);
        failed |= ibmpc_machine_runtime_publish_display(session, LIB_TRUE) != LIB_STATUS_OK;
    }
    failed |= !ibmpc_machine_test_runtime_support_display_composition_delivery(session);
    ega_snapshot_generation = session->display_snapshot_generation;
    failed |= !session->display_snapshot_generation_valid ||
        ibmpc_hardware_board_base_observe_display_snapshot(session->board, LIB_TRUE,
            ega_snapshot_generation, &observation) != LIB_STATUS_OK ||
        !observation.generation_reliable || observation.capture_required ||
        observation.generation != ega_snapshot_generation;
    session->last_display_publish_milliseconds = 0u;
    failed |= ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK ||
        session->latest_snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK ||
        frame.generation <= cga_generation ||
        session->display_snapshot_generation != ega_snapshot_generation;
    ega_pixel = 0x5au;
    failed |= x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
        IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE, &ega_pixel,
        sizeof(ega_pixel)) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_observe_display_snapshot(session->board, LIB_TRUE,
            ega_snapshot_generation, &observation) != LIB_STATUS_OK ||
        !observation.generation_reliable || !observation.capture_required ||
        observation.generation == ega_snapshot_generation;
    session->last_display_publish_milliseconds = 0u;
    failed |= ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK ||
        session->latest_snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16 ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK ||
        frame.generation <= cga_generation ||
        frame.pixels[0] != 0u || session->display_snapshot_generation !=
        observation.generation;

    /* A pitch-only change must traverse the real Machine publication path,
     * not merely a direct chip capture or a forced redraw. */
    failed |= x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
        IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE + 2u, &(lib_u8){0x40u}, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(session->x86_core_base_machine_context,
        IBMPC_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE + 40u, &(lib_u8){0x20u}, 1u) != LIB_STATUS_OK;
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d4u, 0x13u);
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 1u);
    session->last_display_publish_milliseconds = 0u;
    failed |= ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK ||
        frame.pixels[321u] != 15u || frame.pixels[322u] != 0u;
    ega_snapshot_generation = frame.generation;
    session->last_display_publish_milliseconds = 0u;
    failed |= ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK ||
        frame.generation != ega_snapshot_generation;
    ibmpc_machine_test_runtime_support_display_composition_port_write(session, 0x03d5u, 20u);
    session->last_display_publish_milliseconds = 0u;
    failed |= ibmpc_machine_runtime_publish_display(session, LIB_FALSE) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_machine_capture_presentation(session, &frame) != LIB_STATUS_OK ||
        frame.generation <= ega_snapshot_generation ||
        frame.pixels[321u] != 0u || frame.pixels[322u] != 15u;

    ibmpc_machine_runtime_reset(session);
    failed |= x86_core_base_machine_get_elapsed_ticks(session->x86_core_base_machine_context,
        &timeline) != LIB_STATUS_OK || timeline != 0u ||
        ibmpc_hardware_board_base_capture_display_snapshot(session->board, &snapshot) !=
            LIB_STATUS_UNSUPPORTED;
    /* Reset discards programmed geometry; a fresh port program restores text. */
    ibmpc_machine_test_runtime_support_display_composition_enable_text(session, 25u);
    failed |= !ibmpc_machine_test_runtime_support_display_composition_capture(session, &frame, IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) ||
        frame.columns != 80u || frame.rows != 25u;

    failed |= !ibmpc_machine_test_runtime_support_display_composition_enable_planar(session) ||
        !ibmpc_machine_test_runtime_support_display_composition_capture(session, &frame,
            IBMPC_HARDWARE_CHIPS_VIDEO_KIND_EGA_320X200X16) ||
        frame.pixels[0] != 0u || frame.pixel_width != 320u ||
        frame.pixel_height != 200u;

    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("DISPLAY-COMPOSITION:OK\n");
    return 0;
}
