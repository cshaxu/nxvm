#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include "../ibmpc-hardware/board-base/composition/composition_fixture_interface.h"
#include "../ibmpc-hardware/board-base/support/composition_fixture_interface.h"
#include "../ibmpc-hardware/board-base/support/kbc_state_fixture_interface.h"
#include "lib/types/file_interface.h"

#include "app-default/machine_config_interface.h"

#include "support/rom/session_assets_interface.h"

static lib_i32 app_default_test_pcat_topology_registry_matches_profile(
    const ibmpc_hardware_board_base_pc_at_descriptor *profile)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    const ibmpc_hardware_board_at_route *pit_route;
    const ibmpc_hardware_board_at_route *keyboard_route;
    const ibmpc_hardware_board_at_route *aux_route;
    const ibmpc_hardware_board_at_route *cmos_route;
    const ibmpc_hardware_board_at_route *fdc_route;
    ibmpc_hardware_test_board_base_support_composition_observation board;
    lib_size index;
    lib_i32 failed = 0;

    if (app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    board = ibmpc_hardware_test_board_base_support_capture_composition(view.board);
    for (index = 0u; index < profile->port_leaf_count; ++index) {
        const ibmpc_hardware_board_at_port_leaf *leaf =
            &profile->port_leaves[index];

        failed |= ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, leaf->port) != leaf->read ||
            ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, leaf->port) != leaf->write;
    }
    failed |= x86_core_base_machine_reset(view.core) != LIB_STATUS_OK;
    pit_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_PIT_IRQ0);
    keyboard_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_KEYBOARD_IRQ1);
    aux_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_AUX_IRQ12);
    cmos_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_CMOS_IRQ8);
    fdc_route = ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count,
        IBMPC_HARDWARE_BOARD_AT_ROUTE_FDC_IRQ6_DMA2);
    failed |= pit_route == LIB_NULL || keyboard_route == LIB_NULL || aux_route == LIB_NULL ||
        cmos_route == LIB_NULL || fdc_route == LIB_NULL ||
        !ibmpc_hardware_test_board_base_support_pic_source_matches(view.board, IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_PIT_IRQ0, pit_route->irq) ||
        !ibmpc_hardware_test_board_base_support_pic_source_matches(view.board, IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_KEYBOARD_IRQ1, keyboard_route->irq) ||
        !ibmpc_hardware_test_board_base_support_kbc_aux_enabled(view.board) ||
        !ibmpc_hardware_test_board_base_support_kbc_command_matches(view.board,
            view.core, 0x20u, 0x20u, 0u) ||
        !ibmpc_hardware_test_board_base_support_pic_source_matches(view.board, IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_KEYBOARD_IRQ12, aux_route->irq) ||
        board.rtc_irq != cmos_route->irq ||
        board.fdc.irq != fdc_route->irq ||
        board.fdc.dma_channel !=
            fdc_route->dma_channel ||
        board.hdc.irq !=
            profile->hdc.irq;
    failed |= !ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x0061u) ||
        !ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x0061u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x0062u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x0062u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x0063u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x0063u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x03d6u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x03d6u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x03d7u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x03d7u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_read(view.core, 0x03f3u) ||
        ibmpc_hardware_test_board_base_composition_port_accepts_write(view.core, 0x03f3u);
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

static lib_i32 app_default_test_pcat_topology_routes_are_explicit(
    const ibmpc_hardware_board_base_pc_at_descriptor *profile)
{
    static const ibmpc_hardware_board_at_route expected[] = {
        { IBMPC_HARDWARE_BOARD_AT_ROUTE_PIT_IRQ0, 0u,
            IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL },
        { IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_KEYBOARD_IRQ1, 1u,
            IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL },
        { IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_AUX_IRQ12, 12u,
            IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL },
        { IBMPC_HARDWARE_BOARD_AT_ROUTE_CMOS_IRQ8, 8u,
            IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL },
        { IBMPC_HARDWARE_BOARD_AT_ROUTE_FDC_IRQ6_DMA2, 6u, 2u }
    };
    lib_size index;

    if (profile->route_count != sizeof(expected) / sizeof(expected[0])) return 1;
    for (index = 0u; index < profile->route_count; ++index) {
        const ibmpc_hardware_board_at_route *route =
            ibmpc_hardware_board_at_route_find(profile->routes, profile->route_count, expected[index].source);

        if (route == LIB_NULL || lib_memory_compare(route, &expected[index],
                sizeof(*route)) != 0) return 1;
    }
    return 0;
}

static lib_i32 app_default_test_pcat_topology_rejects_before_registration(
    const ibmpc_hardware_board_base_pc_at_descriptor *source)
{
    ibmpc_hardware_board_base_pc_at_descriptor invalid = *source;
    ibmpc_hardware_board_at_port_leaf leaves[96];

    if (source->port_leaf_count > sizeof(leaves) / sizeof(leaves[0])) return 1;
    lib_memory_copy(leaves, source->port_leaves,
        source->port_leaf_count * sizeof(leaves[0]));
    leaves[0].read = LIB_FALSE;
    invalid.port_leaves = leaves;
    /* Profile now owns construction validation; Machine accepts only a
     * frozen plan and cannot be fed a second descriptor route. */
    return ibmpc_hardware_board_base_pc_at_descriptor_is_valid(&invalid) ? 1 : 0;
}

lib_i32 main(void)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *profile =
        app_default_default_pc_at_descriptor_get();

    if (profile == LIB_NULL || !ibmpc_hardware_board_base_pc_at_descriptor_is_valid(profile) ||
        app_default_test_pcat_topology_registry_matches_profile(profile) != 0 ||
        app_default_test_pcat_topology_routes_are_explicit(profile) != 0 ||
        app_default_test_pcat_topology_rejects_before_registration(profile) != 0) {
        return 1;
    }
    lib_c_printf("PCAT-TOPOLOGY:OK\n");
    return 0;
}
