#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/machine_interface.h"

static app_mynes_core_observation app_mynes_test_core_step(app_mynes_core_machine *machine, lib_u32 cycles)
{
    app_mynes_core_run_result run;
    app_mynes_core_observation observation;
    lib_test_assert(app_mynes_core_machine_run(machine, 1u, 10u, &run) == LIB_STATUS_OK);
    lib_test_assert(!run.trap_valid && run.instructions == 1u && run.cycles == cycles);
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
        0xa9u,0x80u, 0xa2u,0u, 0xa0u,0x80u,
        0xa9u,0u, 0x85u,0x10u, 0xa2u,1u, 0xb5u,0x0fu,
        0xa0u,1u, 0xb6u,0x0fu,
        0xa9u,0x80u, 0x8du,0x00u,0x02u, 0xa2u,1u, 0xbcu,0xffu,0x01u,
        0xa0u,1u, 0xbeu,0xffu,0x01u,
        0xa9u,0u, 0x85u,0x20u, 0xa9u,2u, 0x85u,0x21u,
        0xa2u,0u, 0xa1u,0x20u, 0xa0u,0u, 0xb1u,0x20u
    };
    lib_memory_set(bytes, 0, sizeof(bytes));
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u; lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0u; bytes[16u + 0x3ffdu] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, bytes, sizeof(bytes), &options) == LIB_STATUS_OK);
    observation = app_mynes_test_core_step(machine, 2u); lib_test_assert(observation.a == 0x80u && (observation.p & 0x82u) == 0x80u);
    observation = app_mynes_test_core_step(machine, 2u); lib_test_assert(observation.x == 0u && (observation.p & 0x82u) == 0x02u);
    observation = app_mynes_test_core_step(machine, 2u); lib_test_assert(observation.y == 0x80u && (observation.p & 0x82u) == 0x80u);
    (void)app_mynes_test_core_step(machine,2u); (void)app_mynes_test_core_step(machine,3u); (void)app_mynes_test_core_step(machine,2u);
    observation = app_mynes_test_core_step(machine,4u); lib_test_assert(observation.a == 0u && (observation.p & 0x82u) == 0x02u);
    (void)app_mynes_test_core_step(machine,2u);
    observation = app_mynes_test_core_step(machine,4u); lib_test_assert(observation.x == 0u && (observation.p & 0x82u) == 0x02u);
    (void)app_mynes_test_core_step(machine,2u); (void)app_mynes_test_core_step(machine,4u); (void)app_mynes_test_core_step(machine,2u);
    observation = app_mynes_test_core_step(machine,5u); lib_test_assert(observation.y == 0x80u && (observation.p & 0x82u) == 0x80u);
    (void)app_mynes_test_core_step(machine,2u);
    observation = app_mynes_test_core_step(machine,5u); lib_test_assert(observation.x == 0x80u && (observation.p & 0x82u) == 0x80u);
    (void)app_mynes_test_core_step(machine,2u); (void)app_mynes_test_core_step(machine,3u); (void)app_mynes_test_core_step(machine,2u); (void)app_mynes_test_core_step(machine,3u);
    (void)app_mynes_test_core_step(machine,2u);
    observation = app_mynes_test_core_step(machine,6u); lib_test_assert(observation.a == 0x80u && (observation.p & 0x82u) == 0x80u);
    (void)app_mynes_test_core_step(machine,2u);
    observation = app_mynes_test_core_step(machine,5u); lib_test_assert(observation.a == 0x80u && (observation.p & 0x82u) == 0x80u);
    app_mynes_core_machine_destroy(machine);
    return 0;
}
