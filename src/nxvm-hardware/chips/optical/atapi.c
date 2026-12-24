#include "nxvm-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

typedef struct x86_cd_unit {
    lib_u8 error, reason, sector, status;
    lib_u16 count;
    x86_disc disc;
} x86_cd_unit;

struct x86_atapi {
    x86_optical drives[2];
    lib_size units;
    x86_optical_irq irq;
    void *context;
    const char *model;
    x86_cd_unit unit[2];
    lib_u8 control, select, features;
    lib_bool pending, packet, dma;
    lib_u32 cursor, end, limit;
    x86_mmc command;
};

x86_atapi *x86_atapi_create(const x86_optical *drives, lib_size count,
    const char *model, x86_optical_irq irq, void *context)
{
    if (!count || count > 2) return LIB_NULL;
    x86_atapi *cd = lib_allocate_zero(1, sizeof(*cd));
    if (!cd) return LIB_NULL;
    cd->units = count;
    lib_memory_copy(cd->drives, drives, count * sizeof(*drives));
    cd->irq = irq;
    cd->context = context;
    cd->model = model;
    return cd;
}

void x86_atapi_destroy(x86_atapi *cd)
{
    lib_release(cd);
}

lib_u32 x86_atapi_dma(x86_atapi *cd, lib_u8 **data)
{
    if (!cd->dma) return 0;
    if (data) *data = cd->command.data;
    return cd->command.length;
}

enum { READY = 0x40, DRQ = 8, ERR = 1, NIEN = 2, SRST = 4 };

static void irq(x86_atapi *cd, lib_bool pending)
{
    cd->pending = pending;
    cd->irq(cd->context, pending && !(cd->control & NIEN));
}

static void signature(x86_cd_unit *unit)
{
    unit->error = 1;
    unit->reason = unit->sector = 1;
    unit->count = 0xeb14;
    unit->status = 0;
}

void x86_atapi_reset(x86_atapi *cd)
{
    cd->select = cd->control = cd->features = 0;
    cd->packet = cd->dma = LIB_FALSE;
    for (lib_size i = 0; i < cd->units; ++i) signature(&cd->unit[i]);
    irq(cd, LIB_FALSE);
}

void x86_atapi_complete(x86_atapi *cd, lib_bool success)
{
    x86_cd_unit *unit = &cd->unit[cd->select];
    if (!success && cd->dma) {
        unit->disc.key = 0x0b; /* aborted transport */
        unit->disc.asc = 0;
    }
    cd->dma = LIB_FALSE;
    unit->reason = 3;
    unit->error = success ? 0 : (lib_u8)((unit->disc.key << 4) | 4u);
    unit->status = success ? READY : READY | ERR;
    irq(cd, LIB_TRUE);
}

static void next_phase(x86_atapi *cd)
{
    x86_cd_unit *unit = &cd->unit[cd->select];
    if (cd->cursor >= cd->command.length) {
        x86_atapi_complete(cd, LIB_TRUE);
        return;
    }
    lib_u32 bytes = cd->command.length - cd->cursor;
    if (bytes > cd->limit) bytes = cd->limit;
    unit->count = (lib_u16)bytes;
    unit->reason = 2;
    unit->status = READY | DRQ;
    cd->end = cd->cursor + bytes;
    irq(cd, LIB_TRUE);
}

static lib_u16 read_word(x86_atapi *cd, x86_cd_unit *unit)
{
    if (!(unit->status & DRQ) || cd->packet) return 0xffff;
    lib_u16 word = cd->command.data[cd->cursor++];
    if (cd->cursor < cd->end) word |= (lib_u16)cd->command.data[cd->cursor++] << 8;
    if (cd->cursor == cd->end) {
        if (unit->reason == 2) next_phase(cd);
        else unit->status = READY;
    }
    return word;
}

