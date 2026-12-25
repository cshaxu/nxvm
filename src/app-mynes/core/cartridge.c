#include "lib/types/memory_interface.h"
#include "core/cartridge.h"

#define APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES 16u
#define APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES 16384u
#define APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES 8192u
#define APP_MYNES_CORE_CARTRIDGE_CHR_PAGE_BYTES 4096u
#define APP_MYNES_CORE_CARTRIDGE_LEGACY_SUFFIX_BYTES 128u

enum {
    APP_MYNES_CORE_CARTRIDGE_MAPPER_NROM = 0u,
    APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC1 = 1u,
    APP_MYNES_CORE_CARTRIDGE_MAPPER_UXROM = 2u,
    APP_MYNES_CORE_CARTRIDGE_MAPPER_CNROM = 3u,
    APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3 = 4u,
    APP_MYNES_CORE_CARTRIDGE_MIRROR_SINGLE_LOW = 0u,
    APP_MYNES_CORE_CARTRIDGE_MIRROR_SINGLE_HIGH = 1u,
    APP_MYNES_CORE_CARTRIDGE_MIRROR_VERTICAL = 2u,
    APP_MYNES_CORE_CARTRIDGE_MIRROR_HORIZONTAL = 3u
};

typedef enum app_mynes_core_cartridge_profile {
    APP_MYNES_CORE_CARTRIDGE_PROFILE_NROM,
    APP_MYNES_CORE_CARTRIDGE_PROFILE_MMC1,
    APP_MYNES_CORE_CARTRIDGE_PROFILE_UXROM,
    APP_MYNES_CORE_CARTRIDGE_PROFILE_CNROM,
    APP_MYNES_CORE_CARTRIDGE_PROFILE_MMC3
} app_mynes_core_cartridge_profile;

typedef struct app_mynes_core_cartridge_descriptor {
    lib_size prg_bytes;
    lib_size chr_bytes;
    lib_u8 mapper;
    lib_u8 mirroring;
    app_mynes_core_cartridge_profile profile;
    lib_bool chr_ram;
    lib_bool battery_backed;
} app_mynes_core_cartridge_descriptor;

static lib_bool app_mynes_core_cartridge_profile_select(const lib_u8 *bytes,
    lib_u8 mapper, app_mynes_core_cartridge_descriptor *out_descriptor)
{
    app_mynes_core_cartridge_profile profile;

    if (out_descriptor == LIB_NULL) return LIB_FALSE;
    if (mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_NROM) {
        if ((bytes[4] != 1u && bytes[4] != 2u) || bytes[5] > 1u) return LIB_FALSE;
        profile = APP_MYNES_CORE_CARTRIDGE_PROFILE_NROM;
    } else if (mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC1) {
        if (bytes[4] != 2u || bytes[5] != 4u) return LIB_FALSE;
        profile = APP_MYNES_CORE_CARTRIDGE_PROFILE_MMC1;
    } else if (mapper == 2u) {
        if (bytes[4] != 8u || bytes[5] != 0u) return LIB_FALSE;
        profile = APP_MYNES_CORE_CARTRIDGE_PROFILE_UXROM;
    } else if (mapper == 3u) {
        if (bytes[4] != 2u || bytes[5] == 0u || bytes[5] > 4u) return LIB_FALSE;
        profile = APP_MYNES_CORE_CARTRIDGE_PROFILE_CNROM;
    } else if (mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3) {
        if (bytes[4] < 2u || bytes[4] > 32u || bytes[5] > 32u) return LIB_FALSE;
        profile = APP_MYNES_CORE_CARTRIDGE_PROFILE_MMC3;
    } else return LIB_FALSE;
    out_descriptor->prg_bytes = (lib_size)bytes[4] * APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES;
    out_descriptor->chr_bytes = (lib_size)bytes[5] * APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES;
    out_descriptor->mapper = mapper;
    out_descriptor->mirroring = (bytes[6] & 1u) != 0u ?
        APP_MYNES_CORE_CARTRIDGE_MIRROR_VERTICAL : APP_MYNES_CORE_CARTRIDGE_MIRROR_HORIZONTAL;
    out_descriptor->profile = profile;
    out_descriptor->chr_ram = bytes[5] == 0u;
    return LIB_TRUE;
}

