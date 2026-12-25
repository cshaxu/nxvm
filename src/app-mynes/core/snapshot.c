#include "lib/types/memory_interface.h"
#include "core/snapshot_interface.h"

#include "core/machine.h"

enum { APP_MYNES_CORE_SNAPSHOT_VERSION = 3u, APP_MYNES_CORE_SNAPSHOT_PRG_RAM_BYTES = 8192u };

#define APP_MYNES_CORE_SNAPSHOT_STEP(expression) \
    do { if (status == LIB_STATUS_OK) status = (expression); } while (0)

static lib_status app_mynes_core_snapshot_write_u32(app_mynes_core_snapshot_write_callback write,
    void *context, lib_u32 value)
{
    lib_u8 bytes[4] = {(lib_u8)value, (lib_u8)(value >> 8u),
        (lib_u8)(value >> 16u), (lib_u8)(value >> 24u)};
    return write(context, bytes, sizeof(bytes));
}

static lib_status app_mynes_core_snapshot_write_u16(app_mynes_core_snapshot_write_callback write,
    void *context, lib_u16 value)
{
    lib_u8 bytes[2] = {(lib_u8)value, (lib_u8)(value >> 8u)};
    return write(context, bytes, sizeof(bytes));
}


static lib_status app_mynes_core_snapshot_write_u64(app_mynes_core_snapshot_write_callback write,
    void *context, lib_u64 value)
{
    lib_u8 bytes[8]; lib_u32 index;
    for (index = 0u; index < 8u; ++index) bytes[index] = (lib_u8)(value >> (index * 8u));
    return write(context, bytes, sizeof(bytes));
}

static lib_status app_mynes_core_snapshot_read_u32(app_mynes_core_snapshot_read_callback read,
    void *context, lib_u32 *out_value)
{
    lib_u8 bytes[4];
    lib_status status = read(context, bytes, sizeof(bytes));
    if (status != LIB_STATUS_OK) return status;
    *out_value = (lib_u32)bytes[0] | ((lib_u32)bytes[1] << 8u) |
        ((lib_u32)bytes[2] << 16u) | ((lib_u32)bytes[3] << 24u);
    return LIB_STATUS_OK;
}

static lib_status app_mynes_core_snapshot_read_u16(app_mynes_core_snapshot_read_callback read,
    void *context, lib_u16 *out_value)
{
    lib_u8 bytes[2];
    lib_status status = read(context, bytes, sizeof(bytes));
    if (status == LIB_STATUS_OK)
        *out_value = (lib_u16)((lib_u16)bytes[0] | ((lib_u16)bytes[1] << 8u));
    return status;
}

static lib_status app_mynes_core_snapshot_write_u16s(app_mynes_core_snapshot_write_callback write,
    void *context, const lib_u16 *values, lib_u32 count)
{
    lib_status status = LIB_STATUS_OK;
    lib_u32 index;
    for (index = 0u; index < count && status == LIB_STATUS_OK; ++index)
        status = app_mynes_core_snapshot_write_u16(write, context, values[index]);
    return status;
}

static lib_status app_mynes_core_snapshot_read_u16s(app_mynes_core_snapshot_read_callback read,
    void *context, lib_u16 *values, lib_u32 count)
{
    lib_status status = LIB_STATUS_OK;
    lib_u32 index;
    for (index = 0u; index < count && status == LIB_STATUS_OK; ++index)
        status = app_mynes_core_snapshot_read_u16(read, context, &values[index]);
    return status;
}


static lib_status app_mynes_core_snapshot_read_u64(app_mynes_core_snapshot_read_callback read,
    void *context, lib_u64 *out_value)
{
    lib_u8 bytes[8]; lib_u32 index; lib_status status = read(context, bytes, sizeof(bytes));
    if (status != LIB_STATUS_OK) return status;
    *out_value = 0u;
    for (index = 0u; index < 8u; ++index) *out_value |= (lib_u64)bytes[index] << (index * 8u);
    return LIB_STATUS_OK;
}

static lib_status app_mynes_core_snapshot_write_bool(app_mynes_core_snapshot_write_callback write,
    void *context, lib_bool value)
{
    lib_u8 byte = value ? 1u : 0u;
    return write(context, &byte, 1u);
}

