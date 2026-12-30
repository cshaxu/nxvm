#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/profile_contract_interface.h"

static const lib_u32 ibmpc_hardware_test_board_base_vm_profile_contract_ids[] = {7u};

static ibmpc_hardware_board_base_contract_values ibmpc_hardware_test_board_base_vm_profile_contract_values_create(void)
{
    ibmpc_hardware_board_base_contract_values values = {0};

    values.core.id = 7u;
    values.core.configuration.memory_bytes = 1024u;
    values.core.configuration.cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086;
    values.enabled_devices = 1u;
    values.port_leaves[0] = (ibmpc_hardware_board_base_contract_port_leaf) {
        1u, 0x20u, LIB_TRUE, LIB_TRUE};
    values.port_leaf_count = 1u;
    values.memory_windows[0] = (ibmpc_hardware_board_base_contract_window) {0u, 0xffu, 1u};
    values.memory_window_count = 1u;
    values.irq_routes[0] = (ibmpc_hardware_board_base_contract_route) {1u, 5u};
    values.irq_route_count = 1u;
    values.drq_routes[0] = (ibmpc_hardware_board_base_contract_route) {1u, 2u};
    values.drq_route_count = 1u;
    values.firmware_policy = IBMPC_HARDWARE_BOARD_BASE_CONTRACT_FIRMWARE_POLICY_BUILTIN;
    values.media_policy = IBMPC_HARDWARE_BOARD_BASE_CONTRACT_MEDIA_POLICY_SESSION;
    values.allowed_session_options = 1u;
    return values;
}

static lib_i32 ibmpc_hardware_test_board_base_vm_profile_contract_accepts_direct_values(void)
{
    const ibmpc_hardware_board_base_contract_catalog catalog = {ibmpc_hardware_test_board_base_vm_profile_contract_ids,
        sizeof(ibmpc_hardware_test_board_base_vm_profile_contract_ids) / sizeof(ibmpc_hardware_test_board_base_vm_profile_contract_ids[0])};
    const ibmpc_hardware_board_base_contract_values values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();

    return ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) != LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_vm_profile_contract_rejects_invalid_values(void)
{
    const ibmpc_hardware_board_base_contract_catalog catalog = {ibmpc_hardware_test_board_base_vm_profile_contract_ids,
        sizeof(ibmpc_hardware_test_board_base_vm_profile_contract_ids) / sizeof(ibmpc_hardware_test_board_base_vm_profile_contract_ids[0])};
    ibmpc_hardware_board_base_contract_values values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();

    values.port_leaves[0].device = 2u;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) == LIB_STATUS_OK) return 1;
    values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();
    values.irq_route_count = IBMPC_HARDWARE_BOARD_BASE_CONTRACT_ROUTE_CAPACITY + 1u;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) == LIB_STATUS_OK) return 1;
    values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();
    values.port_leaves[1] = values.port_leaves[0];
    values.port_leaf_count = 2u;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) == LIB_STATUS_OK) return 1;
    values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();
    values.irq_routes[1] = values.irq_routes[0];
    values.irq_route_count = 2u;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) == LIB_STATUS_OK) return 1;
    values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();
    values.memory_windows[1] = (ibmpc_hardware_board_base_contract_window) {0x80u, 0x17fu, 1u};
    values.memory_window_count = 2u;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) == LIB_STATUS_OK) return 1;
    values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();
    values.core.id = 0u;
    if (ibmpc_hardware_board_base_contract_validate(&values, &catalog, 1u) == LIB_STATUS_OK) return 1;
    values = ibmpc_hardware_test_board_base_vm_profile_contract_values_create();
    return ibmpc_hardware_board_base_contract_validate(&values, &catalog, 2u) == LIB_STATUS_OK;
}

lib_i32 main(void)
{
    return ibmpc_hardware_test_board_base_vm_profile_contract_accepts_direct_values() ||
        ibmpc_hardware_test_board_base_vm_profile_contract_rejects_invalid_values();
}
