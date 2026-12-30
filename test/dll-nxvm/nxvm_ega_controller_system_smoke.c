#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "support/rom/session_assets_interface.h"

lib_i32 main(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_u8 value = 0x5au;
    lib_u8 read_value = 0u;
    lib_u32 port_value = 0u;
    lib_i32 failed = 0;

    if (dll_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_active(session) || ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL) {
        return 1;
    }
    (void)ibmpc_machine_test_runtime_support_session_reset(session);
    failed |= x86_core_base_machine_debug_write_port(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03ceu, 6u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_bus_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03cfu, &port_value) != LIB_STATUS_UNSUPPORTED || port_value != 0u;
    failed |= x86_core_base_machine_debug_write_port(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03cfu, 0x09u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_bus_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03cfu, &port_value) != LIB_STATUS_UNSUPPORTED || port_value != 0u;
    failed |= x86_core_base_machine_memory_write(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x000b0000u,
        &value, sizeof(value)) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x000b0000u,
        &read_value, sizeof(read_value)) != LIB_STATUS_OK || read_value != value;
    failed |= x86_core_base_machine_debug_write_port(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03c0u, 0x32u) != LIB_STATUS_OK || x86_core_base_machine_debug_write_port(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03c0u, 0xffu) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_bus_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03c1u, &port_value) != LIB_STATUS_UNSUPPORTED || port_value != 0u;
    (void)x86_core_base_machine_debug_read_port(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03dau, &port_value);
    failed |= x86_core_base_machine_debug_write_port(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03c0u, 0x10u) != LIB_STATUS_OK;
    port_value = 0x5au;
    failed |= x86_core_base_machine_bus_read(ibmpc_machine_test_runtime_support_session_observe(session).core, 0x03c1u, &port_value) != LIB_STATUS_UNSUPPORTED || port_value != 0x5au;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    printf("EGA-CONTROLLER:SYSTEM:OK\n");
    printf("REGRESSIONS:OK\n");
    return 0;
}
