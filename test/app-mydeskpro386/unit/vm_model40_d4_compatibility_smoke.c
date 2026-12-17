#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "../../x86-nxvm/board-base/support/composition_fixture_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "../support/model40_session_assets_interface.h"

static lib_i32 vm_model40_d4_read(x86_core_machine *machine,
    lib_u32 physical, lib_u8 expected)
{
    lib_u8 observed = 0u;

    return x86_core_machine_memory_read(machine, physical, &observed,
        sizeof(observed)) == LIB_STATUS_OK && observed == expected;
}

lib_i32 main(void)
{
    static lib_u8 even[MYDESKPRO386_ROM_CHIP_BYTES];
    static lib_u8 odd[MYDESKPRO386_ROM_CHIP_BYTES];
    x86_nxvm_machine_config invalid_config = {0};
    x86_nxvm_machine_assets missing_assets = {0};
    x86_nxvm_machine *session = LIB_NULL;
    x86_core_machine_run_result result;
    lib_u8 write = 0u;
    lib_u32 port_b = 0u;
    lib_i32 failed = 0;

    even[0u] = 0x11u;
    odd[0u] = 0x22u;
    even[0x3ff8u] = 0xf4u;

    failed |= vm_model40_fixture_machine_create_from_assets(
        &invalid_config, &missing_assets, &session) !=
        LIB_STATUS_INVALID_ARGUMENT || session != LIB_NULL;
    if (!failed) failed |= vm_model40_fixture_create_bytes(even, odd, &session) !=
        LIB_STATUS_OK || session == LIB_NULL;
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);

        failed = x86_core_machine_bus_read(view.core, X86_NXVM_BOARD_PC_AT_PORT_B,
                &port_b) != LIB_STATUS_OK || (port_b & 0x10u) == 0u ||
            (test_board_pit_advance(view.board, 18u),
             x86_core_machine_bus_read(view.core, X86_NXVM_BOARD_PC_AT_PORT_B,
                &port_b) != LIB_STATUS_OK) || (port_b & 0x10u) != 0u ||
            !vm_model40_d4_read(view.core,
                MYDESKPRO386_ROM_LOW_PHYSICAL_START, 0x11u) ||
            !vm_model40_d4_read(view.core,
                MYDESKPRO386_ROM_LOW_PHYSICAL_START + 1u, 0x22u) ||
            !vm_model40_d4_read(view.core, 0x000ffff0u, 0xf4u) ||
            x86_core_machine_memory_write(view.core,
                MYDESKPRO386_ROM_LOW_PHYSICAL_START, &write,
                sizeof(write)) != LIB_STATUS_OK ||
            /* Immutable firmware accepts the bus write but retains its sole ROM
             * byte; the companion mapping test covers the same property. */
            !vm_model40_d4_read(view.core, 0x000f0000u, 0x11u) ||
            x86_core_machine_set_address_clear_mask(view.core, 0u) != LIB_STATUS_OK ||
            x86_core_machine_reset(view.core) != LIB_STATUS_OK ||
            x86_core_machine_bus_read(view.core, X86_NXVM_BOARD_PC_AT_PORT_B,
                &port_b) != LIB_STATUS_OK || (port_b & 0x10u) == 0u;
    }
    if (!failed) failed |= x86_core_machine_run(test_x86_nxvm_session_observe(session).core,
        (x86_core_machine_run_budget) {1u, 0u}, &result) != LIB_STATUS_OK ||
        result.executed != 1u ||
        result.reason != X86_CORE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (!failed) lib_c_printf("D4-SOLE-ROM-MAP:OK\n");
    if (!failed) lib_c_printf("D4-COMPATIBILITY-RESET:OK\n");
    if (!failed) lib_c_printf("AT-REFRESH-CLOCK:OK\n");
    return failed ? 1 : 0;
}
