#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "../executor_fixture.h"
#include "../board_board_fixture_interface.h"

typedef struct ibmpc_hardware_test_board_base_composition_checked_memory_provider {
    lib_u32 read_count;
    lib_u32 write_count;
    lib_u32 query_count;
    lib_u8 value;
} ibmpc_hardware_test_board_base_composition_checked_memory_provider;

static lib_status ibmpc_hardware_test_board_base_composition_checked_memory_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    ibmpc_hardware_test_board_base_composition_checked_memory_provider *provider = (ibmpc_hardware_test_board_base_composition_checked_memory_provider *)owner;

    if (provider == LIB_NULL || physical != 0x00180000u || bytes != 1u) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    if (!observe_only) ++provider->read_count;
    *(lib_u8 *)destination = provider->value;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_test_board_base_composition_checked_memory_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    ibmpc_hardware_test_board_base_composition_checked_memory_provider *provider = (ibmpc_hardware_test_board_base_composition_checked_memory_provider *)owner;

    if (provider == LIB_NULL || physical != 0x00180000u || bytes != 1u) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    ++provider->write_count;
    provider->value = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_test_board_base_composition_checked_memory_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    ibmpc_hardware_test_board_base_composition_checked_memory_provider *provider = (ibmpc_hardware_test_board_base_composition_checked_memory_provider *)owner;

    if (provider == LIB_NULL || physical != 0x00180000u || bytes != 1u ||
        (access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ &&
         access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    ++provider->query_count;
    return LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_expect_status(lib_status actual, lib_status expected)
{
    return actual == expected ? 0 : 1;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_test_board_base_composition_checked_memory_provider provider = { 0u, 0u, 0u, 0x5au };
    x86_core_base_machine_memory_route route;
    lib_u8 value = 0u;
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_composition_expect_status(ibmpc_hardware_test_board_base_create_executor(
        (2u * 1024u * 1024u), &machine), LIB_STATUS_OK);
    if (failed) return 1;

    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route), LIB_STATUS_INVALID_STATE);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(ibmpc_hardware_test_board_base_machine_fixture_register_memory_device_provider(machine,
        0x00180000u, 1u, ibmpc_hardware_test_board_base_composition_checked_memory_read, ibmpc_hardware_test_board_base_composition_checked_memory_write,
        ibmpc_hardware_test_board_base_composition_checked_memory_query, &provider), LIB_STATUS_OK);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_freeze_execution_providers(machine),
        LIB_STATUS_OK);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_set_address_clear_mask(machine, 0u), LIB_STATUS_OK);

    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0x20u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route), LIB_STATUS_OK);
    failed |= route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM;
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0x00180000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route), LIB_STATUS_OK);
    failed |= route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;
    failed |= provider.query_count != 1u || provider.read_count != 0u ||
        provider.write_count != 0u;
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0x00180000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route), LIB_STATUS_OK);
    failed |= provider.query_count != 2u || provider.read_count != 0u ||
        provider.write_count != 0u;
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_read(machine, 0x00180000u,
        &value, 1u), LIB_STATUS_OK);
    failed |= value != 0x5au || provider.read_count != 1u;
    value = 0x3cu;
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_write(machine, 0x00180000u,
        &value, 1u), LIB_STATUS_OK);
    failed |= provider.value != 0x3cu || provider.write_count != 1u;

    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0u, 0u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route), LIB_STATUS_INVALID_ARGUMENT);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0u, 1u,
        (x86_core_base_machine_memory_access)99, &route), LIB_STATUS_INVALID_ARGUMENT);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0xffffffffu, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route), LIB_STATUS_INTERNAL_ERROR);
    failed |= ibmpc_hardware_test_board_base_composition_expect_status(x86_core_base_machine_memory_query(machine, 0x001fffffu, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route), LIB_STATUS_INTERNAL_ERROR);

    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("%s\n", "CHECKED-MEMORY:OK");
    return 0;
}
