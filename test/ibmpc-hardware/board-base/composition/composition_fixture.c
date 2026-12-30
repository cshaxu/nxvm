#include "composition_fixture_interface.h"
/* This fixture also belongs to root-registered Release tests. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "lib/types/test_interface.h"

x86_core_base_machine_context *ibmpc_hardware_test_board_base_composition_port_owner_create(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return LIB_NULL;
    return machine;
}

void ibmpc_hardware_test_board_base_composition_port_owner_destroy(x86_core_base_machine_context *machine)
{
    x86_core_base_machine_destroy(machine);
}

lib_bool ibmpc_hardware_test_board_base_composition_port_accepts_read(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value = 0u;
    const lib_status status = x86_core_base_machine_bus_read(machine, port, &value);

    lib_test_assert(status == LIB_STATUS_OK || status == LIB_STATUS_UNSUPPORTED);
    return status == LIB_STATUS_OK;
}

lib_bool ibmpc_hardware_test_board_base_composition_port_accepts_write(x86_core_base_machine_context *machine, lib_u16 port)
{
    const lib_status status = x86_core_base_machine_bus_write(machine, port, 0u);

    lib_test_assert(status == LIB_STATUS_OK || status == LIB_STATUS_UNSUPPORTED);
    return status == LIB_STATUS_OK;
}

/* Bounded run returns a paused boundary; keep the public bus admission. */
void ibmpc_hardware_test_board_base_composition_write_port_after_run(x86_core_base_machine_context *machine, lib_u16 port, lib_u32 value)
{
    const lib_status status = x86_core_base_machine_bus_write(machine, port, value);
    lib_test_assert(status == LIB_STATUS_OK);
}

lib_bool ibmpc_hardware_test_board_base_composition_a20_is_enabled(const x86_core_base_machine_context *machine)
{
    lib_u32 clear_mask;
    return x86_core_base_machine_observe_address_clear_mask(machine, &clear_mask) ==
        LIB_STATUS_OK && clear_mask == 0u;
}

lib_u64 ibmpc_hardware_test_board_base_composition_elapsed_ticks(const x86_core_base_machine_context *machine)
{
    lib_u64 ticks = 0u;
    const lib_status status = x86_core_base_machine_get_elapsed_ticks(machine, &ticks);
    lib_test_assert(status == LIB_STATUS_OK);
    return ticks;
}

lib_bool ibmpc_hardware_test_board_base_composition_cpu_is_halted(const x86_core_base_machine_context *machine)
{
    x86_core_base_cpu_state cpu;
    const lib_status status = x86_core_base_machine_get_cpu_state(machine, &cpu);
    lib_test_assert(status == LIB_STATUS_OK);
    return cpu.halted;
}

lib_u32 ibmpc_hardware_test_board_base_composition_read_port_after_run(x86_core_base_machine_context *machine, lib_u16 port)
{
    lib_u32 value = 0u;
    const lib_status status = x86_core_base_machine_bus_read(machine, port, &value);
    lib_test_assert(status == LIB_STATUS_OK);
    return value;
}