static lib_status app_mynes_core_snapshot_read_bool(app_mynes_core_snapshot_read_callback read,
    void *context, lib_bool *out_value)
{
    lib_u8 byte;
    lib_status status = read(context, &byte, 1u);
    if (status != LIB_STATUS_OK)
        return status;
    if (byte > 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = byte != 0u;
    return LIB_STATUS_OK;
}

static lib_status app_mynes_core_snapshot_write_cartridge(const app_mynes_core_cartridge *c,
    app_mynes_core_snapshot_write_callback w, void *x)
{
    lib_status status;
    /* Fixed mapper registers; no pointers, size_t, or padding enter the stream. */
    status = w(x, &c->mirroring, 1u);
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->uxrom_prg_bank, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->cnrom_chr_bank, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc1_control, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc1_chr_bank0, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc1_chr_bank1, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc1_prg_bank, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc1_shift_data, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc1_shift_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc3_bank_select, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, c->mmc3_bank_data, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc3_irq_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc3_irq_counter, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(w(x, &c->mmc3_a12_low_ticks, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->mmc3_irq_reload));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->mmc3_irq_enabled));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->mmc3_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->mmc3_a12_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->mmc3_prg_ram_enabled));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->mmc3_prg_ram_protected));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->battery_backed));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->prg_ram_dirty));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(w, x, c->chr_ram));
    return status;
}

static lib_status app_mynes_core_snapshot_read_cartridge(app_mynes_core_cartridge *c,
    app_mynes_core_snapshot_read_callback r, void *x)
{
    lib_status status;
    status = r(x, &c->mirroring, 1u);
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->uxrom_prg_bank, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->cnrom_chr_bank, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc1_control, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc1_chr_bank0, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc1_chr_bank1, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc1_prg_bank, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc1_shift_data, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc1_shift_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc3_bank_select, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, c->mmc3_bank_data, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc3_irq_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc3_irq_counter, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(r(x, &c->mmc3_a12_low_ticks, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->mmc3_irq_reload));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->mmc3_irq_enabled));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->mmc3_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->mmc3_a12_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->mmc3_prg_ram_enabled));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->mmc3_prg_ram_protected));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->battery_backed));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->prg_ram_dirty));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(r, x, &c->chr_ram));
    if (status == LIB_STATUS_OK && (c->mirroring > 3u ||
        c->mmc1_shift_count > 4u || c->mmc1_shift_data >= (1u << c->mmc1_shift_count) ||
        c->mmc1_control > 31u || c->mmc1_chr_bank0 > 31u ||
        c->mmc1_chr_bank1 > 31u || c->mmc1_prg_bank > 31u ||
        (c->mapper == 3u && c->cnrom_chr_bank >= c->chr_bytes / 8192u)))
        status = LIB_STATUS_INVALID_ARGUMENT;
    return status;
}

static lib_status app_mynes_core_snapshot_write_apu(const app_mynes_core_apu *apu,
    app_mynes_core_snapshot_write_callback write, void *context)
{
    lib_status status = LIB_STATUS_OK;
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, apu->registers, sizeof(apu->registers)));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16s(write, context, apu->pulse_timer, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16s(write, context, apu->pulse_counter, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->triangle_timer));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->triangle_counter));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->noise_counter));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->noise_shift));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->dmc_counter));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->dmc_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, apu->dmc_bytes_remaining));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16s(write, context, apu->length, 4u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, apu->pulse_phase, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->triangle_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, apu->envelope_decay, 3u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, apu->envelope_divider, 3u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, apu->sweep_divider, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->triangle_linear, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->dmc_shift, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->dmc_sample, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->dmc_bits, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->frame_mode, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->enabled, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &apu->dmc_output, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u32(write, context, apu->frame_cycles));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u32(write, context, apu->sample_phase));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->frame_irq));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->dmc_irq));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->dmc_dma_requested));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->envelope_start[0]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->envelope_start[1]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->envelope_start[2]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->sweep_reload[0]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->sweep_reload[1]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->triangle_reload));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->dmc_sample_empty));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, apu->pulse_even_cycle));
    return status;
}

