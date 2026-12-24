#include "../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "../../nxvm-hardware/board-base/composition/bus_fixture_interface.h"
#include "../../nxvm-hardware/support/video_topology_fixture_interface.h"
#include "../../nxvm-hardware/board-base/support/video_topology_fixture_interface.h"
#include "../support/rom/session_assets_interface.h"

lib_i32 main(void)
{
    nxvm_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = vm_test_default_pc_at_session_create(LIB_NULL, &session) !=
        LIB_STATUS_OK || session == LIB_NULL;

    if (!failed) failed |= test_video_ega_ports(nxvm_machine_test_runtime_support_session_observe(session).core);
    if (!failed) failed |= !nxvm_machine_test_runtime_support_session_reset(session);
    if (!failed) failed |= nxvm_hardware_test_board_base_support_video_aperture_mismatch(nxvm_machine_test_runtime_support_session_observe(session).board, LIB_TRUE) << 5;
    if (!failed) {
        lib_u32 value = 0xa5u;

        nxvm_hardware_test_board_base_composition_machine_fixture_write_port(nxvm_machine_test_runtime_support_session_observe(session).core, 0x3ceu, 6u);
        failed |= (x86_core_machine_bus_read(nxvm_machine_test_runtime_support_session_observe(session).core, 0x3cfu, &value) !=
            LIB_STATUS_UNSUPPORTED || value != 0xa5u) << 6;
    }
    failed |= nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("NXVM:EGA-TOPOLOGY:OK\n");
    return 0;
}
