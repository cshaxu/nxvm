#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/bus.h"
#include "core/machine.h"

static void app_mynes_test_core_write_serial(app_mynes_core_machine *machine, lib_u16 address, lib_u8 value)
{
    lib_u8 bit;
    for (bit = 0u; bit < 5u; ++bit)
        lib_test_assert(app_mynes_core_bus_write(machine, address, (lib_u8)((value >> bit) & 1u)) ==
            LIB_STATUS_OK);
}

static void app_mynes_test_core_ppu_address(app_mynes_core_machine *machine, lib_u16 address)
{
    app_mynes_core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u,
        (lib_u8)(address >> 8u));
    app_mynes_core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u,
        (lib_u8)address);
}

static lib_u8 app_mynes_test_core_ppu_read(app_mynes_core_machine *machine, lib_u16 address)
{
    app_mynes_test_core_ppu_address(machine, address);
    (void)app_mynes_core_ppu_cpu_read(&machine->ppu, machine->cartridge, 7u);
    return app_mynes_core_ppu_cpu_read(&machine->ppu, machine->cartridge, 7u);
}

int main(void)
{
    lib_u8 image[16u + 32768u + 32768u];
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_machine_options options = { 0 };
    lib_size index;
    lib_u8 value;

    lib_memory_set(image, 0, sizeof(image));
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 2u; image[5] = 4u; image[6] = 0x10u;
    for (index = 0u; index < 32768u; ++index)
        image[16u + index] = (lib_u8)(index >> 14u);
    for (index = 0u; index < 32768u; ++index)
        image[16u + 32768u + index] = (lib_u8)(index >> 12u);
    image[16u + 32768u - 4u] = 0u;
    image[16u + 32768u - 3u] = 0x80u;
    lib_test_assert(app_mynes_core_machine_create(&machine, image, sizeof(image), &options) == LIB_STATUS_OK);

    lib_test_assert(app_mynes_core_bus_read(machine, 0x8000u, &value) == LIB_STATUS_OK && value == 0u);
    lib_test_assert(app_mynes_core_bus_read(machine, 0xc000u, &value) == LIB_STATUS_OK && value == 1u);
    app_mynes_test_core_write_serial(machine, 0x8000u, 0x1eu);
    app_mynes_test_core_write_serial(machine, 0xa000u, 3u);
    app_mynes_test_core_write_serial(machine, 0xc000u, 6u);
    lib_test_assert(app_mynes_test_core_ppu_read(machine, 0u) == 3u);
    lib_test_assert(app_mynes_test_core_ppu_read(machine, 0x1000u) == 6u);
    app_mynes_test_core_write_serial(machine, 0xe000u, 1u);
    lib_test_assert(app_mynes_core_bus_read(machine, 0x8000u, &value) == LIB_STATUS_OK && value == 1u);
    app_mynes_test_core_write_serial(machine, 0x8000u, 2u);
    app_mynes_test_core_ppu_address(machine, 0x2000u);
    app_mynes_core_ppu_cpu_write(&machine->ppu, machine->cartridge, 7u, 0x5au);
    lib_test_assert(app_mynes_test_core_ppu_read(machine, 0x2800u) == 0x5au);
    lib_test_assert(app_mynes_test_core_ppu_read(machine, 0x2400u) != 0x5au);

    app_mynes_core_machine_destroy(machine);
    return 0;
}
