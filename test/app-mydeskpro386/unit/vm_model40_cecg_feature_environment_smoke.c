#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "lib/types/file_interface.h"

#include "x86-nxvm/board-base/vadp_interface.h"
#include "../../x86-nxvm/board-base/composition/bus_fixture_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "../support/model40_session_assets_interface.h"

lib_i32 main(void)
{
    x86_nxvm_machine *session = LIB_NULL;
    x86_video_snapshot snapshot;
    static const lib_u8 text[] = { 'O', 0x07u, 'K', 0x07u };
    lib_i32 failed = 0;

    failed |= vm_model40_fixture_create(&session) !=
        LIB_STATUS_OK || session == LIB_NULL;
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);
        /* This Feature-register receiver needs a real two-character text row. */
        const lib_u8 geometry[][2] = {
            {1u, 1u}, {9u, 7u}, {0x12u, 7u}, {0x13u, 1u},
            {0x17u, 0xa3u}, {0x18u, 0xffu}
        };

        for (lib_size index = 0u; index < sizeof(geometry) / sizeof(geometry[0]); ++index) {
            test_x86_nxvm_machine_fixture_write_port(view.core, 0x03d4u,
                geometry[index][0]);
            test_x86_nxvm_machine_fixture_write_port(view.core, 0x03d5u,
                geometry[index][1]);
        }
        test_x86_nxvm_machine_fixture_write_port(view.core, 0x03ceu, 6u);
        test_x86_nxvm_machine_fixture_write_port(view.core, 0x03cfu, 0x0eu);
        failed |= x86_core_machine_memory_write(view.core,
            0x000b8000u, text, sizeof(text)) != LIB_STATUS_OK ||
            x86_nxvm_board_capture_display_snapshot(view.board, &snapshot) !=
                LIB_STATUS_OK || snapshot.kind != X86_VIDEO_KIND_TEXT ||
            snapshot.characters[0] != 'O' || snapshot.characters[1] != 'K';
    }
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);
        failed |= test_x86_nxvm_machine_fixture_read_bus(view.core,
            0x07c6u) != 0x0du;
        for (lib_u8 feature = 0u; feature < 4u; ++feature) {
            test_x86_nxvm_machine_fixture_write_port(view.core,
                0x03dau, feature);
            failed |= test_x86_nxvm_machine_fixture_read_bus(view.core,
                0x07c6u) != 0x0du;
        }
        failed |= x86_core_machine_bus_write(view.core, 0x07c6u,
            0xffu) != LIB_STATUS_UNSUPPORTED ||
            test_x86_nxvm_machine_fixture_read_bus(view.core,
                0x07c6u) != 0x0du;
    }
    if (!failed) failed = !test_x86_nxvm_session_reset(session);
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);
        failed |= test_x86_nxvm_machine_fixture_read_bus(view.core,
            0x07c6u) != 0x0du;
    }
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (!failed) {
        lib_c_printf("MODEL40-FEATURE-ENVIRONMENT:OK\n");
        return 0;
    }
    lib_c_fprintf(lib_c_stderr, "MODEL40-FEATURE-ENVIRONMENT:FAIL\n");
    return 1;
}