static lib_bool app_mynes_core_cartridge_descriptor_create(const lib_u8 *bytes,
    lib_size byte_count, app_mynes_core_cartridge_descriptor *out_descriptor)
{
    lib_u8 mapper;
    lib_size payload;
    lib_size index;

    if (bytes == LIB_NULL || out_descriptor == LIB_NULL ||
        byte_count < APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES) return LIB_FALSE;
    if (bytes[0] != 0x4eu || bytes[1] != 0x45u ||
        bytes[2] != 0x53u || bytes[3] != 0x1au) return LIB_FALSE;
    if ((bytes[7] & 0x0cu) == 0x08u || (bytes[6] & 0x0cu) != 0u ||
        (bytes[7] & 0x0fu) != 0u) return LIB_FALSE;
    for (index = 9u; index < APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES; ++index)
        if (bytes[index] != 0u) return LIB_FALSE;
    mapper = (lib_u8)((bytes[6] >> 4u) | (bytes[7] & 0xf0u));
    if (bytes[8] != 0u && (mapper != APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3 ||
        bytes[8] != 1u)) return LIB_FALSE;
    if (!app_mynes_core_cartridge_profile_select(bytes, mapper, out_descriptor)) return LIB_FALSE;
    if ((bytes[6] & 2u) != 0u && (mapper != APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3 ||
        bytes[8] != 1u)) return LIB_FALSE;
    out_descriptor->battery_backed = (bytes[6] & 2u) != 0u;
    if (out_descriptor->prg_bytes > LIB_SIZE_MAX - APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES ||
        out_descriptor->chr_bytes > LIB_SIZE_MAX - APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES -
            out_descriptor->prg_bytes) return LIB_FALSE;
    payload = APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES + out_descriptor->prg_bytes +
        out_descriptor->chr_bytes;
    return payload == byte_count;
}

static lib_u64 app_mynes_core_cartridge_content_identity(const lib_u8 *bytes,
    lib_size byte_count)
{
    lib_u64 value = 1469598103934665603ull;
    lib_size index;

    for (index = 0u; index < byte_count; ++index)
        value = (value ^ bytes[index]) * 1099511628211ull;
    return value;
}

lib_size app_mynes_core_cartridge_maximum_image_bytes(void)
{
    return APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES + 32u * APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES +
        32u * APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES + APP_MYNES_CORE_CARTRIDGE_LEGACY_SUFFIX_BYTES;
}

lib_bool app_mynes_core_cartridge_normalize_ines_size(const lib_u8 *bytes,
    lib_size *in_out_byte_count)
{
    lib_size payload;

    if (bytes == LIB_NULL || in_out_byte_count == LIB_NULL ||
        *in_out_byte_count < APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES ||
        bytes[0] != 'N' || bytes[1] != 'E' || bytes[2] != 'S' || bytes[3] != 0x1au)
        return LIB_FALSE;
    payload = APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES + (lib_size)bytes[4] *
        APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES + (lib_size)bytes[5] * APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES;
    if (*in_out_byte_count == payload) return LIB_TRUE;
    if (*in_out_byte_count != payload + APP_MYNES_CORE_CARTRIDGE_LEGACY_SUFFIX_BYTES - 1u &&
        *in_out_byte_count != payload + APP_MYNES_CORE_CARTRIDGE_LEGACY_SUFFIX_BYTES) return LIB_FALSE;
    *in_out_byte_count = payload;
    return LIB_TRUE;
}

