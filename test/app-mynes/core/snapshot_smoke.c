#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

#include "core/bytes_interface.h"
#include "core/machine.h"
#include "core/snapshot_interface.h"

typedef struct app_mynes_test_core_snapshot_bytes {
    lib_u8 bytes[262144];
    lib_size size, cursor;
} app_mynes_test_core_snapshot_bytes;

static lib_status app_mynes_test_core_put(void *opaque, const lib_u8 *bytes, lib_size count)
{
    app_mynes_test_core_snapshot_bytes *s = opaque;
    if (count > sizeof(s->bytes) - s->size) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(s->bytes + s->size, bytes, count);
    s->size += count;
    return LIB_STATUS_OK;
}

static lib_status app_mynes_test_core_get(void *opaque, lib_u8 *bytes, lib_size count)
{
    app_mynes_test_core_snapshot_bytes *s = opaque;
    if (count > s->size - s->cursor) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(bytes, s->bytes + s->cursor, count);
    s->cursor += count;
    return LIB_STATUS_OK;
}

static void app_mynes_test_core_capture(app_mynes_core_machine *machine, app_mynes_test_core_snapshot_bytes *snapshot)
{
    snapshot->size = snapshot->cursor = 0u;
    lib_test_assert(app_mynes_core_snapshot_write(machine, app_mynes_test_core_put, snapshot) == LIB_STATUS_OK);
}

static void app_mynes_test_core_fixture(lib_u8 *rom)
{
    lib_memory_set(rom, 0, 16400u);
    rom[0] = 'N'; rom[1] = 'E'; rom[2] = 'S'; rom[3] = 0x1au;
    rom[4] = 1u;
    rom[16] = 0xa2u; rom[17] = 0u; rom[18] = 0xe8u;
    rom[19] = 0x4cu; rom[20] = 2u; rom[21] = 0x80u;
    rom[16396] = 0u; rom[16397] = 0x80u;
}

static void app_mynes_test_core_reject_against(app_mynes_core_machine *machine, app_mynes_test_core_snapshot_bytes *bad,
    const app_mynes_test_core_snapshot_bytes *before)
{
    static app_mynes_test_core_snapshot_bytes after;
    bad->cursor = 0u;
    lib_test_assert(app_mynes_core_snapshot_read(machine, app_mynes_test_core_get, bad) != LIB_STATUS_OK);
    app_mynes_test_core_capture(machine, &after);
    lib_test_assert(before->size == after.size);
    lib_test_assert(lib_memory_compare(before->bytes, after.bytes, before->size) == 0);
}

static void app_mynes_test_core_reject_unchanged(app_mynes_core_machine *machine, app_mynes_test_core_snapshot_bytes *bad)
{
    static app_mynes_test_core_snapshot_bytes before;
    app_mynes_test_core_capture(machine, &before);
    app_mynes_test_core_reject_against(machine, bad, &before);
}

static void app_mynes_test_core_invalid_fields(app_mynes_core_machine *source, app_mynes_core_machine *target)
{
    static app_mynes_test_core_snapshot_bytes bad, baseline;
    static const struct { lib_size offset; lib_u8 value; } cases[] = {
        {lib_offsetof(app_mynes_core_machine, ppu.next_secondary_oam_count), 32u},
        {lib_offsetof(app_mynes_core_machine, ppu.secondary_oam_count), 9u},
        {lib_offsetof(app_mynes_core_machine, ppu.next_sprite_count), 9u},
        {lib_offsetof(app_mynes_core_machine, ppu.selected_sprite_count), 9u},
        {lib_offsetof(app_mynes_core_machine, ppu.next_secondary_oam_count), 1u},
        {lib_offsetof(app_mynes_core_machine, ppu.fine_x), 255u},
        {lib_offsetof(app_mynes_core_machine, ppu.sprite_evaluation_byte), 4u},
        {lib_offsetof(app_mynes_core_machine, apu.pulse_phase[0]), 8u},
        {lib_offsetof(app_mynes_core_machine, apu.triangle_phase), 32u},
        {lib_offsetof(app_mynes_core_machine, apu.dmc_bits), 9u},
        {lib_offsetof(app_mynes_core_machine, apu.frame_mode), 2u},
        {lib_offsetof(app_mynes_core_machine, apu.dmc_output), 128u},
        {lib_offsetof(app_mynes_core_machine, controller.index), 9u},
        {lib_offsetof(app_mynes_core_machine, dma_phase), 4u},
        {lib_offsetof(app_mynes_core_machine, dmc_dma_phase), 5u},
        {lib_offsetof(app_mynes_core_machine, interrupt_phase), 3u}
    };
    lib_size index;
    app_mynes_test_core_capture(target, &baseline);
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        lib_u8 *field = (lib_u8 *)source + cases[index].offset;
        lib_u8 saved = *field;
        *field = cases[index].value;
        app_mynes_test_core_capture(source, &bad);
        *field = saved;
        app_mynes_test_core_reject_against(target, &bad, &baseline);
    }
    source->cartridge->mmc1_shift_count = 32u;
    app_mynes_test_core_capture(source, &bad);
    source->cartridge->mmc1_shift_count = 0u;
    app_mynes_test_core_reject_against(target, &bad, &baseline);
    source->cartridge->chr_ram = LIB_FALSE;
    app_mynes_test_core_capture(source, &bad);
    source->cartridge->chr_ram = LIB_TRUE;
    app_mynes_test_core_reject_against(target, &bad, &baseline);
}

