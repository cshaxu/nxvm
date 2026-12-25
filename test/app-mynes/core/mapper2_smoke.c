#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/bus.h"
#include "core/machine.h"

#define APP_MYNES_TEST_CORE_MAPPER2_IMAGE_BYTES (16u + 8u * 16384u)

static void app_mynes_test_core_make_image(lib_u8 *image, lib_bool vertical)
{
    lib_size index;

    lib_memory_set(image, 0, APP_MYNES_TEST_CORE_MAPPER2_IMAGE_BYTES);
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 8u;
    image[6] = (lib_u8)(0x20u | (vertical ? 1u : 0u));
    for (index = 0u; index < 8u * 16384u; ++index)
        image[16u + index] = (lib_u8)(index >> 14u);
}

static lib_u8 app_mynes_test_core_bus_read(app_mynes_core_machine *machine, lib_u16 address)
{
    lib_u8 value;

    lib_test_assert(app_mynes_core_bus_read(machine, address, &value) == LIB_STATUS_OK);
    return value;
}

static void app_mynes_test_core_bus_write(app_mynes_core_machine *machine, lib_u16 address, lib_u8 value)
{
    lib_test_assert(app_mynes_core_bus_write(machine, address, value) == LIB_STATUS_OK);
}

int main(void)
{
    lib_u8 image[APP_MYNES_TEST_CORE_MAPPER2_IMAGE_BYTES];
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_machine_options options = { 0 };

    app_mynes_test_core_make_image(image, LIB_FALSE);
    lib_test_assert(app_mynes_core_machine_create(&machine, image, sizeof(image), &options) ==
        LIB_STATUS_OK);
    lib_test_assert(machine->cartridge->mapper == 2u &&
        machine->cartridge->chr_ram == LIB_TRUE);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0x8000u) == 0u);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0xc000u) == 7u);
    app_mynes_test_core_bus_write(machine, 0xc000u, 5u);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0x8000u) == 5u);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0xc000u) == 7u);
    /* The currently mapped bank 5 drives the bus at $8000, so writing 7
     * produces the hardware AND result 5 rather than selecting bank 7. */
    app_mynes_test_core_bus_write(machine, 0x8000u, 7u);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0x8000u) == 5u);
    app_mynes_test_core_bus_write(machine, 0xc000u, 0xffu);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0x8000u) == 7u);
    app_mynes_test_core_bus_write(machine, 0x7fffu, 0u);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0x8000u) == 7u);
    lib_test_assert(app_mynes_core_cartridge_ppu_write(machine->cartridge, 0u, 0x5au));
    lib_test_assert(app_mynes_core_cartridge_ppu_write(machine->cartridge, 0x1fffu, 0xa5u));
    lib_test_assert(app_mynes_core_cartridge_ppu_read(machine->cartridge, 0u) == 0x5au);
    lib_test_assert(app_mynes_core_cartridge_ppu_read(machine->cartridge, 0x1fffu) == 0xa5u);
    lib_test_assert(app_mynes_core_cartridge_ciram_address(machine->cartridge, 0x2000u) ==
        app_mynes_core_cartridge_ciram_address(machine->cartridge, 0x2400u));
    app_mynes_core_machine_destroy(machine);

    app_mynes_test_core_make_image(image, LIB_TRUE);
    lib_test_assert(app_mynes_core_machine_create(&machine, image, sizeof(image), &options) ==
        LIB_STATUS_OK);
    app_mynes_test_core_bus_write(machine, 0xc000u, 3u);
    lib_test_assert(app_mynes_test_core_bus_read(machine, 0x8000u) == 3u);
    lib_test_assert(app_mynes_core_cartridge_ciram_address(machine->cartridge, 0x2000u) ==
        app_mynes_core_cartridge_ciram_address(machine->cartridge, 0x2800u));
    lib_test_assert(app_mynes_core_cartridge_ciram_address(machine->cartridge, 0x2000u) !=
        app_mynes_core_cartridge_ciram_address(machine->cartridge, 0x2400u));
    app_mynes_core_machine_destroy(machine);
    return 0;
}