void app_mynes_core_cartridge_rebuild_mapping(app_mynes_core_cartridge *cartridge)
{
    lib_u32 banks;
    lib_u32 selected;
    lib_u32 pages;

    if (cartridge->mapper != APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3) return;
    banks = (lib_u32)(cartridge->prg_bytes / 8192u);
    selected = (cartridge->mmc3_bank_data[6u] % banks) * 8192u;
    cartridge->mmc3_prg_offsets[0] = (cartridge->mmc3_bank_select & 0x40u) != 0u ?
        (banks - 2u) * 8192u : selected;
    cartridge->mmc3_prg_offsets[1] = (cartridge->mmc3_bank_data[7u] % banks) * 8192u;
    cartridge->mmc3_prg_offsets[2] = (cartridge->mmc3_bank_select & 0x40u) != 0u ?
        selected : (banks - 2u) * 8192u;
    cartridge->mmc3_prg_offsets[3] = (banks - 1u) * 8192u;
    pages = (lib_u32)(cartridge->chr_bytes / 1024u);
    for (lib_u8 slot = 0u; slot < 8u; ++slot) {
        lib_u8 mapped = (cartridge->mmc3_bank_select & 0x80u) != 0u ? slot ^ 4u : slot;
        lib_u8 index = mapped < 4u ? mapped >> 1u : mapped - 2u;
        lib_u8 bank = cartridge->mmc3_bank_data[index];
        if (index < 2u) bank = (lib_u8)((bank & 0xfeu) + (slot & 1u));
        cartridge->mmc3_chr_offsets[slot] = (bank % pages) * 1024u;
    }
}

lib_status app_mynes_core_cartridge_create(app_mynes_core_cartridge **out_cartridge,
    const lib_u8 *bytes, lib_size byte_count)
{
    app_mynes_core_cartridge *cartridge;
    app_mynes_core_cartridge_descriptor descriptor;

    if (out_cartridge == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_cartridge = LIB_NULL;
    if (!app_mynes_core_cartridge_descriptor_create(bytes, byte_count, &descriptor))
        return LIB_STATUS_INVALID_ARGUMENT;
    cartridge = lib_allocate_zero(1u, sizeof(*cartridge));
    if (cartridge == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    cartridge->prg = lib_allocate(descriptor.prg_bytes);
    cartridge->chr = descriptor.chr_ram ?
        lib_allocate_zero(1u, APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES) :
        lib_allocate(descriptor.chr_bytes);
    cartridge->prg_ram = descriptor.profile == APP_MYNES_CORE_CARTRIDGE_PROFILE_MMC3 ?
        lib_allocate_zero(1u, 8192u) : LIB_NULL;
    if (cartridge->prg == LIB_NULL || cartridge->chr == LIB_NULL ||
        (descriptor.profile == APP_MYNES_CORE_CARTRIDGE_PROFILE_MMC3 && cartridge->prg_ram == LIB_NULL)) {
        app_mynes_core_cartridge_destroy(cartridge);
        return LIB_STATUS_NO_MEMORY;
    }
    lib_memory_copy(cartridge->prg, bytes + APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES,
        descriptor.prg_bytes);
    if (!descriptor.chr_ram) lib_memory_copy(cartridge->chr,
        bytes + APP_MYNES_CORE_CARTRIDGE_HEADER_BYTES + descriptor.prg_bytes,
        descriptor.chr_bytes);
    cartridge->prg_bytes = descriptor.prg_bytes;
    cartridge->chr_bytes = descriptor.chr_ram ? APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES :
        descriptor.chr_bytes;
    cartridge->chr_ram = descriptor.chr_ram;
    cartridge->battery_backed = descriptor.battery_backed;
    cartridge->mapper = descriptor.mapper;
    cartridge->mirroring = descriptor.mirroring;
    cartridge->content_identity = app_mynes_core_cartridge_content_identity(bytes, byte_count);
    cartridge->mmc1_control = 0x0cu;
    app_mynes_core_cartridge_rebuild_mapping(cartridge);
    *out_cartridge = cartridge;
    return LIB_STATUS_OK;
}

void app_mynes_core_cartridge_destroy(app_mynes_core_cartridge *cartridge)
{
    if (cartridge == LIB_NULL) return;
    lib_release(cartridge->prg);
    lib_release(cartridge->chr);
    lib_release(cartridge->prg_ram);
    lib_release(cartridge);
}

lib_u8 app_mynes_core_cartridge_cpu_read(const app_mynes_core_cartridge *cartridge, lib_u16 address)
{
    lib_size offset;
    lib_size bank;

    if (cartridge == LIB_NULL) return 0u;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3 &&
        address >= 0x6000u && address < 0x8000u)
        return cartridge->mmc3_prg_ram_enabled ? cartridge->prg_ram[address & 0x1fffu] : 0u;
    if (address < 0x8000u) return 0u;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_NROM) {
        offset = (lib_size)(address - 0x8000u);
        if (cartridge->prg_bytes == APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES)
            offset %= APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES;
        return cartridge->prg[offset];
    }
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_UXROM) {
        bank = address < 0xc000u ?
            (lib_size)(cartridge->uxrom_prg_bank & 7u) : 7u;
        return cartridge->prg[bank * APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES +
            (address & 0x3fffu)];
    }
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_CNROM)
        return cartridge->prg[address - 0x8000u];
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3)
        return cartridge->prg[cartridge->mmc3_prg_offsets[(address >> 13u) & 3u] +
            (address & 0x1fffu)];
    /* The admitted MMC1 board has two PRG banks and eight CHR pages. */
    if ((cartridge->mmc1_control & 0x0cu) <= 4u) {
        offset = address - 0x8000u;
    } else if ((cartridge->mmc1_control & 0x0cu) == 8u) {
        bank = address < 0xc000u ? 0u :
            (lib_size)(cartridge->mmc1_prg_bank & 1u);
        offset = bank * APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES + (address & 0x3fffu);
    } else {
        bank = address < 0xc000u ?
            (lib_size)(cartridge->mmc1_prg_bank & 1u) : 1u;
        offset = bank * APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES + (address & 0x3fffu);
    }
    return cartridge->prg[offset];
}