static lib_status app_mynes_core_snapshot_read_apu(app_mynes_core_apu *apu,
    app_mynes_core_snapshot_read_callback read, void *context)
{
    lib_status status = LIB_STATUS_OK;
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, apu->registers, sizeof(apu->registers)));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16s(read, context, apu->pulse_timer, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16s(read, context, apu->pulse_counter, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->triangle_timer));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->triangle_counter));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->noise_counter));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->noise_shift));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->dmc_counter));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->dmc_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &apu->dmc_bytes_remaining));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16s(read, context, apu->length, 4u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, apu->pulse_phase, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->triangle_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, apu->envelope_decay, 3u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, apu->envelope_divider, 3u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, apu->sweep_divider, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->triangle_linear, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->dmc_shift, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->dmc_sample, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->dmc_bits, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->frame_mode, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->enabled, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &apu->dmc_output, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u32(read, context, &apu->frame_cycles));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u32(read, context, &apu->sample_phase));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->frame_irq));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->dmc_irq));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->dmc_dma_requested));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->envelope_start[0]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->envelope_start[1]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->envelope_start[2]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->sweep_reload[0]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->sweep_reload[1]));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->triangle_reload));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->dmc_sample_empty));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &apu->pulse_even_cycle));
    if (status == LIB_STATUS_OK && (apu->pulse_phase[0] > 7u ||
        apu->pulse_phase[1] > 7u || apu->triangle_phase > 31u ||
        apu->triangle_linear > 127u || apu->dmc_bits > 8u ||
        apu->dmc_output > 127u || apu->frame_mode > 1u ||
        apu->frame_cycles >= (apu->frame_mode ? 37281u : 29829u) ||
        apu->sample_phase >= 236250000u))
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK) {
        lib_memory_set(apu->samples, 0, sizeof(apu->samples));
        apu->sample_read = 0u;
        apu->sample_write = 0u;
        apu->sample_count = 0u;
        apu->dropped_samples = 0u;
    }
    return status;
}

static lib_status app_mynes_core_snapshot_write_ppu(const app_mynes_core_ppu *ppu,
    app_mynes_core_snapshot_write_callback write, void *context)
{
    lib_status status = LIB_STATUS_OK;
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->ciram, sizeof(ppu->ciram)));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->palette, sizeof(ppu->palette)));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->control, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->mask, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->status, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->io_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->read_buffer, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->oam, sizeof(ppu->oam)));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->oam_address, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->selected_sprites, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->selected_sprite_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->secondary_oam, 32u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->secondary_oam_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->sprite_pattern_low, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->sprite_pattern_high, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->next_sprites, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->next_sprite_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->sprite_evaluation_index, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->sprite_evaluation_byte, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->next_secondary_oam, 32u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->next_secondary_oam_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->address));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->temporary_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->background_tile, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->background_attribute, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->background_pattern_low, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->background_pattern_high, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->background_prefetch_pattern_low, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->background_prefetch_pattern_high, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, ppu->background_prefetch_attribute, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->background_pattern_shift_low));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->background_pattern_shift_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->background_attribute_shift_low));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->background_attribute_shift_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, ppu->address_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &ppu->fine_x, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->dot));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, ppu->scanline));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, ppu->odd_frame));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16s(write, context, ppu->completed,
        APP_MYNES_CORE_PPU_WIDTH * APP_MYNES_CORE_PPU_HEIGHT));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16s(write, context, ppu->pixel_delay, 4u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, ppu->frame_ready));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u32(write, context, ppu->frame_revision));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, ppu->nmi_line));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, ppu->suppress_vblank));
    return status;
}

