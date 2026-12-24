#include "lib/types/test_interface.h"
#ifndef NXVM_HARDWARE_TEST_BOARD_AT_KBC_FIXTURE_INTERFACE_H
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_FIXTURE_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "nxvm-hardware/board-at/kbc_interface.h"

/* Guest-visible controller status bits. */
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_OBF 0x01u
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_SYS 0x04u
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_CD 0x08u
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_INHIBIT 0x10u
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_STATUS_AUX 0x20u
#define NXVM_HARDWARE_TEST_BOARD_AT_KBC_COMMAND_DISABLE_AUX 0x20u

/* Protocol tests compose the real adapter and an opaque executor. Keep
 * construction open for IRQ wiring, then freeze before guest bus access. */
static inline x86_core_base_machine_context *nxvm_hardware_test_board_at_kbc_create_executor(void)
{
    const x86_core_base_machine_executor_config config = {
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .memory_bytes = (2u * 1024u * 1024u)
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return machine;
}

static inline x86_core_base_machine_context *nxvm_hardware_test_board_at_kbc_create(nxvm_hardware_board_at_kbc **adapter)
{
    x86_core_base_machine_context *machine = nxvm_hardware_test_board_at_kbc_create_executor();
    if (nxvm_hardware_board_at_kbc_create(machine, adapter) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return machine;
}

static inline void nxvm_hardware_test_board_at_kbc_ready(x86_core_base_machine_context *machine)
{
    if (x86_core_base_machine_configuration_is_open(machine) &&
        (x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
         x86_core_base_machine_reset(machine) != LIB_STATUS_OK)) lib_test_assert(LIB_FALSE);
}

static inline lib_u32 nxvm_hardware_test_board_at_kbc_port_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value = 0u;
    nxvm_hardware_test_board_at_kbc_ready(machine);
    if (x86_core_base_machine_bus_read(machine, port, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline void nxvm_hardware_test_board_at_kbc_port_write(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value)
{
    nxvm_hardware_test_board_at_kbc_ready(machine);
    if (x86_core_base_machine_bus_write(machine, port, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}
#endif