lib_bool app_mynes_core_cartridge_cpu_write(app_mynes_core_cartridge *cartridge, lib_u16 address,
    lib_u8 value)
{
    lib_u8 *target;

    if (cartridge == LIB_NULL) return LIB_FALSE;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3 &&
        address >= 0x6000u && address < 0x8000u) {
        if (cartridge->mmc3_prg_ram_enabled && !cartridge->mmc3_prg_ram_protected) {
            cartridge->prg_ram[address & 0x1fffu] = value;
            if (cartridge->battery_backed) cartridge->prg_ram_dirty = LIB_TRUE;
        }
        return LIB_TRUE;
    }
    if (address < 0x8000u) return LIB_FALSE;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_NROM) return LIB_TRUE;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_UXROM) {
        lib_u8 rom_value = app_mynes_core_cartridge_cpu_read(cartridge, address);
        lib_size banks = cartridge->prg_bytes / APP_MYNES_CORE_CARTRIDGE_PRG_BANK_BYTES;

        cartridge->uxrom_prg_bank = (lib_u8)((value & rom_value) % banks);
        return LIB_TRUE;
    }
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_CNROM) {
        lib_u8 rom_value = app_mynes_core_cartridge_cpu_read(cartridge, address);
        lib_size banks = cartridge->chr_bytes / APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES;

        cartridge->cnrom_chr_bank = (lib_u8)((value & rom_value) % banks);
        return LIB_TRUE;
    }
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3) {
        if (address < 0xa000u) {
            if ((address & 1u) == 0u) cartridge->mmc3_bank_select = value;
            else cartridge->mmc3_bank_data[cartridge->mmc3_bank_select & 7u] = value;
            app_mynes_core_cartridge_rebuild_mapping(cartridge);
        } else if (address < 0xc000u) {
            if ((address & 1u) == 0u)
                cartridge->mirroring = (value & 1u) != 0u ?
                    APP_MYNES_CORE_CARTRIDGE_MIRROR_HORIZONTAL : APP_MYNES_CORE_CARTRIDGE_MIRROR_VERTICAL;
            else {
                cartridge->mmc3_prg_ram_enabled = (value & 0x80u) != 0u;
                cartridge->mmc3_prg_ram_protected = (value & 0x40u) != 0u;
            }
        } else if (address < 0xe000u) {
            if ((address & 1u) == 0u) cartridge->mmc3_irq_latch = value;
            else {
                cartridge->mmc3_irq_counter = 0u;
                cartridge->mmc3_irq_reload = LIB_TRUE;
            }
        } else if ((address & 1u) == 0u) {
            cartridge->mmc3_irq_enabled = LIB_FALSE;
            cartridge->mmc3_irq_asserted = LIB_FALSE;
        } else cartridge->mmc3_irq_enabled = LIB_TRUE;
        return LIB_TRUE;
    }
    if ((value & 0x80u) != 0u) {
        cartridge->mmc1_shift_data = 0u;
        cartridge->mmc1_shift_count = 0u;
        cartridge->mmc1_control |= 0x0cu;
        return LIB_TRUE;
    }
    cartridge->mmc1_shift_data |= (lib_u8)((value & 1u) << cartridge->mmc1_shift_count);
    ++cartridge->mmc1_shift_count;
    if (cartridge->mmc1_shift_count != 5u) return LIB_TRUE;
    if (address < 0xa000u) target = &cartridge->mmc1_control;
    else if (address < 0xc000u) target = &cartridge->mmc1_chr_bank0;
    else if (address < 0xe000u) target = &cartridge->mmc1_chr_bank1;
    else target = &cartridge->mmc1_prg_bank;
    *target = cartridge->mmc1_shift_data;
    cartridge->mmc1_shift_data = 0u;
    cartridge->mmc1_shift_count = 0u;
    if (target == &cartridge->mmc1_control)
        cartridge->mirroring = cartridge->mmc1_control & 3u;
    return LIB_TRUE;
}

