#include "video_registration_fixture.h"
#include "ibmpc-hardware/board-base/vadp.h"

static lib_u32 ibmpc_hardware_test_board_base_rejected_dependency;
static lib_bool ibmpc_hardware_test_board_base_rejection_reached;
static lib_size ibmpc_hardware_test_board_base_submitted_ports;
static lib_size ibmpc_hardware_test_board_base_published_memory;
static lib_size ibmpc_hardware_test_board_base_removed_memory;
static const void *ibmpc_hardware_test_board_base_published_owner;
static const void *ibmpc_hardware_test_board_base_removed_owner;

static lib_status ibmpc_hardware_test_board_base_video_test_ports(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    ibmpc_hardware_test_board_base_submitted_ports = count;
    if (ibmpc_hardware_test_board_base_rejected_dependency == 2u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_base_machine_install_port_routes(machine, routes, count);
}

static lib_status ibmpc_hardware_test_board_base_video_test_memory(x86_core_base_machine_context *machine,
    const x86_core_base_machine_memory_device_route *routes, lib_size count,
    const x86_core_base_machine_memory_watch *observer,
    const x86_core_base_machine_memory_parity_config *parity, void *owner)
{
    if (ibmpc_hardware_test_board_base_rejected_dependency == 1u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    const lib_status status = x86_core_base_machine_install_memory_device_routes(
        machine, routes, count, observer, parity, owner);
    if (status == LIB_STATUS_OK) {
        ++ibmpc_hardware_test_board_base_published_memory;
        ibmpc_hardware_test_board_base_published_owner = owner;
    }
    return status;
}

static lib_status ibmpc_hardware_test_board_base_video_test_remove_memory(x86_core_base_machine_context *machine,
    const void *owner)
{
    const lib_status status = x86_core_base_machine_remove_memory_device_routes(machine, owner);

    if (status == LIB_STATUS_OK) {
        ++ibmpc_hardware_test_board_base_removed_memory;
        ibmpc_hardware_test_board_base_removed_owner = owner;
    }
    return status;
}

/* Observe the real Board publication/rollback calls, never Machine storage. */
#define x86_core_base_machine_install_port_routes ibmpc_hardware_test_board_base_video_test_ports
#define x86_core_base_machine_install_memory_device_routes ibmpc_hardware_test_board_base_video_test_memory
#define x86_core_base_machine_remove_memory_device_routes ibmpc_hardware_test_board_base_video_test_remove_memory
#include "ibmpc-hardware/board-base/vadp.c"
#undef x86_core_base_machine_remove_memory_device_routes
#undef x86_core_base_machine_install_memory_device_routes
#undef x86_core_base_machine_install_port_routes

lib_i32 ibmpc_hardware_test_board_base_video_registration_initial_failure(ibmpc_hardware_board_base_vadp *adapter,
    x86_core_base_machine_context *machine)
{
    ibmpc_hardware_test_board_base_rejected_dependency = 2u;
    ibmpc_hardware_test_board_base_rejection_reached = LIB_FALSE;
    ibmpc_hardware_test_board_base_submitted_ports = 0u;
    const lib_i32 failed = ibmpc_hardware_test_board_base_video_registration_initialize(adapter, machine,
        LIB_STATUS_NO_MEMORY) || !ibmpc_hardware_test_board_base_rejection_reached || ibmpc_hardware_test_board_base_submitted_ports != 8u;

    ibmpc_hardware_test_board_base_rejected_dependency = 0u;
    return failed;
}

lib_i32 ibmpc_hardware_test_board_base_video_registration_dependency_failure(ibmpc_hardware_board_base_vadp *adapter,
    const ibmpc_hardware_board_base_display_config *config, lib_bool reject_memory,
    lib_size port_count)
{
    ibmpc_hardware_test_board_base_rejected_dependency = reject_memory ? 1u : 2u;
    ibmpc_hardware_test_board_base_rejection_reached = LIB_FALSE;
    ibmpc_hardware_test_board_base_submitted_ports = ibmpc_hardware_test_board_base_published_memory = ibmpc_hardware_test_board_base_removed_memory = 0u;
    ibmpc_hardware_test_board_base_published_owner = ibmpc_hardware_test_board_base_removed_owner = LIB_NULL;
    const lib_i32 failed = ibmpc_hardware_test_board_base_video_registration_configure_rollback(adapter,
        config, LIB_STATUS_NO_MEMORY) || !ibmpc_hardware_test_board_base_rejection_reached ||
        ibmpc_hardware_test_board_base_submitted_ports != (reject_memory ? 0u : port_count) ||
        ibmpc_hardware_test_board_base_published_memory != (reject_memory ? 0u : 1u) || ibmpc_hardware_test_board_base_removed_memory != 1u ||
        (!reject_memory && ibmpc_hardware_test_board_base_removed_owner != ibmpc_hardware_test_board_base_published_owner);

    ibmpc_hardware_test_board_base_rejected_dependency = 0u;
    return failed;
}

lib_i32 ibmpc_hardware_test_board_base_video_registration_initialize(ibmpc_hardware_board_base_vadp *adapter,
    x86_core_base_machine_context *machine, lib_status expected)
{
    const lib_status status = ibmpc_hardware_board_base_vadp_initialize(adapter, machine);

    return status != expected ||
        (expected == LIB_STATUS_NO_MEMORY && adapter->chip != LIB_NULL);
}

void ibmpc_hardware_test_board_base_video_registration_finalize(ibmpc_hardware_board_base_vadp *adapter)
{
    ibmpc_hardware_board_base_vadp_finalize(adapter);
}

lib_bool ibmpc_hardware_test_board_base_video_registration_unconfigured(const ibmpc_hardware_board_base_vadp *adapter)
{
    return !adapter->configured &&
        !ibmpc_hardware_chips_video_ega_aperture_contains(adapter->chip, 0xa0000u, 1u);
}

lib_i32 ibmpc_hardware_test_board_base_video_registration_configure_rollback(ibmpc_hardware_board_base_vadp *adapter,
    const ibmpc_hardware_board_base_display_config *config, lib_status expected)
{
    ibmpc_hardware_chips_video_device *original = adapter->chip;
    const lib_status status = ibmpc_hardware_board_base_vadp_configure(adapter, config);

    return status != expected || adapter->chip != original;
}

lib_i32 main(void)
{
    ibmpc_hardware_board_base_vadp adapter;

    return ibmpc_hardware_test_board_base_video_registration_routes(&adapter);
}
