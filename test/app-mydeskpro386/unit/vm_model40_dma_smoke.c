#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "lib/types/file_interface.h"

#include "../../x86-nxvm/board-base/composition/bus_fixture_interface.h"
#include "../../x86-nxvm/board-base/board_binding_fixture_interface.h"
#include "../../x86-nxvm/board-base/support/composition_fixture_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "../support/model40_session_assets_interface.h"

lib_i32 main(void)
{
    x86_nxvm_machine *session = LIB_NULL;
    lib_i32 failed = 0;
    const x86_nxvm_board_dma_channel_provider duplicate_provider = {0};
    x86_nxvm_board_dma_request_binding duplicate_request = {0};
    x86_core_machine_executor_config executor = {0};
    lib_size constructor_count = 0u;

    test_board_observe_constructor(&executor, &constructor_count);
    const lib_status created = vm_model40_fixture_create(&session);
    test_board_observe_constructor(LIB_NULL, LIB_NULL);

    if (created != LIB_STATUS_OK || constructor_count != 1u ||
        session == LIB_NULL || !test_board_capture_composition(test_x86_nxvm_session_observe(session).board).dma_configured ||
        executor.transaction_contract.dma_cycle_wait_quanta != 1u ||
        executor.transaction_contract.dma_cycle_bus_ready_gate_enabled != LIB_TRUE ||
        test_board_capture_composition(test_x86_nxvm_session_observe(session).board).dma_wiring.fdc_channel != 2u ||
        test_board_capture_composition(test_x86_nxvm_session_observe(session).board).dma_wiring.controller_count !=
            X86_NXVM_BOARD_DMA_CONTROLLER_COUNT ||
        test_board_capture_composition(test_x86_nxvm_session_observe(session).board).dma_wiring.cascade_channel !=
            X86_NXVM_BOARD_DMA_CASCADE_CHANNEL ||
        test_board_dma_duplicate_bind(test_x86_nxvm_session_observe(session).board, 2u,
            &duplicate_provider, &duplicate_request) !=
            LIB_STATUS_INVALID_STATE) {
        failed = 1;
        goto done;
    }

    test_x86_nxvm_machine_fixture_write_port(test_x86_nxvm_session_observe(session).core, 0x00d6u,
        0xc0u);
    test_x86_nxvm_machine_fixture_write_port(test_x86_nxvm_session_observe(session).core, 0x00d4u,
        0u);
    test_x86_nxvm_machine_fixture_write_port(test_x86_nxvm_session_observe(session).core, 0x000bu,
        0x86u);
    test_x86_nxvm_machine_fixture_write_port(test_x86_nxvm_session_observe(session).core, 0x000eu,
        0u);
    test_x86_nxvm_machine_fixture_write_port(test_x86_nxvm_session_observe(session).core, 0x0009u,
        0x06u);
    if (!test_board_dma_has_pending_request(test_x86_nxvm_session_observe(session).board)) {
        failed = 1;
        goto done;
    }

    if (!test_x86_nxvm_session_reset(session) ||
            test_board_dma_has_pending_request(test_x86_nxvm_session_observe(session).board)) {
        failed = 1;
        goto done;
    }

done:
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("DUAL-DMA-TOPOLOGY:OK\n");
    lib_c_printf("DMA-WORD-CASCADE:OK\n");
    lib_c_printf("DMA-RESET-BINDING:OK\n");
    lib_c_printf("D4-DMA-GRANT-WAIT:OK\n");
    lib_c_printf("D4-DMA-BUSRDY:OK\n");
    return 0;
}