static lib_status app_mynes_core_snapshot_read_ppu(app_mynes_core_ppu *ppu,
    app_mynes_core_snapshot_read_callback read, void *context)
{
    lib_status status = LIB_STATUS_OK;
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->ciram, sizeof(ppu->ciram)));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->palette, sizeof(ppu->palette)));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->control, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->mask, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->status, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->io_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->read_buffer, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->oam, sizeof(ppu->oam)));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->oam_address, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->selected_sprites, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->selected_sprite_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->secondary_oam, 32u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->secondary_oam_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->sprite_pattern_low, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->sprite_pattern_high, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->next_sprites, 8u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->next_sprite_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->sprite_evaluation_index, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->sprite_evaluation_byte, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->next_secondary_oam, 32u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->next_secondary_oam_count, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->address));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->temporary_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->background_tile, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->background_attribute, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->background_pattern_low, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->background_pattern_high, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->background_prefetch_pattern_low, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->background_prefetch_pattern_high, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, ppu->background_prefetch_attribute, 2u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->background_pattern_shift_low));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->background_pattern_shift_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->background_attribute_shift_low));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->background_attribute_shift_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &ppu->address_high));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &ppu->fine_x, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->dot));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &ppu->scanline));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &ppu->odd_frame));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16s(read, context, ppu->completed,
        APP_MYNES_CORE_PPU_WIDTH * APP_MYNES_CORE_PPU_HEIGHT));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16s(read, context, ppu->pixel_delay, 4u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &ppu->frame_ready));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u32(read, context, &ppu->frame_revision));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &ppu->nmi_line));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &ppu->suppress_vblank));
    if (status == LIB_STATUS_OK && (ppu->dot > 340u || ppu->scanline > 261u ||
        ppu->selected_sprite_count > 8u || ppu->next_sprite_count > 8u ||
        ppu->secondary_oam_count > 8u || ppu->next_secondary_oam_count > 8u ||
        ppu->selected_sprite_count != ppu->secondary_oam_count ||
        ppu->next_sprite_count != ppu->next_secondary_oam_count ||
        ppu->sprite_evaluation_byte > 3u ||
        ppu->fine_x > 7u))
        status = LIB_STATUS_INVALID_ARGUMENT;
    return status;
}

static lib_status app_mynes_core_snapshot_write_machine(const app_mynes_core_machine *machine,
    app_mynes_core_snapshot_write_callback write, void *context)
{
    lib_status status = LIB_STATUS_OK;
    lib_u32 index;
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_apu(&machine->apu, write, context));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_ppu(&machine->ppu, write, context));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->controller.live, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->controller.held, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->controller.transient, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->controller.captured, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->controller.index, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->controller.strobe));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, machine->ram, sizeof(machine->ram)));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->a, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->x, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->y, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->s, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->p, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->data_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->initial_ram_byte, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->external_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->cartridge_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->apu_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->external_nmi_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->ppu_nmi_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->irq_poll_i));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->nmi_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->nmi_pending));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->nmi_defer_once));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->interrupt_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->dma_page, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->dma_pending));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->dma_active));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->dma_alignment_pending));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->dma_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->dma_index));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->dma_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->dmc_dma_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->dmc_dma_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->dmc_dma_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->dmc_dma_active));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u64(write, context, machine->cycles));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u64(write, context, machine->slots));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u64(write, context, machine->instructions));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trap.a, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trap.x, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trap.y, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trap.s, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trap.p, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->trap.pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u64(write, context, machine->trap.cycles));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u64(write, context, machine->trap.instructions));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->trap.cartridge_present));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->trap.trap_valid));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u32(write, context, (lib_u32)machine->trap.trap_reason));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->trap.trap_pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->trap.trap_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trap.trap_opcode, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u32(write, context, machine->trace_count));
    for (index = 0u; index < APP_MYNES_CORE_MACHINE_TRACE_CAPACITY && status == LIB_STATUS_OK; ++index) {
        APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->trace[index].address));
        APP_MYNES_CORE_SNAPSHOT_STEP(write(context, &machine->trace[index].value, 1u));
        APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u32(write, context, (lib_u32)machine->trace[index].kind));
    }
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16s(write, context, machine->breakpoints, 16u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->breakpoint_count));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_u16(write, context, machine->breakpoint_bypass_pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_write_bool(write, context, machine->breakpoint_bypass_valid));
    return status;
}

