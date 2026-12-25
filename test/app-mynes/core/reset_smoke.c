#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/machine_interface.h"

int main(void)
{
    lib_u8 bytes[16u + 16384u];
    app_mynes_core_machine_options options = { .initial_ram_byte = 0xa5u };
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_observation observation;
    app_mynes_core_run_result run;
    lib_u8 value;
    static const lib_u8 program[] = {
        0xa9u, 0x55u, 0x85u, 0x00u, 0xa2u, 0x80u, 0x9au, 0xa0u, 0x33u
    };

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u; lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, bytes, sizeof(bytes), &options) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_machine_peek(machine, 0u, 1u, &value) == LIB_STATUS_OK && value == 0xa5u);
    lib_test_assert(app_mynes_core_machine_run(machine, 5u, 20u, &run) == LIB_STATUS_OK && run.instructions == 5u);
    lib_test_assert(app_mynes_core_machine_reset(machine, APP_MYNES_CORE_RESET_WARM) == LIB_STATUS_OK);
    {
        app_mynes_core_bus_transfer trace[APP_MYNES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 count = 0u;
        lib_test_assert(app_mynes_core_machine_trace_copy(machine, trace, APP_MYNES_CORE_MACHINE_TRACE_CAPACITY,
            &count) == LIB_STATUS_OK);
        lib_test_assert(count == 7u);
        lib_test_assert(trace[0].kind == APP_MYNES_CORE_BUS_TRANSFER_READ && trace[1].kind == APP_MYNES_CORE_BUS_TRANSFER_READ);
        lib_test_assert(trace[2].address == 0x0180u && trace[3].address == 0x017fu &&
            trace[4].address == 0x017eu);
        lib_test_assert(trace[5].address == 0xfffcu && trace[6].address == 0xfffdu);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.a == 0x55u && observation.x == 0x80u && observation.y == 0x33u);
    lib_test_assert(observation.s == 0x7du && observation.p == 0x24u && observation.pc == 0x8000u);
    lib_test_assert(observation.cycles == 25u && observation.instructions == 5u);
    lib_test_assert(app_mynes_core_machine_peek(machine, 0u, 1u, &value) == LIB_STATUS_OK && value == 0x55u);
    lib_test_assert(app_mynes_core_machine_reset(machine, APP_MYNES_CORE_RESET_POWER) == LIB_STATUS_OK);
    {
        app_mynes_core_bus_transfer trace[APP_MYNES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 count = 0u;
        lib_test_assert(app_mynes_core_machine_trace_copy(machine, trace, APP_MYNES_CORE_MACHINE_TRACE_CAPACITY,
            &count) == LIB_STATUS_OK);
        lib_test_assert(count == 7u);
        lib_test_assert(trace[2].address == 0x0100u && trace[3].address == 0x01ffu &&
            trace[4].address == 0x01feu);
        lib_test_assert(trace[5].address == 0xfffcu && trace[6].address == 0xfffdu);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.a == 0u && observation.x == 0u && observation.y == 0u);
    lib_test_assert(observation.s == 0xfdu && observation.p == 0x24u && observation.pc == 0x8000u);
    lib_test_assert(app_mynes_core_machine_peek(machine, 0u, 1u, &value) == LIB_STATUS_OK && value == 0xa5u);
    app_mynes_core_machine_destroy(machine);
    return 0;
}
