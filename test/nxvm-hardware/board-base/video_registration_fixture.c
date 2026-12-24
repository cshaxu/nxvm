#include "video_registration_fixture.h"
#include "nxvm-hardware/board-base/vadp.h"

static lib_u32 nxvm_hardware_test_board_base_rejected_dependency;
static lib_bool nxvm_hardware_test_board_base_rejection_reached;
static lib_size nxvm_hardware_test_board_base_submitted_ports;
static lib_size nxvm_hardware_test_board_base_published_memory;
static lib_size nxvm_hardware_test_board_base_removed_memory;
static const void *nxvm_hardware_test_board_base_published_owner;
static const void *nxvm_hardware_test_board_base_removed_owner;

static lib_status nxvm_hardware_test_board_base_video_test_ports(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    nxvm_hardware_test_board_base_submitted_ports = count;
    if (nxvm_hardware_test_board_base_rejected_dependency == 2u) {
        nxvm_hardware_test_board_base_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_base_machine_install_port_routes(machine, routes, count);
}

static lib_status nxvm_hardware_test_board_base_video_test_memory(x86_core_base_machine_context *machine,
    const x86_core_base_machine_memory_device_route *routes, lib_size count,
    const x86_core_base_machine_memory_watch *observer,
    const x86_core_base_machine_memory_parity_config *parity, void *owner)
{
    if (nxvm_hardware_test_board_base_rejected_dependency == 1u) {
        nxvm_hardware_test_board_base_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    const lib_status status = x86_core_base_machine_install_memory_device_routes(
        machine, routes, count, observer, parity, owner);
    if (status == LIB_STATUS_OK) {
        ++nxvm_hardware_test_board_base_published_memory;
        nxvm_hardware_test_board_base_published_owner = owner;
    }
    return status;
}

static lib_status nxvm_hardware_test_board_base_video_test_remove_memory(x86_core_base_machine_context *machine,
    const void *owner)
{
    const lib_status status = x86_core_base_machine_remove_memory_device_routes(machine, owner);

    if (status == LIB_STATUS_OK) {
        ++nxvm_hardware_test_board_base_removed_memory;
        nxvm_hardware_test_board_base_removed_owner = owner;
    }
    return status;
}

/* Observe the real Board publication/rollback calls, never Machine storage. */
#define x86_core_base_machine_install_port_routes nxvm_hardware_test_board_base_video_test_ports
#define x86_core_base_machine_install_memory_device_routes nxvm_hardware_test_board_base_video_test_memory
#define x86_core_base_machine_remove_memory_device_routes nxvm_hardware_test_board_base_video_test_remove_memory
#include "nxvm-hardware/board-base/vadp.c"
#undef x86_core_base_machine_remove_memory_device_routes
#undef x86_core_base_machine_install_memory_device_routes
#undef x86_core_base_machine_install_port_routes

lib_i32 nxvm_hardware_test_board_base_video_registration_initial_failure(nxvm_hardware_board_base_vadp *adapter,
    x86_core_base_machine_context *machine)
{
    nxvm_hardware_test_board_base_rejected_dependency = 2u;
    nxvm_hardware_test_board_base_rejection_reached = LIB_FALSE;
    nxvm_hardware_test_board_base_submitted_ports = 0u;
    const lib_i32 failed = nxvm_hardware_test_board_base_video_registration_initialize(adapter, machine,
        LIB_STATUS_NO_MEMORY) || !nxvm_hardware_test_board_base_rejection_reached || nxvm_hardware_test_board_base_submitted_ports != 8u;

    nxvm_hardware_test_board_base_rejected_dependency = 0u;
    return failed;
}

lib_i32 nxvm_hardware_test_board_base_video_registration_dependency_failure(nxvm_hardware_board_base_vadp *adapter,
    const nxvm_hardware_board_base_display_config *config, lib_bool reject_memory,
    lib_size port_count)
{
    nxvm_hardware_test_board_base_rejected_dependency = reject_memory ? 1u : 2u;
    nxvm_hardware_test_board_base_rejection_reached = LIB_FALSE;
    nxvm_hardware_test_board_base_submitted_ports = nxvm_hardware_test_board_base_published_memory = nxvm_hardware_test_board_base_removed_memory = 0u;
    nxvm_hardware_test_board_base_published_owner = nxvm_hardware_test_board_base_removed_owner = LIB_NULL;
    const lib_i32 failed = nxvm_hardware_test_board_base_video_registration_configure_rollback(adapter,
        config, LIB_STATUS_NO_MEMORY) || !nxvm_hardware_test_board_base_rejection_reached ||
        nxvm_hardware_test_board_base_submitted_ports != (reject_memory ? 0u : port_count) ||
        nxvm_hardware_test_board_base_published_memory != (reject_memory ? 0u : 1u) || nxvm_hardware_test_board_base_removed_memory != 1u ||
        (!reject_memory && nxvm_hardware_test_board_base_removed_owner != nxvm_hardware_test_board_base_published_owner);

    nxvm_hardware_test_board_base_rejected_dependency = 0u;
    return failed;
}

lib_i32 nxvm_hardware_test_board_base_video_registration_initialize(nxvm_hardware_board_base_vadp *adapter,
    x86_core_base_machine_context *machine, lib_status expected)
{
    const lib_status status = nxvm_hardware_board_base_vadp_initialize(adapter, machine);

    return status != expected ||
        (expected == LIB_STATUS_NO_MEMORY && adapter->chip != LIB_NULL);
}

void nxvm_hardware_test_board_base_video_registration_finalize(nxvm_hardware_board_base_vadp *adapter)
{
    nxvm_hardware_board_base_vadp_finalize(adapter);
}

lib_bool nxvm_hardware_test_board_base_video_registration_unconfigured(const nxvm_hardware_board_base_vadp *adapter)
{
    return !adapter->configured &&
        !nxvm_hardware_chips_video_ega_aperture_contains(adapter->chip, 0xa0000u, 1u);
}

lib_i32 nxvm_hardware_test_board_base_video_registration_configure_rollback(nxvm_hardware_board_base_vadp *adapter,
    const nxvm_hardware_board_base_display_config *config, lib_status expected)
{
    nxvm_hardware_chips_video_device *original = adapter->chip;
    const lib_status status = nxvm_hardware_board_base_vadp_configure(adapter, config);

    return status != expected || adapter->chip != original;
}

lib_i32 main(void)
{
    nxvm_hardware_board_base_vadp adapter;

    return nxvm_hardware_test_board_base_video_registration_routes(&adapter);
}
