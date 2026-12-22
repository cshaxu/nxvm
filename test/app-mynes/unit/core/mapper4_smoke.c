#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "core/bus.h"
#include "core/machine.h"

#define MAPPER4_IMAGE_BYTES (16u + 131072u + 131072u)
#define MAPPER4_CHR_RAM_IMAGE_BYTES (16u + 32768u)

static void make_image(lib_u8 *image)
{
    lib_size index;

    lib_memory_set(image, 0, MAPPER4_IMAGE_BYTES);
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 8u; image[5] = 16u; image[6] = 0x43u; image[8] = 1u;
    for (index = 0u; index < 131072u; ++index)
        image[16u + index] = (lib_u8)(index >> 13u);
    for (index = 0u; index < 131072u; ++index)
        image[16u + 131072u + index] = (lib_u8)(index >> 10u);
    image[16u + 131072u - 4u] = 0u;
    image[16u + 131072u - 3u] = 0x80u;
}

static void make_chr_ram_image(lib_u8 *image)
{
    lib_memory_set(image, 0, MAPPER4_CHR_RAM_IMAGE_BYTES);
    image[0] = 'N'; image[1] = 'E'; image[2] = 'S'; image[3] = 0x1au;
    image[4] = 2u; image[5] = 0u; image[6] = 0x40u;
    image[MAPPER4_CHR_RAM_IMAGE_BYTES - 4u] = 0u;
    image[MAPPER4_CHR_RAM_IMAGE_BYTES - 3u] = 0x80u;
}

static void mapper_write(core_machine *machine, lib_u16 address, lib_u8 value)
{
    lib_test_assert(core_bus_write(machine, address, value) == LIB_STATUS_OK);
}

static lib_u8 bus_read(core_machine *machine, lib_u16 address)
{
    lib_u8 value;
    lib_test_assert(core_bus_read(machine, address, &value) == LIB_STATUS_OK);
    return value;
}

static lib_u8 ppu_read(core_machine *machine, lib_u16 address)
{
    core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u,
        (lib_u8)(address >> 8u));
    core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u, (lib_u8)address);
    (void)core_ppu_cpu_read(&machine->ppu, machine->cartridge, 7u);
    return core_ppu_cpu_read(&machine->ppu, machine->cartridge, 7u);
}

static void qualified_edge(core_cartridge *cartridge)
{
    lib_u8 index;

    for (index = 0u; index < 8u; ++index)
        core_cartridge_ppu_a12_tick(cartridge, LIB_FALSE);
    core_cartridge_ppu_a12_tick(cartridge, LIB_TRUE);
}

