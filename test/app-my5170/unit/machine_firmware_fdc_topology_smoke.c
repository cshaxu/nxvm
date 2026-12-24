#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"

#include "../../nxvm-hardware/board-base/composition/composition_fixture_interface.h"
#include "../../nxvm-hardware/board-base/support/composition_fixture_interface.h"
#include "../../nxvm-machine/runtime/support/session_checks_interface.h"
#include "app-my5170/machine_config_interface.h"
#include "../support/session_assets_interface.h"

lib_i32 main(void)
{
    const nxvm_machine_runtime_config config = {0};
    const nxvm_hardware_board_base_pc_at_descriptor *profile =
        vm_profile_ibm_5170_model_339_descriptor_get();
    const nxvm_hardware_board_at_route *route;
    nxvm_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed = 1;
    if (profile == LIB_NULL ||
        profile->firmware_slot !=
            NXVM_HARDWARE_BOARD_BASE_PC_AT_FIRMWARE_SLOT_IBM_5170_REV3_ABSTRACT ||
        profile->diskette_drive_a_field_upgrade || profile->cmos.floppy_type != 0x20u ||
        vm_test_ibm_5170_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) goto done;

    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    route = nxvm_hardware_board_at_route_find(profile->routes, profile->route_count,
        NXVM_HARDWARE_BOARD_AT_ROUTE_FDC_IRQ6_DMA2);
    if (route == LIB_NULL || route->irq != 6u ||
        route->dma_channel != 2u ||
        !nxvm_hardware_test_board_base_composition_port_accepts_write(view.core, 0x03f2u) ||
        !nxvm_hardware_test_board_base_composition_port_accepts_read(view.core, 0x03f4u) ||
        !nxvm_hardware_test_board_base_composition_port_accepts_write(view.core, 0x03f5u)) goto done;
    const nxvm_hardware_test_board_base_support_composition_observation composition =
        nxvm_hardware_test_board_base_support_capture_composition(view.board);
    failed = composition.fdc.irq != route->irq ||
        composition.fdc.dma_channel != route->dma_channel;
done:
    failed |= nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("MODEL339-FIRMWARE-FDC-TOPOLOGY:OK\n");
    return 0;
}
