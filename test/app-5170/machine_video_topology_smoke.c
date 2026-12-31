#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "../ibmpc-hardware/board-base/composition/bus_fixture_interface.h"
#include "../ibmpc-hardware/board-base/support/video_topology_fixture_interface.h"
#include "support/session_assets_interface.h"
#include "../ibmpc-machine/runtime/support/session_checks_interface.h"

lib_i32 main(void)
{
    const ibmpc_machine_runtime_config config = {0};
    ibmpc_hardware_chips_video_snapshot snapshot;
    lib_u8 value = 0x5au;
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = app_5170_test_support_ibm_5170_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL;

    if (!failed) failed = ibmpc_hardware_test_board_base_support_video_cga_ports(ibmpc_machine_test_runtime_support_session_observe(session).core);
    if (!failed) failed = !ibmpc_machine_test_runtime_support_session_reset(session);
    if (!failed) {
        const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);

        failed = ibmpc_hardware_test_board_base_support_video_aperture_mismatch(view.board, LIB_FALSE) ||
            ibmpc_hardware_board_base_capture_display_snapshot(view.board, &snapshot) != LIB_STATUS_OK ||
            snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT ||
            x86_core_base_machine_memory_write(view.core, 0x000a0000u,
                &value, sizeof(value)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(view.core, 0x000a0000u,
                &value, sizeof(value)) != LIB_STATUS_OK || value != 0xffu;
    }
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("MY5170:CGA-TOPOLOGY:OK\n");
    return 0;
}