static lib_status app_mynes_core_snapshot_read_machine(app_mynes_core_machine *machine,
    app_mynes_core_snapshot_read_callback read, void *context)
{
    lib_status status = LIB_STATUS_OK;
    lib_u32 index, kind, reason;
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_apu(&machine->apu, read, context));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_ppu(&machine->ppu, read, context));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->controller.live, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->controller.held, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->controller.transient, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->controller.captured, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->controller.index, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->controller.strobe));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, machine->ram, sizeof(machine->ram)));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->a, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->x, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->y, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->s, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->p, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->data_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->initial_ram_byte, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->external_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->cartridge_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->apu_irq_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->external_nmi_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->ppu_nmi_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->irq_poll_i));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->nmi_asserted));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->nmi_pending));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->nmi_defer_once));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->interrupt_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->dma_page, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->dma_pending));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->dma_active));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->dma_alignment_pending));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->dma_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->dma_index));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->dma_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->dmc_dma_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->dmc_dma_phase, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->dmc_dma_latch, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->dmc_dma_active));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u64(read, context, &machine->cycles));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u64(read, context, &machine->slots));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u64(read, context, &machine->instructions));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trap.a, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trap.x, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trap.y, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trap.s, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trap.p, 1u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->trap.pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u64(read, context, &machine->trap.cycles));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u64(read, context, &machine->trap.instructions));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->trap.cartridge_present));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->trap.trap_valid));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u32(read, context, &reason));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->trap.trap_pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->trap.trap_address));
    APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trap.trap_opcode, 1u));
    if (status == LIB_STATUS_OK && reason > (lib_u32)APP_MYNES_CORE_MACHINE_STOP_BUS_FAILURE)
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK)
        machine->trap.trap_reason = (app_mynes_core_machine_stop_reason)reason;
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u32(read, context, &machine->trace_count));
    for (index = 0u; index < APP_MYNES_CORE_MACHINE_TRACE_CAPACITY && status == LIB_STATUS_OK; ++index) {
        APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->trace[index].address));
        APP_MYNES_CORE_SNAPSHOT_STEP(read(context, &machine->trace[index].value, 1u));
        APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u32(read, context, &kind));
        if (status == LIB_STATUS_OK && kind > (lib_u32)APP_MYNES_CORE_BUS_TRANSFER_WRITE)
            status = LIB_STATUS_INVALID_ARGUMENT;
        if (status == LIB_STATUS_OK)
            machine->trace[index].kind = (app_mynes_core_bus_transfer_kind)kind;
    }
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16s(read, context, machine->breakpoints, 16u));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->breakpoint_count));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_u16(read, context, &machine->breakpoint_bypass_pc));
    APP_MYNES_CORE_SNAPSHOT_STEP(app_mynes_core_snapshot_read_bool(read, context, &machine->breakpoint_bypass_valid));
    if (status == LIB_STATUS_OK && (machine->controller.index > 8u ||
        machine->trace_count > APP_MYNES_CORE_MACHINE_TRACE_CAPACITY || machine->breakpoint_count > 16u ||
        machine->interrupt_phase > 2u || machine->dma_phase > 3u ||
        machine->dma_index > 256u || (machine->dma_active && machine->dma_index >= 256u) ||
        machine->dmc_dma_phase > 4u ||
        (machine->dmc_dma_active && machine->dmc_dma_phase >= 4u)))
        status = LIB_STATUS_INVALID_ARGUMENT;
    return status;
}

