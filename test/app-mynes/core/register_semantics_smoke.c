#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/machine_interface.h"

static app_mynes_core_observation app_mynes_test_core_step(app_mynes_core_machine *machine)
{
    app_mynes_core_run_result run;
    app_mynes_core_observation observation;
    lib_test_assert(app_mynes_core_machine_run(machine, 1u, 10u, &run) == LIB_STATUS_OK);
    lib_test_assert(!run.trap_valid && run.instructions == 1u && run.cycles == 2u);
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    return observation;
}

int main(void)
{
    lib_u8 bytes[16u + 16384u];
    app_mynes_core_machine_options options = { 0 };
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_observation observation;
    static const lib_u8 program[] = {
        0xa9u, 0x80u, 0xaau, 0xe8u, 0xcau, 0xa8u, 0xc8u, 0x88u,
        0x8au, 0x98u, 0xa2u, 0u, 0x9au, 0xbau
    };
    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u; lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, bytes, sizeof(bytes), &options) == LIB_STATUS_OK);
    (void)app_mynes_test_core_step(machine);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.x == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.x == 0x81u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.x == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.y == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.y == 0x81u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.y == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.a == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.a == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.x == 0u && (observation.p & 0x82u) == 0x02u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.s == 0u && (observation.p & 0x82u) == 0x02u);
    observation = app_mynes_test_core_step(machine); lib_test_assert(observation.x == 0u && (observation.p & 0x82u) == 0x02u);
    app_mynes_core_machine_destroy(machine);
    return 0;
}
