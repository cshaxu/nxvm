#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "../../x86-nxvm/board-base/composition/bus_fixture_interface.h"
#include "../../x86-nxvm/support/video_topology_fixture_interface.h"
#include "../../x86-nxvm/board-base/support/video_topology_fixture_interface.h"
#include "../support/session_assets_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"

lib_i32 main(void)
{
    const x86_nxvm_machine_config config = {0};
    x86_video_snapshot snapshot;
    lib_u8 value = 0x5au;
    x86_nxvm_machine *session = LIB_NULL;
    lib_i32 failed = vm_test_ibm_5170_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL;

    if (!failed) failed = test_video_cga_ports(test_x86_nxvm_session_observe(session).core);
    if (!failed) failed = !test_x86_nxvm_session_reset(session);
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);

        failed = test_video_aperture_mismatch(view.board, LIB_FALSE) ||
            x86_nxvm_board_capture_display_snapshot(view.board, &snapshot) != LIB_STATUS_OK ||
            snapshot.kind != X86_VIDEO_KIND_TEXT ||
            x86_core_machine_memory_write(view.core, 0x000a0000u,
                &value, sizeof(value)) != LIB_STATUS_OK ||
            x86_core_machine_memory_read(view.core, 0x000a0000u,
                &value, sizeof(value)) != LIB_STATUS_OK || value != 0xffu;
    }
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("MY5170:CGA-TOPOLOGY:OK\n");
    return 0;
}