lib_status app_mynes_core_snapshot_write(const app_mynes_core_machine *machine,
    app_mynes_core_snapshot_write_callback write, void *context)
{
    static const lib_u8 magic[4] = {'M','N','S','1'};
    const app_mynes_core_cartridge *cartridge;
    lib_status status;
    if (machine == LIB_NULL || machine->cartridge == LIB_NULL || write == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    cartridge = machine->cartridge;
    status = write(context, magic, sizeof(magic));
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_u32(write, context, APP_MYNES_CORE_SNAPSHOT_VERSION);
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_u64(write, context, cartridge->content_identity);
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_u32(write, context, cartridge->mapper);
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_u32(write, context,
        cartridge->prg_ram != LIB_NULL ? APP_MYNES_CORE_SNAPSHOT_PRG_RAM_BYTES : 0u);
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_u32(write, context, (lib_u32)cartridge->chr_ram ? (lib_u32)cartridge->chr_bytes : 0u);
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_machine(machine, write, context);
    if (status == LIB_STATUS_OK) status = app_mynes_core_snapshot_write_cartridge(cartridge, write, context);
    if (status == LIB_STATUS_OK && cartridge->prg_ram != LIB_NULL)
        status = write(context, cartridge->prg_ram, APP_MYNES_CORE_SNAPSHOT_PRG_RAM_BYTES);
    if (status == LIB_STATUS_OK && cartridge->chr_ram)
        status = write(context, cartridge->chr, cartridge->chr_bytes);
    return status;
}

lib_status app_mynes_core_snapshot_read(app_mynes_core_machine *machine,
    app_mynes_core_snapshot_read_callback read, void *context)
{
    lib_u8 magic[4], *staged_prg = LIB_NULL, *staged_chr = LIB_NULL;
    lib_u32 version, mapper, prg_ram_bytes, chr_ram_bytes;
    lib_u64 identity; app_mynes_core_machine candidate; app_mynes_core_cartridge cartridge; lib_status status;
    if (machine == LIB_NULL || machine->cartridge == LIB_NULL || read == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = read(context, magic, sizeof(magic));
    if (status != LIB_STATUS_OK ||
        lib_memory_compare(magic, "MNS1", sizeof(magic)) != 0)
        return status == LIB_STATUS_OK ? LIB_STATUS_INVALID_ARGUMENT : status;
    if ((status = app_mynes_core_snapshot_read_u32(read, context, &version)) != LIB_STATUS_OK || version != APP_MYNES_CORE_SNAPSHOT_VERSION ||
        (status = app_mynes_core_snapshot_read_u64(read, context, &identity)) != LIB_STATUS_OK ||
        identity != machine->cartridge->content_identity ||
        (status = app_mynes_core_snapshot_read_u32(read, context, &mapper)) != LIB_STATUS_OK || mapper != machine->cartridge->mapper ||
        (status = app_mynes_core_snapshot_read_u32(read, context, &prg_ram_bytes)) != LIB_STATUS_OK ||
        prg_ram_bytes != (machine->cartridge->prg_ram == LIB_NULL ? 0u : APP_MYNES_CORE_SNAPSHOT_PRG_RAM_BYTES) ||
        (status = app_mynes_core_snapshot_read_u32(read, context, &chr_ram_bytes)) != LIB_STATUS_OK ||
        chr_ram_bytes != (machine->cartridge->chr_ram ? (lib_u32)machine->cartridge->chr_bytes : 0u))
        return status == LIB_STATUS_OK ? LIB_STATUS_INVALID_ARGUMENT : status;
    candidate = *machine; cartridge = *machine->cartridge;
    if ((status = app_mynes_core_snapshot_read_machine(&candidate, read, context)) != LIB_STATUS_OK ||
        (status = app_mynes_core_snapshot_read_cartridge(&cartridge, read, context)) != LIB_STATUS_OK)
        return status == LIB_STATUS_OK ? LIB_STATUS_INVALID_ARGUMENT : status;
    if (cartridge.chr_ram != machine->cartridge->chr_ram ||
        cartridge.battery_backed != machine->cartridge->battery_backed)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (prg_ram_bytes != 0u) {
        staged_prg = lib_allocate(prg_ram_bytes);
        if (staged_prg == LIB_NULL) return LIB_STATUS_NO_MEMORY;
        status = read(context, staged_prg, prg_ram_bytes);
    }
    if (status == LIB_STATUS_OK && chr_ram_bytes != 0u) {
        staged_chr = lib_allocate(chr_ram_bytes);
        if (staged_chr == LIB_NULL) status = LIB_STATUS_NO_MEMORY;
        else status = read(context, staged_chr, chr_ram_bytes);
    }
    if (status != LIB_STATUS_OK) {
        lib_release(staged_prg); lib_release(staged_chr);
        return status;
    }
    app_mynes_core_cartridge_rebuild_mapping(&cartridge);
    candidate.cartridge = machine->cartridge;
    *machine = candidate;
    {
        lib_u8 *prg = machine->cartridge->prg;
        lib_u8 *chr = machine->cartridge->chr;
        lib_u8 *prg_ram = machine->cartridge->prg_ram;
        lib_size prg_bytes = machine->cartridge->prg_bytes;
        lib_size chr_bytes = machine->cartridge->chr_bytes;
        *machine->cartridge = cartridge;
        machine->cartridge->prg = prg; machine->cartridge->chr = chr;
        machine->cartridge->prg_ram = prg_ram;
        machine->cartridge->prg_bytes = prg_bytes;
        machine->cartridge->chr_bytes = chr_bytes;
    }
    if (staged_prg != LIB_NULL)
        lib_memory_copy(machine->cartridge->prg_ram, staged_prg, prg_ram_bytes);
    if (staged_chr != LIB_NULL)
        lib_memory_copy(machine->cartridge->chr, staged_chr, chr_ram_bytes);
    lib_release(staged_prg); lib_release(staged_chr);
    return LIB_STATUS_OK;
}