lib_status x86_atapi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    x86_atapi *cd = owner;
    port &= 0x207u;
    x86_cd_unit *unit = &cd->unit[cd->select];
    if (cd->select >= cd->units) {
        *value = 0;
        return LIB_STATUS_OK;
    }
    switch (port) {
    case 0: *value = read_word(cd, unit); break;
    case 1: *value = unit->error; break;
    case 2: *value = unit->reason; break;
    case 3: *value = unit->sector; break;
    case 4: *value = unit->count & 255u; break;
    case 5: *value = unit->count >> 8; break;
    case 6: *value = 0xa0u | (cd->select << 4); break;
    default:
        if (port == 7) irq(cd, LIB_FALSE);
        *value = cd->control & SRST ? 0x80u : unit->status;
        break;
    }
    return LIB_STATUS_OK;
}

static void identify(x86_atapi *cd, x86_cd_unit *unit)
{
    lib_u16 words[256] = {
        [0] = 0x8580, [49] = 0x0300, [53] = 2, [63] = 7,
        [64] = 3, [80] = 0x003e
    };
    const char *model = cd->model;
    for (lib_u32 i = 0; i < 20u; ++i)
        words[27 + i] = (lib_u16)((model[i * 2] << 8) | model[i * 2 + 1]);
    lib_memory_copy(cd->command.data, words, sizeof(words));
    cd->end = sizeof(words);
    unit->status = READY | DRQ;
    unit->reason = 0;
    irq(cd, LIB_TRUE);
}

static void command(x86_atapi *cd, x86_cd_unit *unit, lib_u8 opcode)
{
    cd->cursor = 0;
    unit->error = 0;
    switch (opcode) {
    case 0x08:
        signature(unit);
        break;
    case 0xa1:
        identify(cd, unit);
        break;
    case 0xa0:
        cd->limit = unit->count & 0xfffeu;
        if (!cd->limit) cd->limit = 0xfffeu;
        cd->packet = LIB_TRUE;
        unit->reason = 1;
        unit->status = READY | DRQ;
        break;
    case 0xef:
        x86_atapi_complete(cd, cd->features == 3u);
        break;
    default:
        signature(unit);
        x86_atapi_complete(cd, LIB_FALSE);
        break;
    }
}

static void packet(x86_atapi *cd, lib_u8 bytes, lib_u32 value)
{
    if (!cd->packet || bytes > sizeof(cd->command.cdb) - cd->cursor) return;
    for (lib_u8 i = 0; i < bytes; ++i, value >>= 8)
        cd->command.cdb[cd->cursor++] = (lib_u8)value;
    if (cd->cursor < sizeof(cd->command.cdb)) return;
    cd->packet = LIB_FALSE;
    cd->cursor = 0;
    if (!x86_mmc_execute(&cd->command, &cd->unit[cd->select].disc, &cd->drives[cd->select])) x86_atapi_complete(cd, LIB_FALSE);
    else if (cd->command.length && (cd->features & 1u)) {
        cd->unit[cd->select].status = 0x80;
        cd->dma = LIB_TRUE;
    } else next_phase(cd);
}

lib_status x86_atapi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    x86_atapi *cd = owner;
    port &= 0x207u;
    x86_cd_unit *unit = &cd->unit[cd->select];
    const lib_u8 v = (lib_u8)value;
    if (port == 0x206) {
        if (v & SRST) x86_atapi_reset(cd);
        cd->control = v;
        irq(cd, cd->pending);
    } else if (port == 0) {
        packet(cd, bytes, value);
    } else if (!(unit->status & (0x80 | DRQ)) && !(cd->control & SRST)) {
        if (port == 6) cd->select = (v >> 4) & 1u;
        else if (cd->select < cd->units) {
            switch (port) {
            case 1: cd->features = v; break;
            case 2: unit->reason = v; break;
            case 3: unit->sector = v; break;
            case 4: unit->count = (unit->count & 0xff00u) | v; break;
            case 5: unit->count = (unit->count & 255u) | (v << 8); break;
            case 7:
                irq(cd, LIB_FALSE);
                command(cd, unit, v);
                break;
            }
        }
    }
    return LIB_STATUS_OK;
}
