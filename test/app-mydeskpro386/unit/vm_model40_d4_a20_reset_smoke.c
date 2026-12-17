#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "lib/types/file_interface.h"

#include "../../x86-nxvm/board-base/composition/composition_fixture_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "../support/model40_session_assets_interface.h"

lib_i32 main(void)
{
    static lib_u8 even[MYDESKPRO386_ROM_CHIP_BYTES];
    static lib_u8 odd[MYDESKPRO386_ROM_CHIP_BYTES];
    x86_core_machine_run_result result;
    lib_u8 high_rom_byte = 0u;
    x86_nxvm_machine *session = LIB_NULL;
    lib_i32 failed = 0;

    odd[0u] = 0xa5u;

    failed |= vm_model40_fixture_create_bytes(even, odd, &session) != LIB_STATUS_OK ||
        session == LIB_NULL;
    if (!failed) {
        const test_x86_nxvm_session_view view = test_x86_nxvm_session_observe(session);
        failed |= !test_x86_nxvm_a20_is_enabled(view.core) ||
            x86_core_machine_bus_write(view.core, 0x0064u, 0xd1u) !=
                LIB_STATUS_OK ||
            x86_core_machine_bus_write(view.core, 0x0060u, 0x03u) !=
                LIB_STATUS_OK || !test_x86_nxvm_a20_is_enabled(view.core) ||
            x86_core_machine_bus_write(view.core, 0x0064u, 0xd1u) !=
                LIB_STATUS_OK ||
            x86_core_machine_bus_write(view.core, 0x0060u, 0x01u) !=
                LIB_STATUS_OK || test_x86_nxvm_a20_is_enabled(view.core) ||
            x86_core_machine_memory_read(view.core,
                MYDESKPRO386_ROM_HIGH_RESET_ALIAS_START + 1u, &high_rom_byte,
                sizeof(high_rom_byte)) != LIB_STATUS_OK || high_rom_byte != 0xa5u ||
            x86_core_machine_bus_write(view.core, 0x0064u, 0xd1u) !=
                LIB_STATUS_OK ||
            x86_core_machine_bus_write(view.core, 0x0060u, 0u) !=
                LIB_STATUS_OK ||
            x86_core_machine_run(view.core, (x86_core_machine_run_budget){1u, 0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_MACHINE_STOP_RESET_REQUESTED ||
            test_x86_nxvm_a20_is_enabled(view.core);
    }
    failed |= x86_nxvm_machine_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("D4-SKEY-A20:OK\n");
    lib_c_printf("CORE-VM-RESET-OWNER:OK\n");
    lib_c_printf("MODEL40-A20-POLICY:OK\n");
    return 0;
}