static lib_size app_mynes_core_cartridge_mmc3_chr_offset(const app_mynes_core_cartridge *cartridge,
    lib_u16 address)
{
    return cartridge->mmc3_chr_offsets[address >> 10u] + (address & 0x03ffu);
}

lib_u8 app_mynes_core_cartridge_ppu_read(const app_mynes_core_cartridge *cartridge, lib_u16 address)
{
    lib_size page;
    if (cartridge == LIB_NULL || address >= 0x2000u) return 0u;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_NROM ||
        cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_UXROM) return cartridge->chr[address];
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_CNROM) {
        return cartridge->chr[(lib_size)cartridge->cnrom_chr_bank *
            APP_MYNES_CORE_CARTRIDGE_CHR_BANK_BYTES + address];
    }
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3)
        return cartridge->chr[app_mynes_core_cartridge_mmc3_chr_offset(cartridge, address)];
    if ((cartridge->mmc1_control & 0x10u) == 0u)
        page = (lib_size)(cartridge->mmc1_chr_bank0 & 6u) +
            (address >= 0x1000u ? 1u : 0u);
    else page = (lib_size)(address < 0x1000u ? cartridge->mmc1_chr_bank0 :
        cartridge->mmc1_chr_bank1) & 7u;
    return cartridge->chr[page * APP_MYNES_CORE_CARTRIDGE_CHR_PAGE_BYTES + (address & 0x0fffu)];
}

lib_bool app_mynes_core_cartridge_ppu_write(app_mynes_core_cartridge *cartridge, lib_u16 address,
    lib_u8 value)
{
    if (cartridge == LIB_NULL || address >= 0x2000u || !cartridge->chr_ram)
        return LIB_FALSE;
    if (cartridge->mapper == APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3)
        cartridge->chr[app_mynes_core_cartridge_mmc3_chr_offset(cartridge, address)] = value;
    else cartridge->chr[address] = value;
    return LIB_TRUE;
}

