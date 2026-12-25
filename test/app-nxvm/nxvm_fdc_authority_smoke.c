#include "nxvm-machine/media/media_interface.h"
#include "../nxvm-machine/runtime/support/session_checks_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "../nxvm-hardware/board-base/support/controller_fixture_interface.h"
#include <stdio.h>

#include "support/rom/session_assets_interface.h"

lib_i32 main(void)
{
    nxvm_machine_runtime_instance *session;
    const nxvm_machine_runtime_instance *machine;

    if (app_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) return 1;
    machine = session;
    if (machine == LIB_NULL ||
        !nxvm_machine_test_runtime_support_session_has_registry(machine) ||
        !nxvm_hardware_test_board_base_support_fdc_binding_matches(nxvm_machine_test_runtime_support_session_observe(machine).board, nxvm_machine_test_runtime_support_session_observe(machine).core,
            NXVM_MACHINE_MEDIA_FDD_ID, 2u)) {
        nxvm_machine_runtime_destroy(session);
        return 1;
    }
    if (nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    puts("FDC-DMA-BINDING:OK");
    puts("FDC-TOPOLOGY:VM:OK");
    return 0;
}
