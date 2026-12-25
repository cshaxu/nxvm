#include "nxvm-hardware/board-base/xt_binding_interface.h"
#include "app-my5160/machine_construction_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"

#include "../nxvm-hardware/board-base/composition/bus_fixture_interface.h"
#include "../nxvm-hardware/board-base/support/composition_fixture_interface.h"
#include "../nxvm-hardware/board-base/support/controller_fixture_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "x86-debug/product/protocol_interface.h"
#include "app-my5160/machine_config.h"

static lib_status app_my5160_test_xt_test_create(const nxvm_machine_runtime_config *config,
    const nxvm_machine_runtime_assets *assets, nxvm_machine_runtime_instance **out_machine)
{
    nxvm_machine_runtime_construction construction;
    lib_status status = app_my5160_machine_plan_create_xt(config, assets, &construction);

    *out_machine = LIB_NULL;
    return status == LIB_STATUS_OK ?
        nxvm_machine_runtime_create(config, &construction, out_machine) : status;
}

static nxvm_hardware_board_base_media_result app_my5160_test_xt_5160_268_fdd_query(void *context,
    nxvm_hardware_board_base_media_info *out_info)
{
    (void)context;
    if (out_info == LIB_NULL) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_set(out_info, 0u, sizeof(*out_info));
    out_info->generation = 1u;
    out_info->capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN;
    out_info->present = LIB_TRUE;
    out_info->geometry = (nxvm_hardware_board_base_media_geometry) {
        720u, 512u, 40u, 2u, 9u};
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const nxvm_hardware_board_base_media_provider app_my5160_test_xt_5160_268_fdd_provider = {
    .query = app_my5160_test_xt_5160_268_fdd_query,
};

static lib_i32 app_my5160_test_xt_5160_268_contract_is_fixed(void)
{
    app_my5160_plan_snapshot profile;

    if (app_my5160_plan_create(&profile, LIB_FALSE) != LIB_STATUS_OK ||
        profile.values.core.configuration.memory_bytes != 256u * 1024u ||
        profile.values.core.configuration.cpu_profile !=
            X86_CORE_BASE_CPU_PROFILE_8088 ||
        profile.values.core.configuration.l1_compatibility_policy !=
            X86_CORE_BASE_MACHINE_L1_COMPATIBILITY_BOUNDED_PROGRESS ||
        profile.topology.absent_memory_count != 3u ||
        profile.topology.absent_memory[0].physical_start != 0x00040000u ||
        profile.topology.absent_memory[0].bytes != 0x00060000u ||
        profile.topology.absent_memory[0].read_value != 0xffu ||
        profile.topology.absent_memory[1].physical_start != 0x000a0000u ||
        profile.topology.absent_memory[1].bytes != 0x00018000u ||
        profile.topology.absent_memory[1].read_value != 0xffu ||
        profile.topology.absent_memory[2].physical_start != 0x000c0000u ||
        profile.topology.absent_memory[2].bytes != 0x00030000u ||
        profile.topology.absent_memory[2].read_value != 0xffu ||
        profile.values.core.configuration.fpu_profile !=
            X86_CORE_BASE_FPU_PROFILE_NONE ||
        profile.values.core.configuration.shared_pit_personality !=
            NXVM_HARDWARE_CHIPS_PIT825X_PERSONALITY_8253 ||
        profile.values.core.configuration.pic_topology !=
            NXVM_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_SINGLE ||
        profile.values.core.configuration.dma_controller_count != 1u ||
        profile.values.core.configuration.keyboard_topology !=
            NXVM_HARDWARE_BOARD_BASE_KEYBOARD_TOPOLOGY_XT_PPI ||
        ((const nxvm_hardware_board_xt_ppi_keyboard_config *)profile.values.core.configuration.keyboard_settings)->port_a != 0x0060u ||
        ((const nxvm_hardware_board_xt_ppi_keyboard_config *)profile.values.core.configuration.keyboard_settings)->control_port != 0x0063u ||
        ((const nxvm_hardware_board_xt_ppi_keyboard_config *)profile.values.core.configuration.keyboard_settings)->irq != 1u ||
        profile.values.core.configuration.clock_plan.pit.numerator != 1u ||
        profile.values.core.configuration.clock_plan.pit.denominator != 4u ||
        profile.values.core.configuration.clock_plan.pit.reset_phase != 0u ||
        profile.values.allowed_session_options != 0u ||
        profile.values.port_leaf_count != 0u ||
        profile.values.memory_window_count != 0u ||
        profile.values.irq_route_count != 0u ||
        profile.values.drq_route_count != 0u ||
        !profile.topology.dma_present ||
        !profile.topology.display_present ||
        !profile.topology.display.cga_memory ||
        profile.topology.display.ega_present ||
        profile.topology.display.ports.crtc_first != 0x03d4u ||
        profile.topology.display.ports.crtc_last != 0x03dau ||
        profile.topology.dma.controller_count != 1u ||
        profile.topology.dma.cascade_channel != 0u ||
        !profile.topology.fdc_present ||
        profile.topology.dma.fdc_channel != 2u ||
        profile.topology.rtc_cmos_present || !profile.topology.hdc_present ||
        profile.topology.hdc_media_id != APP_MY5160_HDD_MEDIA_ID ||
        profile.topology.hdc_slave_media_id != NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID ||
        profile.topology.hdc.protocol != NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT ||
        profile.topology.hdc.irq != 5u ||
        profile.topology.hdc.service.command_ticks != 250u ||
        profile.topology.hdc.service.next_sector_ticks != 0u ||
        profile.topology.hdc.bus.xebec.data_port != 0x0320u ||
        profile.topology.hdc.bus.xebec.hardware_status_reset_port != 0x0321u ||
        profile.topology.hdc.bus.xebec.jumpers_select_port != 0x0322u ||
        profile.topology.hdc.bus.xebec.dma_irq_mask_port != 0x0323u ||
        profile.topology.hdc.bus.xebec.dma_channel != 3u ||
        profile.topology.hdc.bus.xebec.drive_type !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2 ||
        profile.topology.hdc.bus.xebec.expected_media_geometry.logical_sector_count !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_LOGICAL_SECTOR_COUNT ||
        profile.topology.hdc.bus.xebec.expected_media_geometry.bytes_per_sector !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_BYTES_PER_SECTOR ||
        profile.topology.hdc.bus.xebec.expected_media_geometry.cylinders !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_CYLINDERS ||
        profile.topology.hdc.bus.xebec.expected_media_geometry.heads !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_HEADS ||
        profile.topology.hdc.bus.xebec.expected_media_geometry.sectors_per_track !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_TYPE_2_SECTORS_PER_TRACK) return 1;
    if (profile.topology.fdc_drives.media_id[0] !=
            APP_MY5160_FDD_MEDIA_ID ||
        profile.topology.fdc_drives.media_id[1] != NXVM_HARDWARE_BOARD_BASE_MEDIA_ID_INVALID ||
        profile.topology.fdc.dor_port != 0x03f2u ||
        profile.topology.fdc.status_port != 0x03f4u ||
        profile.topology.fdc.data_port != 0x03f5u ||
        profile.topology.fdc.direction_port != 0u ||
        profile.topology.fdc.control_port != 0u || profile.topology.fdc.irq != 6u ||
        profile.topology.fdc.dma_channel != 2u ||
        profile.topology.fdc.clock_ticks_per_second != 4772727u) return 1;
    return 0;
}

static lib_i32 app_my5160_test_xt_5160_268_topology_constructs_one_xt_route(void)
{
    app_my5160_plan_snapshot profile;
    nxvm_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    nxvm_hardware_board_base_state *board = LIB_NULL;
    nxvm_hardware_board_base_dma_request_binding binding = {0};
    nxvm_hardware_board_base_media_registry *media = LIB_NULL;
    nxvm_hardware_chips_video_snapshot snapshot = {0};
    nxvm_hardware_test_board_base_support_composition_observation composition;
    const lib_u8 cells[] = { 'X', 0x1fu };
    lib_u8 open_bus_byte = 0u;
    lib_i32 failed = 1;

    if (app_my5160_plan_create(&profile, LIB_FALSE) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_plan_create(&profile.values.core.configuration, &plan) != LIB_STATUS_OK ||
        plan == LIB_NULL || nxvm_hardware_board_base_media_registry_create(&media) != LIB_STATUS_OK ||
        media == LIB_NULL || nxvm_hardware_board_base_media_registry_bind(media,
        APP_MY5160_FDD_MEDIA_ID, LIB_NULL,
        &app_my5160_test_xt_5160_268_fdd_provider) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_freeze(media) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_plan_bind_media_registry(plan, media) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_plan_set_topology(plan, &profile.topology) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_create_from_plan(plan, &machine, &board) != LIB_STATUS_OK ||
        machine == LIB_NULL || board == LIB_NULL ||
        nxvm_hardware_board_base_get_fdc_dma_request_binding(board, &binding) != LIB_STATUS_OK ||
        binding.core_token == 0u || binding.channel != 2u) goto done;
    composition = nxvm_hardware_test_board_base_support_capture_composition(board);
    if (composition.fdc.irq != 6u || composition.fdc.dma_channel != 2u ||
        composition.fdc.clock_ticks_per_second != 4772727u ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03f4u, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03f5u, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03f2u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03f5u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03f7u, LIB_FALSE, LIB_FALSE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03f7u, LIB_TRUE, LIB_FALSE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03d4u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03d5u, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03d8u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03d9u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03dau, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x03c0u, LIB_FALSE, LIB_FALSE) ||
        !composition.hdc_configured ||
        composition.hdc.protocol != NXVM_HARDWARE_BOARD_BASE_HDC_PROTOCOL_XEBEC_XT ||
        composition.hdc.bus.xebec.drive_type !=
            NXVM_HARDWARE_BOARD_BASE_XEBEC_DRIVE_TYPE_2 ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0320u, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0320u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0321u, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0321u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0322u, LIB_FALSE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0322u, LIB_TRUE, LIB_TRUE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0323u, LIB_FALSE, LIB_FALSE) ||
        nxvm_hardware_test_board_base_composition_machine_fixture_expect_port(machine, 0x0323u, LIB_TRUE, LIB_TRUE) ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x000c8000u,
        &open_bus_byte, sizeof(open_bus_byte)) != LIB_STATUS_OK ||
        open_bus_byte != 0xffu ||
        x86_core_base_machine_bus_write(machine, 0x03d8u, 0x0du) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x000b8000u, cells, sizeof(cells)) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_capture_display_snapshot(board, &snapshot) != LIB_STATUS_OK ||
        snapshot.kind != NXVM_HARDWARE_CHIPS_VIDEO_KIND_TEXT ||
        snapshot.characters[0] != 'X' || snapshot.attributes[0] != 0x1fu) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    nxvm_hardware_board_base_media_registry_destroy(media);
    nxvm_hardware_board_base_plan_destroy(plan);
    return failed;
}

