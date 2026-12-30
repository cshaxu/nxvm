#include "lib/types/test_interface.h"

#include "core/machine_interface.h"

#define DLL_NES_TEST_CORE_FLAG_C 0x01u
#define DLL_NES_TEST_CORE_FLAG_Z 0x02u
#define DLL_NES_TEST_CORE_FLAG_D 0x08u
#define DLL_NES_TEST_CORE_FLAG_U 0x20u
#define DLL_NES_TEST_CORE_FLAG_I 0x04u
#define DLL_NES_TEST_CORE_FLAG_V 0x40u
#define DLL_NES_TEST_CORE_FLAG_N 0x80u

static lib_u8 dll_nes_test_core_expected_flags(lib_u8 a, lib_u8 value, lib_bool carry,
    lib_bool subtract, lib_bool decimal)
{
    lib_u16 total = (lib_u16)a + (subtract ? (lib_u8)~value : value) +
        (carry ? 1u : 0u);
    lib_u8 result = (lib_u8)total;
    lib_u8 flags = DLL_NES_TEST_CORE_FLAG_U | DLL_NES_TEST_CORE_FLAG_I;
    if (decimal) flags |= DLL_NES_TEST_CORE_FLAG_D;
    if (total > 0xffu) flags |= DLL_NES_TEST_CORE_FLAG_C;
    if (result == 0u) flags |= DLL_NES_TEST_CORE_FLAG_Z;
    if ((result & 0x80u) != 0u) flags |= DLL_NES_TEST_CORE_FLAG_N;
    if (((a ^ result) & ((subtract ? (lib_u8)~value : value) ^ result) & 0x80u) != 0u)
        flags |= DLL_NES_TEST_CORE_FLAG_V;
    return flags;
}

#define DLL_NES_TEST_CORE_PROGRAM_ADDRESS 0x0200u

static void dll_nes_test_core_run_case(dll_nes_core_machine *machine, lib_u8 opcode, lib_u8 a, lib_u8 value,
    lib_bool carry, lib_bool decimal)
{
    const lib_u8 program[] = {
        0xa9u, a, carry ? 0x38u : 0x18u, decimal ? 0xf8u : 0xd8u, opcode, value
    };
    dll_nes_core_run_result run;
    dll_nes_core_observation observation;
    lib_bool subtract = opcode == 0xe9u;
    lib_u16 total = (lib_u16)a + (subtract ? (lib_u8)~value : value) +
        (carry ? 1u : 0u);

    lib_test_assert(dll_nes_core_machine_reset(machine, DLL_NES_CORE_RESET_POWER) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_core_machine_poke(machine, DLL_NES_TEST_CORE_PROGRAM_ADDRESS, program, sizeof(program)) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_core_machine_run(machine, 4u, 10u, &run) == LIB_STATUS_OK);
    lib_test_assert(!run.trap_valid && run.instructions == 4u && run.cycles == 8u);
    lib_test_assert(dll_nes_core_machine_observe(machine, &observation) == LIB_STATUS_OK);
    lib_test_assert(observation.pc == DLL_NES_TEST_CORE_PROGRAM_ADDRESS + sizeof(program));
    lib_test_assert(observation.a == (lib_u8)total);
    lib_test_assert(observation.p == dll_nes_test_core_expected_flags(a, value, carry, subtract, decimal));
}

int main(void)
{
    lib_u32 opcode_index;
    lib_u32 decimal;
    lib_u32 carry;
    lib_u32 a;
    lib_u32 value;
    static const lib_u8 opcodes[] = { 0x69u, 0xe9u };

    /* Reuse the cartridge, never CPU state. Reset fetches the entry
     * address from NROM and each independent case runs in CPU RAM. */
    static const lib_u8 rom[16u + 16384u] = {
        'N', 'E', 'S', 0x1au, 1u,
        [16u + 0x3ffcu] = (lib_u8)DLL_NES_TEST_CORE_PROGRAM_ADDRESS,
        [16u + 0x3ffdu] = DLL_NES_TEST_CORE_PROGRAM_ADDRESS >> 8u
    };
    dll_nes_core_machine_options options = { 0 };
    dll_nes_core_machine *machine = LIB_NULL;

    lib_test_assert(dll_nes_core_machine_create(&machine, rom, sizeof(rom), &options) == LIB_STATUS_OK);
    for (opcode_index = 0u; opcode_index < sizeof(opcodes); ++opcode_index)
        for (decimal = 0u; decimal < 2u; ++decimal)
            for (carry = 0u; carry < 2u; ++carry)
                for (a = 0u; a < 256u; ++a)
                    for (value = 0u; value < 256u; ++value)
                        dll_nes_test_core_run_case(machine, opcodes[opcode_index], (lib_u8)a, (lib_u8)value,
                            carry != 0u, decimal != 0u);
    dll_nes_core_machine_destroy(machine);
    return 0;
}
