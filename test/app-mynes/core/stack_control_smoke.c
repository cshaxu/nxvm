#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/machine_interface.h"

static void app_mynes_test_core_run_steps(app_mynes_core_machine *machine, lib_u32 instructions, lib_u32 cycles)
{
    app_mynes_core_run_result run;
    lib_test_assert(app_mynes_core_machine_run(machine, instructions, 30u, &run) == LIB_STATUS_OK);
    lib_test_assert(!run.trap_valid && run.instructions == instructions && run.cycles == cycles);
}

int main(void)
{
    lib_u8 bytes[16u + 16384u];
    app_mynes_core_machine_options options = { 0 };
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_observation observation;
    lib_u8 stack[3];
    static const lib_u8 main_program[] = {
        0x18u, 0x08u, 0x38u, 0x28u, 0xa9u, 0x42u, 0x48u,
        0xa9u, 0u, 0x68u, 0x20u, 0x20u, 0x80u, 0x00u, 0xeau,
        0xa9u, 0x55u
    };

    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u; lib_memory_copy(bytes + 16u, main_program, sizeof(main_program));
    bytes[16u + 0x20u] = 0xa9u; bytes[16u + 0x21u] = 0x99u; bytes[16u + 0x22u] = 0x60u;
    bytes[16u + 0x30u] = 0xa9u; bytes[16u + 0x31u] = 0x77u; bytes[16u + 0x32u] = 0x40u;
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    bytes[16u + 0x3ffeu] = 0x30u; bytes[16u + 0x3fffu] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, bytes, sizeof(bytes), &options) == LIB_STATUS_OK);

    app_mynes_test_core_run_steps(machine, 8u, 22u);
    {
        app_mynes_core_bus_transfer trace[APP_MYNES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 count = 0u;
        lib_test_assert(app_mynes_core_machine_trace_copy(machine, trace, APP_MYNES_CORE_MACHINE_TRACE_CAPACITY,
            &count) == LIB_STATUS_OK);
        lib_test_assert(count == 4u);
        lib_test_assert(trace[0].address == 0x8009u && trace[1].address == 0x800au);
        lib_test_assert(trace[2].address == 0x01fcu && trace[3].address == 0x01fdu &&
            trace[3].value == 0x42u);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.a == 0x42u && observation.p == 0x24u && observation.s == 0xfdu);
    app_mynes_test_core_run_steps(machine, 1u, 6u);
    {
        app_mynes_core_bus_transfer trace[APP_MYNES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 count = 0u;
        lib_test_assert(app_mynes_core_machine_trace_copy(machine, trace, APP_MYNES_CORE_MACHINE_TRACE_CAPACITY,
            &count) == LIB_STATUS_OK);
        lib_test_assert(count == 6u);
        lib_test_assert(trace[0].address == 0x800au && trace[1].address == 0x800bu);
        lib_test_assert(trace[2].address == 0x01fdu && trace[2].kind == APP_MYNES_CORE_BUS_TRANSFER_READ);
        lib_test_assert(trace[3].address == 0x01fdu && trace[3].kind == APP_MYNES_CORE_BUS_TRANSFER_WRITE &&
            trace[3].value == 0x80u);
        lib_test_assert(trace[4].address == 0x01fcu && trace[4].kind == APP_MYNES_CORE_BUS_TRANSFER_WRITE &&
            trace[4].value == 0x0cu);
        lib_test_assert(trace[5].address == 0x800cu && trace[5].kind == APP_MYNES_CORE_BUS_TRANSFER_READ);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.pc == 0x8020u && observation.s == 0xfbu);
    lib_test_assert(app_mynes_core_machine_peek(machine, 0x01fcu, 2u, stack) == LIB_STATUS_OK);
    lib_test_assert(stack[0] == 0x0cu && stack[1] == 0x80u);
    app_mynes_test_core_run_steps(machine, 2u, 8u);
    {
        app_mynes_core_bus_transfer trace[APP_MYNES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 count = 0u;
        lib_test_assert(app_mynes_core_machine_trace_copy(machine, trace, APP_MYNES_CORE_MACHINE_TRACE_CAPACITY,
            &count) == LIB_STATUS_OK);
        lib_test_assert(count == 6u);
        lib_test_assert(trace[0].address == 0x8022u && trace[1].address == 0x8023u);
        lib_test_assert(trace[2].address == 0x01fbu && trace[3].address == 0x01fcu &&
            trace[4].address == 0x01fdu);
        lib_test_assert(trace[5].address == 0x800cu && trace[5].kind == APP_MYNES_CORE_BUS_TRANSFER_READ);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.pc == 0x800du && observation.a == 0x99u && observation.s == 0xfdu);
    app_mynes_test_core_run_steps(machine, 1u, 7u);
    {
        app_mynes_core_bus_transfer trace[APP_MYNES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 count = 0u;
        lib_test_assert(app_mynes_core_machine_trace_copy(machine, trace, APP_MYNES_CORE_MACHINE_TRACE_CAPACITY,
            &count) == LIB_STATUS_OK);
        lib_test_assert(count == 7u);
        lib_test_assert(trace[0].address == 0x800du && trace[1].address == 0x800eu);
        lib_test_assert(trace[2].address == 0x01fdu && trace[3].address == 0x01fcu &&
            trace[4].address == 0x01fbu);
        lib_test_assert(trace[5].address == 0xfffeu && trace[6].address == 0xffffu);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.pc == 0x8030u && observation.s == 0xfau && (observation.p & 0x04u) != 0u);
    lib_test_assert(app_mynes_core_machine_peek(machine, 0x01fbu, 3u, stack) == LIB_STATUS_OK);
    lib_test_assert(stack[0] == 0xb4u && stack[1] == 0x0fu && stack[2] == 0x80u);
    app_mynes_test_core_run_steps(machine, 2u, 8u);
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.pc == 0x800fu && observation.a == 0x77u && observation.p == 0xa4u);
    app_mynes_test_core_run_steps(machine, 1u, 2u);
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK && observation.a == 0x55u);
    app_mynes_core_machine_destroy(machine);
    return 0;
}
