#include "lib/types/test_interface.h"
#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_VIDEO_FIXTURE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_VIDEO_FIXTURE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/board-base/vadp.h"

/* Compose the real adapter with opaque Core. Configuration stays open until
 * the first guest-visible operation; no private executor storage is borrowed. */
static inline x86_core_base_machine_context *ibmpc_hardware_test_board_base_video_create(ibmpc_hardware_board_base_vadp *adapter)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (16u * 1024u * 1024u)
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_vadp_initialize(adapter, machine) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return machine;
}

static inline void ibmpc_hardware_test_board_base_video_ready(x86_core_base_machine_context *machine)
{
    if (x86_core_base_machine_configuration_is_open(machine) &&
        (x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
         x86_core_base_machine_reset(machine) != LIB_STATUS_OK)) lib_test_assert(LIB_FALSE);
}

static inline lib_u32 ibmpc_hardware_test_board_base_video_port_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value = 0u;
    ibmpc_hardware_test_board_base_video_ready(machine);
    if (x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline void ibmpc_hardware_test_board_base_video_port_write(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value)
{
    ibmpc_hardware_test_board_base_video_ready(machine);
    if (x86_core_base_machine_bus_write(machine, port, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

static inline lib_bool ibmpc_hardware_test_board_base_video_port_read_is_unsupported(x86_core_base_machine_context *machine,
    lib_u16 port)
{
    lib_u32 value = 0xa5u;

    ibmpc_hardware_test_board_base_video_ready(machine);
    return x86_core_base_machine_bus_read(machine, port, &value) == LIB_STATUS_UNSUPPORTED &&
        value == 0xa5u;
}

static inline lib_status ibmpc_hardware_test_board_base_video_probe_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *value)
{
    (void)owner; (void)port; (void)tick;
    *value = 0u;
    return LIB_STATUS_OK;
}

static inline lib_status ibmpc_hardware_test_board_base_video_probe_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    (void)owner; (void)port; (void)value;
    return LIB_STATUS_OK;
}

/* Before freeze, exclusive registration proves directional ownership without
 * touching a device register. A successful unused probe removes its own route. */
static inline lib_bool ibmpc_hardware_test_board_base_video_port_is_owned(x86_core_base_machine_context *machine,
    lib_u16 port, lib_bool write)
{
    lib_u8 owner = 0u;
    const x86_core_base_machine_port_provider provider = {
        .read = write ? LIB_NULL : ibmpc_hardware_test_board_base_video_probe_read,
        .write = write ? ibmpc_hardware_test_board_base_video_probe_write : LIB_NULL
    };
    lib_status status;
    if (!x86_core_base_machine_configuration_is_open(machine)) lib_test_assert(LIB_FALSE);
    status = x86_core_base_machine_install_port_provider(machine, port, port, &provider,
        &owner);
    if (status == LIB_STATUS_INVALID_STATE) return LIB_TRUE;
    if (status != LIB_STATUS_OK ||
        x86_core_base_machine_remove_port_routes(machine, &owner) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return LIB_FALSE;
}
#endif
