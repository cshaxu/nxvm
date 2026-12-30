#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/bytes_interface.h"
#include "core/machine.h"
#include "core/snapshot_interface.h"

typedef struct dll_nes_test_core_snapshot_bytes {
    lib_u8 bytes[262144];
    lib_size size, cursor;
} dll_nes_test_core_snapshot_bytes;

static lib_status dll_nes_test_core_put(void *opaque, const lib_u8 *bytes, lib_size count)
{
    dll_nes_test_core_snapshot_bytes *s = opaque;
    if (count > sizeof(s->bytes) - s->size) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(s->bytes + s->size, bytes, count);
    s->size += count;
    return LIB_STATUS_OK;
}

static lib_status dll_nes_test_core_get(void *opaque, lib_u8 *bytes, lib_size count)
{
    dll_nes_test_core_snapshot_bytes *s = opaque;
    if (count > s->size - s->cursor) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(bytes, s->bytes + s->cursor, count);
    s->cursor += count;
    return LIB_STATUS_OK;
}

static void dll_nes_test_core_capture(dll_nes_core_machine *machine, dll_nes_test_core_snapshot_bytes *snapshot)
{
    snapshot->size = snapshot->cursor = 0u;
    lib_test_assert(dll_nes_core_snapshot_write(machine, dll_nes_test_core_put, snapshot) == LIB_STATUS_OK);
}

static void dll_nes_test_core_fixture(lib_u8 *rom)
{
    lib_memory_set(rom, 0, 16400u);
    rom[0] = 'N'; rom[1] = 'E'; rom[2] = 'S'; rom[3] = 0x1au;
    rom[4] = 1u;
    rom[16] = 0xa2u; rom[17] = 0u; rom[18] = 0xe8u;
    rom[19] = 0x4cu; rom[20] = 2u; rom[21] = 0x80u;
    rom[16396] = 0u; rom[16397] = 0x80u;
}

static void dll_nes_test_core_reject_against(dll_nes_core_machine *machine, dll_nes_test_core_snapshot_bytes *bad,
    const dll_nes_test_core_snapshot_bytes *before)
{
    static dll_nes_test_core_snapshot_bytes after;
    bad->cursor = 0u;
    lib_test_assert(dll_nes_core_snapshot_read(machine, dll_nes_test_core_get, bad) != LIB_STATUS_OK);
    dll_nes_test_core_capture(machine, &after);
    lib_test_assert(before->size == after.size);
    lib_test_assert(lib_memory_compare(before->bytes, after.bytes, before->size) == 0);
}

static void dll_nes_test_core_reject_unchanged(dll_nes_core_machine *machine, dll_nes_test_core_snapshot_bytes *bad)
{
    static dll_nes_test_core_snapshot_bytes before;
    dll_nes_test_core_capture(machine, &before);
    dll_nes_test_core_reject_against(machine, bad, &before);
}

static void dll_nes_test_core_invalid_fields(dll_nes_core_machine *source, dll_nes_core_machine *target)
{
    static dll_nes_test_core_snapshot_bytes bad, baseline;
    static const struct { lib_size offset; lib_u8 value; } cases[] = {
        {lib_offsetof(dll_nes_core_machine, ppu.next_secondary_oam_count), 32u},
        {lib_offsetof(dll_nes_core_machine, ppu.secondary_oam_count), 9u},
        {lib_offsetof(dll_nes_core_machine, ppu.next_sprite_count), 9u},
        {lib_offsetof(dll_nes_core_machine, ppu.selected_sprite_count), 9u},
        {lib_offsetof(dll_nes_core_machine, ppu.next_secondary_oam_count), 1u},
        {lib_offsetof(dll_nes_core_machine, ppu.fine_x), 255u},
        {lib_offsetof(dll_nes_core_machine, ppu.sprite_evaluation_byte), 4u},
        {lib_offsetof(dll_nes_core_machine, apu.pulse_phase[0]), 8u},
        {lib_offsetof(dll_nes_core_machine, apu.triangle_phase), 32u},
        {lib_offsetof(dll_nes_core_machine, apu.dmc_bits), 9u},
        {lib_offsetof(dll_nes_core_machine, apu.frame_mode), 2u},
        {lib_offsetof(dll_nes_core_machine, apu.dmc_output), 128u},
        {lib_offsetof(dll_nes_core_machine, controller.index), 9u},
        {lib_offsetof(dll_nes_core_machine, dma_phase), 4u},
        {lib_offsetof(dll_nes_core_machine, dmc_dma_phase), 5u},
        {lib_offsetof(dll_nes_core_machine, interrupt_phase), 3u}
    };
    lib_size index;
    dll_nes_test_core_capture(target, &baseline);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        lib_u8 *field = (lib_u8 *)source + cases[index].offset;
        lib_u8 saved = *field;
        *field = cases[index].value;
        dll_nes_test_core_capture(source, &bad);
        *field = saved;
        dll_nes_test_core_reject_against(target, &bad, &baseline);
    }
    source->cartridge->mmc1_shift_count = 32u;
    dll_nes_test_core_capture(source, &bad);
    source->cartridge->mmc1_shift_count = 0u;
    dll_nes_test_core_reject_against(target, &bad, &baseline);
    source->cartridge->chr_ram = LIB_FALSE;
    dll_nes_test_core_capture(source, &bad);
    source->cartridge->chr_ram = LIB_TRUE;
    dll_nes_test_core_reject_against(target, &bad, &baseline);
}