static void app_mynes_test_core_mapper_restore(void)
{
    static lib_u8 rom[16u + 3u * 16384u + 3u * 8192u];
    static app_mynes_test_core_snapshot_bytes saved, before, after;
    app_mynes_core_machine *source = LIB_NULL, *target = LIB_NULL;
    lib_memory_set(rom, 0, sizeof(rom));
    rom[0] = 'N'; rom[1] = 'E'; rom[2] = 'S'; rom[3] = 0x1au;
    rom[4] = 3u; rom[5] = 3u; rom[6] = 0x40u;
    for (lib_size index = 16u; index < sizeof(rom); ++index)
        rom[index] = (lib_u8)(index >> 10u);
    for (lib_u8 variant = 0u; variant < 2u; ++variant) {
        lib_size size = 16u + 3u * 16384u + (variant == 0u ? 3u * 8192u : 0u);
        rom[5] = variant == 0u ? 3u : 0u;
        lib_test_assert(app_mynes_core_machine_create(&source, rom, size, &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);
        lib_test_assert(app_mynes_core_machine_create(&target, rom, size, &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);
        if (source->cartridge->chr_ram)
            for (lib_size index = 0u; index < source->cartridge->chr_bytes; ++index)
                source->cartridge->chr[index] = (lib_u8)(index >> 10u);
        for (lib_u8 index = 0u; index < 8u; ++index) {
            lib_test_assert(app_mynes_core_cartridge_cpu_write(source->cartridge, 0x8000u, (lib_u8)(0xc0u | index)));
            lib_test_assert(app_mynes_core_cartridge_cpu_write(source->cartridge, 0x8001u, (lib_u8)(255u - index)));
        }
        app_mynes_test_core_capture(source, &saved);
        lib_test_assert(app_mynes_core_snapshot_read(target, app_mynes_test_core_get, &saved) == LIB_STATUS_OK);
        for (lib_u32 address = 0x8000u; address <= 0xffffu; ++address)
            lib_test_assert(app_mynes_core_cartridge_cpu_read(source->cartridge, (lib_u16)address) ==
                app_mynes_core_cartridge_cpu_read(target->cartridge, (lib_u16)address));
        for (lib_u16 address = 0u; address < 0x2000u; ++address)
            lib_test_assert(app_mynes_core_cartridge_ppu_read(source->cartridge, address) ==
                app_mynes_core_cartridge_ppu_read(target->cartridge, address));
        app_mynes_test_core_capture(target, &after);
        lib_test_assert(saved.size == after.size && lib_memory_compare(saved.bytes, after.bytes, saved.size) == 0);
        lib_test_assert(app_mynes_core_machine_reset(target, APP_MYNES_CORE_RESET_WARM) == LIB_STATUS_OK);
        for (lib_u32 address = 0x8000u; address <= 0xffffu; ++address)
            lib_test_assert(app_mynes_core_cartridge_cpu_read(source->cartridge, (lib_u16)address) ==
                app_mynes_core_cartridge_cpu_read(target->cartridge, (lib_u16)address));
        app_mynes_core_machine_destroy(target); app_mynes_core_machine_destroy(source);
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
        lib_test_assert(app_mynes_core_machine_create(&source, cnrom, size, &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);
        lib_test_assert(app_mynes_core_machine_create(&target, cnrom, size, &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);
        lib_test_assert(app_mynes_core_cartridge_cpu_write(source->cartridge, 0x8000u, banks - 1u));
        app_mynes_test_core_capture(source, &saved);
        lib_test_assert(app_mynes_core_snapshot_read(target, app_mynes_test_core_get, &saved) == LIB_STATUS_OK);
        app_mynes_test_core_capture(target, &before);
        for (lib_u32 value = banks; value <= 255u; ++value) {
            source->cartridge->cnrom_chr_bank = (lib_u8)value;
            app_mynes_test_core_capture(source, &saved);
            app_mynes_test_core_reject_against(target, &saved, &before);
        }
        app_mynes_core_machine_destroy(target); app_mynes_core_machine_destroy(source);
    }
}

static void app_mynes_test_core_byte_order(void)
{
    static const lib_u8 fields[] = {
        0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10,
        0xef, 0xcd, 0xab, 0x89, 0x67, 0x45
    };
    lib_u8 encoded[sizeof(fields)];
    app_mynes_core_bytes_write_u64(encoded, 0x1032547698badcfeULL);
    app_mynes_core_bytes_write_u32(encoded + 8u, 0x89abcdefu);
    app_mynes_core_bytes_write_u16(encoded + 12u, 0x4567u);
    lib_test_assert(lib_memory_compare(encoded, fields, sizeof(fields)) == 0);
    lib_test_assert(app_mynes_core_bytes_read_u64(fields) == 0x1032547698badcfeULL);
    lib_test_assert(app_mynes_core_bytes_read_u32(fields + 8u) == 0x89abcdefu);
    lib_test_assert(app_mynes_core_bytes_read_u16(fields + 12u) == 0x4567u);
}

int main(void)
{
    lib_u8 rom[16400], other_rom[16400];
    app_mynes_core_machine *machine = LIB_NULL, *other = LIB_NULL;
    static app_mynes_test_core_snapshot_bytes saved, continued, replayed;
    app_mynes_core_run_result run;
    app_mynes_test_core_byte_order();
    app_mynes_test_core_fixture(rom);
    lib_test_assert(app_mynes_core_machine_create(&machine, rom, sizeof(rom),
        &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_machine_create(&other, rom, sizeof(rom),
        &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);

    app_mynes_test_core_invalid_fields(machine, other);
    lib_test_assert(app_mynes_core_machine_run(machine, 10u, 100u, &run) == LIB_STATUS_OK);
    app_mynes_test_core_capture(machine, &saved);
    lib_test_assert(saved.size == 136007u && saved.bytes[4] == 3u &&
        saved.bytes[5] == 0u && saved.bytes[6] == 0u && saved.bytes[7] == 0u);
    saved.bytes[0] = 'X';
    app_mynes_test_core_reject_unchanged(other, &saved);
    saved.bytes[0] = 'M';
    --saved.size;
    app_mynes_test_core_reject_unchanged(other, &saved);
    ++saved.size;
    saved.bytes[4] = 2u;
    app_mynes_test_core_reject_unchanged(other, &saved);
    saved.bytes[4] = 3u;
    saved.bytes[saved.size - 8193u] = 2u;
    app_mynes_test_core_reject_unchanged(other, &saved);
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
    app_mynes_test_core_capture(machine, &saved);
    other->ppu.sprite_evaluation_byte = 1u;
    lib_test_assert(app_mynes_core_snapshot_read(other, app_mynes_test_core_get, &saved) == LIB_STATUS_OK);
    lib_test_assert(other->ppu.sprite_evaluation_byte == 3u);
    lib_test_assert(app_mynes_core_machine_run(machine, 200u, 2000u, &run) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_machine_run(other, 200u, 2000u, &run) == LIB_STATUS_OK);
    app_mynes_test_core_capture(machine, &continued);
    app_mynes_test_core_capture(other, &replayed);
    lib_test_assert(continued.size == replayed.size);
    lib_test_assert(lib_memory_compare(continued.bytes, replayed.bytes, continued.size) == 0);

    app_mynes_core_machine_destroy(other);
    app_mynes_test_core_fixture(other_rom);
    other_rom[17] = 0xeau;
    lib_test_assert(app_mynes_core_machine_create(&other, other_rom, sizeof(other_rom),
        &(app_mynes_core_machine_options){0}) == LIB_STATUS_OK);
    app_mynes_test_core_reject_unchanged(other, &saved);
    app_mynes_core_machine_destroy(other);
    app_mynes_core_machine_destroy(machine);
    app_mynes_test_core_mapper_restore();
    return 0;
}