lib_u16 app_mynes_core_cartridge_ciram_address(const app_mynes_core_cartridge *cartridge,
    lib_u16 address)
{
    lib_u16 table = (lib_u16)((address - 0x2000u) >> 10u);
    lib_u16 offset = (lib_u16)(address & 0x03ffu);
    lib_u8 mirroring = cartridge == LIB_NULL ? APP_MYNES_CORE_CARTRIDGE_MIRROR_HORIZONTAL :
        cartridge->mirroring;

    if (mirroring == APP_MYNES_CORE_CARTRIDGE_MIRROR_SINGLE_LOW) table = 0u;
    else if (mirroring == APP_MYNES_CORE_CARTRIDGE_MIRROR_SINGLE_HIGH) table = 1u;
    else if (mirroring == APP_MYNES_CORE_CARTRIDGE_MIRROR_VERTICAL) table &= 1u;
    else table >>= 1u;
    return (lib_u16)(table * 1024u + offset);
}

void app_mynes_core_cartridge_ppu_a12_tick(app_mynes_core_cartridge *cartridge, lib_bool high)
{
    if (cartridge == LIB_NULL || cartridge->mapper != APP_MYNES_CORE_CARTRIDGE_MAPPER_MMC3)
        return;
    if (!high) {
        if (cartridge->mmc3_a12_low_ticks != 255u) ++cartridge->mmc3_a12_low_ticks;
        cartridge->mmc3_a12_high = LIB_FALSE;
        return;
    }
    if (cartridge->mmc3_a12_high) return;
    if (cartridge->mmc3_a12_low_ticks < 8u) {
        cartridge->mmc3_a12_high = LIB_TRUE;
        cartridge->mmc3_a12_low_ticks = 0u;
        return;
    }
    cartridge->mmc3_a12_high = LIB_TRUE;
    cartridge->mmc3_a12_low_ticks = 0u;
    if (cartridge->mmc3_irq_reload || cartridge->mmc3_irq_counter == 0u) {
        cartridge->mmc3_irq_counter = cartridge->mmc3_irq_latch;
        cartridge->mmc3_irq_reload = LIB_FALSE;
    } else --cartridge->mmc3_irq_counter;
    if (cartridge->mmc3_irq_counter == 0u && cartridge->mmc3_irq_enabled)
        cartridge->mmc3_irq_asserted = LIB_TRUE;
}

lib_bool app_mynes_core_cartridge_irq_asserted(const app_mynes_core_cartridge *cartridge)
{
    return cartridge != LIB_NULL && cartridge->mmc3_irq_asserted;
}

lib_size app_mynes_core_cartridge_battery_ram_byte_count(const app_mynes_core_cartridge *cartridge)
{ return cartridge != LIB_NULL && cartridge->battery_backed ? 8192u : 0u; }

lib_u64 app_mynes_core_cartridge_battery_identity(const app_mynes_core_cartridge *cartridge)
{ return app_mynes_core_cartridge_battery_ram_byte_count(cartridge) == 0u ? 0u :
    cartridge->content_identity; }

lib_status app_mynes_core_cartridge_export_battery_ram(const app_mynes_core_cartridge *cartridge,
    void *bytes, lib_size byte_count)
{
    if (bytes == LIB_NULL || byte_count != app_mynes_core_cartridge_battery_ram_byte_count(cartridge))
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_copy(bytes, cartridge->prg_ram, byte_count);
    return LIB_STATUS_OK;
}

lib_status app_mynes_core_cartridge_import_battery_ram(app_mynes_core_cartridge *cartridge,
    const void *bytes, lib_size byte_count)
{
    if (bytes == LIB_NULL || byte_count != app_mynes_core_cartridge_battery_ram_byte_count(cartridge))
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_copy(cartridge->prg_ram, bytes, byte_count);
    cartridge->prg_ram_dirty = LIB_FALSE;
    return LIB_STATUS_OK;
}