static lib_i32 app_my5160_test_xt_check_rom(nxvm_machine_runtime_instance *session, lib_u32 address,
    const lib_u8 *expected)
{
    emulator_machine_driver driver;
    const x86_debug_request request = {
        .operation = X86_DEBUG_READ_LINEAR, .address = address, .bytes = 2u};
    x86_debug_response response;
    lib_size bytes;

    return nxvm_machine_runtime_describe_emulator_driver(session, &driver) != LIB_STATUS_OK ||
        driver.execute_debug(driver.context, &request, sizeof(request),
            &response, sizeof(response), &bytes) != LIB_STATUS_OK ||
        bytes != sizeof(response) || response.data[0] != expected[0] ||
        response.data[1] != expected[1];
}

static lib_i32 app_my5160_test_xt_5160_268_byob_session_uses_one_xt_route(void)
{
    static lib_u8 system[APP_MY5160_SYSTEM_ROM_BYTES];
    static lib_u8 xebec[APP_MY5160_XEBEC_ROM_BYTES] = {0x5au, 0xa5u};
    static lib_u8 video[512] = {0x55u, 0xaau, 1u};
    nxvm_machine_runtime_config config = {
        .bios_count = 1u
    };
    nxvm_machine_runtime_assets assets = { .bios = {
        { system, sizeof(system) }, { xebec, sizeof(xebec) }
    }, .video = { video, sizeof(video) } };
    nxvm_machine_runtime_instance *session = LIB_NULL;
    nxvm_machine_runtime_reset_vector vector;
    lib_i32 failed = 1;

    if (app_my5160_test_xt_test_create(
            &config, &assets, &session) != LIB_STATUS_OK ||
        session == LIB_NULL ||
        nxvm_machine_runtime_get_reset_vector(session, &vector) != LIB_STATUS_OK ||
        app_my5160_test_xt_check_rom(session, 0x000c0000u, video)) goto done;
    if (nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    session = LIB_NULL;
    config.bios_count = 2u;
    assets.bios[1].bytes = sizeof(xebec) - 1u;
    if (app_my5160_test_xt_test_create(&config, &assets, &session) != LIB_STATUS_INVALID_ARGUMENT ||
        session != LIB_NULL) goto done;
    assets.bios[1].bytes = sizeof(xebec);
    if (app_my5160_test_xt_test_create(
        &config, &assets, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || app_my5160_test_xt_check_rom(session,
            APP_MY5160_XEBEC_ROM_PHYSICAL_START, xebec)) goto done;
    if (nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    session = LIB_NULL;
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086;
    failed = app_my5160_test_xt_test_create(
        &config, &assets, &session) !=
        LIB_STATUS_INVALID_ARGUMENT || session != LIB_NULL;
done:
    return nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK || failed;
}

int main(void)
{
    if (app_my5160_test_xt_5160_268_contract_is_fixed() ||
        app_my5160_test_xt_5160_268_topology_constructs_one_xt_route() ||
        app_my5160_test_xt_5160_268_byob_session_uses_one_xt_route()) return 1;
    lib_c_printf("XT-FIXED-PROFILE:OK\n");
    lib_c_printf("XT-B2-SHARED-TOPOLOGY:OK\n");
    lib_c_printf("XT-FDC-PLAN:OK\n");
    lib_c_printf("XT-NO-AT-FDC-ALIAS:OK\n");
    lib_c_printf("XT-CGA-PLAN:OK\n");
    lib_c_printf("XT-NO-VIDEO-ALIAS:OK\n");
    lib_c_printf("XT-TYPE2:OK\n");
    lib_c_printf("XT-B6-BYOB-SESSION:OK\n");
    return 0;
}
