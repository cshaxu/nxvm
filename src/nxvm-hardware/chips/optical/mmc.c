#include "nxvm-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

static lib_u32 number(const lib_u8 *p)
{
    return ((lib_u32)p[0] << 24) | ((lib_u32)p[1] << 16) | ((lib_u32)p[2] << 8) | p[3];
}

static void encode(lib_u8 *p, lib_u32 n)
{
    p[0] = (lib_u8)(n >> 24);
    p[1] = (lib_u8)(n >> 16);
    p[2] = (lib_u8)(n >> 8);
    p[3] = (lib_u8)n;
}

static lib_bool check(x86_disc *unit, lib_u8 key, lib_u8 asc)
{
    unit->key = key;
    unit->asc = asc;
    return LIB_FALSE;
}

static lib_bool reply(x86_mmc *cd, lib_u32 length, lib_u32 allocation)
{
    cd->length = length < allocation ? length : allocation;
    return LIB_TRUE;
}

static lib_bool read_blocks(x86_mmc *cd, x86_disc *unit, const x86_optical *drive, lib_u32 sectors)
{
    const lib_u8 *c = cd->cdb;
    const lib_u32 lba = number(c + 2);
    const lib_u32 count = c[0] == 0xa8u ? number(c + 6) : number(c + 5) & 0xffffu;
    if (!count) return LIB_TRUE;
    if (lba >= sectors || count > sectors - lba) return check(unit, 5, 0x21);
    if (count > sizeof(cd->data) / X86_CD_SECTOR) return check(unit, 5, 0x24);
    if (!drive->read(drive->context, lba, count, cd->data)) return check(unit, 3, 0x11);
    cd->length = count * X86_CD_SECTOR;
    return LIB_TRUE;
}

static void address(lib_u8 *p, lib_u32 lba, lib_bool msf)
{
    if (!msf) {
        encode(p, lba);
        return;
    }
    lba += 150u;
    p[1] = (lib_u8)(lba / 4500u);
    p[2] = (lib_u8)(lba / 75u % 60u);
    p[3] = (lib_u8)(lba % 75u);
}

/* Single data track. Session information has no lead-out descriptor. */
static lib_bool toc(x86_mmc *cd, x86_disc *unit, lib_u32 blocks, lib_u16 allocation)
{
    const lib_u8 *c = cd->cdb;
    const lib_u8 format = (c[2] & 15u) | (c[9] >> 6);
    if (format > 1u || (c[6] > 1u && c[6] != 0xaau)) return check(unit, 5, 0x24);
    lib_u8 *p = cd->data;
    p[2] = p[3] = 1;
    lib_u32 size = 4;
    if (c[6] != 0xaau || format) {
        p[5] = 0x14;
        p[6] = 1;
        address(p + 8, 0, (c[1] & 2u) != 0);
        size += 8;
    }
    if (!format) {
        p[size + 1] = 0x14;
        p[size + 2] = 0xaa;
        address(p + size + 4, blocks, (c[1] & 2u) != 0);
        size += 8;
    }
    p[1] = (lib_u8)(size - 2u);
    return reply(cd, size, allocation);
}

static lib_bool capabilities(x86_mmc *cd, x86_disc *unit, lib_u16 allocation)
{
    lib_u8 *p = cd->data;
    const lib_u8 page = cd->cdb[2] & 63u;
    if (page != 0x2au && page != 0x3fu) return check(unit, 5, 0x24);
    p[1] = 30;
    p[3] = 0x80; /* write protected */
    p[8] = 0x2a;
    p[9] = 22;
    p[10] = 8; /* DVD-ROM */
    p[14] = 0x29u | (unit->locked ? 2u : 0u);
    p[16] = p[22] = 0x15;
    p[17] = p[23] = 0xa4;
    p[19] = 2;
    return reply(cd, 32, allocation);
}

static lib_bool media_command(x86_mmc *cd, x86_disc *unit,
    const x86_optical *drive, lib_u16 allocation)
{
    if (unit->unloaded) return check(unit, 2, 0x3a);
    lib_bool changed;
    const lib_u32 sectors = drive->probe(drive->context, &changed);
    if (!sectors) return check(unit, 2, 0x3a);
    if (changed)
        return check(unit, 6, 0x28);

    switch (cd->cdb[0]) {
    case 0: return LIB_TRUE; /* TEST UNIT READY */
    case 0x25:
        encode(cd->data, sectors - 1u);
        encode(cd->data + 4, X86_CD_SECTOR);
        cd->length = 8;
        return LIB_TRUE;
    case 0x28:
    case 0xa8: return read_blocks(cd, unit, drive, sectors);
    case 0x43: return toc(cd, unit, sectors, allocation);
    default: return check(unit, 5, 0x20);
    }
}

lib_bool x86_mmc_execute(x86_mmc *cd, x86_disc *unit, const x86_optical *drive)
{
    const lib_u8 *c = cd->cdb;
    lib_u8 *p = cd->data;
    const lib_u16 allocation = (lib_u16)number(c + 5);
    cd->length = 0;
    lib_memory_set(p, 0, 36);
    switch (c[0]) {
    case 0x03: /* REQUEST SENSE */
        p[0] = 0x70;
        p[2] = unit->key;
        p[7] = 10;
        p[12] = unit->asc;
        unit->key = unit->asc = 0;
        return reply(cd, 18, c[4]);
    case 0xa0: { /* REPORT LUNS. One ordinary LUN, address zero. */
        lib_u32 limit = number(c + 6);
        if (limit < 16 || c[2] > 2) return check(unit, 5, 0x24);
        if (c[2] == 1) return reply(cd, 8, limit); /* No well-known LUNs. */
        p[3] = 8;
        return reply(cd, 16, limit);
    }
    case 0x12: /* INQUIRY */
        if (c[1] & 1u) return check(unit, 5, 0x24);
        p[0] = 5;
        p[1] = 0x80;
        p[2] = p[3] = 2;
        p[4] = 31;
        lib_memory_copy(p + 8, drive->inquiry, 28);
        return reply(cd, 36, c[4]);
    case 0x1b:
        if (c[4] & 2u) {
            if (unit->locked && !(c[4] & 1u)) return check(unit, 5, 0x53);
            unit->unloaded = !(c[4] & 1u);
        }
        return LIB_TRUE;
    case 0x1e:
        unit->locked = (c[4] & 1u) != 0;
        return LIB_TRUE;
    case 0x5a: return capabilities(cd, unit, allocation);
    default: return media_command(cd, unit, drive, allocation);
    }
}