int main(void)
{
    lib_u8 image[MAPPER4_IMAGE_BYTES];
    lib_u8 chr_ram_image[MAPPER4_CHR_RAM_IMAGE_BYTES];
    lib_u8 saved_ram[8192];
    core_machine *machine = LIB_NULL;
    core_machine_options options = { 0 };
    lib_u32 index;

    make_image(image);
    lib_test_assert(core_machine_create(&machine, image, sizeof(image), &options) == LIB_STATUS_OK);
    lib_test_assert(bus_read(machine, 0x8000u) == 0u);
    lib_test_assert(bus_read(machine, 0xa000u) == 0u);
    lib_test_assert(bus_read(machine, 0xc000u) == 14u);
    lib_test_assert(bus_read(machine, 0xe000u) == 15u);

    mapper_write(machine, 0x8000u, 6u);
    mapper_write(machine, 0x8001u, 5u);
    mapper_write(machine, 0x8000u, 7u);
    mapper_write(machine, 0x8001u, 6u);
    lib_test_assert(bus_read(machine, 0x8000u) == 5u);
    lib_test_assert(bus_read(machine, 0xa000u) == 6u);
    mapper_write(machine, 0x8000u, 0x46u);
    lib_test_assert(bus_read(machine, 0x8000u) == 14u);
    lib_test_assert(bus_read(machine, 0xc000u) == 5u);

    mapper_write(machine, 0x8000u, 0u);
    mapper_write(machine, 0x8001u, 4u);
    mapper_write(machine, 0x8000u, 2u);
    mapper_write(machine, 0x8001u, 7u);
    lib_test_assert(ppu_read(machine, 0x0000u) == 4u);
    lib_test_assert(ppu_read(machine, 0x0400u) == 5u);
    lib_test_assert(ppu_read(machine, 0x1000u) == 7u);
    mapper_write(machine, 0x8000u, 0x80u);
    lib_test_assert(ppu_read(machine, 0x1000u) == 4u);

    mapper_write(machine, 0xa000u, 0u);
    lib_test_assert(core_cartridge_ciram_address(machine->cartridge, 0x2000u) ==
        core_cartridge_ciram_address(machine->cartridge, 0x2800u));
    mapper_write(machine, 0xa000u, 1u);
    lib_test_assert(core_cartridge_ciram_address(machine->cartridge, 0x2000u) ==
        core_cartridge_ciram_address(machine->cartridge, 0x2400u));

    mapper_write(machine, 0xa001u, 0x80u);
    mapper_write(machine, 0x6000u, 0x5au);
    lib_test_assert(bus_read(machine, 0x6000u) == 0x5au);
    lib_test_assert(machine->cartridge->battery_backed && machine->cartridge->prg_ram_dirty);
    lib_test_assert(core_cartridge_battery_ram_byte_count(machine->cartridge) == sizeof(saved_ram));
    lib_test_assert(core_cartridge_export_battery_ram(machine->cartridge, saved_ram,
        sizeof(saved_ram)) == LIB_STATUS_OK && saved_ram[0] == 0x5au);
    saved_ram[0] = 0x3cu;
    lib_test_assert(core_cartridge_import_battery_ram(machine->cartridge, saved_ram,
        sizeof(saved_ram)) == LIB_STATUS_OK && !machine->cartridge->prg_ram_dirty);
    lib_test_assert(bus_read(machine, 0x6000u) == 0x3cu);
    mapper_write(machine, 0xa001u, 0xc0u);
    mapper_write(machine, 0x6000u, 0xa5u);
    lib_test_assert(bus_read(machine, 0x6000u) == 0x3cu);
    mapper_write(machine, 0xa001u, 0u);
    lib_test_assert(bus_read(machine, 0x6000u) == 0u);

    mapper_write(machine, 0xc000u, 2u);
    mapper_write(machine, 0xc001u, 0u);
    mapper_write(machine, 0xe001u, 0u);
    qualified_edge(machine->cartridge);
    lib_test_assert(!core_cartridge_irq_asserted(machine->cartridge));
    qualified_edge(machine->cartridge);
    lib_test_assert(!core_cartridge_irq_asserted(machine->cartridge));
    qualified_edge(machine->cartridge);
    lib_test_assert(core_cartridge_irq_asserted(machine->cartridge));
    (void)bus_read(machine, 0u);
    lib_test_assert(machine->irq_asserted);
    mapper_write(machine, 0xe000u, 0u);
    lib_test_assert(!core_cartridge_irq_asserted(machine->cartridge));
    lib_test_assert(!machine->cartridge->mmc3_irq_enabled);
    lib_test_assert(!machine->irq_asserted);

    /* $C001 clears a live counter.  Its latch is not visible until the next
     * qualified A12 edge, so it cannot inherit a prior partial countdown. */
    mapper_write(machine, 0xc000u, 3u);
    mapper_write(machine, 0xc001u, 0u);
    qualified_edge(machine->cartridge);
    qualified_edge(machine->cartridge);
    lib_test_assert(machine->cartridge->mmc3_irq_counter == 2u);
    mapper_write(machine, 0xc001u, 0u);
    lib_test_assert(machine->cartridge->mmc3_irq_counter == 0u);
    lib_test_assert(machine->cartridge->mmc3_irq_reload);
    qualified_edge(machine->cartridge);
    lib_test_assert(machine->cartridge->mmc3_irq_counter == 3u);
    lib_test_assert(!machine->cartridge->mmc3_irq_reload);

    /* $2006 exposes the completed PPU address on the cartridge bus.  After
     * eight low dots, a $0000->$1000 address transition is a qualified MMC3
     * rising edge even before rendering starts. */
    mapper_write(machine, 0xc000u, 0u);
    mapper_write(machine, 0xc001u, 0u);
    mapper_write(machine, 0xe001u, 0u);
    core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u, 0u);
    core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u, 0u);
    for (index = 0u; index < 8u; ++index)
        core_ppu_tick(&machine->ppu, machine->cartridge);
    core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u, 0x10u);
    core_ppu_cpu_write(&machine->ppu, machine->cartridge, 6u, 0u);
    lib_test_assert(core_cartridge_irq_asserted(machine->cartridge));

    /* Rendering fetches a transparent dummy sprite tile for every unused
     * slot.  With background at $0000 and sprites at $1000, the first dummy
     * fetch after the background low phase supplies one qualified MMC3 edge. */
    core_ppu_reset(&machine->ppu, CORE_RESET_POWER);
    machine->ppu.control = 0x08u;
    machine->ppu.mask = 0x18u;
    lib_memory_set(machine->ppu.oam, 0xff, sizeof(machine->ppu.oam));
    machine->cartridge->mmc3_irq_counter = 200u;
    machine->cartridge->mmc3_irq_latch = 255u;
    machine->cartridge->mmc3_irq_reload = LIB_FALSE;
    machine->cartridge->mmc3_irq_enabled = LIB_FALSE;
    machine->cartridge->mmc3_irq_asserted = LIB_FALSE;
    machine->cartridge->mmc3_a12_high = LIB_FALSE;
    machine->cartridge->mmc3_a12_low_ticks = 8u;
    for (index = 0u; index < 341u; ++index)
        core_ppu_tick(&machine->ppu, machine->cartridge);
    lib_test_assert(machine->cartridge->mmc3_irq_counter == 199u);
    for (index = 0u; index < 8u; ++index) {
        lib_test_assert(machine->ppu.sprite_pattern_low[index] == 0u);
        lib_test_assert(machine->ppu.sprite_pattern_high[index] == 0u);
    }

    core_machine_destroy(machine);
    make_chr_ram_image(chr_ram_image);
    lib_test_assert(core_machine_create(&machine, chr_ram_image, sizeof(chr_ram_image),
        &options) == LIB_STATUS_OK);
    core_cartridge_ppu_write(machine->cartridge, 0x0000u, 0x5au);
    core_cartridge_ppu_write(machine->cartridge, 0x1fffu, 0xa5u);
    lib_test_assert(core_cartridge_ppu_read(machine->cartridge, 0x0000u) == 0x5au);
    lib_test_assert(core_cartridge_ppu_read(machine->cartridge, 0x1fffu) == 0xa5u);
    core_machine_destroy(machine);
    return 0;
}
