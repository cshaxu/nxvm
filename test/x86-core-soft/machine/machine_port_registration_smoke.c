#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-soft/machine/machine.h"

typedef struct x86_core_soft_test_machine_port_probe {
    lib_u32 value;
    lib_u32 reads;
} x86_core_soft_test_machine_port_probe;

typedef struct x86_core_soft_test_machine_port_removal {
    x86_core_base_machine_context *machine;
    void *owner;
} x86_core_soft_test_machine_port_removal;

static lib_status x86_core_soft_test_machine_port_read_remove(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    x86_core_soft_test_machine_port_removal *state = owner;
    lib_status status = x86_core_base_machine_remove_port_routes(state->machine, state->owner);

    (void)port;
    (void)tick;
    if (status == LIB_STATUS_OK) *out_value = 4u;
    return status;
}

static lib_status x86_core_soft_test_machine_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    x86_core_soft_test_machine_port_probe *state = (x86_core_soft_test_machine_port_probe *)owner;

    (void)port;
    (void)tick;
    ++state->reads;
    *out_value = state->value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_port_probe *state = (x86_core_soft_test_machine_port_probe *)owner;

    (void)port;
    (void)access_bytes;
    state->value = value;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_port_fresh_create(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    const lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_port_range_transaction(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_port_provider provider = { x86_core_soft_test_machine_port_read, x86_core_soft_test_machine_port_write };
    x86_core_soft_test_machine_port_probe state = {0u};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) {
        failed |= x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e1u,
            &provider, &state) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e1u,
            &provider, &state) != LIB_STATUS_INVALID_STATE;
        failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x00e0u, 0x5au) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_read(machine, 0x00e0u, &value) != LIB_STATUS_OK ||
            value != 0x5au;
    }
    x86_core_base_machine_destroy(machine);
    return failed || x86_core_soft_test_machine_port_fresh_create();
}

static lib_i32 x86_core_soft_test_machine_port_batch_transaction(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_port_provider existing = {
        x86_core_soft_test_machine_port_read, x86_core_soft_test_machine_port_write};
    x86_core_soft_test_machine_port_probe state = {0u};
    x86_core_base_machine_port_route routes[] = {
        {0x00e2u, x86_core_soft_test_machine_port_read, x86_core_soft_test_machine_port_write, &state, LIB_FALSE, 0u},
        {0x00e4u, x86_core_soft_test_machine_port_read, x86_core_soft_test_machine_port_write, &state, LIB_FALSE, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) {
        failed |= x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
            &existing, &state) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_install_port_routes(machine, routes, 2u) !=
            LIB_STATUS_OK;
        failed |= x86_core_base_machine_install_port_routes(machine, routes, 2u) !=
            LIB_STATUS_INVALID_STATE;
        failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_write(machine, 0x00e4u, 0x3cu) != LIB_STATUS_OK ||
            x86_core_base_machine_bus_read(machine, 0x00e2u, &value) != LIB_STATUS_OK ||
            value != 0x3cu;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_port_callback_removal(void)
{
    x86_core_base_machine_context machine = {.lifecycle = X86_CORE_BASE_MACHINE_INITIALIZED};
    x86_core_soft_test_machine_port_probe contributor = {.value = 2u};
    x86_core_soft_test_machine_port_removal removal = {&machine, &contributor};
    const x86_core_base_machine_port_route routes[] = {
        {.address = 0x61u, .read = x86_core_soft_test_machine_port_read_remove, .owner = &removal},
        {.address = 0x61u, .read = x86_core_soft_test_machine_port_read, .owner = &contributor,
            .wired_or_read = LIB_TRUE}
    };
    lib_u32 value = 0u;
    lib_i32 failed;

    machine.executor_port = x86_core_base_machine_port_map_create();
    if (machine.executor_port == LIB_NULL) return 1;
    failed = x86_core_base_machine_install_port_routes(&machine, routes, 2u) != LIB_STATUS_OK;
    machine.lifecycle = X86_CORE_BASE_MACHINE_PAUSED;
    failed |= x86_core_base_machine_bus_read(&machine, 0x61u, &value) != LIB_STATUS_OK ||
        value != 4u || contributor.reads != 0u;
    x86_core_base_machine_port_map_destroy(machine.executor_port);
    return failed;
}

lib_i32 main(void)
{
    if (x86_core_soft_test_machine_port_range_transaction() || x86_core_soft_test_machine_port_batch_transaction() ||
        x86_core_soft_test_machine_port_callback_removal()) return 1;
    lib_c_printf("PORT-REGISTRATION:OK\n");
    return 0;
}