static void dll_nes_test_core_mapper_restore(void)
{
    static lib_u8 rom[16u + 3u * 16384u + 3u * 8192u];
    static dll_nes_test_core_snapshot_bytes saved, before, after;
    dll_nes_core_machine *source = LIB_NULL, *target = LIB_NULL;
    lib_memory_set(rom, 0, sizeof(rom));
    rom[0] = 'N'; rom[1] = 'E'; rom[2] = 'S'; rom[3] = 0x1au;
    rom[4] = 3u; rom[5] = 3u; rom[6] = 0x40u;
    for (lib_size index = 16u; index < sizeof(rom); ++index)
        rom[index] = (lib_u8)(index >> 10u);
    for (lib_u8 variant = 0u; variant < 2u; ++variant) {
        lib_size size = 16u + 3u * 16384u + (variant == 0u ? 3u * 8192u : 0u);
        rom[5] = variant == 0u ? 3u : 0u;
        lib_test_assert(dll_nes_core_machine_create(&source, rom, size, &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);
        lib_test_assert(dll_nes_core_machine_create(&target, rom, size, &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);
        if (source->cartridge->chr_ram)
            for (lib_size index = 0u; index < source->cartridge->chr_bytes; ++index)
                source->cartridge->chr[index] = (lib_u8)(index >> 10u);
        for (lib_u8 index = 0u; index < 8u; ++index) {
            lib_test_assert(dll_nes_core_cartridge_cpu_write(source->cartridge, 0x8000u, (lib_u8)(0xc0u | index)));
            lib_test_assert(dll_nes_core_cartridge_cpu_write(source->cartridge, 0x8001u, (lib_u8)(255u - index)));
        }
        dll_nes_test_core_capture(source, &saved);
        lib_test_assert(dll_nes_core_snapshot_read(target, dll_nes_test_core_get, &saved) == LIB_STATUS_OK);
        for (lib_u32 address = 0x8000u; address <= 0xffffu; ++address)
            lib_test_assert(dll_nes_core_cartridge_cpu_read(source->cartridge, (lib_u16)address) ==
                dll_nes_core_cartridge_cpu_read(target->cartridge, (lib_u16)address));
        for (lib_u16 address = 0u; address < 0x2000u; ++address)
            lib_test_assert(dll_nes_core_cartridge_ppu_read(source->cartridge, address) ==
                dll_nes_core_cartridge_ppu_read(target->cartridge, address));
        dll_nes_test_core_capture(target, &after);
        lib_test_assert(saved.size == after.size && lib_memory_compare(saved.bytes, after.bytes, saved.size) == 0);
        lib_test_assert(dll_nes_core_machine_reset(target, DLL_NES_CORE_RESET_WARM) == LIB_STATUS_OK);
        for (lib_u32 address = 0x8000u; address <= 0xffffu; ++address)
            lib_test_assert(dll_nes_core_cartridge_cpu_read(source->cartridge, (lib_u16)address) ==
                dll_nes_core_cartridge_cpu_read(target->cartridge, (lib_u16)address));
        dll_nes_core_machine_destroy(target); dll_nes_core_machine_destroy(source);
    }

    /* Every accepted CNROM capacity, including three banks. Unsafe restored
     * bank bytes must reject before touching the live machine. */
    for (lib_u8 banks = 1u; banks <= 4u; ++banks) {
        static lib_u8 cnrom[16u + 32768u + 4u * 8192u];
        lib_size size = 16u + 32768u + (lib_size)banks * 8192u;
        lib_memory_set(cnrom, 0xff, size);
        lib_memory_set(cnrom, 0, 16u);
        cnrom[0] = 'N'; cnrom[1] = 'E'; cnrom[2] = 'S'; cnrom[3] = 0x1au;
        cnrom[4] = 2u; cnrom[5] = banks; cnrom[6] = 0x30u;
        lib_test_assert(dll_nes_core_machine_create(&source, cnrom, size, &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);
        lib_test_assert(dll_nes_core_machine_create(&target, cnrom, size, &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);
        lib_test_assert(dll_nes_core_cartridge_cpu_write(source->cartridge, 0x8000u, banks - 1u));
        dll_nes_test_core_capture(source, &saved);
        lib_test_assert(dll_nes_core_snapshot_read(target, dll_nes_test_core_get, &saved) == LIB_STATUS_OK);
        dll_nes_test_core_capture(target, &before);
        for (lib_u32 value = banks; value <= 255u; ++value) {
            source->cartridge->cnrom_chr_bank = (lib_u8)value;
            dll_nes_test_core_capture(source, &saved);
            dll_nes_test_core_reject_against(target, &saved, &before);
        }
        dll_nes_core_machine_destroy(target); dll_nes_core_machine_destroy(source);
    }
}

static void dll_nes_test_core_byte_order(void)
{
    static const lib_u8 fields[] = {
        0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10,
        0xef, 0xcd, 0xab, 0x89, 0x67, 0x45
    };
    lib_u8 encoded[sizeof(fields)];
    dll_nes_core_bytes_write_u64(encoded, 0x1032547698badcfeULL);
    dll_nes_core_bytes_write_u32(encoded + 8u, 0x89abcdefu);
    dll_nes_core_bytes_write_u16(encoded + 12u, 0x4567u);
    lib_test_assert(lib_memory_compare(encoded, fields, sizeof(fields)) == 0);
    lib_test_assert(dll_nes_core_bytes_read_u64(fields) == 0x1032547698badcfeULL);
    lib_test_assert(dll_nes_core_bytes_read_u32(fields + 8u) == 0x89abcdefu);
    lib_test_assert(dll_nes_core_bytes_read_u16(fields + 12u) == 0x4567u);
}

int main(void)
{
    lib_u8 rom[16400], other_rom[16400];
    dll_nes_core_machine *machine = LIB_NULL, *other = LIB_NULL;
    static dll_nes_test_core_snapshot_bytes saved, continued, replayed;
    dll_nes_core_run_result run;
    dll_nes_test_core_byte_order();
    dll_nes_test_core_fixture(rom);
    lib_test_assert(dll_nes_core_machine_create(&machine, rom, sizeof(rom),
        &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_core_machine_create(&other, rom, sizeof(rom),
        &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);

    dll_nes_test_core_invalid_fields(machine, other);
    lib_test_assert(dll_nes_core_machine_run(machine, 10u, 100u, &run) == LIB_STATUS_OK);
    dll_nes_test_core_capture(machine, &saved);
    lib_test_assert(saved.size == 136007u && saved.bytes[4] == 3u &&
        saved.bytes[5] == 0u && saved.bytes[6] == 0u && saved.bytes[7] == 0u);
    saved.bytes[0] = 'X';
    dll_nes_test_core_reject_unchanged(other, &saved);
    saved.bytes[0] = 'M';
    --saved.size;
    dll_nes_test_core_reject_unchanged(other, &saved);
    ++saved.size;
    saved.bytes[4] = 2u;
    dll_nes_test_core_reject_unchanged(other, &saved);
    saved.bytes[4] = 3u;
    saved.bytes[saved.size - 8193u] = 2u;
    dll_nes_test_core_reject_unchanged(other, &saved);
    saved.bytes[saved.size - 8193u] = 1u;

    /* Resume within overflow evaluation with distinct destination history.
     * The evaluation byte must come from the image, not the destination. */
    machine->ppu.mask = 0x18u;
    machine->ppu.dot = 90u;
    machine->ppu.scanline = 1u;
    machine->ppu.next_sprite_count = 8u;
    machine->ppu.next_secondary_oam_count = 8u;
    machine->ppu.sprite_evaluation_index = 9u;
    machine->ppu.sprite_evaluation_byte = 3u;
    dll_nes_test_core_capture(machine, &saved);
    other->ppu.sprite_evaluation_byte = 1u;
    lib_test_assert(dll_nes_core_snapshot_read(other, dll_nes_test_core_get, &saved) == LIB_STATUS_OK);
    lib_test_assert(other->ppu.sprite_evaluation_byte == 3u);
    lib_test_assert(dll_nes_core_machine_run(machine, 200u, 2000u, &run) == LIB_STATUS_OK);
    lib_test_assert(dll_nes_core_machine_run(other, 200u, 2000u, &run) == LIB_STATUS_OK);
    dll_nes_test_core_capture(machine, &continued);
    dll_nes_test_core_capture(other, &replayed);
    lib_test_assert(continued.size == replayed.size);
    lib_test_assert(lib_memory_compare(continued.bytes, replayed.bytes, continued.size) == 0);

    dll_nes_core_machine_destroy(other);
    dll_nes_test_core_fixture(other_rom);
    other_rom[17] = 0xeau;
    lib_test_assert(dll_nes_core_machine_create(&other, other_rom, sizeof(other_rom),
        &(dll_nes_core_machine_options){0}) == LIB_STATUS_OK);
    dll_nes_test_core_reject_unchanged(other, &saved);
    dll_nes_core_machine_destroy(other);
    dll_nes_core_machine_destroy(machine);
    dll_nes_test_core_mapper_restore();
    return 0;
}
