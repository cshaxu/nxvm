#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/machine_interface.h"

static void app_mynes_test_core_make_nrom_fixture(lib_u8 *bytes)
{
    static const lib_u8 program[] = {
        0x78u, 0xa9u, 0x2au, 0x8du, 0x00u, 0x02u, 0xa2u, 0x00u,
        0xe8u, 0xe0u, 0x0au, 0xd0u, 0xfbu, 0x4cu, 0x0du, 0x80u
    };

    lib_memory_set(bytes, 0, 16u + 16384u);
    bytes[0] = 'N'; bytes[1] = 'E'; bytes[2] = 'S'; bytes[3] = 0x1au;
    bytes[4] = 1u;
    lib_memory_copy(bytes + 16u, program, sizeof(program));
    bytes[16u + 0x3ffcu] = 0x00u;
    bytes[16u + 0x3ffdu] = 0x80u;
}

int main(void)
{
    lib_u8 fixture[16u + 16384u];
    lib_u8 large_fixture[16u + 32768u];
    app_mynes_core_machine *machine = 0;
    app_mynes_core_machine_options options;
    app_mynes_core_observation observation;
    app_mynes_core_run_result result;

    app_mynes_test_core_make_nrom_fixture(fixture);
    options.initial_ram_byte = 0u;
    lib_test_assert(app_mynes_core_machine_create(&machine, fixture, sizeof(fixture), &options) ==
        LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.pc == 0x8000u);
    lib_test_assert(observation.cycles == 7u);
    lib_test_assert(app_mynes_core_machine_run(machine, 96u, 1000u, &result) == LIB_STATUS_OK);
    lib_test_assert(!result.trap_valid);
    {
        lib_u8 value = 0u;
        lib_test_assert(app_mynes_core_machine_peek(machine, 0x0200u, 1u, &value) == LIB_STATUS_OK);
        lib_test_assert(value == 0x2au);
    }
    lib_test_assert(app_mynes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.x == 0x0au);
    lib_test_assert(observation.pc == 0x800du);
    app_mynes_core_machine_destroy(machine);

    fixture[0] = 0u;
    lib_test_assert(app_mynes_core_machine_create(&machine, fixture, sizeof(fixture), &options) ==
        LIB_STATUS_INVALID_ARGUMENT);

    app_mynes_test_core_make_nrom_fixture(fixture);
    fixture[4] = 0u;
    lib_test_assert(app_mynes_core_machine_create(&machine, fixture, sizeof(fixture), &options) ==
        LIB_STATUS_INVALID_ARGUMENT);
    app_mynes_test_core_make_nrom_fixture(fixture);
    fixture[5] = 2u;
    lib_test_assert(app_mynes_core_machine_create(&machine, fixture, sizeof(fixture), &options) ==
        LIB_STATUS_INVALID_ARGUMENT);
    app_mynes_test_core_make_nrom_fixture(fixture);
    fixture[6] = 2u;
    lib_test_assert(app_mynes_core_machine_create(&machine, fixture, sizeof(fixture), &options) ==
        LIB_STATUS_INVALID_ARGUMENT);
    app_mynes_test_core_make_nrom_fixture(fixture);
    fixture[7] = 1u;
    lib_test_assert(app_mynes_core_machine_create(&machine, fixture, sizeof(fixture), &options) ==
        LIB_STATUS_INVALID_ARGUMENT);

    lib_memory_set(large_fixture, 0, sizeof(large_fixture));
    large_fixture[0] = 'N'; large_fixture[1] = 'E';
    large_fixture[2] = 'S'; large_fixture[3] = 0x1au;
    large_fixture[4] = 2u;
    large_fixture[16u] = 0x11u;
    large_fixture[16u + 16384u] = 0x22u;
    large_fixture[16u + 0x7ffcu] = 0x00u;
    large_fixture[16u + 0x7ffdu] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, large_fixture, sizeof(large_fixture),
        &options) == LIB_STATUS_OK);
    {
        lib_u8 values[2];
        lib_test_assert(app_mynes_core_machine_peek(machine, 0x8000u, 1u, values) == LIB_STATUS_OK);
        lib_test_assert(values[0] == 0x11u);
        lib_test_assert(app_mynes_core_machine_peek(machine, 0xc000u, 1u, values) == LIB_STATUS_OK);
        lib_test_assert(values[0] == 0x22u);
    }
    app_mynes_core_machine_destroy(machine);
    return 0;
}
